#pragma once

#include "Biquad.h"
#include "../Params.h"

namespace blind::dsp
{
/** The "Compressed" section.
      positive steps : soft-knee feed-forward compressor with makeup gain
      negative steps : envelope-follower transient shaper that lifts attacks
      zero           : fully bypassed
    Stereo-linked, zero latency. */
class Dynamics
{
public:
    void prepare (double fs)
    {
        amount.reset (fs, tuning::smoothingSeconds);
        amount.setCurrentAndTargetValue (0.0f);

        compAttack  = coef (fs, tuning::compAttackMs * 0.001);
        compRelease = coef (fs, tuning::compReleaseMs * 0.001);
        fastAttack  = coef (fs, 0.001);  // peak envelope: 1 ms attack ...
        envRelease  = coef (fs, 0.100);  // ... 100 ms release
        slowCoef    = coef (fs, 0.020);  // 20 ms lag of that envelope

        resetState();
        bypassed = true;
    }

    void setTargetSteps (float steps) { amount.setTargetValue (steps); }

    void process (float* const* channels, int numChannels, int numSamples) noexcept
    {
        if (! amount.isSmoothing() && juce::exactlyEqual (amount.getTargetValue(), 0.0f))
        {
            bypassed = true;
            return;
        }

        if (bypassed)
        {
            resetState();
            bypassed = false;
        }

        const float knee = tuning::compKneeDb;

        for (int i = 0; i < numSamples; ++i)
        {
            const float c = amount.getNextValue();

            float peak = std::abs (channels[0][i]);
            if (numChannels > 1)
                peak = juce::jmax (peak, std::abs (channels[1][i]));

            float totalDb = 0.0f;

            if (c > 0.0f)
            {
                // ---- compressor -------------------------------------------
                const float s     = juce::jmax (c, 1.0f);
                const float thr   = tuning::compThresholdDb (s);
                const float slope = 1.0f / tuning::compRatio (s) - 1.0f;
                const float level = gainToDb (juce::jmax (peak, 1.0e-6f));
                const float over  = level - thr;

                float target = 0.0f;
                if (2.0f * over <= -knee)
                    target = 0.0f;
                else if (2.0f * std::abs (over) < knee)
                {
                    const float t = over + 0.5f * knee;
                    target = slope * t * t / (2.0f * knee);
                }
                else
                    target = slope * over;

                const float a = target < compGainDb ? compAttack : compRelease;
                compGainDb = a * compGainDb + (1.0f - a) * target;

                const float wet = juce::jmin (c, 1.0f); // fades in over the first step
                totalDb = wet * (compGainDb + tuning::compMakeupDb (s));
            }
            else
            {
                compGainDb = 0.0f;
            }

            // ---- transient detector (always tracked so it is ready) --------
            // The slow envelope is a lagged copy of the fast one, so it is only
            // below the fast one while the level is rising, i.e. on attacks.
            const float a = peak > fastEnv ? fastAttack : envRelease;
            fastEnv = a * fastEnv + (1.0f - a) * peak;
            slowEnv = slowCoef * slowEnv + (1.0f - slowCoef) * fastEnv;

            if (c < 0.0f)
            {
                const float diffDb = gainToDb ((fastEnv + 1.0e-5f) / (slowEnv + 1.0e-5f));
                const float attackness = juce::jlimit (0.0f, 1.0f, diffDb / 6.0f);
                totalDb += -c * tuning::transientDbPerStep * attackness;
            }

            const float g = dbToGain (totalDb);
            for (int ch = 0; ch < numChannels; ++ch)
                channels[ch][i] *= g;
        }
    }

private:
    static float coef (double fs, double seconds) { return (float) std::exp (-1.0 / (seconds * fs)); }

    void resetState() noexcept
    {
        compGainDb = 0.0f;
        fastEnv = slowEnv = 0.0f;
    }

    juce::SmoothedValue<float> amount;
    float compAttack = 0, compRelease = 0, fastAttack = 0, envRelease = 0, slowCoef = 0;
    float compGainDb = 0, fastEnv = 0, slowEnv = 0;
    bool bypassed = true;
};

} // namespace blind::dsp
