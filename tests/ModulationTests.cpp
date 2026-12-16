// 调制系统测试（架构 10.1 ModulationTests）：7 源 ×（Destination, Depth）、11 目标满量程、
// 多源同目标相加、None / 0 跳过、Keytrack 源公式、全局源一致。

#include <juce_core/juce_core.h>

#include <cmath>

#include "engine/ModDestinations.h"
#include "engine/Voice.h"

namespace {

using namespace subnext::engine;

class ModulationTests : public juce::UnitTest
{
public:
    ModulationTests() : juce::UnitTest("ModulationTests") {}

    void runTest() override
    {
        testFullScale();
        testPrepareAndSkip();
        testSingleRoute();
        testMultiSourceSameTarget();
        testKeytrackSource();
    }

private:
    static void setRoute(EngineParams& p, ModSource src, ModDestination dest, float depthNorm)
    {
        p.routing[static_cast<int>(src)].destination = dest;
        p.routing[static_cast<int>(src)].depthNorm = depthNorm;
    }

    void testFullScale()
    {
        beginTest("target full scale: pitch 48 st / cutoff 8 oct / percent 100");

        expect(modTargetFullScale(ModDestination::GlobalPitch) == 48.0f);
        expect(modTargetFullScale(ModDestination::Osc1Pitch) == 48.0f);
        expect(modTargetFullScale(ModDestination::Osc2Pitch) == 48.0f);
        expect(modTargetFullScale(ModDestination::HpfCutoff) == 8.0f);
        expect(modTargetFullScale(ModDestination::LpfCutoff) == 8.0f);
        expect(modTargetFullScale(ModDestination::Osc1Level) == 100.0f);
        expect(modTargetFullScale(ModDestination::Osc2Level) == 100.0f);
        expect(modTargetFullScale(ModDestination::NoiseLevel) == 100.0f);
        expect(modTargetFullScale(ModDestination::HpfResonance) == 100.0f);
        expect(modTargetFullScale(ModDestination::LpfResonance) == 100.0f);
        expect(modTargetFullScale(ModDestination::AmpLevel) == 100.0f);
        expect(modTargetFullScale(ModDestination::None) == 0.0f);
    }

    void testPrepareAndSkip()
    {
        beginTest("prepare: dest index and depth scaling; None / zero skipped");

        EngineParams p;
        setRoute(p, ModSource::Lfo1, ModDestination::GlobalPitch, 0.5f / 48.0f);
        setRoute(p, ModSource::Lfo2, ModDestination::None, 0.7f);      // None：无效
        setRoute(p, ModSource::Eg2, ModDestination::LpfCutoff, 0.0f);  // Depth 0：跳过

        ModPrecompute pre;
        pre.prepare(p);
        expect(pre.destIndex[static_cast<int>(ModSource::Lfo1)] == 0);
        expect(std::fabs(pre.depthScaled[static_cast<int>(ModSource::Lfo1)] - 0.5f) < 1.0e-6f);
        expect(pre.destIndex[static_cast<int>(ModSource::Lfo2)] == -1);
        expect(pre.depthScaled[static_cast<int>(ModSource::Lfo2)] == 0.0f);
        expect(pre.destIndex[static_cast<int>(ModSource::Eg2)] == 8);
        expect(pre.depthScaled[static_cast<int>(ModSource::Eg2)] == 0.0f);

        // Init：全部 None。
        ModPrecompute initPre;
        initPre.prepare(EngineParams::makeInit());
        const float sources[kNumModSources] = { 1, 1, 1, 1, 1, 1, 1 };
        ModSums sums;
        initPre.evaluate(sources, sums);
        expect(sums.globalPitchSt == 0.0f && sums.lpfCutoffOct == 0.0f && sums.ampLevelPct == 0.0f);
    }

    void testSingleRoute()
    {
        beginTest("single route: depth scaled to natural units");

        EngineParams p;
        setRoute(p, ModSource::Lfo1, ModDestination::GlobalPitch, 0.5f / 48.0f);
        ModPrecompute pre;
        pre.prepare(p);
        const float sources[kNumModSources] = { 1, 0, 0, 0, 0, 0, 0 }; // LFO1 = +1
        ModSums sums;
        pre.evaluate(sources, sums);
        expect(std::fabs(sums.globalPitchSt - 0.5f) < 1.0e-6f); // LFO 满摆时 ±0.5 半音（7.4 示例）。

        // ModWheel → LpfCutoff +3 oct（7.4 示例）。
        EngineParams mw;
        setRoute(mw, ModSource::ModWheel, ModDestination::LpfCutoff, 3.0f / 8.0f);
        ModPrecompute preMw;
        preMw.prepare(mw);
        const float mwSources[kNumModSources] = { 0, 0, 0, 0, 0, 1, 0, 0 }; // ModWheel（index 5）
        ModSums sumsMw;
        preMw.evaluate(mwSources, sumsMw);
        expect(std::fabs(sumsMw.lpfCutoffOct - 3.0f) < 1.0e-6f);

        // 负深度反相。
        EngineParams neg;
        setRoute(neg, ModSource::Velocity, ModDestination::AmpLevel, -0.25f);
        ModPrecompute preNeg;
        preNeg.prepare(neg);
        const float vSources[kNumModSources] = { 0, 0, 0, 0, 1, 0, 0, 0 }; // Velocity（index 4）
        ModSums sumsNeg;
        preNeg.evaluate(vSources, sumsNeg);
        expect(std::fabs(sumsNeg.ampLevelPct + 25.0f) < 1.0e-5f);
    }

    void testMultiSourceSameTarget()
    {
        beginTest("multi-source same target: additive sum");

        EngineParams p;
        setRoute(p, ModSource::Lfo1, ModDestination::LpfCutoff, 2.0f / 8.0f);
        setRoute(p, ModSource::Lfo2, ModDestination::LpfCutoff, 1.0f / 8.0f);
        ModPrecompute pre;
        pre.prepare(p);
        const float sources[kNumModSources] = { 1, 1, 0, 0, 0, 0, 0 };
        ModSums sums;
        pre.evaluate(sources, sums);
        expect(std::fabs(sums.lpfCutoffOct - 3.0f) < 1.0e-6f); // 2 + 1 = 3 oct，最终钳制在施加处。
    }

    void testKeytrackSource()
    {
        beginTest("keytrack source: clamp((note-60)/48, -1, +1)");

        expect(Voice::keytrackSource(60) == 0.0f);   // 中央 C
        expect(std::fabs(Voice::keytrackSource(108) - 1.0f) < 1.0e-6f);  // +4 oct → +1
        expect(std::fabs(Voice::keytrackSource(12) + 1.0f) < 1.0e-6f);   // -4 oct → -1
        expect(std::fabs(Voice::keytrackSource(72) - 0.25f) < 1.0e-6f);
        expect(std::fabs(Voice::keytrackSource(36) + 0.5f) < 1.0e-6f);
        expect(Voice::keytrackSource(127) == 1.0f);  // 钳制
        expect(Voice::keytrackSource(0) == -1.0f);
    }
};

static ModulationTests modulationTests;

} // namespace
