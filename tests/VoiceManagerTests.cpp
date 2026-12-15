// 声部管理与引擎测试（架构 10.1 VoiceManagerTests）：
// Poly 16 声部分配、窃音优先级与 3 ms 淡出、同音复音、Mono Last-Note 栈、
// Legato 不重触发、Sustain 延迟释放、All Notes Off / All Sound Off。

#include <juce_core/juce_core.h>

#include <vector>

#include "engine/SynthEngine.h"

namespace {

using namespace subnext::engine;
namespace dsp = subnext::dsp;

class VoiceManagerTests : public juce::UnitTest
{
public:
    VoiceManagerTests() : juce::UnitTest("VoiceManagerTests") {}

    void runTest() override
    {
        testPolyAllocation();
        testSameNotePolyphony();
        testStealPriority();
        testStealFade();
        testMonoLastNote();
        testLegatoNoRetrigger();
        testSustain();
        testAllNotesOffAndAllSoundOff();
    }

private:
    static EngineEvent noteOn(int pos, int note, float vel)
    {
        return EngineEvent{ pos, EngineEvent::Type::NoteOn, note, vel };
    }
    static EngineEvent noteOff(int pos, int note)
    {
        return EngineEvent{ pos, EngineEvent::Type::NoteOff, note, 0.0f };
    }
    static EngineEvent cc(int pos, int ccNum, float value01)
    {
        return EngineEvent{ pos, EngineEvent::Type::CC, ccNum, value01 };
    }

    static std::vector<float> run(SynthEngine& eng, const EngineParams& p,
                                  const std::vector<EngineEvent>& events, int samples)
    {
        std::vector<float> out(samples, 0.0f);
        eng.render(p, events.data(), static_cast<int>(events.size()), out.data(), samples);
        return out;
    }

