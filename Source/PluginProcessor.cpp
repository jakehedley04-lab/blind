#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace blind;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BlindAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto stepAttributes = juce::AudioParameterIntAttributes()
        .withStringFromValueFunction ([] (int v, int) { return formatStep (v); })
        .withValueFromStringFunction ([] (const juce::String& s) { return s.trim().getIntValue(); });

    // Parameters are added in signal-flow order (that's how the DAW lists them).
    const char* signalOrder[] = { "weight", "warmth", "presence", "brightness", "compressed", "grit", "wider" };

    for (auto* id : signalOrder)
    {
        for (const auto& s : uiSections())
        {
            if (juce::String (s.paramId) == id)
            {
                layout.add (std::make_unique<juce::AudioParameterInt> (
                    juce::ParameterID { s.paramId, 1 }, s.hostName, s.minStep, s.maxStep, 0, stepAttributes));
            }
        }
    }

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kGainMatchId, 1 }, "Gain Match", true));

    return layout;
}

BlindAudioProcessor::BlindAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BlindState", createLayout())
{
    weightParam     = apvts.getRawParameterValue ("weight");
    warmthParam     = apvts.getRawParameterValue ("warmth");
    presenceParam   = apvts.getRawParameterValue ("presence");
    brightnessParam = apvts.getRawParameterValue ("brightness");
    compressedParam = apvts.getRawParameterValue ("compressed");
    gritParam       = apvts.getRawParameterValue ("grit");
    widerParam      = apvts.getRawParameterValue ("wider");
    gainMatchParam  = apvts.getRawParameterValue (kGainMatchId);
}

//==============================================================================
bool BlindAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void BlindAudioProcessor::prepareToPlay (double sampleRate, int)
{
    eq.prepare (sampleRate);
    dynamics.prepare (sampleRate);
    saturator.prepare (sampleRate, maxChunk);
    widener.prepare (sampleRate);
    gainMatch.prepare (sampleRate);

    setLatencySamples (0); // every stage is zero-latency
}

void BlindAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    const int numCh = juce::jmin (numIn, numOut, buffer.getNumChannels(), 2);
    if (numCh <= 0 || numSamples <= 0)
        return;

    eq.setTargetSteps (dsp::ToneEQ::weight,     weightParam->load());
    eq.setTargetSteps (dsp::ToneEQ::warmth,     warmthParam->load());
    eq.setTargetSteps (dsp::ToneEQ::presence,   presenceParam->load());
    eq.setTargetSteps (dsp::ToneEQ::brightness, brightnessParam->load());
    dynamics.setTargetSteps  (compressedParam->load());
    saturator.setTargetSteps (gritParam->load());
    widener.setTargetSteps   (widerParam->load());
    const bool matchOn = gainMatchParam->load() > 0.5f;

    for (int pos = 0; pos < numSamples; pos += maxChunk)
    {
        const int len = juce::jmin (maxChunk, numSamples - pos);

        float* chans[2] = { buffer.getWritePointer (0, pos),
                            numCh > 1 ? buffer.getWritePointer (1, pos) : nullptr };

        // Signal order: Weight -> Warmth -> Presence -> Brightness -> Compressed
        //               -> Grit -> Wider -> Auto gain match -> Output
        gainMatch.measureInput (chans, numCh, len);

        eq.process (chans, numCh, len);
        dynamics.process (chans, numCh, len);
        saturator.process (juce::dsp::AudioBlock<float> (chans, (size_t) numCh, (size_t) len));

        if (numCh == 2)
            widener.process (chans[0], chans[1], len); // no effect on mono

        gainMatch.processOutput (chans, numCh, len, matchOn);
    }
}

//==============================================================================
int BlindAudioProcessor::getStep (const juce::String& paramId) const
{
    if (auto* v = apvts.getRawParameterValue (paramId))
        return juce::roundToInt (v->load());
    return 0;
}

void BlindAudioProcessor::setStep (const juce::String& paramId, int newStep)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (paramId)))
    {
        const auto& range = p->getNormalisableRange();
        const float clamped = juce::jlimit (range.start, range.end, (float) newStep);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (clamped));
        p->endChangeGesture();
    }
}

bool BlindAudioProcessor::isGainMatchOn() const
{
    return gainMatchParam->load() > 0.5f;
}

void BlindAudioProcessor::setGainMatchOn (bool shouldBeOn)
{
    if (auto* p = apvts.getParameter (kGainMatchId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (shouldBeOn ? 1.0f : 0.0f);
        p->endChangeGesture();
    }
}

void BlindAudioProcessor::setDetailsVisible (bool v)
{
    if (detailsVisible.exchange (v) != v)
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void BlindAudioProcessor::setBarsVisible (bool v)
{
    if (barsVisible.exchange (v) != v)
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

//==============================================================================
void BlindAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("details", detailsVisible.load(), nullptr);
    state.setProperty ("bars", barsVisible.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BlindAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            detailsVisible.store ((bool) tree.getProperty ("details", false));
            barsVisible.store ((bool) tree.getProperty ("bars", true));
            apvts.replaceState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* BlindAudioProcessor::createEditor()
{
    return new BlindAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BlindAudioProcessor();
}
