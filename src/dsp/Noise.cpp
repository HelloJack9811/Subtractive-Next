#include "dsp/Noise.h"

namespace subnext::dsp {

std::uint32_t Noise::nextUint32()
{
    // splitmix32。
    std::uint32_t z = (state_ += 0x9E3779B9u);
    z ^= z >> 16;
    z *= 0x21F0AAADu;
    z ^= z >> 15;
    z *= 0x735A2D97u;
    z ^= z >> 15;
    return z;
}

float Noise::whiteSample()
{
    // 24 位整型映射到 [-1, +1)。
    // 用 double 计算映射，避免 16777215 在 float 舍入到 2^24 触顶 ±1。
    const float white = static_cast<float>(static_cast<double>(nextUint32() >> 8) * (1.0 / 8388608.0) - 1.0);
    return white;
}

float Noise::process(NoiseType type)
{
    const float white = whiteSample();
    if (type == NoiseType::White)
        return white;

    // Paul Kellet 经济型 3 极点粉噪声近似（架构 6.3）。
    b0_ = 0.99765f * b0_ + white * 0.0990460f;
    b1_ = 0.96300f * b1_ + white * 0.2965164f;
    b2_ = 0.57000f * b2_ + white * 1.0526913f;
    // 标定缩放：0.25 初值实测 100 秒峰值约 2.13，乘 0.10 后峰值 < 0.9（架构 6.3 的范围校准）。
    return (b0_ + b1_ + b2_ + white * 0.1848f) * 0.10f;
}

} // namespace subnext::dsp
