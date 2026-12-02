#pragma once

#include "PluginProcessor.h"
#include "UI/Components.h"
#include <array>
#include <memory>

class BlindAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit BlindAudioProcessorEditor (BlindAudioProcessor&);
    ~BlindAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refresh();
    juce::String makeSummary() const;

    struct Section
    {
        const blind::SectionSpec* spec = nullptr;
        std::unique_ptr<blind::ui::ArrowButton> up, down;
        std::unique_ptr<blind::ui::SectionLabel> label;
    };

    BlindAudioProcessor& processor;
    juce::SharedResourcePointer<blind::ui::HandResources> handResources; // keeps the font alive

    std::array<Section, 7> sections;
    blind::ui::HandToggle detailsToggle { "details", 3.1f };
    blind::ui::HandToggle gainToggle    { "gain match", 7.7f };
    blind::ui::HandToggle barsToggle    { "bars", 11.3f };

    juce::Path dividerLine;
    juce::Rectangle<int> summaryArea;
    juce::String summaryText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlindAudioProcessorEditor)
};
