#include "engine/ModDestinations.h"

#include <cmath>

namespace subnext::engine {

float modTargetFullScale(ModDestination destination)
{
    switch (destination) {
    case ModDestination::GlobalPitch:
    case ModDestination::Osc1Pitch:
    case ModDestination::Osc2Pitch:
        return 48.0f; // 半音
    case ModDestination::HpfCutoff:
    case ModDestination::LpfCutoff:
        return 8.0f;  // 八度
    case ModDestination::Osc1Level:
    case ModDestination::Osc2Level:
    case ModDestination::NoiseLevel:
    case ModDestination::HpfResonance:
    case ModDestination::LpfResonance:
    case ModDestination::AmpLevel:
        return 100.0f; // 百分比百分点
    case ModDestination::None:
        break;
    }
    return 0.0f;
}

void ModPrecompute::prepare(const EngineParams& params)
{
    for (int i = 0; i < kNumModSources; ++i) {
        const auto dest = params.routing[i].destination;
        destIndex[i] = (dest == ModDestination::None) ? -1 : static_cast<int>(dest) - 1;
        depthScaled[i] = (destIndex[i] < 0)
                             ? 0.0f
                             : params.routing[i].depthNorm * modTargetFullScale(dest);
        if (std::fabs(depthScaled[i]) < 1.0e-12f)
            depthScaled[i] = 0.0f; // Depth 为 0 的源在逐采样循环中跳过（7.6）。
    }
}

void ModPrecompute::evaluate(const float* sourceValues, ModSums& sums) const
{
    for (int i = 0; i < kNumModSources; ++i) {
        if (depthScaled[i] == 0.0f)
            continue;
        const float contribution = sourceValues[i] * depthScaled[i];
        switch (destIndex[i]) {
        case 0:  sums.globalPitchSt += contribution; break;
        case 1:  sums.osc1PitchSt   += contribution; break;
        case 2:  sums.osc2PitchSt   += contribution; break;
        case 3:  sums.osc1LevelPct  += contribution; break;
        case 4:  sums.osc2LevelPct  += contribution; break;
        case 5:  sums.noiseLevelPct += contribution; break;
        case 6:  sums.hpfCutoffOct  += contribution; break;
        case 7:  sums.hpfResPct     += contribution; break;
        case 8:  sums.lpfCutoffOct  += contribution; break;
        case 9:  sums.lpfResPct     += contribution; break;
        case 10: sums.ampLevelPct   += contribution; break;
        default: break;
        }
    }
}

} // namespace subnext::engine
