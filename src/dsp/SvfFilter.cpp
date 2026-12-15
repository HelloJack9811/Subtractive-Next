#include "dsp/SvfFilter.h"

#include <algorithm>
#include <cmath>

#include "dsp/DspCommon.h"

namespace subnext::dsp {

float SvfFilter::computeCutoffHz(float baseCutoffHz, float keytrack01, int noteNumber,
                                 float modOctaves, double sampleRate)
{
    const double baseOct = std::log2(static_cast<double>(baseCutoffHz < 20.0f ? 20.0f : baseCutoffHz));
    const double keyOct = static_cast<double>(keytrack01) * (noteNumber - 60) / 12.0;
    const double fcOct = baseOct + keyOct + static_cast<double>(modOctaves);
    double fc = std::pow(2.0, fcOct);
    const double hi = std::min(20000.0, 0.45 * sampleRate);
    fc = std::clamp(fc, 20.0, hi);
    return static_cast<float>(fc);
}

float SvfFilter::process(Mode mode, float input, float cutoffHz, float resonance01, double sampleRate)
{
    // 自激映射：r = 1 时 k ≈ 1e-4（架构 6.4）。
    const float r = std::clamp(resonance01, 0.0f, 1.0f);
    const float k = 2.0f * (1.0f - r) * (1.0f - r) + 0.0001f;

    const float fc = std::clamp(cutoffHz, 20.0f, static_cast<float>(std::min(20000.0, 0.45 * sampleRate)));
    const float g = std::tan(3.14159265358979f * fc / static_cast<float>(sampleRate));
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;

    const float v3 = input - ic2_;
    float v1 = a1 * ic1_ + a2 * v3;
    const float v2 = ic2_ + a2 * ic1_ + a3 * v3;

    // 共振反馈路径的极轻柔软限幅：仅在高幅度时起作用，防止自激无界。
    v1 = softSaturate(v1);

    ic1_ = 2.0f * v1 - ic1_;
    ic2_ = 2.0f * v2 - ic2_;

    float out = (mode == Mode::LowPass) ? v2 : (input - k * v1 - v2);

    // 适度增益补偿（初值 1/sqrt(1 + 2r)，听感调试后可校准）。
    const float gainComp = 1.0f / std::sqrt(1.0f + 2.0f * r);
    return out * gainComp;
}

} // namespace subnext::dsp
