#include "plugin/SubNextAudioProcessor.h"

#include <algorithm>

#include "params/ParameterIDs.h"
#include "params/ParameterLayout.h"
#include "params/PresetSerializer.h"
#include "plugin/SubNextAudioProcessorEditor.h"

namespace subnext::plugin {

using namespace subnext::engine;
using namespace subnext::params;

SubNextAudioProcessor::SubNextAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts_(*this, nullptr, "Parameters", createLayout())
    , reader_(apvts_)
    , presetManager_(apvts_, [this] { suppressFx1Sync_.store(true, std::memory_order_relaxed); })
{
}

SubNextAudioProcessor::~SubNextAudioProcessor()
{
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout SubNextAudioProcessor::createLayout()
{
    return subnext::params::createParameterLayout();
}

void SubNextAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine_.prepare(sampleRate, samplesPerBlock);
    reader_.setSampleRate(sampleRate);
    events_.clear();
    events_.reserve(256);
    chunkEvents_.reserve(256);
    scratchL_.assign(static_cast<size_t>(samplesPerBlock), 0.0f);
    scratchR_.assign(static_cast<size_t>(samplesPerBlock), 0.0f);
    suppressFx1Sync_.store(true, std::memory_order_relaxed); // 首块只同步模式，不触发重置
}

void SubNextAudioProcessor::releaseResources() {}

bool SubNextAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (!layouts.getMainInputChannelSet().isDisabled())
        return false;
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SubNextAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // ---- 参数目标快照（原子读取）----
    const auto target = reader_.read();

    // ---- FX1 模式切换：触发参数层同步（写回该模式默认值，H1 / 4.5）----
    const int newMode = static_cast<int>(target.fx1.mode);
    if (suppressFx1Sync_.load(std::memory_order_relaxed)) {
        suppressFx1Sync_.store(false, std::memory_order_relaxed); // 预设 / 宿主状态加载：只同步，不重置
    } else if (lastFx1Mode_.load(std::memory_order_relaxed) != -1
               && lastFx1Mode_.load(std::memory_order_relaxed) != newMode) {
        triggerAsyncUpdate();
    }
    lastFx1Mode_.store(newMode, std::memory_order_relaxed);

    // ---- MIDI → 引擎事件 ----
    events_.clear();
    for (const auto metadata : midi) {
        const auto& msg = metadata.getMessage();
        const int pos = metadata.samplePosition;
        if (msg.isNoteOn() && msg.getVelocity() > 0) {
            events_.push_back({ pos, EngineEvent::Type::NoteOn,
                                msg.getNoteNumber(), msg.getFloatVelocity() });
        } else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0)) {
            events_.push_back({ pos, EngineEvent::Type::NoteOff, msg.getNoteNumber(), 0.0f });
        } else if (msg.isPitchWheel()) {
            const float v = juce::jlimit(-1.0f, 1.0f,
                                         (msg.getPitchWheelValue() - 8192) / 8192.0f);
            events_.push_back({ pos, EngineEvent::Type::PitchBend, 0, v });
        } else if (msg.isController()) {
            const int cc = msg.getControllerNumber();
            if (cc == 1 || cc == 11 || cc == 64 || cc == 120 || cc == 123)
                events_.push_back({ pos, EngineEvent::Type::CC, cc,
                                    msg.getControllerValue() / 127.0f });
        }
        // 其余消息 v1 忽略（5.2）。
    }

    // ---- 分块渲染：连续参数平滑（4.2），事件按采样位置对齐 ----
    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const int n = buffer.getNumSamples();
    const bool mono = outR == nullptr;

    int done = 0;
    int ev = 0;
    while (done < n) {
        const int chunk = std::min(64, n - done);
        const auto params = reader_.advance(target, chunk);

        chunkEvents_.clear();
        while (ev < static_cast<int>(events_.size())
               && events_[static_cast<size_t>(ev)].samplePos < done + chunk) {
            auto e = events_[static_cast<size_t>(ev++)];
            e.samplePos -= done;
            chunkEvents_.push_back(e);
        }

        if (mono) {
            engine_.renderStereo(params, chunkEvents_.data(),
                                 static_cast<int>(chunkEvents_.size()),
                                 scratchL_.data(), scratchR_.data(), chunk);
            std::copy_n(scratchL_.data(), static_cast<size_t>(chunk), outL + done);
        } else {
            engine_.renderStereo(params, chunkEvents_.data(),
                                 static_cast<int>(chunkEvents_.size()),
                                 outL + done, outR + done, chunk);
        }
        done += chunk;
    }
}

juce::AudioProcessorEditor* SubNextAudioProcessor::createEditor()
{
    return new SubNextAudioProcessorEditor(*this);
}

void SubNextAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto v = PresetSerializer::serialize(apvts_, presetManager_.currentName(),
                                               "subnext.state");
    const auto text = juce::JSON::toString(v);
    const auto bytes = text.toStdString();
    destData.append(bytes.data(), bytes.size());
}

void SubNextAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const auto text = juce::String::createStringFromData(data, sizeInBytes);
    juce::String name;
    if (PresetSerializer::deserialize(juce::JSON::parse(text), apvts_, name)) {
        presetManager_.setCurrentName(name);
        suppressFx1Sync_.store(true, std::memory_order_relaxed); // 不触发重置（4.5）
    }
}

// H1 参数层同步：把当前模式的参数组写回默认值（UI / 宿主自动化显示与引擎一致）。
void SubNextAudioProcessor::handleAsyncUpdate()
{
    applyFx1ModeDefaultsToParameters(static_cast<engine::Fx1Mode>(
        lastFx1Mode_.load(std::memory_order_relaxed)));
}

void SubNextAudioProcessor::applyFx1ModeDefaultsToParameters(engine::Fx1Mode mode)
{
    const auto apply = [&](const char* id, float natural) {
        if (auto* p = apvts_.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(natural));
    };

    switch (mode) {
    case engine::Fx1Mode::Chorus: {
        const auto d = Fx1Defaults::chorus();
        apply(kFx1ChorusRate, d.rate);
        apply(kFx1ChorusDepth, d.depth);
        apply(kFx1ChorusMix, d.mix);
        break;
    }
    case engine::Fx1Mode::Ensemble: {
        const auto d = Fx1Defaults::ensemble();
        apply(kFx1EnsembleRate, d.rate);
        apply(kFx1EnsembleDepth, d.depth);
        apply(kFx1EnsembleMix, d.mix);
        break;
    }
    case engine::Fx1Mode::Phaser: {
        const auto d = Fx1Defaults::phaser();
        apply(kFx1PhaserRate, d.rate);
        apply(kFx1PhaserDepth, d.depth);
        apply(kFx1PhaserCenter, d.centerHz);
        apply(kFx1PhaserFeedback, d.feedback);
        apply(kFx1PhaserMix, d.mix);
        break;
    }
    case engine::Fx1Mode::Off:
        break;
    }
}

} // namespace subnext::plugin
