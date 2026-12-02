#pragma once

#include "Biquad.h"
#include <array>
#include <atomic>

namespace blind::dsp
{
/** ITU-R BS.1770 K-weighted mean-square meter with a 3 second sliding window
    built from 100 ms blocks (i.e. "short-term loudness"). */
class KWeightedMeter
{
public:
    void prepare (double fs)
    {
        // Stage 1: high-shelf "head" filter. Stage 2: RLB high-pass.
        // Coefficients derived for any sample rate (as in libebur128).
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K  = std::tan (juce::MathConstants<double>::pi * f0 / fs);
            const double Vh = std::pow (10.0, G / 20.0);
            const double Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            pre.setCoeffs ({ (Vh + Vb * K / Q + K * K) / a0,
                             2.0 * (K * K - Vh) / a0,
                             (Vh - Vb * K / Q + K * K) / a0,
                             2.0 * (K * K - 1.0) / a0,
                             (1.0 - K / Q + K * K) / a0 });
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K  = std::tan (juce::MathConstants<double>::pi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            rlb.setCoeffs ({ 1.0, -2.0, 1.0,
                             2.0 * (K * K - 1.0) / a0,
                             (1.0 - K / Q + K * K) / a0 });
        }

        blockLength = juce::jmax (1, juce::roundToInt (fs * 0.1));
        reset();
    }

    void reset()
    {
        pre.reset();
        rlb.reset();
        ring.fill (0.0);
        ringIndex = ringCount = samplesInBlock = 0;
        accumulator = lastBlock = 0.0;
    }

    /** Returns the number of 100 ms blocks that were completed. */
    int process (const float* const* channels, int numChannels, int numSamples) noexcept
    {
        int completed = 0;
        for (int i = 0; i < numSamples; ++i)
        {
            double sum = 0.0;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const double x = rlb.process (ch, pre.process (ch, channels[ch][i]));
                sum += x * x;
            }
            accumulator += sum;

            if (++samplesInBlock >= blockLength)
            {
                lastBlock = accumulator / (double) blockLength;
                ring[(size_t) ringIndex] = lastBlock;
                ringIndex = (ringIndex + 1) % numBlocks;
                ringCount = juce::jmin (ringCount + 1, numBlocks);
                accumulator = 0.0;
                samplesInBlock = 0;
                ++completed;
            }
        }
        return completed;
    }

    double windowPower() const noexcept
    {
        if (ringCount == 0)
            return 0.0;
        double s = 0.0;
        for (auto p : ring)
            s += p;
        return s / (double) ringCount;
    }

    double lastBlockPower() const noexcept { return lastBlock; }

    static double toLufs (double power) noexcept { return -0.691 + 10.0 * std::log10 (juce::jmax (power, 1.0e-12)); }

private:
    static constexpr int numBlocks = 30; // 30 x 100 ms = 3 s
    Biquad pre, rlb;
    std::array<double, numBlocks> ring {};
    int ringIndex = 0, ringCount = 0, samplesInBlock = 0, blockLength = 4410;
    double accumulator = 0.0, lastBlock = 0.0;
};

//==============================================================================
/** Measures plugin input and (pre-correction) output loudness and applies a
    slow, smooth gain so the output is as loud as the input. */
class GainMatch
{
public:
    void prepare (double fs)
    {
        inMeter.prepare (fs);
        outMeter.prepare (fs);
        slowCoef = (float) std::exp (-1.0 / (1.5 * fs));  // ~1.5 s time constant
        fastCoef = (float) std::exp (-1.0 / (0.05 * fs)); // 50 ms when switching off
        targetDb = appliedDb = 0.0f;
    }

    void measureInput (const float* const* channels, int numChannels, int numSamples) noexcept
    {
        inMeter.process (channels, numChannels, numSamples);
    }

    void processOutput (float* const* channels, int numChannels, int numSamples, bool enabled) noexcept
    {
        if (outMeter.process (channels, numChannels, numSamples) > 0)
            updateTarget();

        const float target = enabled ? targetDb : 0.0f;
        const float a = enabled ? slowCoef : fastCoef;

        if (std::abs (appliedDb - target) < 1.0e-4f && std::abs (appliedDb) < 1.0e-4f)
        {
            appliedDb = target;
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
            {
                appliedDb = a * appliedDb + (1.0f - a) * target;
                const float g = dbToGain (appliedDb);
                for (int ch = 0; ch < numChannels; ++ch)
                    channels[ch][i] *= g;
            }
        }

        // values for the Details read-out
        inputLufs.store ((float) KWeightedMeter::toLufs (inMeter.windowPower()), std::memory_order_relaxed);
        outputLufs.store ((float) KWeightedMeter::toLufs (outMeter.windowPower()) + appliedDb, std::memory_order_relaxed);
        correctionDb.store (appliedDb, std::memory_order_relaxed);
    }

    std::atomic<float> inputLufs { -100.0f }, outputLufs { -100.0f }, correctionDb { 0.0f };

private:
    void updateTarget() noexcept
    {
        const double inPower  = inMeter.windowPower();
        const double outPower = outMeter.windowPower();

        // freeze near silence so the correction doesn't jump in gaps
        if (KWeightedMeter::toLufs (inPower) < -60.0
            || KWeightedMeter::toLufs (inMeter.lastBlockPower()) < -60.0
            || outPower < 1.0e-12)
            return;

        targetDb = (float) juce::jlimit (-12.0, 12.0, 10.0 * std::log10 (inPower / outPower));
    }

    KWeightedMeter inMeter, outMeter;
    float slowCoef = 0.0f, fastCoef = 0.0f;
    float targetDb = 0.0f, appliedDb = 0.0f;
};

} // namespace blind::dsp
