#include "dsp/Phaser.h"

#include <algorithm>
#include <cmath>

#include "dsp/DspCommon.h"

namespace subnext::dsp {

namespace {
constexpr float kFeedbackSafety = 0.85f; // 反馈安全系数（初值）
constexpr float kSweepOct = 2.0f;        // Depth 100% 的上下扫频范围（初值）

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
} // namespace

void Phaser::prepare(double sampleRate)
{
    fs_ = sampleRate;
    lfoL_.reset();
    lfoR_.reset();
    lfoR_.setPhase(0.25f); // L / R 相位差 90°
    fbState_ = 0.0f;
    clear();
}

void Phaser::clear()
{
    for (int c = 0; c < 2; ++c)
        for (int s = 0; s < kStages; ++s)
            x1_[c][s] = y1_[c][s] = 0.0f;
    fbState_ = 0.0f;
}

void Phaser::process(float input, float rateHz, float depth01, float centerHz,
                     float feedback01, float mix01, float& outL, float& outR)
{
    const float depth = clamp01(depth01);
    const float lfo[2] = {
        lfoL_.process(LfoShape::Sine, rateHz, fs_),
        lfoR_.process(LfoShape::Sine, rateHz, fs_),
    };
    const float fbGain = std::clamp(feedback01, 0.0f, 0.9f) * kFeedbackSafety;
    const float mix = clamp01(mix01);

    // 反馈自上一采样的末级输出（软限幅后）引回输入。
    const float driven = input + fbState_;

    for (int c = 0; c < 2; ++c) {
        // 中心频率随 LFO 上下扫频（±2 oct 满量程，初值），钳制到安全范围。
        const float fc = std::clamp(centerHz * std::pow(2.0f, kSweepOct * depth * lfo[c]),
                                    20.0f, static_cast<float>(0.45 * fs_));
        const float t = std::tan(3.14159265358979f * fc / static_cast<float>(fs_));
        const float a = (t - 1.0f) / (t + 1.0f);

        float x = driven;
        for (int s = 0; s < kStages; ++s) {
            const float y = a * x + x1_[c][s] - a * y1_[c][s];
            x1_[c][s] = x;
            y1_[c][s] = y;
            x = y;
        }
        wet_[c] = x;
    }

    fbState_ = softSaturate(0.5f * (wet_[0] + wet_[1])) * fbGain;

    outL = input * (1.0f - mix) + wet_[0] * mix;
    outR = input * (1.0f - mix) + wet_[1] * mix;
}

} // namespace subnext::dsp
