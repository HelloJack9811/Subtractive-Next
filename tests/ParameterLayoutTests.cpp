// 参数布局与读取测试（架构 10.1 ParameterLayoutTests）：
// 78 参数注册、ID 唯一、默认值 / 范围 / 选项键与 ParameterSpecs 一致、
// 对数映射、全部可自动化；ParameterReader 的自然单位换算与离散跟随。

#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <set>

#include "engine/EngineTypes.h"
#include "params/ParameterIDs.h"
#include "params/ParameterLayout.h"
#include "params/ParameterReader.h"
#include "params/ParameterSpecs.h"

namespace {

// 测试用最小音频处理器（承载 APVTS）。
class DummyProcessor : public juce::AudioProcessor
{
public:
    DummyProcessor()
        : apvts(*this, nullptr, "Parameters", subnext::params::createParameterLayout())
    {
    }

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        buffer.clear();
    }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "Dummy"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::AudioProcessorValueTreeState apvts;
};

class ParameterLayoutTests : public juce::UnitTest
{
public:
    ParameterLayoutTests() : juce::UnitTest("ParameterLayoutTests") {}

    void runTest() override
    {
        testLayoutCompleteness();
        testDefaultsAndRanges();
        testChoiceKeys();
        testReader();
    }

private:
    void testLayoutCompleteness()
    {
        beginTest("layout: 78 params, unique ids, automatable, matches specs");

        DummyProcessor proc;
        expect(proc.getNumParameters() == 78);

        std::set<std::string> seen;
        for (const auto& spec : subnext::params::parameterSpecs()) {
            const bool first = seen.insert(spec.id).second;
            expect(first); // specs 无重复
            auto* param = proc.apvts.getParameter(spec.id);
            expect(param != nullptr);
            if (param == nullptr)
                continue;
            expect(param->isAutomatable()); // 全部可自动化（后续 VST3 暴露给宿主）
            expect(param->getName(64) == juce::String(spec.label));
        }
        expect(seen.size() == 78);
        expect(static_cast<int>(seen.size()) == subnext::params::kNumParameters);
    }

    void testDefaultsAndRanges()
    {
        beginTest("layout: defaults, ranges, log skew, intervals");

        DummyProcessor proc;
        for (const auto& spec : subnext::params::parameterSpecs()) {
            auto* param = proc.apvts.getParameter(spec.id);
            if (param == nullptr)
                continue;

            const double tol = 1.0e-4;
            switch (spec.kind) {
            case subnext::params::ParamKind::Float: {
                auto* p = dynamic_cast<juce::AudioParameterFloat*>(param);
                expect(p != nullptr);
                if (p == nullptr)
                    break;
                const auto range = p->getNormalisableRange();
                expect(std::fabs(range.start - spec.minValue) < tol);
                expect(std::fabs(range.end - spec.maxValue) < tol);
                const double expectedDefault = range.convertTo0to1(
                    static_cast<float>(spec.defaultValue));
                // AudioParameterFloat 把 getDefaultValue 藏成 private，走基类接口。
                expect(std::fabs(param->getDefaultValue() - expectedDefault) < tol);
                // 对数 / 线性映射。
                if (spec.logarithmic)
                    expect(std::fabs(range.skew - 1.0f) > 0.01f);
                else
                    expect(std::fabs(range.skew - 1.0f) < 1.0e-6f);
                if (spec.id == subnext::params::kPitchBendRange)
                    expect(std::fabs(range.interval - 1.0f) < 1.0e-6f);
                break;
            }
            case subnext::params::ParamKind::Int: {
                auto* p = dynamic_cast<juce::AudioParameterInt*>(param);
                expect(p != nullptr);
                if (p == nullptr)
                    break;
                expect(p->getRange().getStart() == static_cast<int>(spec.minValue));
                expect(p->getRange().getEnd() == static_cast<int>(spec.maxValue));
                expect(p->get() == static_cast<int>(spec.defaultValue));
                break;
            }
            case subnext::params::ParamKind::Bool: {
                auto* p = dynamic_cast<juce::AudioParameterBool*>(param);
                expect(p != nullptr);
                if (p == nullptr)
                    break;
                expect(p->get() == (spec.defaultValue > 0.5));
                break;
            }
            case subnext::params::ParamKind::Choice:
                break; // 在 testChoiceKeys 中覆盖
            }
        }
    }

