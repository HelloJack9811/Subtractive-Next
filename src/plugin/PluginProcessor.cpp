// 格式封装入口：JUCE 插件格式层从这里取得处理器实例。

#include "plugin/SubNextAudioProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new subnext::plugin::SubNextAudioProcessor();
}
