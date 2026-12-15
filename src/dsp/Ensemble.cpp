#include "dsp/Ensemble.h"

#include <cmath>

namespace subnext::dsp {

namespace {
constexpr float kBaseMs[3] = { 8.0f, 14.0f, 20.0f }; // 基延迟（初值）
constexpr float kModMs = 5.0f;                       // Depth 100% 的调制幅度（初值）

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
} // namespace

void Ensemble::process(float input, float rateHz, float depth01, float mix01,
                       float& outL, float& outR)
{
    const float depth = clamp01(depth01);
    const float modSamples = kModMs * depth * 0.001f * static_cast<float>(fs_);

    float wet[3];
    for (int i = 0; i < 3; ++i) {
        const float lfo = lfos_[i].process(LfoShape::Sine, rateHz, fs_);
        float d = kBaseMs[i] * 0.001f * static_cast<float>(fs_) + modSamples * lfo;
        d = std::max(d, 1.0f);
        lines_[i].write(input);
        wet[i] = lines_[i].read(d);
    }

    const float wetL = 0.5f * (wet[0] + wet[2]);
    const float wetR = 0.5f * (wet[1] + wet[2]);

    const float mix = clamp01(mix01);
    outL = input + (wetL - input) * mix;
    outR = input + (wetR - input) * mix;
}

} // namespace subnext::dsp
