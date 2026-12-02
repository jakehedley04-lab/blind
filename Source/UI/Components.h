#pragma once

#include "HandDrawn.h"
#include "../Params.h"
#include <functional>

namespace blind::ui
{
//==============================================================================
/** Wide hand-drawn triangle. One click = one call to onClick. */
class ArrowButton : public juce::Component
{
public:
    ArrowButton (bool pointsUp, float seedToUse) : up (pointsUp), seed (seedToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    std::function<void()> onClick;

    void setCanStep (bool shouldBeAbleToStep)
    {
        if (canStep != shouldBeAbleToStep)
        {
            canStep = shouldBeAbleToStep;
            setMouseCursor (canStep ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        float fillAlpha = 0.0f;
        if (canStep && pressed)        fillAlpha = 0.55f;
        else if (canStep && hovering)  fillAlpha = 0.18f;

        if (fillAlpha > 0.0f)
        {
            g.setColour (colours::ink.withAlpha (fillAlpha));
            g.fillPath (shape);
        }

        strokeInk (g, shape, 4.5f, canStep ? 1.0f : 0.22f);
    }

    void resized() override
    {
        auto r = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
        const float h = juce::jmin (r.getHeight(), r.getWidth() * 0.58f);
        r = r.withSizeKeepingCentre (r.getWidth(), h);

        juce::Path tri;
        if (up)
            tri.addTriangle (r.getX(), r.getBottom(), r.getRight(), r.getBottom(), r.getCentreX(), r.getY());
        else
            tri.addTriangle (r.getX(), r.getY(), r.getRight(), r.getY(), r.getCentreX(), r.getBottom());

        shape = wobbleClosed (tri, seed, 1.4f);
    }

    bool hitTest (int x, int y) override
    {
        return shape.getBounds().expanded (6.0f).contains ((float) x, (float) y);
    }

    void mouseEnter (const juce::MouseEvent&) override { hovering = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { hovering = false; repaint(); }

    void mouseDown (const juce::MouseEvent&) override
    {
        pressed = canStep;
        repaint();
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const bool wasPressed = pressed;
        pressed = false;
        repaint();

        if (wasPressed && canStep && getLocalBounds().contains (e.getPosition()) && onClick)
            onClick();
    }

private:
    const bool up;
    const float seed;
    juce::Path shape;
    bool canStep = true, hovering = false, pressed = false;
};

//==============================================================================
/** The rounded box with the section name, the optional position bar and the
    optional Details read-out. Double-click resets the section. */
class SectionLabel : public juce::Component
{
public:
    SectionLabel (const SectionSpec& specToUse, float seedToUse) : spec (specToUse), seed (seedToUse) {}

    std::function<void()> onReset;

    void setState (int newStep, bool showBar, bool showDetails)
    {
        if (newStep != step || showBar != barVisible || showDetails != detailsVisible)
        {
            step = newStep;
            barVisible = showBar;
            detailsVisible = showDetails;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        strokeInk (g, box, 4.0f);

        auto inner = getLocalBounds().toFloat().reduced (10.0f, 8.0f);

        if (barVisible)
        {
            auto barArea = inner.removeFromRight (9.0f).reduced (0.0f, 4.0f);
            inner.removeFromRight (7.0f);
            drawBar (g, barArea);
        }

        g.setColour (colours::ink);

        if (! detailsVisible)
        {
            g.setFont (handFont (25.0f));
            g.drawFittedText (spec.label, inner.toNearestInt(), juce::Justification::centred, 1, 0.7f);
            return;
        }

        const auto lines = describeStep (spec.kind, step);

        g.setFont (handFont (21.0f));
        g.drawFittedText (spec.label, inner.removeFromTop (24.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);

        g.setFont (handFont (22.0f));
        g.drawFittedText (lines[0], inner.removeFromTop (24.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);

        g.setColour (colours::ink.withAlpha (0.85f));
        g.setFont (handFont (15.5f));
        for (int i = 1; i < lines.size(); ++i)
            g.drawFittedText (lines[i], inner.removeFromTop (17.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }

    void resized() override
    {
        juce::Path r;
        r.addRoundedRectangle (getLocalBounds().toFloat().reduced (3.0f), 12.0f);
        box = wobbleClosed (r, seed, 1.2f);
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (onReset)
            onReset();
    }

private:
    void drawBar (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        const float range = (float) juce::jmax (std::abs (spec.minStep), std::abs (spec.maxStep));
        const bool unipolar = spec.minStep >= 0;

        g.setColour (colours::ink.withAlpha (0.35f));
        g.drawRoundedRectangle (area, area.getWidth() * 0.5f, 1.5f);

        juce::Rectangle<float> fill;
        if (unipolar)
        {
            const float h = area.getHeight() * (float) step / range;
            fill = area.withTop (area.getBottom() - h);
        }
        else
        {
            g.drawLine (area.getX() - 2.0f, area.getCentreY(), area.getRight() + 2.0f, area.getCentreY(), 1.5f);
            const float h = area.getHeight() * 0.5f * std::abs ((float) step) / range;
            fill = step >= 0 ? area.withTop (area.getCentreY() - h).withBottom (area.getCentreY())
                             : area.withTop (area.getCentreY()).withBottom (area.getCentreY() + h);
        }

        if (fill.getHeight() > 0.0f)
        {
            g.setColour (colours::ink);
            g.fillRoundedRectangle (fill.reduced (1.0f, 0.0f), 2.5f);
        }
    }

    const SectionSpec& spec;
    const float seed;
    juce::Path box;
    int step = 0;
    bool barVisible = true, detailsVisible = false;
};

//==============================================================================
/** Hand-drawn on/off switch with a text label to its left. */
class HandToggle : public juce::Component
{
public:
    HandToggle (juce::String labelText, float seedToUse) : text (std::move (labelText)), seed (seedToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    std::function<void (bool)> onChange;

    void setOn (bool shouldBeOn)
    {
        if (on != shouldBeOn)
        {
            on = shouldBeOn;
            repaint();
        }
    }

    bool isOn() const { return on; }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        r.removeFromRight (pillW + 6.0f);

        g.setColour (colours::ink);
        g.setFont (handFont (21.0f));
        g.drawFittedText (text, r.reduced (2.0f, 0.0f).toNearestInt(), juce::Justification::centredRight, 1, 0.7f);

        if (on || hovering)
        {
            g.setColour (colours::ink.withAlpha (on ? 0.22f : 0.08f));
            g.fillPath (pill);
        }
        strokeInk (g, pill, 3.0f);

        const auto pb = pill.getBounds();
        const float d = pb.getHeight() - 9.0f;
        const float x = on ? pb.getRight() - d - 4.5f : pb.getX() + 4.5f;
        const juce::Rectangle<float> knob (x, pb.getCentreY() - d * 0.5f, d, d);

        if (on)
        {
            g.setColour (colours::ink);
            g.fillEllipse (knob);
        }
        else
        {
            g.setColour (colours::ink);
            g.drawEllipse (knob, 2.5f);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().toFloat();
        auto s = r.removeFromRight (pillW + 6.0f).withSizeKeepingCentre (pillW, pillH);
        juce::Path p;
        p.addRoundedRectangle (s, pillH * 0.5f);
        pill = wobbleClosed (p, seed, 0.8f, 3.0f);
    }

    void mouseEnter (const juce::MouseEvent&) override { hovering = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { hovering = false; repaint(); }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains (e.getPosition()))
        {
            on = ! on;
            repaint();
            if (onChange)
                onChange (on);
        }
    }

private:
    static constexpr float pillW = 46.0f, pillH = 24.0f;
    juce::String text;
    const float seed;
    juce::Path pill;
    bool on = false, hovering = false;
};

} // namespace blind::ui
