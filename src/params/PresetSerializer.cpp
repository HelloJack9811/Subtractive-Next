#include "params/PresetSerializer.h"

#include <algorithm>
#include <cmath>

#include "params/ParameterIDs.h"
#include "params/ParameterSpecs.h"

namespace subnext::params {

juce::var PresetSerializer::serialize(juce::AudioProcessorValueTreeState& apvts,
                                      const juce::String& name, const juce::String& format)
{
    juce::var parametersVar(new juce::DynamicObject());
    auto* parameters = parametersVar.getDynamicObject();

    for (const auto& spec : parameterSpecs()) {
        auto* param = apvts.getParameter(spec.id);
        if (param == nullptr)
            continue;
        switch (spec.kind) {
        case ParamKind::Float:
            if (auto* p = dynamic_cast<juce::AudioParameterFloat*>(param))
                parameters->setProperty(spec.id, juce::var(p->get()));
            break;
        case ParamKind::Int:
            if (auto* p = dynamic_cast<juce::AudioParameterInt*>(param))
                parameters->setProperty(spec.id, juce::var(p->get()));
            break;
        case ParamKind::Choice:
            if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(param)) {
                const int idx = juce::jlimit(0, p->choices.size() - 1, p->getIndex());
                parameters->setProperty(spec.id, juce::var(p->choices[idx]));
            }
            break;
        case ParamKind::Bool:
            if (auto* p = dynamic_cast<juce::AudioParameterBool*>(param))
                parameters->setProperty(spec.id, juce::var(p->get()));
            break;
        }
    }

    juce::var rootVar(new juce::DynamicObject());
    auto* root = rootVar.getDynamicObject();
    root->setProperty("format", juce::var(format));
    root->setProperty("version", juce::var(kCurrentVersion));
    root->setProperty("name", juce::var(name));
    root->setProperty("parameters", parametersVar);
    return rootVar;
}

void PresetSerializer::migrate(juce::var& /*json*/, int /*fromVersion*/)
{
    // 当前版本 1：无迁移。后续版本在此按 fromVersion 逐级升级。
}

bool PresetSerializer::deserialize(const juce::var& json, juce::AudioProcessorValueTreeState& apvts,
                                   juce::String& outName)
{
    if (!json.isObject())
        return false;

    const auto format = json.getProperty("format", juce::var()).toString();
    if (format != "subnext.preset" && format != "subnext.state")
        return false;

    const int version = static_cast<int>(json.getProperty("version", juce::var(0)));
    if (version > kCurrentVersion)
        return false;
    if (version < kCurrentVersion)
        migrate(const_cast<juce::var&>(json), version);

    const auto params = json.getProperty("parameters", juce::var());
    outName = json.getProperty("name", juce::var("Init")).toString();
    if (!outName.isNotEmpty())
        outName = "Init";

    for (const auto& spec : parameterSpecs()) {
        auto* param = apvts.getParameter(spec.id);
        if (param == nullptr)
            continue;
        const bool has = params.hasProperty(spec.id);

        switch (spec.kind) {
        case ParamKind::Float: {
            auto* p = dynamic_cast<juce::AudioParameterFloat*>(param);
            if (p == nullptr)
                break;
            float v = spec.defaultValue;
            if (has) {
                const double raw = static_cast<double>(params.getProperty(spec.id, juce::var()));
                if (std::isfinite(raw))
                    v = juce::jlimit(static_cast<float>(spec.minValue),
                                     static_cast<float>(spec.maxValue), static_cast<float>(raw));
            }
            p->setValueNotifyingHost(p->convertTo0to1(v));
            break;
        }
        case ParamKind::Int: {
            auto* p = dynamic_cast<juce::AudioParameterInt*>(param);
            if (p == nullptr)
                break;
            int v = static_cast<int>(spec.defaultValue);
            if (has)
                v = juce::jlimit(static_cast<int>(spec.minValue),
                                 static_cast<int>(spec.maxValue),
                                 static_cast<int>(std::lround(
                                     static_cast<double>(params.getProperty(spec.id, juce::var())))));
            p->setValueNotifyingHost(p->convertTo0to1(v));
            break;
        }
        case ParamKind::Choice: {
            auto* p = dynamic_cast<juce::AudioParameterChoice*>(param);
            if (p == nullptr)
                break;
            int idx = spec.defaultOptionIndex;
            if (has) {
                const juce::String key = params.getProperty(spec.id, juce::var()).toString();
                const int found = p->choices.indexOf(key);
                idx = found >= 0 ? found : spec.defaultOptionIndex;
            }
            idx = juce::jlimit(0, p->choices.size() - 1, idx);
            const float normalized = p->choices.size() > 1
                                         ? static_cast<float>(idx) / static_cast<float>(p->choices.size() - 1)
                                         : 0.0f;
            p->setValueNotifyingHost(normalized);
            break;
        }
        case ParamKind::Bool: {
            auto* p = dynamic_cast<juce::AudioParameterBool*>(param);
            if (p == nullptr)
                break;
            const bool b = has ? static_cast<int>(params.getProperty(spec.id, juce::var())) != 0
                               : spec.defaultValue > 0.5;
            p->setValueNotifyingHost(b ? 1.0f : 0.0f);
            break;
        }
        }
    }
    return true;
}

} // namespace subnext::params
