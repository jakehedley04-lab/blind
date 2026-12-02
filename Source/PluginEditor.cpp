#include "PluginEditor.h"

using namespace blind;
using namespace blind::ui;

namespace
{
    constexpr int windowWidth  = 900;
    constexpr int windowHeight = 380;
    constexpr int topBarHeight = 58;
    constexpr int summaryHeight = 28;

    juce::String levelText (float lufs)
    {
        return lufs < -70.0f ? juce::String ("--") : juce::String (lufs, 1);
    }
}

//==============================================================================
BlindAudioProcessorEditor::BlindAudioProcessorEditor (BlindAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    const auto& specs = uiSections();

    for (size_t i = 0; i < specs.size(); ++i)
    {
        auto& s = sections[i];
        s.spec  = &specs[i];
        const float seed = 1.7f + (float) i * 2.9f;

        s.up    = std::make_unique<ArrowButton> (true,  seed);
        s.down  = std::make_unique<ArrowButton> (false, seed + 1.3f);
        s.label = std::make_unique<SectionLabel> (specs[i], seed + 0.6f);

        const juce::String id = s.spec->paramId;
        s.up->onClick    = [this, id] { processor.setStep (id, processor.getStep (id) + 1); refresh(); };
        s.down->onClick  = [this, id] { processor.setStep (id, processor.getStep (id) - 1); refresh(); };
        s.label->onReset = [this, id] { processor.setStep (id, 0); refresh(); };

        s.up->setTitle (juce::String (s.spec->hostName) + " up");
        s.down->setTitle (juce::String (s.spec->hostName) + " down");
        s.label->setTitle (s.spec->hostName);

        addAndMakeVisible (*s.up);
        addAndMakeVisible (*s.label);
        addAndMakeVisible (*s.down);
    }

    detailsToggle.onChange = [this] (bool on) { processor.setDetailsVisible (on); refresh(); };
    gainToggle.onChange    = [this] (bool on) { processor.setGainMatchOn (on);    refresh(); };
    barsToggle.onChange    = [this] (bool on) { processor.setBarsVisible (on);    refresh(); };

    addAndMakeVisible (detailsToggle);
    addAndMakeVisible (gainToggle);
    addAndMakeVisible (barsToggle);

    setResizable (false, false);
    setSize (windowWidth, windowHeight);

    refresh();
    startTimerHz (30);
}

BlindAudioProcessorEditor::~BlindAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void BlindAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::paper);

    g.setColour (colours::ink);
    g.setFont (handFont (34.0f));
    g.drawText (kPluginDisplayName, juce::Rectangle<int> (22, 6, 300, topBarHeight - 10),
                juce::Justification::centredLeft, false);

    strokeInk (g, dividerLine, 3.0f, 0.55f);

    if (processor.isDetailsVisible() && summaryText.isNotEmpty())
    {
        g.setColour (colours::ink);
        g.setFont (handFont (19.0f));
        g.drawText (summaryText, summaryArea, juce::Justification::centred, true);
    }
}

void BlindAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    auto top = area.removeFromTop (topBarHeight).reduced (18, 10);
    barsToggle.setBounds    (top.removeFromRight (100));
    top.removeFromRight (14);
    gainToggle.setBounds    (top.removeFromRight (140));
    top.removeFromRight (14);
    detailsToggle.setBounds (top.removeFromRight (118));

    dividerLine = wobbleLine ({ 18.0f, (float) topBarHeight }, { (float) getWidth() - 18.0f, (float) topBarHeight }, 5.5f, 1.2f);

    summaryArea = area.removeFromBottom (summaryHeight).reduced (18, 0);

    area.reduce (14, 8);
    const int colWidth = area.getWidth() / (int) sections.size();

    for (auto& s : sections)
    {
        auto col = area.removeFromLeft (colWidth).reduced (5, 0);
        s.up->setBounds (col.removeFromTop (80));
        col.removeFromTop (4);
        s.down->setBounds (col.removeFromBottom (80));
        col.removeFromBottom (4);
        s.label->setBounds (col);
    }
}

//==============================================================================
void BlindAudioProcessorEditor::timerCallback()
{
    refresh();
}

void BlindAudioProcessorEditor::refresh()
{
    const bool details = processor.isDetailsVisible();
    const bool bars    = processor.isBarsVisible();

    for (auto& s : sections)
    {
        const int step = processor.getStep (s.spec->paramId);
        s.up->setCanStep (step < s.spec->maxStep);
        s.down->setCanStep (step > s.spec->minStep);
        s.label->setState (step, bars, details);
    }

    detailsToggle.setOn (details);
    gainToggle.setOn (processor.isGainMatchOn());
    barsToggle.setOn (bars);

    const auto newSummary = details ? makeSummary() : juce::String();
    if (newSummary != summaryText)
    {
        summaryText = newSummary;
        repaint (summaryArea);
    }
}

juce::String BlindAudioProcessorEditor::makeSummary() const
{
    const juce::String match = processor.isGainMatchOn()
        ? "gain match " + formatDb (processor.getCorrectionDb(), 1)
        : juce::String ("gain match off");

    return match
         + "     in " + levelText (processor.getInputLufs()) + " LUFS"
         + "     out " + levelText (processor.getOutputLufs()) + " LUFS";
}
