#include "dsp/DspTypes.h"

#include <cmath>

namespace subnext::dsp {

float lfoBeatsPerCycle(SyncDivision division)
{
    switch (division) {
    case SyncDivision::Whole:        return 4.0f;
    case SyncDivision::Half:         return 2.0f;
    case SyncDivision::Quarter:      return 1.0f;
    case SyncDivision::Eighth:       return 0.5f;
    case SyncDivision::Sixteenth:    return 0.25f;
    case SyncDivision::ThirtySecond: return 0.125f;
    }
    return 1.0f;
}

float lfoSyncedFreq(SyncDivision division, float bpm)
{
    const float beats = lfoBeatsPerCycle(division);
    if (beats <= 0.0f || bpm <= 0.0f)
        return 1.0f;
    return (bpm / 60.0f) / beats;
}

} // namespace subnext::dsp
