#include "engine/EngineTypes.h"

namespace subnext::engine {

const char* syncDivisionKey(SyncDivision division)
{
    switch (division) {
    case SyncDivision::Whole:       return "Whole";
    case SyncDivision::Half:        return "Half";
    case SyncDivision::Quarter:     return "Quarter";
    case SyncDivision::Eighth:      return "Eighth";
    case SyncDivision::Sixteenth:   return "Sixteenth";
    case SyncDivision::ThirtySecond: return "ThirtySecond";
    }
    return "Quarter";
}

const char* modDestinationKey(ModDestination destination)
{
    switch (destination) {
    case ModDestination::None:          return "None";
    case ModDestination::GlobalPitch:   return "GlobalPitch";
    case ModDestination::Osc1Pitch:     return "Osc1Pitch";
    case ModDestination::Osc2Pitch:     return "Osc2Pitch";
    case ModDestination::Osc1Level:     return "Osc1Level";
    case ModDestination::Osc2Level:     return "Osc2Level";
    case ModDestination::NoiseLevel:    return "NoiseLevel";
    case ModDestination::HpfCutoff:     return "HpfCutoff";
    case ModDestination::HpfResonance:  return "HpfResonance";
    case ModDestination::LpfCutoff:     return "LpfCutoff";
    case ModDestination::LpfResonance:  return "LpfResonance";
    case ModDestination::AmpLevel:      return "AmpLevel";
    }
    return "None";
}

} // namespace subnext::engine
