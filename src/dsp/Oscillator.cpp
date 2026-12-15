#include "dsp/Oscillator.h"

#include <cmath>

namespace subnext::dsp {

float oscPitchToFreq(float pitchSemitones, double sampleRate)
{
    const double freq = 440.0 * std::pow(2.0, (static_cast<double>(pitchSemitones) - 69.0) / 12.0);
    const double nyquistCeiling = 0.45 * sampleRate;
    const double hi = 20000.0 < nyquistCeiling ? 20000.0 : nyquistCeiling;
    const double clamped = freq < 8.0 ? 8.0 : (freq > hi ? hi : freq);
    return static_cast<float>(clamped);
}

float Oscillator::polyBlep(float t, float dt)
{
    if (t < dt) {
        const float tp = t / dt;
        return tp + tp - tp * tp - 1.0f;
    }
    if (t > 1.0f - dt) {
        const float tp = (t - 1.0f) / dt;
        return tp * tp + tp + tp + 1.0f;
    }
    return 0.0f;
}

float Oscillator::process(OscWaveform wave, float freqHz, double sampleRate)
{
    const float invFs = static_cast<float>(1.0 / sampleRate);
    const float dt = freqHz * invFs;

    float out = 0.0f;
    switch (wave) {
    case OscWaveform::Sine:
        out = std::sin(2.0f * 3.14159265358979f * phase_);
        break;
    case OscWaveform::Triangle:
        // 0 → +1 → 0 → −1 → 0（分段线性）。
        if (phase_ < 0.25f)
            out = 4.0f * phase_;
        else if (phase_ < 0.75f)
            out = 2.0f - 4.0f * phase_;
        else
            out = 4.0f * phase_ - 4.0f;
        break;
    case OscWaveform::Pulse50:
    case OscWaveform::Pulse25: {
        const float w = (wave == OscWaveform::Pulse50) ? 0.5f : 0.25f;
        out = phase_ < w ? 1.0f : -1.0f;
        // 上升沿（φ = 0）加修正，下降沿（φ = w）减修正。
        out += polyBlep(phase_, dt);
        const float tFall = std::fmod(phase_ - w + 1.0f, 1.0f);
        out -= polyBlep(tFall, dt);
        break;
    }
    case OscWaveform::Saw:
        out = 2.0f * phase_ - 1.0f;
        out -= polyBlep(phase_, dt);
        break;
    }

    phase_ += dt;
    if (phase_ >= 1.0f)
        phase_ -= std::floor(phase_);
    return out;
}

} // namespace subnext::dsp
