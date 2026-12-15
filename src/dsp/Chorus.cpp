#include "dsp/Chorus.h"

#include <cmath>

namespace subnext::dsp {

namespace {
constexpr float kBaseMs = 12.0f; // 基延迟（初值）
constexpr float kModMs = 6.0f;   // Depth 100% 的调制幅度（初值）

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
} // namespace

void Chorus::process(float input, float rateHz, float depth01, float mix01,
                     float& outL, float& outR)
{
    const float lfoL = lfoL_.process(LfoShape::Sine, rateHz, fs_);
    const float lfoR = lfoR_.process(LfoShape::Sine, rateHz, fs_);

    const float depth = clamp01(depth01);
    const float modSamples = kModMs * depth * 0.001f * static_cast<float>(fs_);
    float dL = (kBaseMs * 0.001f * static_cast<float>(fs_)) + modSamples * lfoL;
    float dR = (kBaseMs * 0.001f * static_cast<float>(fs_)) + modSamples * lfoR;
    dL = std::max(dL, 1.0f);
    dR = std::max(dR, 1.0f);

    lineL_.write(input);
    lineR_.write(input);
    const float wetL = lineL_.read(dL);
    const float wetR = lineR_.read(dR);

    const float mix = clamp01(mix01);
    outL = input + (wetL - input) * mix;
    outR = input + (wetR - input) * mix;
}

} // namespace subnext::dsp
