#include "params/ParameterLayout.h"

#include <cmath>

#include "params/ParameterIDs.h"
#include "params/ParameterSpecs.h"

namespace subnext::params {

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& spec : parameterSpecs()) {
        const juce::ParameterID pid(spec.id, 1);

        switch (spec.kind) {
        case ParamKind::Float: {
            auto range = juce::NormalisableRange<float>(
                static_cast<float>(spec.minValue), static_cast<float>(spec.maxValue));
            if (spec.logarithmic)
                range.setSkewForCentre(
                    std::sqrt(static_cast<float>(spec.minValue) * static_cast<float>(spec.maxValue)));
            if (spec.id == kPitchBendRange)
                range.interval = 1.0f; // ui-controls：步进 1 半音
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                pid, juce::String(spec.label), range, static_cast<float>(spec.defaultValue)));
            break;
        }
        case ParamKind::Int:
            layout.add(std::make_unique<juce::AudioParameterInt>(
                pid, juce::String(spec.label), static_cast<int>(spec.minValue),
                static_cast<int>(spec.maxValue), static_cast<int>(spec.defaultValue)));
            break;
        case ParamKind::Choice: {
            juce::StringArray options;
            for (int i = 0; i < spec.numOptions; ++i)
                options.add(spec.options[i]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(
                pid, juce::String(spec.label), options, spec.defaultOptionIndex));
            break;
        }
        case ParamKind::Bool:
            layout.add(std::make_unique<juce::AudioParameterBool>(
                pid, juce::String(spec.label), spec.defaultValue > 0.5));
            break;
        }
    }
    return layout;
}

} // namespace subnext::params
