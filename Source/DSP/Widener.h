#pragma once

#include "Biquad.h"
#include "../Params.h"

namespace blind::dsp
{
/** Mid/side width.
      positive steps : side +1 dB per step, side content below 120 Hz removed
                       (24 dB/oct Linkwitz-Riley high-pass) so the lows stay mono
      negative steps : side scaled down linearly, -6 = fully mono
    Only used on stereo tracks. */
class Widener
{
public:
    void prepare (double fs)
    {
        amount.reset (fs, tuning::smoothingSeconds);
        amount.setCurrentAndTargetValue (0.0f);

        const auto hp = rbj::highPass (fs, tuning::monoBelowHz, 0.70710678);
        hp1.setCoeffs (hp);
        hp2.setCoeffs (hp);
        hp1.reset();
        hp2.reset();
    }

    void setTargetSteps (float steps) { amount.setTargetValue (steps); }

    void process (float* left, float* right, int numSamples) noexcept
    {
        if (! amount.isSmoothing() && juce::exactlyEqual (amount.getTargetValue(), 0.0f))
        {
            hp1.reset();
            hp2.reset();
            return; // fully bypassed
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float c = amount.getNextValue();
            const float mid  = 0.5f * (left[i] + right[i]);
            const float side = 0.5f * (left[i] - right[i]);

            // keep the high-pass running so it is settled when widening starts
            const float sideHigh = hp2.process (0, hp1.process (0, side));

            float newSide;
            if (c >= 0.0f)
            {
                const float w = juce::jmin (c, 1.0f);         // fades lows-to-mono in over step 1
                const float g = dbToGain (c * tuning::sideDbPerStep);
                newSide = (1.0f - w) * side + w * g * sideHigh;
            }
            else
            {
                newSide = side * juce::jmax (0.0f, 1.0f + c / 6.0f);
            }

            left[i]  = mid + newSide;
            right[i] = mid - newSide;
        }
    }

private:
    juce::SmoothedValue<float> amount;
    Biquad hp1, hp2;
};

} // namespace blind::dsp
