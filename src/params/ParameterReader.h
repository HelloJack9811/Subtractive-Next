#pragma once
// APVTS → EngineParams 快照读取（架构 4.1 / 4.3）。
// read() 返回目标快照；advance() 以约 8 ms 时间常数把内部快照向目标步进，
// 连续参数平滑，离散参数（枚举 / 布尔 / 整数）立即跟随（4.2）。

#include <juce_audio_processors/juce_audio_processors.h>

#include "engine/EngineParams.h"

namespace subnext::params {

class ParameterReader
{
public:
    explicit ParameterReader(juce::AudioProcessorValueTreeState& apvts)
        : apvts_(apvts)
    {
    }

    void setSampleRate(double fs) { fs_ = fs; }

    engine::EngineParams read() const;

    // 每个 sub-block 调用一次：向目标推进并返回当前平滑快照。
    engine::EngineParams advance(const engine::EngineParams& target, int numSamples);

private:
    float raw(const char* id) const;
    int rawInt(const char* id) const { return static_cast<int>(std::lround(raw(id))); }
    bool rawBool(const char* id) const { return raw(id) > 0.5f; }

    juce::AudioProcessorValueTreeState& apvts_;
    engine::EngineParams current_{};
    bool primed_ = false;
    double fs_ = 48000.0;
};

} // namespace subnext::params
