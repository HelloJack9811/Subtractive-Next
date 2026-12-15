// LFO 测试（架构 10.1）：三种波形值、自由 Hz 与 6 档同步频率、Key Sync 相位行为。

#include <juce_core/juce_core.h>

#include <cmath>

#include "dsp/Lfo.h"
#include "dsp/DspTypes.h"

namespace {

using subnext::dsp::Lfo;
using subnext::dsp::LfoShape;
using subnext::dsp::SyncDivision;
using subnext::dsp::lfoSyncedFreq;

class LfoTests : public juce::UnitTest
{
public:
    LfoTests() : juce::UnitTest("LfoTests") {}

    void runTest() override
    {
        testShapes();
        testFreeRate();
        testSyncedDivisions();
        testPhaseContinuity();
    }

private:
    void testShapes()
    {
        beginTest("shape values at known phases");

        const double fs = 48000.0;
        Lfo lfo;
        lfo.setPhase(0.0f);
        expect(std::fabs(lfo.process(LfoShape::Sine, 0.0f, fs)) < 1.0e-4f); // 频率 0：相位不动。

        lfo.setPhase(0.25f);
        expect(std::fabs(lfo.process(LfoShape::Sine, 0.0f, fs) - 1.0f) < 1.0e-4f);

        lfo.setPhase(0.125f);
        expect(std::fabs(lfo.process(LfoShape::Triangle, 0.0f, fs) - 0.5f) < 1.0e-4f);
        lfo.setPhase(0.75f);
        expect(std::fabs(lfo.process(LfoShape::Triangle, 0.0f, fs) + 1.0f) < 1.0e-4f);

        lfo.setPhase(0.25f);
        expect(lfo.process(LfoShape::Square, 0.0f, fs) == 1.0f);
        lfo.setPhase(0.75f);
        expect(lfo.process(LfoShape::Square, 0.0f, fs) == -1.0f);

        // 双极范围。
        Lfo sweep;
        float minV = 1e9f, maxV = -1e9f;
        for (int i = 0; i < 4800; ++i) {
            const float v = sweep.process(LfoShape::Sine, 100.0f, fs);
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
        }
        expect(minV < -0.9f && maxV > 0.9f);
    }

    void testFreeRate()
    {
        beginTest("free rate: 2 Hz sine completes 2 cycles per second");

        const double fs = 48000.0;
        Lfo lfo;
        int crossings = 0;
        float prev = lfo.process(LfoShape::Sine, 2.0f, fs);
        for (int i = 1; i < static_cast<int>(fs); ++i) {
            const float v = lfo.process(LfoShape::Sine, 2.0f, fs);
            if (prev < 0.0f && v >= 0.0f)
                ++crossings;
            prev = v;
        }
        expect(std::abs(crossings - 2) <= 1);
    }

    void testSyncedDivisions()
    {
        beginTest("tempo sync: 6 straight divisions at 120 BPM");

        // 120 BPM → 每拍 0.5 s；whole(4 拍)=0.5 Hz … 32nd(0.125 拍)=16 Hz。
        expect(std::fabs(lfoSyncedFreq(SyncDivision::Whole, 120.0f) - 0.5f) < 1.0e-5f);
        expect(std::fabs(lfoSyncedFreq(SyncDivision::Half, 120.0f) - 1.0f) < 1.0e-5f);
        expect(std::fabs(lfoSyncedFreq(SyncDivision::Quarter, 120.0f) - 2.0f) < 1.0e-5f);
        expect(std::fabs(lfoSyncedFreq(SyncDivision::Eighth, 120.0f) - 4.0f) < 1.0e-5f);
        expect(std::fabs(lfoSyncedFreq(SyncDivision::Sixteenth, 120.0f) - 8.0f) < 1.0e-5f);
        expect(std::fabs(lfoSyncedFreq(SyncDivision::ThirtySecond, 120.0f) - 16.0f) < 1.0e-5f);

        // 频率换算进入相位：Quarter @ 120 BPM 跑 0.5 s = 1 个周期。
        const double fs = 48000.0;
        Lfo lfo;
        for (int i = 0; i < 24000; ++i)
            lfo.process(LfoShape::Sine, lfoSyncedFreq(SyncDivision::Quarter, 120.0f), fs);
        logMessage(juce::String::formatted("lfo sync phase after 0.5s = %g", lfo.phase()));
        // 浮点累积可能停在 1.0 的下方：0 或 1 都算回绕完成。
        const float ph = lfo.phase();
        expect(std::fabs(ph) < 0.01f || std::fabs(ph - 1.0f) < 0.01f);
    }

    void testPhaseContinuity()
    {
        beginTest("phase continuity under reset / setPhase");

        Lfo lfo;
        lfo.reset();
        expect(lfo.phase() == 0.0f);
        lfo.setPhase(0.9f);
        expect(std::fabs(lfo.phase() - 0.9f) < 1.0e-6f);
        // 相位回绕：0.3 Hz 跑 0.5 秒（24000 采样）= +0.15 → 1.05 → 0.05。
        for (int i = 0; i < 24000; ++i)
            lfo.process(LfoShape::Sine, 0.3f, 48000.0);
        expect(std::fabs(lfo.phase() - 0.05f) < 1.0e-3f);
    }
};

static LfoTests lfoTests;

} // namespace
