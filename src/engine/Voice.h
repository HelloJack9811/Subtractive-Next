#pragma once
// 单声部（架构 6）：2 OSC + Noise → Mix ×1/3 → HPF → LPF → VCA 的完整音频链，
// 以及独立调制源状态（LFO×2、EG2、Velocity 锁存、Keytrack）与 Destination 模式求值。
// 声部状态只在音频线程内修改；窃音淡出 3 ms，淡出结束同一采样触发新音（E6）。

#include <cstdint>

#include "dsp/Adsr.h"
#include "dsp/DspCommon.h"
#include "dsp/Lfo.h"
#include "dsp/Noise.h"
#include "dsp/Oscillator.h"
#include "dsp/SvfFilter.h"
#include "engine/ControllerState.h"
#include "engine/EngineParams.h"
#include "engine/ModDestinations.h"

namespace subnext::engine {

class Voice
{
public:
    void prepare(double sampleRate);
    void setIndex(int i) { index_ = i; }
    int index() const { return index_; }

    // —— 状态观察 ——
    bool isActive() const { return note_ >= 0; }
    int note() const { return note_; }
    float velocity() const { return velocity_; }
    bool keyHeld() const { return keyHeld_; }
    void setKeyHeld(bool on) { keyHeld_ = on; }
    bool sustained() const { return sustained_; }
    void setSustained(bool on) { sustained_ = on; }

    std::uint64_t noteSequence() const { return noteSequence_; }
    void setNoteSequence(std::uint64_t s) { noteSequence_ = s; }
    std::int64_t startSample() const { return startSample_; }
    void setStartSample(std::int64_t s) { startSample_ = s; }
    std::int64_t releaseStartSample() const { return releaseStartSample_; }
    void setReleaseStartSample(std::int64_t s) { releaseStartSample_ = s; }

    // —— 触发（架构 5.3 / 5.4）——
    // 正常触发：相位归零（C5）、EG 重触发（按 amp.env_trigger）、Key Sync 生效。
    void triggerNoteOn(int note, float velocity01, const EngineParams& params);
    // Legato 重叠按键：只改音高，不重触发包络、不重置相位（5.3）。
    void setNoteLegato(int note);
    // 松键：两个包络都进入 Release。
    void releaseEnvelopes(const EngineParams& params);
    // 回收：Amp EG Idle 后回到空闲池（5.4）。
    void markIdle();
    bool needsReclaim() const
    {
        return isActive() && !stealActive_ && pendingNote_ < 0
               && ampEg_.state() == dsp::AdsrState::Idle;
    }

    // —— 窃音（E6：3 ms 线性淡出，结束同一采样触发排队的新音符）——
    void beginSteal(int pendingNote, float pendingVelocity01);
    bool stealActive() const { return stealActive_; }
    float stealGain() const { return stealGain_; }
    int pendingNote() const { return pendingNote_; }

    // —— 渲染（架构 6.1 的单采样顺序）——
    float renderSample(const EngineParams& params, const ModPrecompute& mod,
                       const ControllerState& ctrl);

    // —— 噪声种子（C8：每声部不同；测试可注入固定种子）——
    void seedNoise(std::uint32_t seed) { noise_.seed(seed); }

    // Keytrack 路由源公式（7.1）：中央 C 为 0，±4 个八度到 ±1。
    static float keytrackSource(int noteNumber)
    {
        const float v = static_cast<float>(noteNumber - 60) / 48.0f;
        return dsp::clamp(v, -1.0f, 1.0f);
    }

    // —— 测试观察 ——
    float osc1Phase() const { return osc1_.phase(); }
    float lfo1Phase() const { return lfo1_.phase(); }
    dsp::AdsrState ampState() const { return ampEg_.state(); }
    float ampEnvLevel() const { return ampEg_.value(); }
    dsp::AdsrState eg2State() const { return eg2_.state(); }

private:
    int index_ = 0;
    int note_ = -1;
    float velocity_ = 0.0f;
    std::uint64_t noteSequence_ = 0;
    std::int64_t startSample_ = -1;
    std::int64_t releaseStartSample_ = -1;
    bool keyHeld_ = false;
    bool sustained_ = false;

    bool stealActive_ = false;
    float stealGain_ = 1.0f;
    float stealInc_ = 0.0f;
    int pendingNote_ = -1;
    float pendingVelocity_ = 0.0f;

    double fs_ = 48000.0;
    dsp::Oscillator osc1_, osc2_;
    dsp::Noise noise_;
    dsp::SvfFilter hpf_, lpf_;
    dsp::Adsr ampEg_, eg2_, eg3_;
    dsp::Lfo lfo1_, lfo2_;
};

} // namespace subnext::engine
