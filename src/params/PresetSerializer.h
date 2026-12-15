#pragma once
// JSON 状态与预设序列化（架构 4.4，J4）。
// 结构：{ "format": "subnext.preset" | "subnext.state", "version": 1, "name": "...",
//         "parameters": { "<参数ID>": 值 } }
// 取值规则：浮点写自然单位数值；选项写稳定选项键；整数写整数；布尔写 true/false。
// 读取规则：缺失填默认、未知忽略、非法钳制/回退；version 走迁移入口。

#include <juce_audio_processors/juce_audio_processors.h>

namespace subnext::params {

class PresetSerializer
{
public:
    static constexpr int kCurrentVersion = 1;

    static juce::var serialize(juce::AudioProcessorValueTreeState& apvts,
                               const juce::String& name, const juce::String& format);

    // 应用到 apvts；返回是否成功。outName 带出预设名（缺失时 "Init"）。
    static bool deserialize(const juce::var& json, juce::AudioProcessorValueTreeState& apvts,
                            juce::String& outName);

    // 版本迁移入口（当前 v1：无操作）。
    static void migrate(juce::var& json, int fromVersion);
};

} // namespace subnext::params
