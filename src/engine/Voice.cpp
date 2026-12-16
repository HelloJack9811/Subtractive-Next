#include "engine/Voice.h"

#include <algorithm>
#include <cmath>

#include "dsp/DspCommon.h"

namespace subnext::engine {

namespace {
constexpr float kPi = 3.14159265358979f;

float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}
} // namespace

void Voice::prepare(double sampleRate)
{
    fs_ = sampleRate;
    ampEg_.setSampleRate(sampleRate);
    eg2_.setSampleRate(sampleRate);
    eg3_.setSampleRate(sampleRate);
    markIdle();
}

void Voice::triggerNoteOn(int note, float velocity01, const EngineParams& params)
{
    note_ = note;
    velocity_ = clamp01(velocity01);
    keyHeld_ = true;
    sustained_ = false;
    releaseStartSample_ = -1;
    pendingNote_ = -1;

    // C5：每次 Note On 相位归零（同一固定相位）；Legato 重叠按键走 setNoteLegato，不经此处。
    osc1_.reset();
    osc2_.reset();
    // 滤波器从静音状态起音，避免上一次发声的残留状态。
    hpf_.reset();
    lpf_.reset();
    // F3：Key Sync 开启时 Note On 重置该声部 LFO 相位。
    if (params.lfo1.keySync)
        lfo1_.reset();
    if (params.lfo2.keySync)
        lfo2_.reset();
    // E3：Amp EG 按 Reset / Legato 重触发；EG2 / EG3 恒从 0 重新开始（E4）。
    ampEg_.trigger(params.amp.envTrigger == EnvTrigger::Legato);
    eg2_.trigger(false);
    eg3_.trigger(false);
    // C8：噪声 PRNG 序列不重置（每次起音的噪声不完全相同）。
}

void Voice::setNoteLegato(int note)
{
    // 只改音高：不重触发 Amp EG / EG2，不重置振荡器相位（5.3）。
    note_ = note;
    keyHeld_ = true;
    sustained_ = false;
}

void Voice::releaseEnvelopes(const EngineParams& params)
{
    ampEg_.noteOff(params.amp.eg.releaseMs);
    eg2_.noteOff(params.eg2.releaseMs);
    eg3_.noteOff(params.eg3.releaseMs);
}

void Voice::markIdle()
{
    note_ = -1;
    keyHeld_ = false;
    sustained_ = false;
    stealActive_ = false;
    pendingNote_ = -1;
    ampEg_.reset();
    eg2_.reset();
    eg3_.reset();
}

void Voice::beginSteal(int pendingNote, float pendingVelocity01)
{
    stealActive_ = true;
    stealGain_ = 1.0f;
    stealInc_ = 1.0f / (0.003f * static_cast<float>(fs_)); // 3 ms 线性淡出（E6）
    pendingNote_ = pendingNote;
    pendingVelocity_ = clamp01(pendingVelocity01);
}

