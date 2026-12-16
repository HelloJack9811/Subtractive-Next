// M0 骨架测试：参数 ID / 规格表草案的完整性，以及 EngineTypes / DspCommon 的基础行为。

#include <juce_core/juce_core.h>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "dsp/DspCommon.h"
#include "engine/EngineTypes.h"
#include "params/ParameterIDs.h"
#include "params/ParameterSpecs.h"

namespace {

class SkeletonTests : public juce::UnitTest
{
public:
    SkeletonTests() : juce::UnitTest("SkeletonTests") {}

    void runTest() override
    {
        testParameterIds();
        testParameterSpecs();
        testEngineTypeKeys();
        testDspCommon();
    }

private:
    // 注意：beginTest / expect / expectEquals 是 juce::UnitTest 的非静态成员，
    // 因此这些辅助函数不能声明为 static。
    void testParameterIds()
    {
        beginTest("parameter ids: count 84 and unique");

        expect(subnext::params::kNumParameters == 84);
        expect(sizeof(subnext::params::kParameterIds) / sizeof(const char*) == 84);

        std::set<std::string> unique;
        for (const char* id : subnext::params::kParameterIds) {
            expect(id != nullptr);
            expect(juce::String(id).isNotEmpty());
            unique.insert(id);
        }
        expectEquals((int) unique.size(), 84);
    }

    void testParameterSpecs()
    {
        beginTest("parameter specs: draft covers exactly the 84 ids");

        const auto& specs = subnext::params::parameterSpecs();
        expectEquals((int) specs.size(), 84);

        std::set<std::string> specIds;
        for (const auto& spec : specs) {
            specIds.insert(spec.id);

            // 数值健全性：min < max，默认值落在范围内。
            expect(spec.minValue < spec.maxValue);
            expect(spec.defaultValue >= spec.minValue && spec.defaultValue <= spec.maxValue);

            if (spec.kind == subnext::params::ParamKind::Choice) {
                expect(spec.options != nullptr);
                expect(spec.numOptions > 1);
                expect(spec.defaultOptionIndex >= 0 && spec.defaultOptionIndex < spec.numOptions);
                for (int i = 0; i < spec.numOptions; ++i)
                    expect(juce::String(spec.options[i]).isNotEmpty());
            } else {
                expect(spec.options == nullptr && spec.numOptions == 0);
            }

            if (spec.kind == subnext::params::ParamKind::Float)
                expect(spec.minValue <= spec.defaultValue);
        }

        expectEquals((int) specIds.size(), 84);

        // 双向覆盖：ID 表与规格表完全一致。
        for (const char* id : subnext::params::kParameterIds)
            expect(specIds.count(id) == 1);

        // 关键选项组的尺寸（ui-controls.md 第 8、9、10 节）。
        expect(subnext::params::kDestinationOptions[0] == std::string("None"));
        expect(subnext::params::kSyncDivisionOptions[3] == std::string("Eighth"));
        expect(subnext::params::kFx1ModeOptions[0] == std::string("Off"));
        expect(subnext::params::kOscWaveOptions[4] == std::string("Saw"));
    }

    void testEngineTypeKeys()
    {
        beginTest("engine types: stable option keys");

        using subnext::engine::ModDestination;
        using subnext::engine::SyncDivision;

        expect(subnext::engine::kNumModDestinations == 12);
        expect(subnext::engine::kNumSyncDivisions == 6);

        std::set<std::string> destinationKeys;
        for (int i = 0; i < subnext::engine::kNumModDestinations; ++i)
            destinationKeys.insert(
                subnext::engine::modDestinationKey(static_cast<ModDestination>(i)));
        expectEquals((int) destinationKeys.size(), 12);

        std::set<std::string> divisionKeys;
        for (int i = 0; i < subnext::engine::kNumSyncDivisions; ++i)
            divisionKeys.insert(
                subnext::engine::syncDivisionKey(static_cast<SyncDivision>(i)));
        expectEquals((int) divisionKeys.size(), 6);

        // 16 声部（B1）。
        expect(subnext::engine::kNumVoices == 16);
    }

    void testDspCommon()
    {
        beginTest("dsp common: clamp / db conversion / denormal flush");

        using subnext::dsp::clamp;
        using subnext::dsp::dbToGain;
        using subnext::dsp::flushDenormal;
        using subnext::dsp::gainToDb;

        expect(clamp(5, 0, 3) == 3);
        expect(clamp(-2.0, 0.0, 1.0) == 0.0);
        expect(clamp(0.5, 0.0, 1.0) == 0.5);

        expect(std::abs(dbToGain(0.0) - 1.0) < 1.0e-12);
        expect(std::abs(dbToGain(-6.0) - 0.5012) < 1.0e-3);
        expect(std::abs(gainToDb(1.0)) < 1.0e-12);
        expect(std::abs(gainToDb(0.5) - (-6.0206)) < 1.0e-3);

        expect(flushDenormal(1.0e-30f) == 0.0f);
        expect(flushDenormal(1.0f) == 1.0f);
    }
};

static SkeletonTests skeletonTests;

} // namespace
