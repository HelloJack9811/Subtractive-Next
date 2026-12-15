#pragma once
// 原生参数界面（M5 过渡版）：顶部预设栏 + JUCE Generic 参数编辑器（覆盖 78 参数）。
// 分组面板版原生 UI（UI-1）与最终自绘 UI 属 M6 / 后续 FigCraft 流程。

#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "plugin/SubNextAudioProcessor.h"

namespace subnext::plugin {

class SubNextAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit SubNextAudioProcessorEditor(SubNextAudioProcessor& processor);

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SubNextAudioProcessor& processor_;
    juce::Label presetLabel_;
    juce::TextButton prevBtn_, nextBtn_, saveBtn_, saveAsBtn_, loadBtn_;
    juce::Viewport viewport_;
    std::unique_ptr<juce::GenericAudioProcessorEditor> generic_;
    std::unique_ptr<juce::FileChooser> chooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SubNextAudioProcessorEditor)
};

} // namespace subnext::plugin
