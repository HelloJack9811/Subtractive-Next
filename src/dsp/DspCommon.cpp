#include "dsp/DspCommon.h"

#include <cmath>

namespace subnext::dsp {

float flushDenormal(float value) noexcept
{
    return std::fabs(value) < 1.0e-20f ? 0.0f : value;
}

double dbToGain(double db) noexcept
{
    return std::pow(10.0, db / 20.0);
}

double gainToDb(double gain) noexcept
{
    return 20.0 * std::log10(gain > 1.0e-12 ? gain : 1.0e-12);
}

float softSaturate(float x, float knee, float width) noexcept
{
    const float a = std::fabs(x);
    if (a <= knee)
        return x;
    const float compressed = knee + width * std::tanh((a - knee) / width);
    return x < 0.0f ? -compressed : compressed;
}

} // namespace subnext::dsp
