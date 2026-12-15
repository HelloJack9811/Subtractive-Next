// 包络测试（架构 10.1）：线性 ADSR 时间与电平、Reset vs Legato、Release 中再触发、
// 零 / 极值参数、采样率无关。

#include <juce_core/juce_core.h>

#include <cmath>

#include "dsp/Adsr.h"

namespace {

using subnext::dsp::Adsr;
using subnext::dsp::AdsrState;

class EnvelopeTests : public juce::UnitTest
{
public:
    EnvelopeTests() : juce::UnitTest("EnvelopeTests") {}

    void runTest() override
    {
        testAttackDecaySustain();
        testRelease();
        testResetVsLegato();
        testRetriggerDuringRelease();
        testSampleRateIndependence();
    }

private:
    static void runMs(Adsr& eg, const float p[4], int samples)
    {
        for (int i = 0; i < samples; ++i)
            eg.process(p[0], p[1], p[2], p[3]);
    }

    void testAttackDecaySustain()
    {
        beginTest("linear attack / decay / sustain levels");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        eg.trigger(false);
        expect(eg.state() == AdsrState::Attack);

        // Attack 1000 ms → 500 ms 后电平 ≈ 0.5。
        const float p[4] = { 1000.0f, 200.0f, 0.5f, 100.0f };
        runMs(eg, p, 24000);
        expect(std::fabs(eg.value() - 0.5f) < 0.02f);

        // 再过 500 ms 到 1.0 进入 Decay；再 100 ms（Decay 200 ms 从 1 → 0.5）≈ 0.75。
        runMs(eg, p, 24000);
        expect(eg.state() == AdsrState::Decay);
        runMs(eg, p, 4800);
        expect(std::fabs(eg.value() - 0.75f) < 0.02f);

        // Decay 完成（剩余 100 ms）进入 Sustain = 0.5。
        runMs(eg, p, 4800);
        expect(eg.state() == AdsrState::Sustain);
        expect(std::fabs(eg.value() - 0.5f) < 1.0e-4f);
    }

    void testRelease()
    {
        beginTest("release from current level reaches zero in release time");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        const float p[4] = { 5.0f, 5.0f, 1.0f, 100.0f };
        eg.trigger(false);
        runMs(eg, p, 600); // 480 采样（5+5 ms）到 sustain 1.0，留余量。
        expect(std::fabs(eg.value() - 1.0f) < 1.0e-3f);

        eg.noteOff(100.0f);
        expect(eg.state() == AdsrState::Release);
        runMs(eg, p, 2400); // 50 ms = Release（100 ms）的一半 → ≈ 0.5。
        expect(std::fabs(eg.value() - 0.5f) < 0.02f);
        runMs(eg, p, 4800);
        expect(eg.state() == AdsrState::Idle);
        expect(eg.value() == 0.0f);
    }

    void testResetVsLegato()
    {
        beginTest("Reset restarts from zero; Legato continues from current level");

        const double fs = 48000.0;
        const float p[4] = { 1000.0f, 100.0f, 1.0f, 100.0f };

        Adsr reset;
        reset.setSampleRate(fs);
        reset.trigger(false);
        runMs(reset, p, 24000); // 0.5
        reset.trigger(false);   // Reset：从 0 重新 Attack
        expect(std::fabs(reset.value()) < 0.02f);

        Adsr legato;
        legato.setSampleRate(fs);
        legato.trigger(false);
        runMs(legato, p, 24000); // 0.5
        legato.trigger(true);    // Legato：从当前电平继续
        expect(std::fabs(legato.value() - 0.5f) < 0.02f);
        runMs(legato, p, 12000); // 再 250 ms → ≈ 0.75（快于从 0 出发）。
        expect(std::fabs(legato.value() - 0.75f) < 0.03f);

        // Legato 在 Idle 状态触发时等同于 Reset（从 0 开始）。
        Adsr idleLegato;
        idleLegato.setSampleRate(fs);
        idleLegato.trigger(true);
        expect(idleLegato.state() == AdsrState::Attack);
        runMs(idleLegato, p, 480);
        expect(idleLegato.value() > 0.005f && idleLegato.value() < 0.05f);
    }

    void testRetriggerDuringRelease()
    {
        beginTest("retrigger during release");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        const float p[4] = { 5.0f, 5.0f, 1.0f, 1000.0f };
        eg.trigger(false);
        runMs(eg, p, 480);
        eg.noteOff(1000.0f);
        runMs(eg, p, 24000); // 释放到 ≈ 0.5
        expect(std::fabs(eg.value() - 0.5f) < 0.03f);

        eg.trigger(false); // Release 中 Reset 触发：从 0 开始。
        expect(eg.state() == AdsrState::Attack);
        expect(std::fabs(eg.value()) < 0.02f);
    }

    void testSampleRateIndependence()
    {
        beginTest("sample-rate independence of segment timing");

        const float p[4] = { 800.0f, 400.0f, 0.25f, 100.0f };
        for (double fs : { 44100.0, 48000.0, 96000.0 }) {
            Adsr eg;
            eg.setSampleRate(fs);
            eg.trigger(false);
            const int samples40pct = static_cast<int>(0.4 * p[0] * 0.001 * fs);
            runMs(eg, p, samples40pct);
            expect(std::fabs(eg.value() - 0.4f) < 0.02f); // Attack 40% 处电平一致。
        }
    }
};

static EnvelopeTests envelopeTests;

} // namespace
