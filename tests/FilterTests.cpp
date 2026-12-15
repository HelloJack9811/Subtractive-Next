// 滤波器测试（架构 10.1）：HPF / LPF 幅频响应、Keytrack 八度跟随、快速调制稳定、
// Res 100% 自激有界、截止合成公式。

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

#include "dsp/SvfFilter.h"

namespace {

using subnext::dsp::SvfFilter;

class FilterTests : public juce::UnitTest
{
public:
    FilterTests() : juce::UnitTest("FilterTests") {}

    void runTest() override
    {
        testMagnitudeResponse();
        testKeytrackFormula();
        testFastModulationStability();
        testSelfOscillationBounded();
    }

private:
    // 稳态正弦增益：跑足够长取末段 RMS 比值。
    static double steadyGain(SvfFilter::Mode mode, double fs, float testFreq,
                             float cutoff, float res)
    {
        SvfFilter f;
        const int settle = static_cast<int>(fs * 0.05);
        const int measure = static_cast<int>(fs * 0.05);
        const double w = 2.0 * 3.14159265358979 * testFreq;
        double sumIn = 0.0, sumOut = 0.0;
        for (int i = 0; i < settle + measure; ++i) {
            const float x = static_cast<float>(0.25 * std::sin(w * i / fs));
            const float y = f.process(mode, x, cutoff, res, fs);
            if (i >= settle) {
                sumIn += x * x;
                sumOut += y * y;
            }
        }
        return std::sqrt(sumOut / sumIn);
    }

    // TPT SVF 理论幅度：双线性映射下 s = Ω/g（Ω = tan(π·f/fs)，g = tan(π·fc/fs)），
    // |H_LP(s)| = 1/sqrt((1-s²)² + (k·s)²)，|H_HP| = s²/sqrt(...)，
    // 再乘本实现的增益补偿 1/sqrt(1+2r)。f = fc 处 |H_LP| = 1/k。
    static double expectedGain(double fs, double testFreq, double cutoff, double r, bool highPass)
    {
        const double omega = std::tan(3.14159265358979 * testFreq / fs);
        const double g = std::tan(3.14159265358979 * cutoff / fs);
        const double s = omega / g;
        const double k = 2.0 * (1.0 - r) * (1.0 - r) + 0.0001;
        const double denom = std::sqrt(std::pow(1.0 - s * s, 2) + std::pow(k * s, 2));
        const double mag = highPass ? (s * s) / denom : 1.0 / denom;
        return mag / std::sqrt(1.0 + 2.0 * r);
    }

    void expectCloseDb(double measured, double expected, double tolDb, int lineHint)
    {
        const double errDb = 20.0 * std::log10((measured + 1.0e-9) / (expected + 1.0e-9));
        if (!(std::fabs(errDb) < tolDb))
            logMessage(juce::String::formatted("gain mismatch (case %d): measured=%g expected=%g err=%g dB",
                                               lineHint, measured, expected, errDb));
        expect(std::fabs(errDb) < tolDb);
    }

    void testMagnitudeResponse()
    {
        beginTest("LP/HP magnitude response matches TPT SVF");

        const double fs = 48000.0;
        int caseIdx = 0;
        for (auto cutoff : { 500.0f, 2000.0f, 8000.0f }) {
            for (auto testFreq : { 100.0f, cutoff * 0.5f, cutoff, cutoff * 2.0f }) {
                expectCloseDb(steadyGain(SvfFilter::Mode::LowPass, fs, testFreq, cutoff, 0.0f),
                              expectedGain(fs, testFreq, cutoff, 0.0, false), 1.0, caseIdx++);
            }
        }
        for (auto cutoff : { 500.0f, 2000.0f }) {
            for (auto testFreq : { 100.0f, cutoff, cutoff * 4.0f }) {
                expectCloseDb(steadyGain(SvfFilter::Mode::HighPass, fs, testFreq, cutoff, 0.0f),
                              expectedGain(fs, testFreq, cutoff, 0.0, true), 1.0, caseIdx++);
            }
        }
    }

