#pragma once
// 全项目唯一的参数 ID 命名来源（M0 草案，与 docs/ui-controls.md 一致）。
// 全项目不得散落参数 ID 字符串字面量；预设 JSON、APVTS、UI 绑定都引用这里的常量。
// 参数总数：84（v1.2 起含 EG3 的 6 个参数）。

namespace subnext::params {

// ---- 全局（4） ----
inline constexpr const char* kVoiceMode       = "voice.mode";
inline constexpr const char* kPitchBendRange  = "pitchbend.range";
inline constexpr const char* kGlobalBpm       = "global.bpm";
inline constexpr const char* kMasterVolume    = "master.volume";

// ---- OSC 1（5） ----
inline constexpr const char* kOsc1Wave   = "osc1.wave";
inline constexpr const char* kOsc1Octave = "osc1.octave";
inline constexpr const char* kOsc1Semi   = "osc1.semi";
inline constexpr const char* kOsc1Fine   = "osc1.fine";
inline constexpr const char* kOsc1Level  = "osc1.level";

// ---- OSC 2（5） ----
inline constexpr const char* kOsc2Wave   = "osc2.wave";
inline constexpr const char* kOsc2Octave = "osc2.octave";
inline constexpr const char* kOsc2Semi   = "osc2.semi";
inline constexpr const char* kOsc2Fine   = "osc2.fine";
inline constexpr const char* kOsc2Level  = "osc2.level";

// ---- 噪声（2） ----
inline constexpr const char* kNoiseType  = "noise.type";
inline constexpr const char* kNoiseLevel = "noise.level";

// ---- HPF（3） ----
inline constexpr const char* kHpfCutoff    = "hpf.cutoff";
inline constexpr const char* kHpfResonance = "hpf.resonance";
inline constexpr const char* kHpfKeytrack  = "hpf.keytrack";

// ---- LPF（3） ----
inline constexpr const char* kLpfCutoff    = "lpf.cutoff";
inline constexpr const char* kLpfResonance = "lpf.resonance";
inline constexpr const char* kLpfKeytrack  = "lpf.keytrack";

// ---- Amp（7） ----
inline constexpr const char* kAmpAttack     = "amp.attack";
inline constexpr const char* kAmpDecay      = "amp.decay";
inline constexpr const char* kAmpSustain    = "amp.sustain";
inline constexpr const char* kAmpRelease    = "amp.release";
inline constexpr const char* kAmpVelocity   = "amp.velocity";
inline constexpr const char* kAmpLevel      = "amp.level";
inline constexpr const char* kAmpEnvTrigger = "amp.env_trigger";

// ---- EG2（6：4 包络 + Destination/Depth） ----
inline constexpr const char* kEg2Attack      = "eg2.attack";
inline constexpr const char* kEg2Decay       = "eg2.decay";
inline constexpr const char* kEg2Sustain     = "eg2.sustain";
inline constexpr const char* kEg2Release     = "eg2.release";
inline constexpr const char* kEg2Destination = "eg2.destination";
inline constexpr const char* kEg2Depth       = "eg2.depth";

// ---- EG3（6：4 包络 + Destination/Depth，v1.2 自由调制源） ----
inline constexpr const char* kEg3Attack      = "eg3.attack";
inline constexpr const char* kEg3Decay       = "eg3.decay";
inline constexpr const char* kEg3Sustain     = "eg3.sustain";
inline constexpr const char* kEg3Release     = "eg3.release";
inline constexpr const char* kEg3Destination = "eg3.destination";
inline constexpr const char* kEg3Depth       = "eg3.depth";

// ---- LFO 1（7：5 基础 + Destination/Depth） ----
inline constexpr const char* kLfo1Shape      = "lfo1.shape";
inline constexpr const char* kLfo1Rate       = "lfo1.rate";
inline constexpr const char* kLfo1Sync       = "lfo1.sync";
inline constexpr const char* kLfo1Division   = "lfo1.division";
inline constexpr const char* kLfo1KeySync    = "lfo1.key_sync";
inline constexpr const char* kLfo1Destination = "lfo1.destination";
inline constexpr const char* kLfo1Depth      = "lfo1.depth";

// ---- LFO 2（7） ----
inline constexpr const char* kLfo2Shape      = "lfo2.shape";
inline constexpr const char* kLfo2Rate       = "lfo2.rate";
inline constexpr const char* kLfo2Sync       = "lfo2.sync";
inline constexpr const char* kLfo2Division   = "lfo2.division";
inline constexpr const char* kLfo2KeySync    = "lfo2.key_sync";
inline constexpr const char* kLfo2Destination = "lfo2.destination";
inline constexpr const char* kLfo2Depth      = "lfo2.depth";

// ---- Controllers：Velocity / ModWheel / Expression / Keytrack（8） ----
inline constexpr const char* kVelocityDestination   = "velocity.destination";
inline constexpr const char* kVelocityDepth         = "velocity.depth";
inline constexpr const char* kModwheelDestination   = "modwheel.destination";
inline constexpr const char* kModwheelDepth         = "modwheel.depth";
inline constexpr const char* kExpressionDestination = "expression.destination";
inline constexpr const char* kExpressionDepth       = "expression.depth";
inline constexpr const char* kKeytrackDestination   = "keytrack.destination";
inline constexpr const char* kKeytrackDepth         = "keytrack.depth";

// ---- FX1（12：模式 + Chorus 3 + Ensemble 3 + Phaser 5） ----
inline constexpr const char* kFx1Mode          = "fx1.mode";
inline constexpr const char* kFx1ChorusRate    = "fx1.chorus.rate";
inline constexpr const char* kFx1ChorusDepth   = "fx1.chorus.depth";
inline constexpr const char* kFx1ChorusMix     = "fx1.chorus.mix";
inline constexpr const char* kFx1EnsembleRate  = "fx1.ensemble.rate";
inline constexpr const char* kFx1EnsembleDepth = "fx1.ensemble.depth";
inline constexpr const char* kFx1EnsembleMix   = "fx1.ensemble.mix";
inline constexpr const char* kFx1PhaserRate    = "fx1.phaser.rate";
inline constexpr const char* kFx1PhaserDepth   = "fx1.phaser.depth";
inline constexpr const char* kFx1PhaserCenter  = "fx1.phaser.center";
inline constexpr const char* kFx1PhaserFeedback = "fx1.phaser.feedback";
inline constexpr const char* kFx1PhaserMix     = "fx1.phaser.mix";

// ---- FX2（9） ----
inline constexpr const char* kFx2Sync     = "fx2.sync";
inline constexpr const char* kFx2Division = "fx2.division";
inline constexpr const char* kFx2TimeL    = "fx2.time_l";
inline constexpr const char* kFx2TimeR    = "fx2.time_r";
inline constexpr const char* kFx2Link     = "fx2.link";
inline constexpr const char* kFx2Feedback = "fx2.feedback";
inline constexpr const char* kFx2Mix      = "fx2.mix";
inline constexpr const char* kFx2Tone     = "fx2.tone";
inline constexpr const char* kFx2Pingpong = "fx2.pingpong";

// ---- 全集（78） ----
inline constexpr int kNumParameters = 84;
inline constexpr const char* const kParameterIds[kNumParameters] = {
    // 全局
    kVoiceMode, kPitchBendRange, kGlobalBpm, kMasterVolume,
    // OSC 1
    kOsc1Wave, kOsc1Octave, kOsc1Semi, kOsc1Fine, kOsc1Level,
    // OSC 2
    kOsc2Wave, kOsc2Octave, kOsc2Semi, kOsc2Fine, kOsc2Level,
    // 噪声
    kNoiseType, kNoiseLevel,
    // HPF
    kHpfCutoff, kHpfResonance, kHpfKeytrack,
    // LPF
    kLpfCutoff, kLpfResonance, kLpfKeytrack,
    // Amp
    kAmpAttack, kAmpDecay, kAmpSustain, kAmpRelease, kAmpVelocity, kAmpLevel, kAmpEnvTrigger,
    // EG2
    kEg2Attack, kEg2Decay, kEg2Sustain, kEg2Release, kEg2Destination, kEg2Depth,
    // EG3
    kEg3Attack, kEg3Decay, kEg3Sustain, kEg3Release, kEg3Destination, kEg3Depth,
    // LFO 1
    kLfo1Shape, kLfo1Rate, kLfo1Sync, kLfo1Division, kLfo1KeySync, kLfo1Destination, kLfo1Depth,
    // LFO 2
    kLfo2Shape, kLfo2Rate, kLfo2Sync, kLfo2Division, kLfo2KeySync, kLfo2Destination, kLfo2Depth,
    // Controllers
    kVelocityDestination, kVelocityDepth,
    kModwheelDestination, kModwheelDepth,
    kExpressionDestination, kExpressionDepth,
    kKeytrackDestination, kKeytrackDepth,
    // FX1
    kFx1Mode,
    kFx1ChorusRate, kFx1ChorusDepth, kFx1ChorusMix,
    kFx1EnsembleRate, kFx1EnsembleDepth, kFx1EnsembleMix,
    kFx1PhaserRate, kFx1PhaserDepth, kFx1PhaserCenter, kFx1PhaserFeedback, kFx1PhaserMix,
    // FX2
    kFx2Sync, kFx2Division, kFx2TimeL, kFx2TimeR, kFx2Link, kFx2Feedback, kFx2Mix, kFx2Tone, kFx2Pingpong
};

} // namespace subnext::params
