#include "engine/SynthEngine.h"

namespace subnext::engine {

void SynthEngine::dispatch_(const EngineEvent& e, const EngineParams& params, int samplePos)
{
    switch (e.type) {
    case EngineEvent::Type::NoteOn:
        mgr_.noteOn(e.noteOrCc, e.value, params, samplePos);
        break;
    case EngineEvent::Type::NoteOff:
        mgr_.noteOff(e.noteOrCc, params, samplePos);
        break;
    case EngineEvent::Type::CC:
        switch (e.noteOrCc) {
        case 1: // Mod Wheel（F5）
            ctrl_.setModWheel(e.value);
            break;
        case 11: // Expression（F5）
            ctrl_.setExpression(e.value);
            break;
        case 64: // Sustain（F7）
        {
            const bool down = e.value >= 64.0f / 127.0f;
            ctrl_.setSustain(down);
            mgr_.sustainPedal(down, params, samplePos);
            break;
        }
        case 120:
            mgr_.allSoundOff();
            break;
        case 123:
            mgr_.allNotesOff(params, samplePos);
            break;
        default:
            break; // 其他 CC v1 忽略（5.2）。
        }
        break;
    case EngineEvent::Type::PitchBend:
        ctrl_.setPitchBend(e.value);
        break;
    case EngineEvent::Type::AllNotesOff:
        mgr_.allNotesOff(params, samplePos);
        break;
    case EngineEvent::Type::AllSoundOff:
        mgr_.allSoundOff();
        break;
    }
}

void SynthEngine::render(const EngineParams& params, const EngineEvent* events, int numEvents,
                         float* monoOut, int numSamples)
{
    pre_.prepare(params); // 块首预计算 dest[i] 与 depthScaled[i]（7.3 / 7.6）。

    int ev = 0;
    for (int s = 0; s < numSamples; ++s) {
        while (ev < numEvents && events[ev].samplePos == s)
            dispatch_(events[ev++], params, s);

        ctrl_.tick(); // 全局源每采样平滑一次，所有声部共享（7.5）。

        float sum = 0.0f;
        for (int i = 0; i < kNumVoices; ++i) {
            Voice& v = mgr_.voice(i);
            if (v.isActive())
                sum += v.renderSample(params, pre_, ctrl_);
        }
        monoOut[s] = sum;
    }
}

void SynthEngine::renderStereo(const EngineParams& params, const EngineEvent* events,
                               int numEvents, float* outL, float* outR, int numSamples)
{
    if (static_cast<int>(monoBuf_.size()) < numSamples)
        monoBuf_.resize(static_cast<size_t>(numSamples));

    render(params, events, numEvents, monoBuf_.data(), numSamples);

    // 块首：FX 目标值更新（含 FX1 模式切换重置，H1 / 4.5）。
    fx1_.updateTargets(params.fx1);
    fx2_.updateTargets(params.fx2, params.bpm);
    master_.setTargetDb(params.masterVolumeDb);

    for (int s = 0; s < numSamples; ++s) {
        float l = 0.0f, r = 0.0f;
        fx1_.processSample(monoBuf_[static_cast<size_t>(s)], l, r);
        fx2_.processSample(l, r, l, r);
        master_.processSample(l, r);
        outL[s] = l;
        outR[s] = r;
    }
}

} // namespace subnext::engine
