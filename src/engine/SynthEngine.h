#pragma once
// 引擎外壳（架构 5.1 / 8）：按 MIDI 事件时间分段渲染、逐采样调制、声部求和，
// 之后走全局总线：FX1（单入双出）→ FX2（立体声）→ Master Volume + 软限幅。

#include <vector>

#include "engine/ControllerState.h"
#include "engine/EngineParams.h"
#include "engine/Fx1Processor.h"
#include "engine/Fx2Processor.h"
#include "engine/MasterStage.h"
#include "engine/ModDestinations.h"
#include "engine/VoiceManager.h"

namespace subnext::engine {

// 引擎侧 MIDI 事件（samplePos 为块内采样偏移；同位置按数组顺序处理）。
struct EngineEvent {
    enum class Type { NoteOn, NoteOff, CC, PitchBend, AllNotesOff, AllSoundOff };
    int samplePos = 0;
    Type type = Type::NoteOn;
    int noteOrCc = 0;   // NoteOn/NoteOff：MIDI 音符号；CC：控制器号
    float value = 0.0f; // NoteOn：velocity/127；CC：value/127；PitchBend：-1..+1
};

class SynthEngine
{
public:
    void prepare(double sampleRate, int maxBlock)
    {
        fs_ = sampleRate;
        mgr_.prepare(sampleRate);
        ctrl_.prepare(sampleRate);
        ctrl_.reset();
        fx1_.prepare(sampleRate);
        fx2_.prepare(sampleRate);
        master_.prepare(sampleRate);
        monoBuf_.assign(static_cast<size_t>(maxBlock), 0.0f);
    }

    void reset()
    {
        mgr_.allSoundOff();
        ctrl_.reset();
        fx1_.clear();
        fx2_.clear();
    }

    VoiceManager& voiceManager() { return mgr_; }
    ControllerState& controller() { return ctrl_; }

    // 渲染一个块的声部单声道和（FX 之前）。events 需按 samplePos 升序。
    void render(const EngineParams& params, const EngineEvent* events, int numEvents,
                float* monoOut, int numSamples);

    // 完整信号链渲染：声部求和 → FX1 → FX2 → Master → 立体声输出。
    void renderStereo(const EngineParams& params, const EngineEvent* events, int numEvents,
                      float* outL, float* outR, int numSamples);

private:
    void dispatch_(const EngineEvent& e, const EngineParams& params, int samplePos);

    double fs_ = 48000.0;
    VoiceManager mgr_;
    ControllerState ctrl_;
    ModPrecompute pre_;
    Fx1Processor fx1_;
    Fx2Processor fx2_;
    MasterStage master_;
    std::vector<float> monoBuf_;
};

} // namespace subnext::engine
