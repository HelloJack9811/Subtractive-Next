// 序列化与预设测试（架构 10.1 SerializationTests）：
// 78 参数 JSON 往返一致；缺失填默认、未知忽略、非法钳制/回退；版本迁移入口；
// 预设文件保存 / 读取；上一 / 下一循环。

#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>

#include "params/ParameterIDs.h"
#include "params/ParameterLayout.h"
#include "params/ParameterSpecs.h"
#include "params/PresetManager.h"
#include "params/PresetSerializer.h"

namespace {

class SerializationProcessor : public juce::AudioProcessor
{
public:
    SerializationProcessor()
        : apvts(*this, nullptr, "Parameters", subnext::params::createParameterLayout())
    {
    }

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        buffer.clear();
    }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "SerializationDummy"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::AudioProcessorValueTreeState apvts;
};

class SerializationTests : public juce::UnitTest
{
public:
    SerializationTests() : juce::UnitTest("SerializationTests") {}

    void runTest() override
    {
        testRoundTrip();
        testMissingUnknownIllegal();
        testVersionEntry();
        testPresetManager();
    }

private:
    // 把每个参数设为偏离默认的有效值，便于区分往返前后。
    static void setAllNonDefaults(SerializationProcessor& proc)
    {
        for (const auto& spec : subnext::params::parameterSpecs()) {
            auto* param = proc.apvts.getParameter(spec.id);
            if (param == nullptr)
                continue;
            switch (spec.kind) {
            case subnext::params::ParamKind::Float: {
                auto* p = dynamic_cast<juce::AudioParameterFloat*>(param);
                const double span = spec.maxValue - spec.minValue;
                float v = static_cast<float>(spec.defaultValue + span * 0.37);
                v = juce::jlimit(static_cast<float>(spec.minValue),
                                 static_cast<float>(spec.maxValue), v);
                p->setValueNotifyingHost(p->convertTo0to1(v));
                break;
            }
            case subnext::params::ParamKind::Int: {
                auto* p = dynamic_cast<juce::AudioParameterInt*>(param);
                const int span = static_cast<int>(spec.maxValue - spec.minValue);
                const int v = juce::jlimit(static_cast<int>(spec.minValue),
                                           static_cast<int>(spec.maxValue),
                                           static_cast<int>(spec.defaultValue) + span / 3);
                p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(v)));
                break;
            }
            case subnext::params::ParamKind::Choice: {
                auto* p = dynamic_cast<juce::AudioParameterChoice*>(param);
                const int idx = (spec.defaultOptionIndex + 1) % p->choices.size();
                p->setValueNotifyingHost(
                    p->choices.size() > 1
                        ? static_cast<float>(idx) / (p->choices.size() - 1)
                        : 0.0f);
                break;
            }
            case subnext::params::ParamKind::Bool: {
                auto* p = dynamic_cast<juce::AudioParameterBool*>(param);
                p->setValueNotifyingHost((spec.defaultValue > 0.5) ? 0.0f : 1.0f); // 翻转
                break;
            }
            }
        }
    }

    static bool sameState(SerializationProcessor& a, SerializationProcessor& b)
    {
        for (const auto& spec : subnext::params::parameterSpecs()) {
            auto* pa = a.apvts.getParameter(spec.id);
            auto* pb = b.apvts.getParameter(spec.id);
            if (pa == nullptr || pb == nullptr)
                return false;
            if (std::fabs(pa->getValue() - pb->getValue()) > 1.0e-6f)
                return false;
        }
        return true;
    }

    void testRoundTrip()
    {
        beginTest("serialization: 78-param JSON round trip identical");

        SerializationProcessor a;
        setAllNonDefaults(a);

        const auto json = subnext::params::PresetSerializer::serialize(
            a.apvts, "RoundTrip", "subnext.preset");
        expect(json.isObject());
        expect(json.getProperty("format", {}).toString() == "subnext.preset");
        expect(static_cast<int>(json.getProperty("version", 0))
               == subnext::params::PresetSerializer::kCurrentVersion);

        SerializationProcessor b;
        juce::String name;
        expect(subnext::params::PresetSerializer::deserialize(json, b.apvts, name));
        expect(name == "RoundTrip");
        expect(sameState(a, b));
    }

    void testMissingUnknownIllegal()
    {
        beginTest("serialization: missing -> defaults, unknown ignored, illegal clamped");

        SerializationProcessor proc;

        // 非法与未知字段。
        juce::var paramsVar(new juce::DynamicObject());
        auto* params = paramsVar.getDynamicObject();
        params->setProperty(subnext::params::kHpfCutoff, juce::var(99999.0)); // 超上限
        params->setProperty(subnext::params::kLfo1Depth, juce::var(5.0));     // 超范围（钳 -1）
        params->setProperty(subnext::params::kOsc1Wave, juce::var("Nope"));   // 非法键 → 默认
        params->setProperty("unknown.field", juce::var(123));                 // 未知忽略
        juce::var rootVar(new juce::DynamicObject());
        auto* root = rootVar.getDynamicObject();
        root->setProperty("format", juce::var("subnext.preset"));
        root->setProperty("version", juce::var(1));
        root->setProperty("name", juce::var("Edge"));
        root->setProperty("parameters", paramsVar);
        const juce::var json = rootVar;

        juce::String name;
        expect(subnext::params::PresetSerializer::deserialize(json, proc.apvts, name));
        expect(name == "Edge");

        auto* hpf = dynamic_cast<juce::AudioParameterFloat*>(
            proc.apvts.getParameter(subnext::params::kHpfCutoff));
        expect(std::fabs(hpf->get() - 20000.0f) < 0.01f); // 钳制到上限

        auto* depth = dynamic_cast<juce::AudioParameterFloat*>(
            proc.apvts.getParameter(subnext::params::kLfo1Depth));
        expect(std::fabs(depth->get() - 1.0f) < 1.0e-4f); // jlimit 钳到上界 +1

        auto* wave = dynamic_cast<juce::AudioParameterChoice*>(
            proc.apvts.getParameter(subnext::params::kOsc1Wave));
        expect(wave->getIndex() == 4); // 回退默认 Saw

        // 缺失字段：全部其余参数保持默认。
        int specIdx = 0;
        for (const auto& spec : subnext::params::parameterSpecs()) {
            ++specIdx;
            if (spec.id == subnext::params::kHpfCutoff
                || spec.id == subnext::params::kLfo1Depth
                || spec.id == subnext::params::kOsc1Wave)
                continue;
            auto* param = proc.apvts.getParameter(spec.id);
            if (param == nullptr)
                continue;
            // Choice 的默认在 defaultOptionIndex（defaultValue 字段对选项行不使用）。
            const double choiceDefault = static_cast<double>(spec.defaultOptionIndex);
            const double expectedDefault = param->convertTo0to1(
                static_cast<float>(spec.kind == subnext::params::ParamKind::Choice
                                       ? choiceDefault
                                       : spec.defaultValue));
            if (!(std::fabs(param->getValue() - expectedDefault) < 1.0e-4f))
                logMessage(juce::String::formatted(
                    "not at default: idx=%d id=%s value=%g expected=%g",
                    specIdx, juce::String(spec.id).toRawUTF8(),
                    param->getValue(), expectedDefault));
            expect(std::fabs(param->getValue() - expectedDefault) < 1.0e-4f);
        }
    }

    void testVersionEntry()
    {
        beginTest("serialization: version migration entry and format guard");

        SerializationProcessor proc;
        juce::var rootVar(new juce::DynamicObject());
        auto* root = rootVar.getDynamicObject();
        root->setProperty("format", juce::var("subnext.preset"));
        root->setProperty("version", juce::var(0)); // 旧版本 → 迁移入口
        root->setProperty("name", juce::var("Migrated"));
        root->setProperty("parameters", juce::var(new juce::DynamicObject()));
        juce::var json = rootVar;

        subnext::params::PresetSerializer::migrate(json, 0);
        juce::String name;
        expect(subnext::params::PresetSerializer::deserialize(json, proc.apvts, name));
        expect(name == "Migrated");

        // 未来版本拒绝；错误 format 拒绝。
        juce::var futureVar(new juce::DynamicObject());
        auto* future = futureVar.getDynamicObject();
        future->setProperty("format", juce::var("subnext.preset"));
        future->setProperty("version", juce::var(99));
        juce::String n;
        expect(!subnext::params::PresetSerializer::deserialize(futureVar, proc.apvts, n));

        juce::var badFormatVar(new juce::DynamicObject());
        auto* badFormat = badFormatVar.getDynamicObject();
        badFormat->setProperty("format", juce::var("other.format"));
        expect(!subnext::params::PresetSerializer::deserialize(badFormatVar, proc.apvts, n));

        expect(!subnext::params::PresetSerializer::deserialize(juce::var(42), proc.apvts, n));
    }

    void testPresetManager()
    {
        beginTest("preset manager: save/load/prev/next in temp directory");

        SerializationProcessor proc;
        const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("subnext_preset_test");
        dir.deleteRecursively();
        subnext::params::PresetManager mgr(proc.apvts, {}, dir);

        expect(mgr.saveAs("B"));
        expect(mgr.currentName() == "B");
        expect(mgr.saveAs("A"));
        expect(mgr.saveAs("C"));

        const auto names = mgr.presetNames();
        expect(names.size() == 3);
        expect(names[0] == "A" && names[1] == "B" && names[2] == "C");

        // 上一 / 下一循环。
        mgr.loadByName("B");
        mgr.next();
        expect(mgr.currentName() == "C");
        mgr.next();
        expect(mgr.currentName() == "A"); // 循环
        mgr.previous();
        expect(mgr.currentName() == "C");
        mgr.previous();
        expect(mgr.currentName() == "B");

        // 加载文件：状态差异可区分（A 与 B 的参数不同——先改参数再保存验证往返）。
        auto* cutoff = dynamic_cast<juce::AudioParameterFloat*>(
            proc.apvts.getParameter(subnext::params::kLpfCutoff));
        cutoff->setValueNotifyingHost(cutoff->convertTo0to1(400.0f));
        expect(mgr.saveAs("Dark"));
        mgr.loadByName("A");
        expect(std::fabs(cutoff->get() - 12000.0f) < 0.01f); // A 是 Dark 之前保存的 12k
        mgr.loadByName("Dark");
        expect(std::fabs(cutoff->get() - 400.0f) < 0.01f);

        dir.deleteRecursively();
    }
};

static SerializationTests serializationTests;

} // namespace
