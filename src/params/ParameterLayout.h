#pragma once
// APVTS 参数布局（M5）：由 ParameterSpecs（78 参数）生成。
// 浮点对数参数用 setSkewForCentre；选项参数的 choices 与稳定键一一对应。

#include <juce_audio_processors/juce_audio_processors.h>

namespace subnext::params {

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace subnext::params
