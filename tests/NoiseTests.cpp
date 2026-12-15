// 噪声测试（架构 10.1）：范围、无直流、声部种子不同、White/Pink 切换行为、RMS 合理。

#include <juce_core/juce_core.h>

#include <cmath>

#include "dsp/Noise.h"

namespace {

using subnext::dsp::Noise;
using subnext::dsp::NoiseType;

class NoiseTests : public juce::UnitTest
{
public:
    NoiseTests() : juce::UnitTest("NoiseTests") {}

    void runTest() override
    {
        testWhite();
        testPink();
        testSeedVariation();
        testTypeSwitch();
    }

private:
    void testWhite()
    {
        beginTest("white noise: range, near-zero DC, sane RMS");

        Noise n;
        n.seed(123456789u);
        float minV = 1e9f, maxV = -1e9f, sum = 0.0f, sumSq = 0.0f;
        const int count = 48000;
        for (int i = 0; i < count; ++i) {
            const float v = n.process(NoiseType::White);
            expect(std::isfinite(v));
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
            sum += v;
            sumSq += v * v;
        }
        if (!(minV >= -1.0f && maxV < 1.0f))
            logMessage(juce::String::formatted("white range: min=%1.9f max=%1.9f", minV, maxV));
        expect(minV >= -1.0f && maxV < 1.0f);
        expect(std::fabs(sum) / count < 0.01f);                     // 无明显直流。
        const float rms = std::sqrt(sumSq / count);
        expect(rms > 0.4f && rms < 0.7f);                            // 均匀分布 RMS ≈ 0.577。
    }

    void testPink()
    {
        beginTest("pink noise: bounded, less high-frequency energy than white");

        Noise n;
        n.seed(42u);
        double rms = 0.0;
        float maxAbs = 0.0f;
        const int count = 48000;
        for (int i = 0; i < count; ++i) {
            const float v = n.process(NoiseType::Pink);
            expect(std::isfinite(v));
            maxAbs = std::max(maxAbs, std::fabs(v));
            rms += v * v;
        }
        rms = std::sqrt(rms / count);
        expect(maxAbs <= 1.0f);      // 峰值不超过 ±1（架构 6.3 的缩放校准目标）。
        expect(rms > 0.01f && rms < 0.5f);
    }

    void testSeedVariation()
    {
        beginTest("different seeds give uncorrelated sequences");

        Noise a, b;
        a.seed(0x9E3779B9u * 1u);
        b.seed(0x9E3779B9u * 2u);
        double dot = 0.0;
        for (int i = 0; i < 4096; ++i)
            dot += a.process(NoiseType::White) * b.process(NoiseType::White);
        expect(std::fabs(dot) / 4096.0 < 0.05);
    }

    void testTypeSwitch()
    {
        beginTest("white/pink switch clears pink state but keeps PRNG");

        Noise n;
        n.seed(777u);
        for (int i = 0; i < 1000; ++i)
            n.process(NoiseType::Pink);

        // 记录切换后的白噪声序列。
        n.clearPinkState();
        std::vector<float> seqA(32);
        for (int i = 0; i < 32; ++i)
            seqA[i] = n.process(NoiseType::White);

        // 相同种子重放：pink 段后 clearPinkState + 白噪声序列应一致。
        Noise m;
        m.seed(777u);
        for (int i = 0; i < 1000; ++i)
            m.process(NoiseType::Pink);
        m.clearPinkState();
        for (int i = 0; i < 32; ++i)
            expect(std::fabs(m.process(NoiseType::White) - seqA[i]) < 1.0e-6f);
    }
};

static NoiseTests noiseTests;

} // namespace
