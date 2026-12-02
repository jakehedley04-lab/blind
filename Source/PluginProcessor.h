#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "DSP/ToneEQ.h"
#include "DSP/Dynamics.h"
#include "DSP/Saturator.h"
#include "DSP/Widener.h"
#include "DSP/GainMatch.h"

class BlindAudioProcessor : public juce::AudioProcessor
{
public:
    BlindAudioProcessor();
    ~BlindAudioProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Used by the editor
    juce::AudioProcessorValueTreeState apvts;

    int getStep (const juce::String& paramId) const;
    void setStep (const juce::String& paramId, int newStep);

    bool isGainMatchOn() const;
    void setGainMatchOn (bool shouldBeOn);

    // UI-only toggles; not automatable, but saved with the project
    bool isDetailsVisible() const { return detailsVisible.load(); }
    bool isBarsVisible() const    { return barsVisible.load(); }
    void setDetailsVisible (bool v);
    void setBarsVisible (bool v);

    float getInputLufs() const     { return gainMatch.inputLufs.load (std::memory_order_relaxed); }
    float getOutputLufs() const    { return gainMatch.outputLufs.load (std::memory_order_relaxed); }
    float getCorrectionDb() const  { return gainMatch.correctionDb.load (std::memory_order_relaxed); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static constexpr int maxChunk = 512; // internal processing chunk size

    std::atomic<float>* weightParam = nullptr;
    std::atomic<float>* warmthParam = nullptr;
    std::atomic<float>* presenceParam = nullptr;
    std::atomic<float>* brightnessParam = nullptr;
    std::atomic<float>* compressedParam = nullptr;
    std::atomic<float>* gritParam = nullptr;
    std::atomic<float>* widerParam = nullptr;
    std::atomic<float>* gainMatchParam = nullptr;

    std::atomic<bool> detailsVisible { false }, barsVisible { true };

    blind::dsp::ToneEQ    eq;
    blind::dsp::Dynamics  dynamics;
    blind::dsp::Saturator saturator;
    blind::dsp::Widener   widener;
    blind::dsp::GainMatch gainMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlindAudioProcessor)
};
