#include "engine/VoiceManager.h"

#include <algorithm>

namespace subnext::engine {

namespace {
constexpr int kStealFadeMs = 3; // E6：抢占时 2–5 ms 淡出，本工程取 3 ms。
} // namespace

void VoiceManager::prepare(double sampleRate)
{
    fs_ = sampleRate;
    sequence_ = 0;
    sustainOn_ = false;
    monoVoice_ = -1;
    stackCount_ = 0;
    for (int i = 0; i < kNumVoices; ++i) {
        voices_[i].setIndex(i);
        voices_[i].prepare(sampleRate);
        // C8：不同声部不同初始种子；由引擎注入口令（架构 6.3）。
        voices_[i].seedNoise(0x9E3779B9u * static_cast<std::uint32_t>(i + 1));
    }
}

int VoiceManager::activeCount() const
{
    int n = 0;
    for (int i = 0; i < kNumVoices; ++i)
        if (voices_[i].isActive())
            ++n;
    return n;
}

Voice* VoiceManager::findIdleVoice_()
{
    for (int i = 0; i < kNumVoices; ++i)
        if (!voices_[i].isActive() && !voices_[i].stealActive())
            return &voices_[i];
    return nullptr;
}

// 窃音优先级（E6）：先选 Release 中的声部（按开始 Release 时间从早到晚），
// 否则选发声最久的活跃声部。窃音淡出中的声部不再参与。
Voice* VoiceManager::findStealCandidate_()
{
    Voice* best = nullptr;
    bool bestIsReleasing = false;

    for (int i = 0; i < kNumVoices; ++i) {
        Voice& v = voices_[i];
        if (!v.isActive() || v.stealActive())
            continue;
        const bool releasing = v.ampState() == dsp::AdsrState::Release;
        if (!best) {
            best = &v;
            bestIsReleasing = releasing;
            continue;
        }
        if (releasing && !bestIsReleasing) {
            best = &v;
            bestIsReleasing = true;
        } else if (releasing == bestIsReleasing) {
            const std::int64_t vTime = releasing ? v.releaseStartSample() : v.startSample();
            const std::int64_t bTime = releasing ? best->releaseStartSample() : best->startSample();
            if (vTime < bTime)
                best = &v;
        }
    }
    return best;
}

void VoiceManager::startVoice_(Voice& v, int note, float velocity01, const EngineParams& params,
                               std::int64_t samplePos)
{
    v.setNoteSequence(++sequence_);
    v.setStartSample(samplePos);
    v.setReleaseStartSample(-1);
    v.triggerNoteOn(note, velocity01, params);
}

void VoiceManager::releaseVoice_(Voice& v, const EngineParams& params, std::int64_t samplePos)
{
    v.setReleaseStartSample(samplePos);
    v.releaseEnvelopes(params);
}

// 松键：Sustain 踩下时标记“待释放”，否则进入 Release（F7）。
void VoiceManager::keyOffVoice_(Voice& v, const EngineParams& params, std::int64_t samplePos)
{
    v.setKeyHeld(false);
    if (sustainOn_) {
        v.setSustained(true);
    } else {
        releaseVoice_(v, params, samplePos);
    }
}

void VoiceManager::noteOn(int note, float velocity01, const EngineParams& params,
                          std::int64_t samplePos)
{
    if (params.voiceMode == VoiceMode::Poly) {
        reclaimFinished();
        if (Voice* v = findIdleVoice_()) {
            startVoice_(*v, note, velocity01, params, samplePos);
            return;
        }
        if (Voice* v = findStealCandidate_()) {
            v->beginSteal(note, velocity01);
            return;
        }
        return; // 全部声部都在窃音淡出：极端并发，丢弃该音符。
    }

    // ---- Mono / Legato：单声部 + Last-Note 栈（5.3）----
    Voice* v = nullptr;
    if (monoVoice_ >= 0 && voices_[monoVoice_].isActive() && !voices_[monoVoice_].stealActive())
        v = &voices_[monoVoice_];

    const bool phraseRestart = (stackCount_ == 0); // 所有键已松开后按下新音：新乐句起点。
    pushStack_(note, velocity01);

    if (v == nullptr) {
        reclaimFinished();
        Voice* fresh = findIdleVoice_();
        if (fresh == nullptr)
            fresh = findStealCandidate_();
        if (fresh == nullptr)
            return;
        monoVoice_ = fresh->index();
        startVoice_(*fresh, note, velocity01, params, samplePos);
        return;
    }

    if (phraseRestart || params.voiceMode == VoiceMode::Mono) {
        // Mono：重叠 Note On 重新触发 Amp EG / EG2 并重置振荡器相位。
        startVoice_(*v, note, velocity01, params, samplePos);
    } else {
        // Legato：重叠按键只改音高，不重触发、不重置相位（5.3）。
        v->setNoteLegato(note);
    }
}

void VoiceManager::noteOff(int note, const EngineParams& params, std::int64_t samplePos)
{
    if (params.voiceMode == VoiceMode::Poly) {
        // 同音重复：释放最早分配且未释放的同音声部（5.3）。
        Voice* best = nullptr;
        for (int i = 0; i < kNumVoices; ++i) {
            Voice& v = voices_[i];
            if (v.note() != note || !v.keyHeld() || v.stealActive())
                continue;
            if (best == nullptr || v.noteSequence() < best->noteSequence())
                best = &v;
        }
        if (best != nullptr)
            keyOffVoice_(*best, params, samplePos);
        return;
    }

    // ---- Mono / Legato ----
    const int idx = stackIndexOf_(note);
    if (idx < 0)
        return;
    removeStackAt_(idx);

    if (monoVoice_ < 0 || !voices_[monoVoice_].isActive())
        return;
    Voice& v = voices_[monoVoice_];

    if (stackCount_ == 0) {
        keyOffVoice_(v, params, samplePos);
        return;
    }
    const HeldNote& top = stack_[stackCount_ - 1];
    if (params.voiceMode == VoiceMode::Mono)
        startVoice_(v, top.note, top.velocity, params, samplePos); // 回到栈中最近的音并重新触发。
    else
        v.setNoteLegato(top.note); // Legato：只改音高。
}

void VoiceManager::sustainPedal(bool down, const EngineParams& params, std::int64_t samplePos)
{
    sustainOn_ = down;
    if (down)
        return;

    // 松开踏板：所有待释放声部进入 Release；仍按住的键保持发声（F7）。
    for (int i = 0; i < kNumVoices; ++i) {
        Voice& v = voices_[i];
        if (!v.sustained())
            continue;
        v.setSustained(false);
        if (!v.keyHeld())
            releaseVoice_(v, params, samplePos);
    }
}

void VoiceManager::allNotesOff(const EngineParams& params, std::int64_t samplePos)
{
    // CC123：立即释放所有声部并清空 Mono 栈与延音队列（5.2）。
    stackCount_ = 0;
    for (int i = 0; i < kNumVoices; ++i) {
        Voice& v = voices_[i];
        if (!v.isActive() || v.stealActive())
            continue;
        v.setKeyHeld(false);
        v.setSustained(false);
        releaseVoice_(v, params, samplePos);
    }
}

void VoiceManager::allSoundOff()
{
    // CC120：硬停声部。
    stackCount_ = 0;
    monoVoice_ = -1;
    for (int i = 0; i < kNumVoices; ++i)
        voices_[i].markIdle();
}

void VoiceManager::reclaimFinished()
{
    for (int i = 0; i < kNumVoices; ++i) {
        if (voices_[i].needsReclaim())
            voices_[i].markIdle();
        if (monoVoice_ == i && !voices_[i].isActive())
            monoVoice_ = -1;
    }
}

void VoiceManager::pushStack_(int note, float velocity01)
{
    if (stackCount_ < kMaxStack) {
        stack_[stackCount_].note = note;
        stack_[stackCount_].velocity = velocity01;
        ++stackCount_;
    } else {
        // 栈满（理论上 16 键以上）：挤掉最旧的。
        for (int i = 1; i < kMaxStack; ++i)
            stack_[i - 1] = stack_[i];
        stack_[kMaxStack - 1] = HeldNote{ note, velocity01 };
    }
}

int VoiceManager::stackIndexOf_(int note) const
{
    for (int i = stackCount_ - 1; i >= 0; --i)
        if (stack_[i].note == note)
            return i;
    return -1;
}

void VoiceManager::removeStackAt_(int index)
{
    for (int i = index + 1; i < stackCount_; ++i)
        stack_[i - 1] = stack_[i];
    --stackCount_;
}

} // namespace subnext::engine
