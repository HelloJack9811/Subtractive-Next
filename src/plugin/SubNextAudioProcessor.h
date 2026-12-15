#pragma once
// SubNext 音频处理器（M5）：APVTS 参数层 → EngineParams 快照 → 引擎渲染；
// Standalone MIDI 设备输入解析为引擎事件；FX1 模式切换的参数层同步（H1 / 4.5）；
// JSON 状态与预设（处理器状态 + PresetManager）。

#include <atomic>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "engine/SynthEngine.h"
#include "params/ParameterReader.h"
#include "params/PresetManager.h"

namespace subnext::plugin {

class SubNextAudioProcessor : public juce::AudioProcessor,
                              private juce::AsyncUpdater
{
public:
    SubNextAudioProcessor();
    ~SubNextAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    const juce::String getName() const override { return "SubNext"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& parameters() { return apvts_; }
    subnext::params::PresetManager& presets() { return presetManager_; }

private:
    void handleAsyncUpdate() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyFx1ModeDefaultsToParameters(engine::Fx1Mode mode); // 消息线程（H1 参数层同步）

    juce::AudioProcessorValueTreeState apvts_;
    subnext::engine::SynthEngine engine_;
    subnext::params::ParameterReader reader_;
    subnext::params::PresetManager presetManager_;

    std::vector<subnext::engine::EngineEvent> events_;
    std::vector<subnext::engine::EngineEvent> chunkEvents_;
    std::vector<float> scratchL_, scratchR_;

    std::atomic<int> lastFx1Mode_ { -1 };
    std::atomic<bool> suppressFx1Sync_ { false }; // 预设 / 宿主状态加载后首个块同步模式，不触发重置

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SubNextAudioProcessor)
};

} // namespace subnext::plugin
