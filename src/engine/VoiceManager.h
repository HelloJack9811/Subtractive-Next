#pragma once
// 声部管理（架构 5）：16 个预分配声部；Poly 分配与窃音、Mono / Legato 音符栈、
// Sustain 延迟释放、All Notes Off / All Sound Off。
// 声部状态只在音频线程内修改。

#include <cstdint>

#include "engine/EngineParams.h"
#include "engine/Voice.h"

namespace subnext::engine {

class VoiceManager
{
public:
    void prepare(double sampleRate);

    Voice& voice(int i) { return voices_[i]; }
    const Voice& voice(int i) const { return voices_[i]; }
    int activeCount() const;

    // —— 音符与控制（由 SynthEngine 按 MIDI 事件时间分发）——
    void noteOn(int note, float velocity01, const EngineParams& params, std::int64_t samplePos);
    void noteOff(int note, const EngineParams& params, std::int64_t samplePos);
    void sustainPedal(bool down, const EngineParams& params, std::int64_t samplePos);
    void allNotesOff(const EngineParams& params, std::int64_t samplePos); // CC123
    void allSoundOff();                                                    // CC120

    // Amp EG Idle 的声部回收到空闲池；Mono 声部指针同步清理。
    void reclaimFinished();

private:
    static constexpr int kMaxStack = kNumVoices;
    struct HeldNote {
        int note = -1;
        float velocity = 0.0f;
    };

    Voice* findIdleVoice_();
    Voice* findStealCandidate_();
    void startVoice_(Voice& v, int note, float velocity01, const EngineParams& params,
                     std::int64_t samplePos);
    void releaseVoice_(Voice& v, const EngineParams& params, std::int64_t samplePos);
    void keyOffVoice_(Voice& v, const EngineParams& params, std::int64_t samplePos);

    // Mono / Legato 按住键栈（Last-Note Priority）。
    void pushStack_(int note, float velocity01);
    int stackIndexOf_(int note) const;
    void removeStackAt_(int index);

    Voice voices_[kNumVoices];
    double fs_ = 48000.0;
    std::uint64_t sequence_ = 0;
    bool sustainOn_ = false;

    int monoVoice_ = -1;
    HeldNote stack_[kMaxStack];
    int stackCount_ = 0;
};

} // namespace subnext::engine
