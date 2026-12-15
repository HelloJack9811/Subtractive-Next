#pragma once
// 噪声（C7、C8）：每声部独立 PRNG，White / Pink 离散切换。
// 切换类型时清零粉噪声滤波器状态、保留 PRNG 状态（架构 6.3）。

#include <cstdint>

#include "dsp/DspTypes.h"

namespace subnext::dsp {

class Noise
{
public:
    // 注入初始种子（splitmix32 状态）。测试用固定种子保证确定性。
    void seed(std::uint32_t s) { state_ = s; }

    // 切换噪声类型时调用：清零粉噪声滤波器状态，保留 PRNG。
    void clearPinkState()
    {
        b0_ = b1_ = b2_ = 0.0f;
    }

    // 生成一个采样，范围约 [-1, +1]。
    float process(NoiseType type);

    // 供测试观察白噪声原始值。
    float whiteSample();

private:
    std::uint32_t nextUint32();

    std::uint32_t state_ = 0x9E3779B9u;
    float b0_ = 0.0f, b1_ = 0.0f, b2_ = 0.0f;
};

} // namespace subnext::dsp
