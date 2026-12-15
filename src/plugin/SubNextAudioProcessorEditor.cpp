#include "plugin/SubNextAudioProcessorEditor.h"

namespace subnext::plugin {

SubNextAudioProcessorEditor::SubNextAudioProcessorEditor(SubNextAudioProcessor& processorIn)
    : AudioProcessorEditor(processorIn), processor_(processorIn)
{
    presetLabel_.setText(processor_.presets().currentName(), juce::dontSendNotification);
    presetLabel_.setFont(juce::Font(15.0f, juce::Font::plain));
    presetLabel_.setColour(juce::Label::textColourId, juce::Colours::white);
    presetLabel_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(presetLabel_);

    const auto makeBtn = [this](juce::TextButton& b, const juce::String& text, auto onClick) {
        b.setButtonText(text);
        b.onClick = onClick;
        addAndMakeVisible(b);
    };
    makeBtn(prevBtn_, "<", [this] { processor_.presets().previous(); });
    makeBtn(nextBtn_, ">", [this] { processor_.presets().next(); });
    makeBtn(saveBtn_, "保存", [this] { processor_.presets().saveAs(processor_.presets().currentName()); });
    makeBtn(saveAsBtn_, "另存为", [this] {
        chooser_ = std::make_unique<juce::FileChooser>(
            "另存为预设", processor_.presets().directory().getChildFile(
                             processor_.presets().currentName() + ".subnext"),
            "*.subnext");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [this](const juce::FileChooser& fc) {
                                  if (fc.getResults().isEmpty())
                                      return;
                                  processor_.presets().saveAs(
                                      fc.getResult().getFileNameWithoutExtension());
                              });
    });
    makeBtn(loadBtn_, "加载", [this] {
        chooser_ = std::make_unique<juce::FileChooser>("加载预设",
                                                       processor_.presets().directory(),
                                                       "*.subnext");
        chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this](const juce::FileChooser& fc) {
                                  if (fc.getResults().isEmpty())
                                      return;
                                  processor_.presets().loadFromFile(fc.getResult());
                              });
    });

    generic_ = std::make_unique<juce::GenericAudioProcessorEditor>(processor_);
    viewport_.setViewedComponent(generic_.get(), false);
    addAndMakeVisible(viewport_);

    setSize(880, 640);
    startTimerHz(15);
}

void SubNextAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff101214));
    g.setColour(juce::Colour(0xff2a2d33));
    g.drawHorizontalLine(40, 0.0f, static_cast<float>(getWidth()));
}

void SubNextAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto bar = area.removeFromTop(40).reduced(10, 4);
    presetLabel_.setBounds(bar.removeFromLeft(240));

    for (juce::TextButton* b : { &loadBtn_, &saveAsBtn_, &saveBtn_, &nextBtn_, &prevBtn_ }) {
        b->setBounds(bar.removeFromRight(64).reduced(2, 2));
        bar.removeFromRight(4);
    }

    viewport_.setBounds(area);
    if (generic_ != nullptr)
        generic_->setSize(area.getWidth() - 12, generic_->getHeight() < 100 ? 1200 : generic_->getHeight());
}

void SubNextAudioProcessorEditor::timerCallback()
{
    presetLabel_.setText(processor_.presets().currentName(), juce::dontSendNotification);
}

} // namespace subnext::plugin
