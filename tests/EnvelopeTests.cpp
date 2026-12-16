// 包络测试（架构 10.1，v1.2 指数语义）：
// Attack 线性（时长 = 完整上升时间）；Decay / Release 为凸形指数衰减，
// 参数 ms 按「走完剩余距离的 90% / 降到起始值的 10%」解释，末端数值吸附；
// Reset / Legato 重触发、Release 中再触发、采样率无关。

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
        testAttackLinear();
        testDecayExponential();
        testReleaseExponential();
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

    // 快速进入 Sustain（attack 5ms + decay 直接吸附）。
    static void attackToFull(Adsr& eg, const float p[4])
    {
        eg.trigger(false);
        runMs(eg, p, 600); // 480 采样（5+5 ms）已到 sustain
    }

    void testAttackLinear()
    {
        beginTest("attack: linear rise, full time to 1.0");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        eg.trigger(false);
        expect(eg.state() == AdsrState::Attack);

        // Attack 1000 ms → 500 ms 后电平 ≈ 0.5（线性）。
        const float p[4] = { 1000.0f, 200.0f, 0.5f, 100.0f };
        runMs(eg, p, 24000);
        expect(std::fabs(eg.value() - 0.5f) < 0.02f);

        // 1000 ms 完整到达 1.0 并进入 Decay（浮点累加误差放宽）。
        runMs(eg, p, 24000);
        expect(std::fabs(eg.value() - 1.0f) < 0.02f);
        expect(eg.state() == AdsrState::Decay);
    }

    void testDecayExponential()
    {
        beginTest("decay: exponential, 90% of distance in decayMs, end snap");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        eg.trigger(false);

        // Attack 1000 ms 到 1.0；Decay 200 ms → sustain 0.5。
        const float p[4] = { 1000.0f, 200.0f, 0.5f, 100.0f };
        runMs(eg, p, 48000);
        expect(std::fabs(eg.value() - 1.0f) < 0.02f);

        // decayMs（200 ms）后剩余距离 ≈ 10%：level ≈ 0.5 + 0.5×0.1 = 0.55。
        runMs(eg, p, 9600);
        expect(std::fabs(eg.value() - 0.55f) < 0.02f);
        expect(eg.state() == AdsrState::Decay); // 尚未吸附

        // 两倍 decayMs 后剩余 1%：level ≈ 0.505。
        runMs(eg, p, 9600);
        expect(std::fabs(eg.value() - 0.505f) < 0.01f);

        // 足够长时间后吸附到 sustain 并进入 Sustain。
        runMs(eg, p, 48000);
        expect(eg.state() == AdsrState::Sustain);
        expect(std::fabs(eg.value() - 0.5f) < 1.0e-4f);
    }

    void testReleaseExponential()
    {
        beginTest("release: exponential to zero, 10% remains after releaseMs");

        const double fs = 48000.0;
        Adsr eg;
        eg.setSampleRate(fs);
        const float p[4] = { 5.0f, 5.0f, 1.0f, 100.0f };
        attackToFull(eg, p);
        expect(std::fabs(eg.value() - 1.0f) < 1.0e-3f);

        eg.noteOff(100.0f);
        expect(eg.state() == AdsrState::Release);

        // releaseMs（100 ms）后电平 ≈ 起始值的 10%。
        runMs(eg, p, 4800);
        expect(std::fabs(eg.value() - 0.1f) < 0.02f);
        expect(eg.state() == AdsrState::Release);

        // 末端吸附（1e-4，约 4 倍 releaseMs）后进入 Idle。
        runMs(eg, p, 48000);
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
        legato.trigger(true);    // Legato：从当前电平继续（线性斜率不变，更快到 1）
        expect(std::fabs(legato.value() - 0.5f) < 0.02f);
        runMs(legato, p, 12000); // 再 250 ms → ≈ 0.75。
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
        attackToFull(eg, p);

        eg.noteOff(1000.0f);
        runMs(eg, p, 24000); // 释放 500 ms（半程）→ 10%^0.5 ≈ 0.316
        expect(std::fabs(eg.value() - 0.316f) < 0.03f);

        eg.trigger(false); // Release 中 Reset 触发：从 0 开始。
        expect(eg.state() == AdsrState::Attack);
        expect(std::fabs(eg.value()) < 0.02f);
    }

    void testSampleRateIndependence()
    {
        beginTest("sample-rate independence of segment timing");

        // Attack：线性，800 ms 的 40% 处电平 0.4。
        const float p[4] = { 800.0f, 400.0f, 0.25f, 100.0f };
        for (double fs : { 44100.0, 48000.0, 96000.0 }) {
            Adsr eg;
            eg.setSampleRate(fs);
            eg.trigger(false);
            const int samples40pct = static_cast<int>(0.4 * p[0] * 0.001 * fs);
            runMs(eg, p, samples40pct);
            expect(std::fabs(eg.value() - 0.4f) < 0.02f);
        }

        // Decay：400 ms 处剩余距离 10%（level = 0.25 + 0.75×0.1 = 0.325）。
        for (double fs : { 44100.0, 48000.0, 96000.0 }) {
            Adsr eg;
            eg.setSampleRate(fs);
            eg.trigger(false);
            const float q[4] = { 5.0f, 400.0f, 0.25f, 100.0f };
            runMs(eg, q, 480); // 到 1.0
            runMs(eg, q, static_cast<int>(400.0 * 0.001 * fs));
            expect(std::fabs(eg.value() - 0.325f) < 0.02f);
        }
    }
};

static EnvelopeTests envelopeTests;

} // namespace
