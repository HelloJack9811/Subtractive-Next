#include "params/ParameterReader.h"

#include <cmath>

#include "params/ParameterIDs.h"

namespace subnext::params {

using namespace subnext::engine;

float ParameterReader::raw(const char* id) const
{
    if (auto* v = apvts_.getRawParameterValue(id))
        return v->load(std::memory_order_relaxed);
    return 0.0f;
}

engine::EngineParams ParameterReader::read() const
{
    engine::EngineParams p;

    // 全局
    p.voiceMode = static_cast<VoiceMode>(rawInt(kVoiceMode));
    p.pitchBendRange = raw(kPitchBendRange);
    p.bpm = raw(kGlobalBpm);
    p.masterVolumeDb = raw(kMasterVolume);

    // 声源
    p.osc1.wave = static_cast<OscWaveform>(rawInt(kOsc1Wave));
    p.osc1.octave = rawInt(kOsc1Octave);
    p.osc1.semi = rawInt(kOsc1Semi);
    p.osc1.fineCents = raw(kOsc1Fine);
    p.osc1.level = raw(kOsc1Level) / 100.0f;
    p.osc2.wave = static_cast<OscWaveform>(rawInt(kOsc2Wave));
    p.osc2.octave = rawInt(kOsc2Octave);
    p.osc2.semi = rawInt(kOsc2Semi);
    p.osc2.fineCents = raw(kOsc2Fine);
    p.osc2.level = raw(kOsc2Level) / 100.0f;
    p.noise.type = static_cast<NoiseType>(rawInt(kNoiseType));
    p.noise.level = raw(kNoiseLevel) / 100.0f;

    // 滤波器
    p.hpf.cutoffHz = raw(kHpfCutoff);
    p.hpf.resonance = raw(kHpfResonance) / 100.0f;
    p.hpf.keytrack = raw(kHpfKeytrack) / 100.0f;
    p.lpf.cutoffHz = raw(kLpfCutoff);
    p.lpf.resonance = raw(kLpfResonance) / 100.0f;
    p.lpf.keytrack = raw(kLpfKeytrack) / 100.0f;

    // 包络
    p.amp.eg.attackMs = raw(kAmpAttack);
    p.amp.eg.decayMs = raw(kAmpDecay);
    p.amp.eg.sustain = raw(kAmpSustain) / 100.0f;
    p.amp.eg.releaseMs = raw(kAmpRelease);
    p.amp.velocitySens = raw(kAmpVelocity) / 100.0f;
    p.amp.level = raw(kAmpLevel) / 100.0f;
    p.amp.envTrigger = static_cast<EnvTrigger>(rawInt(kAmpEnvTrigger));
    p.eg2.attackMs = raw(kEg2Attack);
    p.eg2.decayMs = raw(kEg2Decay);
    p.eg2.sustain = raw(kEg2Sustain) / 100.0f;
    p.eg2.releaseMs = raw(kEg2Release);
    p.eg3.attackMs = raw(kEg3Attack);
    p.eg3.decayMs = raw(kEg3Decay);
    p.eg3.sustain = raw(kEg3Sustain) / 100.0f;
    p.eg3.releaseMs = raw(kEg3Release);

    // LFO
    p.lfo1.shape = static_cast<LfoShape>(rawInt(kLfo1Shape));
    p.lfo1.rateHz = raw(kLfo1Rate);
    p.lfo1.sync = rawBool(kLfo1Sync);
    p.lfo1.division = static_cast<SyncDivision>(rawInt(kLfo1Division));
    p.lfo1.keySync = rawBool(kLfo1KeySync);
    p.lfo2.shape = static_cast<LfoShape>(rawInt(kLfo2Shape));
    p.lfo2.rateHz = raw(kLfo2Rate);
    p.lfo2.sync = rawBool(kLfo2Sync);
    p.lfo2.division = static_cast<SyncDivision>(rawInt(kLfo2Division));
    p.lfo2.keySync = rawBool(kLfo2KeySync);

    // Destination 模式路由（索引顺序 = ModSource 枚举顺序）
    p.routing[static_cast<int>(ModSource::Lfo1)] = {
        static_cast<ModDestination>(rawInt(kLfo1Destination)), raw(kLfo1Depth)
    };
    p.routing[static_cast<int>(ModSource::Lfo2)] = {
        static_cast<ModDestination>(rawInt(kLfo2Destination)), raw(kLfo2Depth)
    };
    p.routing[static_cast<int>(ModSource::Eg2)] = {
        static_cast<ModDestination>(rawInt(kEg2Destination)), raw(kEg2Depth)
    };
    p.routing[static_cast<int>(ModSource::Eg3)] = {
        static_cast<ModDestination>(rawInt(kEg3Destination)), raw(kEg3Depth)
    };
    p.routing[static_cast<int>(ModSource::Velocity)] = {
        static_cast<ModDestination>(rawInt(kVelocityDestination)), raw(kVelocityDepth)
    };
    p.routing[static_cast<int>(ModSource::ModWheel)] = {
        static_cast<ModDestination>(rawInt(kModwheelDestination)), raw(kModwheelDepth)
    };
    p.routing[static_cast<int>(ModSource::Expression)] = {
        static_cast<ModDestination>(rawInt(kExpressionDestination)), raw(kExpressionDepth)
    };
    p.routing[static_cast<int>(ModSource::Keytrack)] = {
        static_cast<ModDestination>(rawInt(kKeytrackDestination)), raw(kKeytrackDepth)
    };

    // FX1 / FX2
    p.fx1.mode = static_cast<Fx1Mode>(rawInt(kFx1Mode));
    p.fx1.chorus.rate = raw(kFx1ChorusRate);
    p.fx1.chorus.depth = raw(kFx1ChorusDepth) / 100.0f;
    p.fx1.chorus.mix = raw(kFx1ChorusMix) / 100.0f;
    p.fx1.ensemble.rate = raw(kFx1EnsembleRate);
    p.fx1.ensemble.depth = raw(kFx1EnsembleDepth) / 100.0f;
    p.fx1.ensemble.mix = raw(kFx1EnsembleMix) / 100.0f;
    p.fx1.phaser.rate = raw(kFx1PhaserRate);
    p.fx1.phaser.depth = raw(kFx1PhaserDepth) / 100.0f;
    p.fx1.phaser.centerHz = raw(kFx1PhaserCenter);
    p.fx1.phaser.feedback = raw(kFx1PhaserFeedback) / 100.0f;
    p.fx1.phaser.mix = raw(kFx1PhaserMix) / 100.0f;
    p.fx2.sync = rawBool(kFx2Sync);
    p.fx2.division = static_cast<SyncDivision>(rawInt(kFx2Division));
    p.fx2.timeMsL = raw(kFx2TimeL);
    p.fx2.timeMsR = raw(kFx2TimeR);
    p.fx2.link = rawBool(kFx2Link);
    p.fx2.feedback = raw(kFx2Feedback) / 100.0f;
    p.fx2.mix = raw(kFx2Mix) / 100.0f;
    p.fx2.toneHz = raw(kFx2Tone);
    p.fx2.pingpong = rawBool(kFx2Pingpong);

    return p;
}

engine::EngineParams ParameterReader::advance(const engine::EngineParams& target, int numSamples)
{
    if (!primed_) {
        primed_ = true;
        current_ = target;
        return current_;
    }

    const float k = 1.0f - std::exp(-static_cast<float>(numSamples)
                                    / (0.008f * static_cast<float>(fs_)));
    const auto st = [&](float current, float t) { return current + (t - current) * k; };

    // 连续参数：指数平滑（4.2）。
    current_.pitchBendRange = st(current_.pitchBendRange, target.pitchBendRange);
    current_.bpm = st(current_.bpm, target.bpm);
    current_.masterVolumeDb = st(current_.masterVolumeDb, target.masterVolumeDb);
    current_.osc1.fineCents = st(current_.osc1.fineCents, target.osc1.fineCents);
    current_.osc1.level = st(current_.osc1.level, target.osc1.level);
    current_.osc2.fineCents = st(current_.osc2.fineCents, target.osc2.fineCents);
    current_.osc2.level = st(current_.osc2.level, target.osc2.level);
    current_.noise.level = st(current_.noise.level, target.noise.level);
    current_.hpf.cutoffHz = st(current_.hpf.cutoffHz, target.hpf.cutoffHz);
    current_.hpf.resonance = st(current_.hpf.resonance, target.hpf.resonance);
    current_.hpf.keytrack = st(current_.hpf.keytrack, target.hpf.keytrack);
    current_.lpf.cutoffHz = st(current_.lpf.cutoffHz, target.lpf.cutoffHz);
    current_.lpf.resonance = st(current_.lpf.resonance, target.lpf.resonance);
    current_.lpf.keytrack = st(current_.lpf.keytrack, target.lpf.keytrack);
    current_.amp.eg.attackMs = st(current_.amp.eg.attackMs, target.amp.eg.attackMs);
    current_.amp.eg.decayMs = st(current_.amp.eg.decayMs, target.amp.eg.decayMs);
    current_.amp.eg.sustain = st(current_.amp.eg.sustain, target.amp.eg.sustain);
    current_.amp.eg.releaseMs = st(current_.amp.eg.releaseMs, target.amp.eg.releaseMs);
    current_.amp.velocitySens = st(current_.amp.velocitySens, target.amp.velocitySens);
    current_.amp.level = st(current_.amp.level, target.amp.level);
    current_.eg2.attackMs = st(current_.eg2.attackMs, target.eg2.attackMs);
    current_.eg2.decayMs = st(current_.eg2.decayMs, target.eg2.decayMs);
    current_.eg2.sustain = st(current_.eg2.sustain, target.eg2.sustain);
    current_.eg2.releaseMs = st(current_.eg2.releaseMs, target.eg2.releaseMs);
    current_.eg3.attackMs = st(current_.eg3.attackMs, target.eg3.attackMs);
    current_.eg3.decayMs = st(current_.eg3.decayMs, target.eg3.decayMs);
    current_.eg3.sustain = st(current_.eg3.sustain, target.eg3.sustain);
    current_.eg3.releaseMs = st(current_.eg3.releaseMs, target.eg3.releaseMs);
    current_.lfo1.rateHz = st(current_.lfo1.rateHz, target.lfo1.rateHz);
    current_.lfo2.rateHz = st(current_.lfo2.rateHz, target.lfo2.rateHz);
    for (int i = 0; i < kNumModSources; ++i)
        current_.routing[i].depthNorm = st(current_.routing[i].depthNorm, target.routing[i].depthNorm);
    current_.fx1.chorus.rate = st(current_.fx1.chorus.rate, target.fx1.chorus.rate);
    current_.fx1.chorus.depth = st(current_.fx1.chorus.depth, target.fx1.chorus.depth);
    current_.fx1.chorus.mix = st(current_.fx1.chorus.mix, target.fx1.chorus.mix);
    current_.fx1.ensemble.rate = st(current_.fx1.ensemble.rate, target.fx1.ensemble.rate);
    current_.fx1.ensemble.depth = st(current_.fx1.ensemble.depth, target.fx1.ensemble.depth);
    current_.fx1.ensemble.mix = st(current_.fx1.ensemble.mix, target.fx1.ensemble.mix);
    current_.fx1.phaser.rate = st(current_.fx1.phaser.rate, target.fx1.phaser.rate);
    current_.fx1.phaser.depth = st(current_.fx1.phaser.depth, target.fx1.phaser.depth);
    current_.fx1.phaser.centerHz = st(current_.fx1.phaser.centerHz, target.fx1.phaser.centerHz);
    current_.fx1.phaser.feedback = st(current_.fx1.phaser.feedback, target.fx1.phaser.feedback);
    current_.fx1.phaser.mix = st(current_.fx1.phaser.mix, target.fx1.phaser.mix);
    current_.fx2.timeMsL = st(current_.fx2.timeMsL, target.fx2.timeMsL);
    current_.fx2.timeMsR = st(current_.fx2.timeMsR, target.fx2.timeMsR);
    current_.fx2.feedback = st(current_.fx2.feedback, target.fx2.feedback);
    current_.fx2.mix = st(current_.fx2.mix, target.fx2.mix);
    current_.fx2.toneHz = st(current_.fx2.toneHz, target.fx2.toneHz);

    // 离散参数（枚举 / 布尔 / 整数）：立即跟随目标。
    current_.voiceMode = target.voiceMode;
    current_.osc1.wave = target.osc1.wave;
    current_.osc1.octave = target.osc1.octave;
    current_.osc1.semi = target.osc1.semi;
    current_.osc2.wave = target.osc2.wave;
    current_.osc2.octave = target.osc2.octave;
    current_.osc2.semi = target.osc2.semi;
    current_.noise.type = target.noise.type;
    current_.amp.envTrigger = target.amp.envTrigger;
    current_.lfo1.shape = target.lfo1.shape;
    current_.lfo1.sync = target.lfo1.sync;
    current_.lfo1.division = target.lfo1.division;
    current_.lfo1.keySync = target.lfo1.keySync;
    current_.lfo2.shape = target.lfo2.shape;
    current_.lfo2.sync = target.lfo2.sync;
    current_.lfo2.division = target.lfo2.division;
    current_.lfo2.keySync = target.lfo2.keySync;
    for (int i = 0; i < kNumModSources; ++i)
        current_.routing[i].destination = target.routing[i].destination;
    current_.fx1.mode = target.fx1.mode;
    current_.fx2.sync = target.fx2.sync;
    current_.fx2.division = target.fx2.division;
    current_.fx2.link = target.fx2.link;
    current_.fx2.pingpong = target.fx2.pingpong;

    return current_;
}

} // namespace subnext::params