    void testPolyAllocation()
    {
        beginTest("poly: 16 voices, 17th note steals");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p; // Poly

        std::vector<EngineEvent> events;
        for (int i = 0; i < 16; ++i)
            events.push_back(noteOn(i, 60 + i, 0.8f));
        run(eng, p, events, 64);
        expect(eng.voiceManager().activeCount() == 16);

        // 第 17 个音符：无空闲 → 窃音（某个声部进入 StealFade）。
        std::vector<EngineEvent> steal = { noteOn(0, 100, 0.8f) };
        run(eng, p, steal, 8);
        int stealing = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).stealActive())
                ++stealing;
        expect(stealing == 1);
    }

    void testSameNotePolyphony()
    {
        beginTest("same-note polyphony: noteOff releases earliest voice first");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;

        run(eng, p, { noteOn(0, 60, 0.9f), noteOn(8, 60, 0.5f) }, 32);
        int sameNote = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).note() == 60)
                ++sameNote;
        expect(sameNote == 2);

        run(eng, p, { noteOff(0, 60) }, 8);
        int held = 0, releasing = 0;
        for (int i = 0; i < kNumVoices; ++i) {
            const Voice& v = eng.voiceManager().voice(i);
            if (v.note() != 60)
                continue;
            if (v.keyHeld())
                ++held;
            else
                ++releasing;
        }
        expect(held == 1 && releasing == 1); // 只释放最早分配的一个。

        run(eng, p, { noteOff(0, 60) }, 8);
        held = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).note() == 60 && eng.voiceManager().voice(i).keyHeld())
                ++held;
        expect(held == 0);
    }

    void testStealPriority()
    {
        beginTest("steal priority: releasing voice first (earliest release), else oldest");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;

        std::vector<EngineEvent> events;
        for (int i = 0; i < 16; ++i)
            events.push_back(noteOn(i, 60 + i, 0.8f));
        run(eng, p, events, 32);

        // 释放最早的 3 个（60、61、62）。
        run(eng, p, { noteOff(0, 60), noteOff(0, 61), noteOff(0, 62) }, 32);

        std::vector<int> releasingBefore;
        std::int64_t earliestRelease = -1;
        for (int i = 0; i < kNumVoices; ++i) {
            const Voice& v = eng.voiceManager().voice(i);
            if (v.ampState() == dsp::AdsrState::Release) {
                releasingBefore.push_back(i);
                if (earliestRelease < 0 || v.releaseStartSample() < earliestRelease)
                    earliestRelease = v.releaseStartSample();
            }
        }
        expect(releasingBefore.size() == 3);

        run(eng, p, { noteOn(0, 100, 0.8f) }, 4);
        for (int i = 0; i < kNumVoices; ++i) {
            const Voice& v = eng.voiceManager().voice(i);
            if (!v.stealActive())
                continue;
            // 被抢的必须是 Release 中最早的那个（note 60）。
            expect(v.note() == 60);
            expect(v.pendingNote() == 100);
        }
    }

    void testStealFade()
    {
        beginTest("steal fade: 3 ms linear fade, new note starts when fade ends");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;

        std::vector<EngineEvent> events;
        for (int i = 0; i < 16; ++i)
            events.push_back(noteOn(i, 60 + i, 0.8f));
        run(eng, p, events, 16);
        run(eng, p, { noteOn(0, 100, 0.8f) }, 4);

        // 渲染约 3 ms（144 采样 @48k，留 2 采样浮点余量）后新音应已触发。
        run(eng, p, {}, 146);
        int triggered = 0;
        for (int i = 0; i < kNumVoices; ++i) {
            const Voice& v = eng.voiceManager().voice(i);
            if (v.note() == 100 && !v.stealActive())
                ++triggered;
        }
        expect(triggered == 1);
    }

    void testMonoLastNote()
    {
        beginTest("mono: last-note priority with retrigger stack");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;
        p.voiceMode = VoiceMode::Mono;

        run(eng, p, { noteOn(0, 60, 0.8f) }, 16);
        int active = -1;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).isActive())
                active = i;
        expect(active >= 0);
        expect(eng.voiceManager().voice(active).note() == 60);

        run(eng, p, { noteOn(0, 64, 0.8f) }, 16);
        expect(eng.voiceManager().voice(active).note() == 64); // 最后按下的音优先。
        expect(eng.voiceManager().voice(active).ampEnvLevel() < 0.1f); // Mono 重新触发（16 采样 Attack 已到 ~0.07）。

        run(eng, p, { noteOff(0, 64) }, 16);
        expect(eng.voiceManager().voice(active).note() == 60); // 回到栈中的音。

        run(eng, p, { noteOff(0, 60) }, 16);
        expect(eng.voiceManager().voice(active).ampState() == dsp::AdsrState::Release);
    }

    void testLegatoNoRetrigger()
    {
        beginTest("legato: overlap changes pitch only (no env/phase reset)");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;
        p.voiceMode = VoiceMode::Legato;

        std::vector<float> out = run(eng, p, { noteOn(0, 60, 0.8f) }, 48);
        int active = -1;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).isActive())
                active = i;
        Voice& v = eng.voiceManager().voice(active);

        // 再渲染一些采样，让 Attack 有进展。
        float levelBefore = 0.0f;
        for (int i = 0; i < 240; ++i) {
            eng.controller().tick();
            levelBefore = v.renderSample(p, {}, eng.controller());
        }
        expect(levelBefore > 0.005f); // 包络在上升。

        const float phaseBefore = v.osc1Phase();
        run(eng, p, { noteOn(0, 64, 0.9f) }, 2);
        expect(v.note() == 64);
        // 相位未重置：2 个采样的推进 ≈ 2·f(note64)/fs；重置则会回到 ≈ 0。
        eng.controller().tick();
        v.renderSample(p, {}, eng.controller());
        const float expectedAdvance = dsp::oscPitchToFreq(64.0f, 48000.0) / 48000.0f;
        float expectedPhase = phaseBefore + 3.0f * expectedAdvance; // run 2 采样 + 手动 1 采样
        expectedPhase -= std::floor(expectedPhase);
        float phaseDiff = std::fabs(v.osc1Phase() - expectedPhase);
        phaseDiff = std::min(phaseDiff, 1.0f - phaseDiff);
        logMessage(juce::String::formatted("legato phase: before=%g after=%g expected=%g",
                                           phaseBefore, v.osc1Phase(), expectedPhase));
        expect(phaseDiff < 0.002f);

        // 包络电平继续（不跳回 0）。
        eng.controller().tick();
        const float levelAfter = v.renderSample(p, {}, eng.controller());
        expect(levelAfter > levelBefore * 0.5f);

        // 所有键松开后再按下新音：新乐句起点，正常触发（包络从 0 / env_trigger 语义）。
        run(eng, p, { noteOff(0, 64), noteOff(0, 60) }, 48000);
        eng.voiceManager().reclaimFinished();
        run(eng, p, { noteOn(0, 72, 0.8f) }, 2);
        expect(v.ampState() == dsp::AdsrState::Attack);
        expect(v.ampEnvLevel() < 0.01f);
    }

    void testSustain()
    {
        beginTest("sustain pedal: deferred release, pedal off releases");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;

        run(eng, p, { noteOn(0, 60, 0.8f), noteOn(16, 64, 0.8f), cc(32, 64, 1.0f) }, 64);
        run(eng, p, { noteOff(0, 60), noteOff(0, 64) }, 32);

        int sounding = 0, sustained = 0;
        for (int i = 0; i < kNumVoices; ++i) {
            const Voice& v = eng.voiceManager().voice(i);
            if (v.isActive()) {
                ++sounding;
                if (v.sustained())
                    ++sustained;
            }
        }
        expect(sounding == 2 && sustained == 2); // 踩踏板时松键不释放。

        run(eng, p, { cc(0, 64, 0.0f) }, 32);
        int releasing = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).ampState() == dsp::AdsrState::Release)
                ++releasing;
        expect(releasing == 2); // 松踏板进入 Release。
    }

    void testAllNotesOffAndAllSoundOff()
    {
        beginTest("CC123 all notes off / CC120 all sound off");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;

        std::vector<EngineEvent> events;
        for (int i = 0; i < 8; ++i)
            events.push_back(noteOn(i, 60 + i, 0.8f));
        run(eng, p, events, 32);
        run(eng, p, { EngineEvent{ 0, EngineEvent::Type::AllNotesOff, 123, 0.0f } }, 8);
        int releasing = 0;
        for (int i = 0; i < kNumVoices; ++i)
            if (eng.voiceManager().voice(i).isActive()
                && eng.voiceManager().voice(i).ampState() == dsp::AdsrState::Release)
                ++releasing;
        expect(releasing == 8);

        run(eng, p, { EngineEvent{ 0, EngineEvent::Type::AllSoundOff, 120, 0.0f } }, 8);
        expect(eng.voiceManager().activeCount() == 0);
    }
};

static VoiceManagerTests voiceManagerTests;

} // namespace