    void testKeytrackFormula()
    {
        beginTest("cutoff keytrack: 100% moves 1 octave per octave of pitch");

        const double fs = 48000.0;
        // 中央 C（60）：无偏移。
        expect(std::fabs(SvfFilter::computeCutoffHz(1000.0f, 1.0f, 60, 0.0f, fs) - 1000.0f) < 1.0f);
        // C5（72）：恰好一个八度。
        expect(std::fabs(SvfFilter::computeCutoffHz(1000.0f, 1.0f, 72, 0.0f, fs) - 2000.0f) < 2.0f);
        // C3（48）：低一个八度。
        expect(std::fabs(SvfFilter::computeCutoffHz(1000.0f, 1.0f, 48, 0.0f, fs) - 500.0f) < 1.0f);
        // 50% Keytrack：半个八度。
        const float half = SvfFilter::computeCutoffHz(1000.0f, 0.5f, 72, 0.0f, fs);
        expect(std::fabs(half - 1000.0f * std::sqrt(2.0f)) < 2.0f);
        // 调制叠加（+1 oct）与最终钳制。
        expect(std::fabs(SvfFilter::computeCutoffHz(1000.0f, 0.0f, 60, 1.0f, fs) - 2000.0f) < 2.0f);
        expect(SvfFilter::computeCutoffHz(1000.0f, 0.0f, 60, 20.0f, fs) <= 20000.0f);
        expect(SvfFilter::computeCutoffHz(1000.0f, 0.0f, 60, -50.0f, fs) >= 20.0f);
    }

    void testFastModulationStability()
    {
        beginTest("per-sample cutoff modulation stays stable and finite");

        const double fs = 48000.0;
        SvfFilter f;
        float maxAbs = 0.0f;
        const int n = static_cast<int>(fs);
        for (int i = 0; i < n; ++i) {
            // 截止以 50 Hz 速率在 200 Hz..8 kHz 之间扫动。
            const float cutoff = 200.0f * std::pow(40.0f, 0.5f + 0.5f * std::sin(2.0f * 3.14159265f * 50.0f * i / static_cast<float>(fs)));
            const float x = 0.5f * std::sin(2.0f * 3.14159265f * 220.0f * i / fs);
            const float y = f.process(SvfFilter::Mode::LowPass, x, cutoff, 0.95f, fs);
            expect(std::isfinite(y));
            maxAbs = std::max(maxAbs, std::fabs(y));
        }
        expect(maxAbs < 10.0f); // 有界。
    }

    void testSelfOscillationBounded()
    {
        beginTest("resonance 100%: ring sustains after excitation and stays bounded");

        const double fs = 48000.0;
        SvfFilter f;
        const int burst = static_cast<int>(fs * 0.2);  // 200 ms 共振点正弦激励“泵入”能量。
        const int tail = static_cast<int>(fs * 0.3);   // 之后 300 ms 静音，观察余振。
        float maxAbs = 0.0f;
        double tailSumSq = 0.0;

        for (int i = 0; i < burst + tail; ++i) {
            const float x = (i < burst)
                                ? static_cast<float>(0.3 * std::sin(2.0 * 3.14159265358979 * 1000.0 * i / fs))
                                : 0.0f;
            const float y = f.process(SvfFilter::Mode::LowPass, x, 1000.0f, 1.0f, fs);
            expect(std::isfinite(y));
            maxAbs = std::max(maxAbs, std::fabs(y));
            if (i >= burst + tail / 2)
                tailSumSq += y * y;
        }

        const double tailRms = std::sqrt(tailSumSq / (tail / 2));
        logMessage(juce::String::formatted("self-osc: maxAbs=%g tailRms=%g", maxAbs, tailRms));
        // 激励停止后半秒仍有明显余振（Res 100% 起振，D2），且幅度有界（软限幅 + 增益补偿）。
        expect(tailRms > 0.05);
        expect(maxAbs < 2.0f);
    }
};

static FilterTests filterTests;

} // namespace
