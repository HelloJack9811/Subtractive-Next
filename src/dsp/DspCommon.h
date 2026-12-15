#pragma once
// DSP 层公共数值工具。本层不依赖 JUCE，保持可确定性单测。

#include <cmath>

namespace subnext::dsp {

// 标量钳制。
template <typename T>
constexpr T clamp(T value, T lo, T hi) noexcept
{
    return value < lo ? lo : (value > hi ? hi : value);
}

// 冲洗接近 0 的非正规数，避免延迟线 / 滤波器在静音时挂住 denormal。
float flushDenormal(float value) noexcept;

// dB <-> 线性增益。
double dbToGain(double db) noexcept;
double gainToDb(double gain) noexcept;

// 平滑软限幅：|x| ≤ knee 保持线性；超过后 tanh 压缩，渐近 knee + width。
// C1 连续；用于 SVF 共振路径限幅与主输出软限幅（拐点为听感初值）。
float softSaturate(float x, float knee = 0.9f, float width = 0.1f) noexcept;

// 一阶低通（反馈回路 Tone、参数平滑等使用）。
class OnePoleLowpass
{
public:
    void reset() { y_ = 0.0f; }

    // 由截止频率计算系数（每块或每采样调用皆可）。
    static float coefficientFor(float cutoffHz, double sampleRate)
    {
        const float a = 1.0f - std::exp(-2.0f * 3.14159265358979f
                                        * cutoffHz / static_cast<float>(sampleRate));
        return a < 1.0f ? a : 1.0f;
    }

    void setCoefficient(float a) { a_ = a; }

    float process(float x)
    {
        y_ += a_ * (x - y_);
        return y_;
    }

private:
    float y_ = 0.0f;
    float a_ = 1.0f;
};

} // namespace subnext::dsp
