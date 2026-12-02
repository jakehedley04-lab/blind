#pragma once

#include "Biquad.h"
#include "../Params.h"
#include <array>

namespace blind::dsp
{
/** Weight -> Warmth -> Presence -> Brightness, each a smoothed RBJ biquad.
    A band that sits exactly at 0 dB is skipped entirely (true bypass). */
class ToneEQ
{
public:
    enum Band { weight = 0, warmth, presence, brightness, numBands };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        for (int b = 0; b < numBands; ++b)
        {
            smoothers[(size_t) b].reset (sampleRate, tuning::smoothingSeconds);
            smoothers[(size_t) b].setCurrentAndTargetValue (0.0f);
            currentDb[(size_t) b] = 0.0f;
            filters[(size_t) b].setCoeffs (design ((Band) b, 0.0f));
            filters[(size_t) b].reset();
        }
    }

    void setTargetSteps (Band b, float steps)
    {
        smoothers[(size_t) b].setTargetValue (steps * tuning::eqDbPerStep);
    }

    void process (float* const* channels, int numChannels, int numSamples) noexcept
    {
        for (int pos = 0; pos < numSamples; pos += updateInterval)
        {
            const int len = juce::jmin (updateInterval, numSamples - pos);

            for (int b = 0; b < numBands; ++b)
            {
                auto& sm = smoothers[(size_t) b];
                auto& f  = filters[(size_t) b];
                const float db = sm.isSmoothing() ? sm.skip (len) : sm.getTargetValue();

                if (! juce::exactlyEqual (db, currentDb[(size_t) b]))
                {
                    f.setCoeffs (design ((Band) b, db));
                    currentDb[(size_t) b] = db;
                }

                if (juce::exactlyEqual (db, 0.0f) && ! sm.isSmoothing())
                {
                    f.reset(); // neutral: fully bypassed
                    continue;
                }

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    float* d = channels[ch] + pos;
                    for (int i = 0; i < len; ++i)
                        d[i] = f.process (ch, d[i]);
                }
            }
        }
    }

private:
    BiquadCoeffs design (Band b, float db) const
    {
        switch (b)
        {
            case weight:     return rbj::lowShelf  (sampleRate, tuning::weightHz,     tuning::shelfQ,    db);
            case warmth:     return rbj::peak      (sampleRate, tuning::warmthHz,     tuning::warmthQ,   db);
            case presence:   return rbj::peak      (sampleRate, tuning::presenceHz,   tuning::presenceQ, db);
            case brightness: return rbj::highShelf (sampleRate, tuning::brightnessHz, tuning::shelfQ,    db);
            case numBands:   break;
        }
        return {};
    }

    static constexpr int updateInterval = 16; // recompute coefficients every 16 samples while moving

    double sampleRate = 44100.0;
    std::array<juce::SmoothedValue<float>, numBands> smoothers;
    std::array<Biquad, numBands> filters;
    std::array<float, numBands> currentDb {};
};

} // namespace blind::dsp
