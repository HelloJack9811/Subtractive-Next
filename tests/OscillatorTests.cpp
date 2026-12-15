// 振荡器测试（架构 10.1）：5 档波形输出范围、频率精度、相位重置、PolyBLEP 混叠抑制、
// 无 NaN / Inf、极端音高钳制。

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "dsp/Oscillator.h"
#include "dsp/DspTypes.h"

namespace {

using subnext::dsp::OscWaveform;
using subnext::dsp::Oscillator;
namespace dsp = subnext::dsp;

class OscillatorTests : public juce::UnitTest
{
public:
    OscillatorTests() : juce::UnitTest("OscillatorTests") {}

    void runTest() override
    {
        testRanges();
        testFrequencyAccuracy();
        testPhaseReset();
        testPolyBlepAliasing();
        testExtremes();
    }

private:
    void testRanges()
    {
        beginTest("waveform output ranges and zero mean");

        for (int w = 0; w < 5; ++w) {
            Oscillator osc;
            const auto wave = static_cast<OscWaveform>(w);
            float minV = 1e9f, maxV = -1e9f, sum = 0.0f;
            const int n = 4800; // 100 Hz @ 48k，整周期。
            for (int i = 0; i < n; ++i) {
                const float v = osc.process(wave, 100.0f, 48000.0);
                minV = std::min(minV, v);
                maxV = std::max(maxV, v);
                sum += v;
            }
            expect(minV >= -1.05f && maxV <= 1.05f);
            // 固定占空比脉冲带固有直流（Pulse25 均值 -0.5），由声部链中的 HPF 去除；
            // 其余波形应接近零均值。
            const float mean = sum / n;
            if (wave == OscWaveform::Pulse25)
                expect(std::fabs(mean + 0.5f) < 0.05f);
            else
                expect(std::fabs(mean) < 0.02f);
        }
    }

    void testFrequencyAccuracy()
    {
        beginTest("frequency / period accuracy via zero crossings");

        const double fs = 48000.0;
        for (double freq : { 100.0, 440.0, 1000.0 }) {
            Oscillator osc;
            // 用正弦的过零计数测频率：跑 1 秒，上升过零次数应等于 freq。
            int crossings = 0;
            float prev = osc.process(OscWaveform::Sine, freq, fs);
            for (int i = 1; i < static_cast<int>(fs); ++i) {
                const float v = osc.process(OscWaveform::Sine, freq, fs);
                if (prev < 0.0f && v >= 0.0f)
                    ++crossings;
                prev = v;
            }
            expect(std::abs(crossings - static_cast<int>(freq)) <= 1);
        }
    }

    void testPhaseReset()
    {
        beginTest("phase reset gives identical restart");

        Oscillator a, b;
        for (int i = 0; i < 777; ++i)
            a.process(OscWaveform::Saw, 220.0f, 48000.0);
        b.process(OscWaveform::Saw, 220.0f, 48000.0);
        a.reset();
        b.reset();
        for (int i = 0; i < 16; ++i)
            expect(std::fabs(a.process(OscWaveform::Saw, 220.0f, 48000.0)
                             - b.process(OscWaveform::Saw, 220.0f, 48000.0)) < 1.0e-6f);
    }

    // 与理想带限锯齿（谐波 1..K，K = Nyquist 以下全部）的残差能量比。
    // 直接度量混叠误差：PolyBLEP 只 remove 折返分量，高频真实谐波保留。
    void testPolyBlepAliasing()
    {
        beginTest("polyBLEP reduces aliasing residual vs naive saw");

        const double fs = 48000.0;
        const float freq = 1000.0f;
        const int n = static_cast<int>(fs / freq) * 8; // 整周期窗。
        const int kMax = static_cast<int>(24000.0 / freq);

        Oscillator osc;
        std::vector<float> xCorrected(n), xNaive(n), xIdeal(n);
        float phase = 0.0f;
        const float dt = static_cast<float>(freq / fs);
        for (int i = 0; i < n; ++i) {
            xCorrected[i] = osc.process(OscWaveform::Saw, freq, fs);
            xNaive[i] = 2.0f * phase - 1.0f;
            double ideal = 0.0;
            for (int k = 1; k <= kMax; ++k)
                ideal += (2.0 / (3.14159265358979 * k)) * std::sin(2.0 * 3.14159265358979 * k * phase);
            xIdeal[i] = static_cast<float>(-ideal);
            phase += dt;
            if (phase >= 1.0f)
                phase -= std::floor(phase);
        }

        double residCorrected = 0.0, residNaive = 0.0;
        for (int i = 0; i < n; ++i) {
            const double dc = xCorrected[i] - xIdeal[i];
            const double dn = xNaive[i] - xIdeal[i];
            residCorrected += dc * dc;
            residNaive += dn * dn;
        }
        const double ratio = residCorrected / residNaive;
        logMessage(juce::String::formatted("alias residual ratio (corrected/naive) = %g", ratio));
        expect(ratio < 0.25);
    }

    void testExtremes()
    {
        beginTest("extreme pitch clamp: finite output inside bounds");

        Oscillator osc;
        for (int w = 0; w < 5; ++w) {
            const auto wave = static_cast<OscWaveform>(w);
            for (float f : { dsp::oscPitchToFreq(-200.0f, 48000.0),
                             dsp::oscPitchToFreq(400.0f, 48000.0),
                             dsp::oscPitchToFreq(69.0f, 44100.0) }) {
                for (int i = 0; i < 480; ++i) {
                    const float v = osc.process(wave, f, 48000.0);
                    expect(std::isfinite(v));
                    expect(v >= -1.1f && v <= 1.1f);
                }
            }
        }
        // 钳制边界。
        expect(dsp::oscPitchToFreq(-200.0f, 48000.0) == 8.0f);
        expect(dsp::oscPitchToFreq(400.0f, 48000.0) <= 20000.0f);
    }
};

static OscillatorTests oscillatorTests;

} // namespace