float Voice::renderSample(const EngineParams& params, const ModPrecompute& mod,
                          const ControllerState& ctrl)
{
    if (note_ < 0)
        return 0.0f;

    // 1. 更新 LFO / EG2 / EG3 / Amp EG（逐采样）。
    ampEg_.process(params.amp.eg.attackMs, params.amp.eg.decayMs,
                   params.amp.eg.sustain, params.amp.eg.releaseMs);
    eg2_.process(params.eg2.attackMs, params.eg2.decayMs,
                 params.eg2.sustain, params.eg2.releaseMs);
    eg3_.process(params.eg3.attackMs, params.eg3.decayMs,
                 params.eg3.sustain, params.eg3.releaseMs);
    const float lfo1Rate = params.lfo1.sync ? dsp::lfoSyncedFreq(params.lfo1.division, params.bpm)
                                            : params.lfo1.rateHz;
    const float lfo2Rate = params.lfo2.sync ? dsp::lfoSyncedFreq(params.lfo2.division, params.bpm)
                                            : params.lfo2.rateHz;
    const float lfo1Value = lfo1_.process(params.lfo1.shape, lfo1Rate, fs_);
    const float lfo2Value = lfo2_.process(params.lfo2.shape, lfo2Rate, fs_);

    // 2. Destination 模式求值：8 源 ×（Destination, Depth），纯加法（7.3）。
    const float sources[kNumModSources] = {
        lfo1Value,                                     // Lfo1
        lfo2Value,                                     // Lfo2
        eg2_.value(),                                  // Eg2（0..1 单极）
        eg3_.value(),                                  // Eg3（0..1 单极，v1.2）
        velocity_,                                     // Velocity（Note On 锁存）
        ctrl.modWheel(),                               // ModWheel（全局平滑）
        ctrl.expression(),                             // Expression（全局平滑）
        keytrackSource(note_),                         // Keytrack（按音符计算）
    };
    ModSums sums;
    mod.evaluate(sources, sums);

    // 3. 振荡器频率与波形（6.2）。
    const float bendSt = ctrl.pitchBend() * params.pitchBendRange;
    const float pitch1 = static_cast<float>(note_) + bendSt + sums.globalPitchSt
                         + sums.osc1PitchSt
                         + params.osc1.octave * 12 + params.osc1.semi + params.osc1.fineCents / 100.0f;
    const float pitch2 = static_cast<float>(note_) + bendSt + sums.globalPitchSt
                         + sums.osc2PitchSt
                         + params.osc2.octave * 12 + params.osc2.semi + params.osc2.fineCents / 100.0f;
    const float freq1 = dsp::oscPitchToFreq(pitch1, fs_);
    const float freq2 = dsp::oscPitchToFreq(pitch2, fs_);
    const float s1 = osc1_.process(params.osc1.wave, freq1, fs_);
    const float s2 = osc2_.process(params.osc2.wave, freq2, fs_);

    // 电平基准 + 调制，钳制 0..100%（7.4）。
    const float osc1Level = clamp01((params.osc1.level * 100.0f + sums.osc1LevelPct) / 100.0f);
    const float osc2Level = clamp01((params.osc2.level * 100.0f + sums.osc2LevelPct) / 100.0f);
    const float noiseLevel = clamp01((params.noise.level * 100.0f + sums.noiseLevelPct) / 100.0f);
    float ns = 0.0f;
    if (noiseLevel > 0.0f)
        ns = noise_.process(params.noise.type); // 起音后连续生成，不重置 PRNG（6.3）。

    // 4. 混合并整体乘 1/3（B4）。
    const float mix = (s1 * osc1Level + s2 * osc2Level + ns * noiseLevel) * (1.0f / 3.0f);

    // 5. HPF → LPF（截止逐采样更新：基准 + Keytrack + 路由调制，6.4）。
    const float hpfCut = dsp::SvfFilter::computeCutoffHz(
        params.hpf.cutoffHz, params.hpf.keytrack, note_, sums.hpfCutoffOct, fs_);
    const float hpfRes = clamp01(params.hpf.resonance + sums.hpfResPct / 100.0f);
    float x = hpf_.process(dsp::SvfFilter::Mode::HighPass, mix, hpfCut, hpfRes, fs_);
    const float lpfCut = dsp::SvfFilter::computeCutoffHz(
        params.lpf.cutoffHz, params.lpf.keytrack, note_, sums.lpfCutoffOct, fs_);
    const float lpfRes = clamp01(params.lpf.resonance + sums.lpfResPct / 100.0f);
    x = lpf_.process(dsp::SvfFilter::Mode::LowPass, x, lpfCut, lpfRes, fs_);

    // 6. VCA：ampEnv × velocityGain × ampLevel × 窃音淡出（6.6）。
    const float velocityGain = (1.0f - params.amp.velocitySens)
                               + params.amp.velocitySens * velocity_;
    const float ampLevel = clamp01(params.amp.level + sums.ampLevelPct / 100.0f);
    const float fadeGain = stealActive_ ? stealGain_ : 1.0f;
    const float out = x * ampEg_.value() * velocityGain * ampLevel * fadeGain;

    // 窃音淡出推进；淡出结束的同一采样触发排队的新音符（5.3）。
    if (stealActive_) {
        stealGain_ -= stealInc_;
        if (stealGain_ <= 0.0f) {
            stealGain_ = 0.0f;
            stealActive_ = false;
            const int nextNote = pendingNote_;
            const float nextVel = pendingVelocity_;
            pendingNote_ = -1;
            if (nextNote >= 0)
                triggerNoteOn(nextNote, nextVel, params);
        }
    }

    return out;
}

} // namespace subnext::engine
