#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>

namespace blind
{
//==============================================================================
// The name drawn in the top-left corner of the window. Change it here.
inline constexpr const char* kPluginDisplayName = "PLUGIN NAME";

inline constexpr const char* kGainMatchId = "gainmatch";

//==============================================================================
enum class SectionKind { weight, warmth, presence, brightness, compressed, grit, wider };

struct SectionSpec
{
    SectionKind kind;
    const char* paramId;   // host parameter ID (never change once released)
    const char* label;     // lowercase text drawn in the label box
    const char* hostName;  // name the DAW shows in automation lanes
    int minStep;
    int maxStep;
};

/** The seven sections in left-to-right UI order. */
inline const std::array<SectionSpec, 7>& uiSections()
{
    static const std::array<SectionSpec, 7> sections { {
        { SectionKind::brightness, "brightness", "brightness", "Brightness", -6, 6 },
        { SectionKind::warmth,     "warmth",     "warmth",     "Warmth",     -6, 6 },
        { SectionKind::weight,     "weight",     "weight",     "Weight",     -6, 6 },
        { SectionKind::presence,   "presence",   "presence",   "Presence",   -6, 6 },
        { SectionKind::compressed, "compressed", "compressed", "Compressed", -6, 6 },
        { SectionKind::wider,      "wider",      "wider",      "Wider",      -6, 6 },
        { SectionKind::grit,       "grit",       "grit",       "Grit",        0, 6 },
    } };
    return sections;
}

//==============================================================================
/** Every number that defines what a "step" does lives here, so the DSP and the
    Details read-outs can never disagree. */
namespace tuning
{
    inline constexpr float smoothingSeconds = 0.05f;   // 50 ms parameter smoothing

    // EQ sections: 1 dB per step
    inline constexpr float eqDbPerStep  = 1.0f;
    inline constexpr float weightHz     = 100.0f;      // low shelf
    inline constexpr float warmthHz     = 250.0f;      // bell
    inline constexpr float warmthQ      = 0.8f;
    inline constexpr float presenceHz   = 3000.0f;     // bell
    inline constexpr float presenceQ    = 1.0f;
    inline constexpr float brightnessHz = 8000.0f;     // high shelf
    inline constexpr float shelfQ       = 0.70710678f; // RBJ shelf slope S = 1

    // Compressor (positive steps)
    inline float compThresholdDb (float step) { return -6.0f - 3.0f * (step - 1.0f); }
    inline float compRatio       (float step) { return 1.5f + 0.4f * (step - 1.0f); }
    inline float compMakeupDb    (float step)
    {
        // Half of the gain reduction a 0 dBFS peak would receive.
        return 0.5f * -compThresholdDb (step) * (1.0f - 1.0f / compRatio (step));
    }
    inline constexpr float compAttackMs  = 10.0f;
    inline constexpr float compReleaseMs = 120.0f;
    inline constexpr float compKneeDb    = 6.0f;

    // Transient enhancer (negative "compressed" steps)
    inline constexpr float transientDbPerStep = 1.0f;

    // Grit: drive multiplier goes 0.5x (step 1) to ~7.9x (step 6), +4.8 dB per step
    inline float gritDriveDb   (float step) { return -6.0f + 4.8f * (step - 1.0f); }
    inline float gritDriveGain (float step) { return std::pow (10.0f, gritDriveDb (step) / 20.0f); }
    inline constexpr float gritReferenceLevel = 0.25f; // level (-12 dBFS) that passes at unity

    // Wider
    inline constexpr float sideDbPerStep = 1.0f;
    inline constexpr float monoBelowHz   = 120.0f;
}

//==============================================================================
inline juce::String formatStep (int step)
{
    return step > 0 ? "+" + juce::String (step) : juce::String (step);
}

inline juce::String formatDb (float db, int decimals = 0)
{
    if (std::abs (db) < 0.05f)
        db = 0.0f;
    return (db > 0.0f ? "+" : "") + juce::String (db, decimals) + " dB";
}

inline juce::String formatHz (float hz)
{
    return hz >= 1000.0f ? juce::String (hz / 1000.0f, 0) + " kHz"
                         : juce::String ((int) hz) + " Hz";
}

/** Lines of text shown under a section's name when "details" is on. */
inline juce::StringArray describeStep (SectionKind kind, int step)
{
    juce::StringArray lines;
    lines.add (formatStep (step));

    auto eq = [&] (float hz)
    {
        lines.add (step == 0 ? juce::String ("flat")
                             : formatDb ((float) step * tuning::eqDbPerStep) + " @ " + formatHz (hz));
    };

    switch (kind)
    {
        case SectionKind::weight:     eq (tuning::weightHz);     break;
        case SectionKind::warmth:     eq (tuning::warmthHz);     break;
        case SectionKind::presence:   eq (tuning::presenceHz);   break;
        case SectionKind::brightness: eq (tuning::brightnessHz); break;

        case SectionKind::compressed:
            if (step > 0)
                lines.add ("thr " + juce::String ((int) tuning::compThresholdDb ((float) step)) + " dB, "
                           + juce::String (tuning::compRatio ((float) step), 1) + ":1");
            else if (step < 0)
                lines.add ("attacks " + formatDb ((float) -step * tuning::transientDbPerStep));
            else
                lines.add ("off");
            break;

        case SectionKind::grit:
            lines.add (step > 0 ? "drive x" + juce::String (tuning::gritDriveGain ((float) step), 1)
                                : juce::String ("off"));
            break;

        case SectionKind::wider:
            if (step > 0)
            {
                lines.add ("side " + formatDb ((float) step * tuning::sideDbPerStep));
                lines.add ("mono < " + formatHz (tuning::monoBelowHz));
            }
            else if (step < 0)
            {
                lines.add (step <= -6 ? juce::String ("mono")
                                      : "side " + juce::String (juce::roundToInt (100.0f * (1.0f + (float) step / 6.0f))) + "%");
            }
            else
            {
                lines.add ("off");
            }
            break;
    }

    return lines;
}

} // namespace blind