    void testChoiceKeys()
    {
        beginTest("layout: choice options match stable keys and defaults");

        DummyProcessor proc;
        for (const auto& spec : subnext::params::parameterSpecs()) {
            if (spec.kind != subnext::params::ParamKind::Choice)
                continue;
            auto* p = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(spec.id));
            expect(p != nullptr);
            if (p == nullptr)
                continue;
            expect(p->choices.size() == spec.numOptions);
            for (int i = 0; i < spec.numOptions; ++i)
                expect(p->choices[i] == juce::String(spec.options[i]));
            expect(p->getIndex() == spec.defaultOptionIndex);
        }
        // 关键选项组抽查。
        auto* fx1 = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(
            subnext::params::kFx1Mode));
        expect(fx1 != nullptr && fx1->choices[0] == "Off");
        auto* dest = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(
            subnext::params::kLfo1Destination));
        expect(dest != nullptr && dest->choices.size() == 12 && dest->choices[0] == "None");
    }

    void testReader()
    {
        beginTest("parameter reader: natural units, enum mapping, discrete follow");

        DummyProcessor proc;
        subnext::params::ParameterReader reader(proc.apvts);
        reader.setSampleRate(48000.0);

        auto setFloat = [&](const char* id, float v) {
            if (auto* p = proc.apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(v));
        };
        auto setChoiceIndex = [&](const char* id, int idx) {
            if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id)))
                p->setValueNotifyingHost(
                    p->choices.size() > 1 ? static_cast<float>(idx) / (p->choices.size() - 1) : 0.0f);
        };
        auto setBool = [&](const char* id, bool b) {
            if (auto* p = proc.apvts.getParameter(id))
                p->setValueNotifyingHost(b ? 1.0f : 0.0f);
        };

        setFloat(subnext::params::kHpfCutoff, 5000.0f);
        setFloat(subnext::params::kLpfCutoff, 800.0f);
        setFloat(subnext::params::kLpfResonance, 40.0f);
        setChoiceIndex(subnext::params::kVoiceMode, 1);          // Mono
        setChoiceIndex(subnext::params::kOsc1Wave, 4);           // Saw
        setChoiceIndex(subnext::params::kLfo1Destination, 9);    // LpfCutoff（None=0 起 9 号）
        setFloat(subnext::params::kLfo1Depth, -0.5f);
        setBool(subnext::params::kLfo1Sync, true);
        setFloat(subnext::params::kMasterVolume, -6.0f);
        setFloat(subnext::params::kFx2TimeL, 700.0f);
        setBool(subnext::params::kFx2Pingpong, true);

        const auto p = reader.read();
        expect(std::fabs(p.hpf.cutoffHz - 5000.0f) < 0.1f);
        expect(std::fabs(p.lpf.cutoffHz - 800.0f) < 0.1f);
        expect(std::fabs(p.lpf.resonance - 0.4f) < 1.0e-4f);
        expect(p.voiceMode == subnext::engine::VoiceMode::Mono);
        expect(p.osc1.wave == subnext::engine::OscWaveform::Saw);
        expect(p.routing[static_cast<int>(subnext::engine::ModSource::Lfo1)].destination
               == subnext::engine::ModDestination::LpfCutoff);
        expect(std::fabs(p.routing[static_cast<int>(subnext::engine::ModSource::Lfo1)].depthNorm
                         + 0.5f) < 1.0e-4f);
        expect(p.lfo1.sync);
        expect(std::fabs(p.masterVolumeDb + 6.0f) < 1.0e-4f);
        expect(std::fabs(p.fx2.timeMsL - 700.0f) < 0.1f);
        expect(p.fx2.pingpong);

        // 平滑：首步 priming（current = 目标），改目标后向新目标收敛，离散立即跟随。
        reader.advance(p, 480); // priming
        auto target2 = p;
        target2.lpf.cutoffHz = 2000.0f;
        const auto mid = reader.advance(target2, 480);
        expect(mid.lpf.cutoffHz > 800.0f && mid.lpf.cutoffHz < 2000.0f);
        expect(mid.voiceMode == target2.voiceMode && mid.fx2.pingpong);
        for (int i = 0; i < 40; ++i)
            reader.advance(target2, 480);
        const auto done = reader.advance(target2, 480);
        expect(std::fabs(done.lpf.cutoffHz - 2000.0f) < 1.0f);
    }
};

static ParameterLayoutTests parameterLayoutTests;

} // namespace
