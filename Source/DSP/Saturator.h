#pragma once

#include "Biquad.h"
#include "../Params.h"
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace blind::dsp
{
/** "Grit": tanh soft saturation at 2x oversampling (polyphase IIR half-band
    filters: no FFT, no added latency).

    Level compensation: the curve is normalised so a signal at the reference
    level (-12 dBFS) comes out at the same level, i.e. grit adds density and
    harmonics rather than loudness.

    At step 0 the whole section (including the oversampler) is bypassed. The
    first step fades the saturated path in over the 50 ms smoothing time. */
class Saturator
{
public:
    void prepare (double fs, int maxBlockSize)
    {
        maxBlock = maxBlockSize;
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) maxChannels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversampler->initProcessing ((size_t) maxBlock);

        dry.setSize (maxChannels, maxBlock);
        drive.assign ((size_t) maxBlock, 1.0f);
        norm.assign  ((size_t) maxBlock, 1.0f);
        mix.assign   ((size_t) maxBlock, 0.0f);

        amount.reset (fs, tuning::smoothingSeconds);
        amount.setCurrentAndTargetValue (0.0f);
        active = false;
    }

    void setTargetSteps (float steps) { amount.setTargetValue (steps); }

    /** block must have <= 2 channels and <= maxBlockSize samples. */
    void process (juce::dsp::AudioBlock<float> block) noexcept
    {
        const int n = (int) block.getNumSamples();
        const int numCh = (int) block.getNumChannels();

        if (! active)
        {
            if (! amount.isSmoothing() && juce::exactlyEqual (amount.getTargetValue(), 0.0f))
                return; // fully bypassed

            oversampler->reset();
            active = true;
        }

        for (int i = 0; i < n; ++i)
        {
            const float c = amount.getNextValue();
            const float s = juce::jmax (c, 1.0f);
            const float g = tuning::gritDriveGain (s);
            drive[(size_t) i] = g;
            norm[(size_t) i]  = tuning::gritReferenceLevel / std::tanh (g * tuning::gritReferenceLevel);
            mix[(size_t) i]   = juce::jlimit (0.0f, 1.0f, c);
        }

        for (int ch = 0; ch < numCh; ++ch)
            dry.copyFrom (ch, 0, block.getChannelPointer ((size_t) ch), n);

        auto up = oversampler->processSamplesUp (block);
        const int upN = (int) up.getNumSamples();

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* d = up.getChannelPointer ((size_t) ch);
            for (int j = 0; j < upN; ++j)
            {
                const size_t k = (size_t) (j >> 1);
                d[j] = std::tanh (drive[k] * d[j]) * norm[k];
            }
        }

        oversampler->processSamplesDown (block);

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* out = block.getChannelPointer ((size_t) ch);
            const float* in = dry.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
                out[i] = in[i] + mix[(size_t) i] * (out[i] - in[i]);
        }

        if (! amount.isSmoothing() && juce::exactlyEqual (amount.getTargetValue(), 0.0f))
            active = false;
    }

private:
    static constexpr int maxChannels = 2;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dry;
    std::vector<float> drive, norm, mix;
    juce::SmoothedValue<float> amount;
    int maxBlock = 512;
    bool active = false;
};

} // namespace blind::dsp
