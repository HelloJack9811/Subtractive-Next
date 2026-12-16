#include "params/ParameterSpecs.h"

#include "engine/EngineTypes.h"
#include "params/ParameterIDs.h"

namespace subnext::params {

// ---------------------------------------------------------------------------
// 稳定选项键（预设 JSON 存这些键；显示名由 UI 层另行映射）。
// ---------------------------------------------------------------------------

const char* const kVoiceModeOptions[3]     = { "Poly", "Mono", "Legato" };
const char* const kOscWaveOptions[5]       = { "Sine", "Triangle", "Pulse50", "Pulse25", "Saw" };
const char* const kNoiseTypeOptions[2]     = { "White", "Pink" };
const char* const kEnvTriggerOptions[2]    = { "Reset", "Legato" };
const char* const kLfoShapeOptions[3]      = { "Sine", "Triangle", "Square" };
const char* const kSyncDivisionOptions[6]  = {
    "Whole", "Half", "Quarter", "Eighth", "Sixteenth", "ThirtySecond"
};
// Destination 键取自 engine::modDestinationKey（含 None 共 12 项）。
const char* const kDestinationOptions[12]  = {
    engine::modDestinationKey(engine::ModDestination::None),
    engine::modDestinationKey(engine::ModDestination::GlobalPitch),
    engine::modDestinationKey(engine::ModDestination::Osc1Pitch),
    engine::modDestinationKey(engine::ModDestination::Osc2Pitch),
    engine::modDestinationKey(engine::ModDestination::Osc1Level),
    engine::modDestinationKey(engine::ModDestination::Osc2Level),
    engine::modDestinationKey(engine::ModDestination::NoiseLevel),
    engine::modDestinationKey(engine::ModDestination::HpfCutoff),
    engine::modDestinationKey(engine::ModDestination::HpfResonance),
    engine::modDestinationKey(engine::ModDestination::LpfCutoff),
    engine::modDestinationKey(engine::ModDestination::LpfResonance),
    engine::modDestinationKey(engine::ModDestination::AmpLevel),
};
const char* const kFx1ModeOptions[4]       = { "Off", "Chorus", "Ensemble", "Phaser" };

namespace {

constexpr bool kLin = false;
constexpr bool kLog = true;

// 行展开辅助宏，压缩重复字段，保持 78 行一一对应 ui-controls.md。
#define ROW_FLOAT(id_, label_, min_, max_, def_, log_, unit_) \
    { id_, label_, ParamKind::Float, min_, max_, def_, log_, unit_, nullptr, 0, 0 }
#define ROW_INT(id_, label_, min_, max_, def_, unit_) \
    { id_, label_, ParamKind::Int, min_, max_, def_, kLin, unit_, nullptr, 0, 0 }
#define ROW_CHOICE(id_, label_, options_, num_, defIdx_) \
    { id_, label_, ParamKind::Choice, 0.0, static_cast<double>((num_) - 1), 0.0, kLin, "", options_, num_, defIdx_ }
#define ROW_BOOL(id_, label_, def_) \
    { id_, label_, ParamKind::Bool, 0.0, 1.0, static_cast<double>(def_), kLin, "", nullptr, 0, 0 }

} // namespace

const std::vector<ParamSpec>& parameterSpecs()
{
    static const std::vector<ParamSpec> specs = {
        // ---- 全局（4） ----
        ROW_CHOICE(kVoiceMode,      "Voice Mode",       kVoiceModeOptions, 3, 0),
        ROW_FLOAT (kPitchBendRange, "Pitch Bend Range", 0.0, 12.0, 2.0,  kLin, "st"),
        ROW_FLOAT (kGlobalBpm,      "Tempo",            40.0, 240.0, 120.0, kLin, "BPM"),
        ROW_FLOAT (kMasterVolume,   "Master Volume",    -60.0, 12.0, 0.0, kLin, "dB"),

        // ---- OSC 1（5） ----
        ROW_CHOICE(kOsc1Wave,   "Waveform", kOscWaveOptions, 5, 4), // Saw
        ROW_INT   (kOsc1Octave, "Octave",   -4, 4, 0, "oct"),
        ROW_INT   (kOsc1Semi,   "Semi",     -12, 12, 0, "st"),
        ROW_FLOAT (kOsc1Fine,   "Fine",     -100.0, 100.0, 0.0, kLin, "cents"),
        ROW_FLOAT (kOsc1Level,  "Level",    0.0, 100.0, 100.0, kLin, "%"),

        // ---- OSC 2（5） ----
        ROW_CHOICE(kOsc2Wave,   "Waveform", kOscWaveOptions, 5, 4),
        ROW_INT   (kOsc2Octave, "Octave",   -4, 4, 0, "oct"),
        ROW_INT   (kOsc2Semi,   "Semi",     -12, 12, 0, "st"),
        ROW_FLOAT (kOsc2Fine,   "Fine",     -100.0, 100.0, 0.0, kLin, "cents"),
        ROW_FLOAT (kOsc2Level,  "Level",    0.0, 100.0, 0.0, kLin, "%"),

        // ---- 噪声（2） ----
        ROW_CHOICE(kNoiseType,  "Noise Type", kNoiseTypeOptions, 2, 0),
        ROW_FLOAT (kNoiseLevel, "Noise Level", 0.0, 100.0, 0.0, kLin, "%"),

        // ---- HPF（3） ----
        ROW_FLOAT (kHpfCutoff,    "Cutoff",    20.0, 20000.0, 20.0, kLog, "Hz"),
        ROW_FLOAT (kHpfResonance, "Resonance", 0.0, 100.0, 0.0, kLin, "%"),
        ROW_FLOAT (kHpfKeytrack,  "Keytrack",  0.0, 100.0, 0.0, kLin, "%"),

        // ---- LPF（3） ----
        ROW_FLOAT (kLpfCutoff,    "Cutoff",    20.0, 20000.0, 12000.0, kLog, "Hz"),
        ROW_FLOAT (kLpfResonance, "Resonance", 0.0, 100.0, 0.0, kLin, "%"),
        ROW_FLOAT (kLpfKeytrack,  "Keytrack",  0.0, 100.0, 0.0, kLin, "%"),

        // ---- Amp（7） ----
        ROW_FLOAT (kAmpAttack,   "Attack",               1.0, 10000.0, 5.0, kLog, "ms"),
        ROW_FLOAT (kAmpDecay,    "Decay",                1.0, 10000.0, 200.0, kLog, "ms"),
        ROW_FLOAT (kAmpSustain,  "Sustain",              0.0, 100.0, 100.0, kLin, "%"),
        ROW_FLOAT (kAmpRelease,  "Release",              1.0, 10000.0, 100.0, kLog, "ms"),
        ROW_FLOAT (kAmpVelocity, "Velocity Sensitivity", 0.0, 100.0, 50.0, kLin, "%"),
        ROW_FLOAT (kAmpLevel,    "Amp Level",            0.0, 100.0, 100.0, kLin, "%"),
        ROW_CHOICE(kAmpEnvTrigger, "Env Retrigger", kEnvTriggerOptions, 2, 0),

        // ---- EG2（6） ----
        ROW_FLOAT (kEg2Attack,  "Attack",  1.0, 10000.0, 5.0, kLog, "ms"),
        ROW_FLOAT (kEg2Decay,   "Decay",   1.0, 10000.0, 300.0, kLog, "ms"),
        ROW_FLOAT (kEg2Sustain, "Sustain", 0.0, 100.0, 100.0, kLin, "%"),
        ROW_FLOAT (kEg2Release, "Release", 1.0, 10000.0, 100.0, kLog, "ms"),
        ROW_CHOICE(kEg2Destination, "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kEg2Depth,   "Modulation", -1.0, 1.0, 0.0, kLin, ""),

        // ---- EG3（6，v1.2：自由调制源，与 EG2 同规格） ----
        ROW_FLOAT (kEg3Attack,  "Attack",  1.0, 10000.0, 5.0, kLog, "ms"),
        ROW_FLOAT (kEg3Decay,   "Decay",   1.0, 10000.0, 300.0, kLog, "ms"),
        ROW_FLOAT (kEg3Sustain, "Sustain", 0.0, 100.0, 100.0, kLin, "%"),
        ROW_FLOAT (kEg3Release, "Release", 1.0, 10000.0, 100.0, kLog, "ms"),
        ROW_CHOICE(kEg3Destination, "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kEg3Depth,   "Modulation", -1.0, 1.0, 0.0, kLin, ""),

        // ---- LFO 1（7） ----
        ROW_CHOICE(kLfo1Shape,      "Shape",      kLfoShapeOptions, 3, 0),
        ROW_FLOAT (kLfo1Rate,       "Rate",       0.01, 50.0, 5.0, kLog, "Hz"),
        ROW_BOOL  (kLfo1Sync,       "Tempo Sync", 0),
        ROW_CHOICE(kLfo1Division,   "Division",   kSyncDivisionOptions, 6, 2), // Quarter
        ROW_BOOL  (kLfo1KeySync,    "Key Sync",   1),
        ROW_CHOICE(kLfo1Destination, "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kLfo1Depth,      "Modulation", -1.0, 1.0, 0.0, kLin, ""),

        // ---- LFO 2（7） ----
        ROW_CHOICE(kLfo2Shape,      "Shape",      kLfoShapeOptions, 3, 0),
        ROW_FLOAT (kLfo2Rate,       "Rate",       0.01, 50.0, 5.0, kLog, "Hz"),
        ROW_BOOL  (kLfo2Sync,       "Tempo Sync", 0),
        ROW_CHOICE(kLfo2Division,   "Division",   kSyncDivisionOptions, 6, 2),
        ROW_BOOL  (kLfo2KeySync,    "Key Sync",   1),
        ROW_CHOICE(kLfo2Destination, "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kLfo2Depth,      "Modulation", -1.0, 1.0, 0.0, kLin, ""),

        // ---- Controllers（8） ----
        ROW_CHOICE(kVelocityDestination,   "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kVelocityDepth,         "Modulation",  -1.0, 1.0, 0.0, kLin, ""),
        ROW_CHOICE(kModwheelDestination,   "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kModwheelDepth,         "Modulation",  -1.0, 1.0, 0.0, kLin, ""),
        ROW_CHOICE(kExpressionDestination, "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kExpressionDepth,       "Modulation",  -1.0, 1.0, 0.0, kLin, ""),
        ROW_CHOICE(kKeytrackDestination,   "Destination", kDestinationOptions, 12, 0),
        ROW_FLOAT (kKeytrackDepth,         "Modulation",  -1.0, 1.0, 0.0, kLin, ""),

        // ---- FX1（12） ----
        ROW_CHOICE(kFx1Mode,          "Mode",     kFx1ModeOptions, 4, 0),
        ROW_FLOAT (kFx1ChorusRate,    "Rate",     0.05, 10.0, 0.6, kLog, "Hz"),
        ROW_FLOAT (kFx1ChorusDepth,   "Depth",    0.0, 100.0, 50.0, kLin, "%"),
        ROW_FLOAT (kFx1ChorusMix,     "Mix",      0.0, 100.0, 50.0, kLin, "%"),
        ROW_FLOAT (kFx1EnsembleRate,  "Rate",     0.05, 10.0, 0.7, kLog, "Hz"),
        ROW_FLOAT (kFx1EnsembleDepth, "Depth",    0.0, 100.0, 60.0, kLin, "%"),
        ROW_FLOAT (kFx1EnsembleMix,   "Mix",      0.0, 100.0, 50.0, kLin, "%"),
        ROW_FLOAT (kFx1PhaserRate,    "Rate",     0.05, 10.0, 0.4, kLog, "Hz"),
        ROW_FLOAT (kFx1PhaserDepth,   "Depth",    0.0, 100.0, 70.0, kLin, "%"),
        ROW_FLOAT (kFx1PhaserCenter,  "Center",   100.0, 8000.0, 800.0, kLog, "Hz"),
        ROW_FLOAT (kFx1PhaserFeedback, "Feedback", 0.0, 90.0, 35.0, kLin, "%"),
        ROW_FLOAT (kFx1PhaserMix,     "Mix",      0.0, 100.0, 50.0, kLin, "%"),

        // ---- FX2（9） ----
        ROW_BOOL  (kFx2Sync,     "Tempo Sync", 0),
        ROW_CHOICE(kFx2Division, "Division",   kSyncDivisionOptions, 6, 3), // Eighth
        ROW_FLOAT (kFx2TimeL,    "Time L",     1.0, 4000.0, 350.0, kLog, "ms"),
        ROW_FLOAT (kFx2TimeR,    "Time R",     1.0, 4000.0, 350.0, kLog, "ms"),
        ROW_BOOL  (kFx2Link,     "Link L/R",   1),
        ROW_FLOAT (kFx2Feedback, "Feedback",   0.0, 95.0, 35.0, kLin, "%"),
        ROW_FLOAT (kFx2Mix,      "Mix",        0.0, 100.0, 0.0, kLin, "%"),
        ROW_FLOAT (kFx2Tone,     "Tone",       200.0, 20000.0, 8000.0, kLog, "Hz"),
        ROW_BOOL  (kFx2Pingpong, "Ping-Pong",  0),
    };

    return specs;
}

} // namespace subnext::params
