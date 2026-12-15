#include "dsp/Lfo.h"

#include <cmath>

namespace subnext::dsp {

float Lfo::process(LfoShape shape, float freqHz, double sampleRate)
{
    float out = 0.0f;
    switch (shape) {
    case LfoShape::Sine:
        out = std::sin(2.0f * 3.14159265358979f * phase_);
        break;
    case LfoShape::Triangle:
        if (phase_ < 0.25f)
            out = 4.0f * phase_;
        else if (phase_ < 0.75f)
            out = 2.0f - 4.0f * phase_;
        else
            out = 4.0f * phase_ - 4.0f;
        break;
    case LfoShape::Square:
        out = phase_ < 0.5f ? 1.0f : -1.0f;
        break;
    }

    phase_ += freqHz * static_cast<float>(1.0 / sampleRate);
    if (phase_ >= 1.0f)
        phase_ -= std::floor(phase_);
    return out;
}

} // namespace subnext::dsp
