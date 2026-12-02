#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

namespace blind::dsp
{
/** Normalised biquad coefficients (a0 == 1). */
struct BiquadCoeffs
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
};

/** Robert Bristow-Johnson "Audio EQ Cookbook" designs. */
namespace rbj
{
    inline double safeFreq (double hz, double fs) { return juce::jlimit (10.0, 0.45 * fs, hz); }

    inline BiquadCoeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
    {
        return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
    }

    inline BiquadCoeffs peak (double fs, double hz, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * safeFreq (hz, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        return normalise (1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A,
                          1.0 + alpha / A, -2.0 * cw, 1.0 - alpha / A);
    }

    inline BiquadCoeffs lowShelf (double fs, double hz, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * safeFreq (hz, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double k = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1.0) - (A - 1.0) * cw + k),
                          2.0 * A * ((A - 1.0) - (A + 1.0) * cw),
                          A * ((A + 1.0) - (A - 1.0) * cw - k),
                          (A + 1.0) + (A - 1.0) * cw + k,
                          -2.0 * ((A - 1.0) + (A + 1.0) * cw),
                          (A + 1.0) + (A - 1.0) * cw - k);
    }

    inline BiquadCoeffs highShelf (double fs, double hz, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * safeFreq (hz, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double k = 2.0 * std::sqrt (A) * alpha;
        return normalise (A * ((A + 1.0) + (A - 1.0) * cw + k),
                          -2.0 * A * ((A - 1.0) + (A + 1.0) * cw),
                          A * ((A + 1.0) + (A - 1.0) * cw - k),
                          (A + 1.0) - (A - 1.0) * cw + k,
                          2.0 * ((A - 1.0) - (A + 1.0) * cw),
                          (A + 1.0) - (A - 1.0) * cw - k);
    }

    inline BiquadCoeffs highPass (double fs, double hz, double q)
    {
        const double w0 = juce::MathConstants<double>::twoPi * safeFreq (hz, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        return normalise ((1.0 + cw) * 0.5, -(1.0 + cw), (1.0 + cw) * 0.5,
                          1.0 + alpha, -2.0 * cw, 1.0 - alpha);
    }
}

//==============================================================================
/** Transposed direct form II biquad for up to two channels. Coefficients can be
    changed at any time (small, smoothed changes are glitch-free). */
class Biquad
{
public:
    void setCoeffs (const BiquadCoeffs& c) noexcept { k = c; }

    void reset() noexcept
    {
        z1[0] = z1[1] = z2[0] = z2[1] = 0.0;
    }

    inline float process (int ch, float in) noexcept
    {
        const double x = in;
        const double y = k.b0 * x + z1[ch];
        z1[ch] = k.b1 * x - k.a1 * y + z2[ch];
        z2[ch] = k.b2 * x - k.a2 * y;
        return (float) y;
    }

private:
    BiquadCoeffs k;
    double z1[2] {}, z2[2] {};
};

inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925465f); } // ln(10)/20
inline float gainToDb (float g)  noexcept { return 20.0f * std::log10 (g); }

} // namespace blind::dsp
