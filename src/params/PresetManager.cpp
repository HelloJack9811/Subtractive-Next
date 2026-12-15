#include "params/PresetManager.h"

#include <algorithm>

#include "params/PresetSerializer.h"

namespace subnext::params {

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvts,
                             std::function<void()> onStateLoaded, juce::File directoryOverride)
    : apvts_(apvts)
    , onStateLoaded_(std::move(onStateLoaded))
    , directory_(std::move(directoryOverride))
{
}

juce::File PresetManager::directory() const
{
    if (directory_ != juce::File())
        return directory_;
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("SubNext")
        .getChildFile("Presets");
}

juce::StringArray PresetManager::presetNames() const
{
    juce::StringArray names;
    const auto dir = directory();
    if (!dir.isDirectory())
        return names;
    for (const auto& f : dir.findChildFiles(juce::File::findFiles, false, "*" + fileExtension()))
        names.add(f.getFileNameWithoutExtension());
    names.sort(true);
    return names;
}

bool PresetManager::saveAs(const juce::String& name)
{
    const auto trimmed = name.trim();
    if (trimmed.isEmpty())
        return false;
    const auto dir = directory();
    dir.createDirectory();
    const auto file = dir.getChildFile(trimmed + fileExtension());

    const auto json = PresetSerializer::serialize(apvts_, trimmed, "subnext.preset");
    if (!file.replaceWithText(juce::JSON::toString(json)))
        return false;
    currentName_ = trimmed;
    return true;
}

bool PresetManager::applyFile(const juce::File& file, const juce::String& name)
{
    if (!file.existsAsFile())
        return false;
    const auto json = juce::JSON::parse(file);
    juce::String loadedName;
    if (!PresetSerializer::deserialize(json, apvts_, loadedName))
        return false;
    currentName_ = name.isNotEmpty() ? name : loadedName;
    if (onStateLoaded_)
        onStateLoaded_();
    return true;
}

bool PresetManager::loadFromFile(const juce::File& file)
{
    return applyFile(file, file.getFileNameWithoutExtension());
}

bool PresetManager::loadByName(const juce::String& name)
{
    return applyFile(directory().getChildFile(name + fileExtension()), name);
}

void PresetManager::next()
{
    const auto names = presetNames();
    if (names.isEmpty())
        return;
    const int idx = names.indexOf(currentName_);
    loadByName(names[(idx < 0 || idx == names.size() - 1) ? 0 : idx + 1]);
}

void PresetManager::previous()
{
    const auto names = presetNames();
    if (names.isEmpty())
        return;
    const int idx = names.indexOf(currentName_);
    loadByName(names[(idx <= 0) ? names.size() - 1 : idx - 1]);
}

} // namespace subnext::params
