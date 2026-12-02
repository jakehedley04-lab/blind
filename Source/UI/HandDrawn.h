#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>
#include <cmath>
#include <vector>

namespace blind::ui
{
namespace colours
{
    inline const juce::Colour ink   { 0xffb5470b }; // burnt orange
    inline const juce::Colour paper { 0xfffbf8f1 }; // off-white
}

/** Owns the embedded hand-written typeface. Hold a SharedResourcePointer to it
    for as long as fonts are needed (the editor does). */
struct HandResources
{
    juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor (
        BinaryData::PatrickHandRegular_ttf, (size_t) BinaryData::PatrickHandRegular_ttfSize);
};

inline juce::Font handFont (float height)
{
    juce::SharedResourcePointer<HandResources> res;
    if (res->typeface != nullptr)
        return juce::Font (juce::FontOptions (res->typeface).withHeight (height));
    return juce::Font (juce::FontOptions (height));
}

//==============================================================================
/** Smooth, repeatable pseudo-noise used to make lines look hand-drawn. */
inline float wobbleNoise (float t, float seed) noexcept
{
    return 0.55f * std::sin (t * 0.090f + seed)
         + 0.30f * std::sin (t * 0.230f + seed * 2.3f)
         + 0.15f * std::sin (t * 0.470f + seed * 0.7f);
}

/** Re-traces a closed shape with a gentle, deterministic wobble. */
inline juce::Path wobbleClosed (const juce::Path& source, float seed, float amount, float spacing = 4.0f)
{
    const float length = source.getLength();
    if (length <= 0.0f)
        return source;

    const int n = juce::jmax (8, (int) (length / spacing));
    std::vector<juce::Point<float>> pts ((size_t) n);
    for (int i = 0; i < n; ++i)
        pts[(size_t) i] = source.getPointAlongPath (length * (float) i / (float) n);

    juce::Path p;
    for (int i = 0; i < n; ++i)
    {
        const auto prev = pts[(size_t) ((i - 1 + n) % n)];
        const auto next = pts[(size_t) ((i + 1) % n)];
        auto tangent = next - prev;
        const float tl = juce::jmax (0.001f, tangent.getDistanceFromOrigin());
        const juce::Point<float> normal { -tangent.y / tl, tangent.x / tl };
        const auto pt = pts[(size_t) i] + normal * (amount * wobbleNoise (length * (float) i / (float) n, seed));

        if (i == 0) p.startNewSubPath (pt);
        else        p.lineTo (pt);
    }
    p.closeSubPath();
    return p;
}

/** A wobbly open line from a to b. */
inline juce::Path wobbleLine (juce::Point<float> a, juce::Point<float> b, float seed, float amount, float spacing = 6.0f)
{
    const float length = a.getDistanceFrom (b);
    const int n = juce::jmax (2, (int) (length / spacing));
    const auto dir = (b - a) / juce::jmax (0.001f, length);
    const juce::Point<float> normal { -dir.y, dir.x };

    juce::Path p;
    for (int i = 0; i <= n; ++i)
    {
        const float t = (float) i / (float) n;
        const auto pt = a + (b - a) * t + normal * (amount * wobbleNoise (length * t, seed));
        if (i == 0) p.startNewSubPath (pt);
        else        p.lineTo (pt);
    }
    return p;
}

inline void strokeInk (juce::Graphics& g, const juce::Path& path, float thickness, float alpha = 1.0f)
{
    g.setColour (colours::ink.withAlpha (alpha));
    g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

} // namespace blind::ui
