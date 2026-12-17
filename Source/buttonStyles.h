/*
  ==============================================================================

    buttonStyles.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Assets.h"

/* ============================================================================== */
// one look for the mono button. a style can draw itself at any point of its own
// entrance (presence 0 -> 1, played backwards when it leaves) and of the
// stereo/mono change (mono 0 -> 1), so each one animates in and out its own way
class ButtonStyle {
public:
    virtual ~ButtonStyle() {}
    
    // bounds is always square
    virtual void resized (juce::Rectangle<float> bounds) = 0;
    virtual void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) = 0;
    
protected:
    // how far t is through the part of the animation between start and end, 0 to 1
    static float stage (float t, float start, float end) { return juce::jlimit (0.f, 1.f, (t - start) / (end - start)); }
    
    static float easeOut (float t) { return 1.f - (1.f - t) * (1.f - t) * (1.f - t); }
    static float easeOutBack (float t) { float u = t - 1.f; return 1.f + u * u * (2.7f * u + 1.7f); }
    
    static juce::Path createTextPath (const juce::String& text) {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (BIGMONO::Fonts::museoSansBold().withHeight (100.f), text, 0.f, 0.f);
        juce::Path path;
        glyphs.createPath (path);
        return path;
    }
    
    // scales a text path to the given width and centres it on a point
    static juce::Path fitText (const juce::Path& text, float width, juce::Point<float> centre) {
        auto fitted = text;
        float scale = width / text.getBounds().getWidth();
        fitted.applyTransform (juce::AffineTransform::scale (scale));
        auto b = fitted.getBounds();
        fitted.applyTransform (juce::AffineTransform::translation (centre.x - b.getCentreX(), centre.y - b.getCentreY()));
        return fitted;
    }
};

/* ============================================================================== */
// clean default: flat grey disc with a thin ring. mono fills it red from the centre.
// comes in by popping up, tracing the ring on from the top, then showing the label
class CleanStyle : public ButtonStyle {
public:
    CleanStyle() {
        stereoText = createTextPath ("stereo");
        monoText = createTextPath ("mono");
    }
    
    void resized (juce::Rectangle<float> bounds) override {
        size = bounds.getWidth();
        centre = bounds.getCentre();
        
        disc = bounds.reduced (size * 0.12f);
        ringRadius = disc.getWidth() * 0.5f - size * 0.03f;
        inner = disc.reduced (size * 0.055f);
        
        ringPath.clear();
        ringPath.addEllipse (juce::Rectangle<float> (ringRadius * 2.f, ringRadius * 2.f).withCentre (centre));
        ringStroke = juce::PathStrokeType (size * 0.01f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        
        // both words share one scale so the letters match
        float textWidth = inner.getWidth() * 0.52f;
        float monoWidth = textWidth * monoText.getBounds().getWidth() / stereoText.getBounds().getWidth();
        stereoTextFitted = fitText (stereoText, textWidth, centre);
        monoTextFitted = fitText (monoText, monoWidth, centre);
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float fade = stage (presence, 0.f, 0.35f);
        float pop = easeOutBack (stage (presence, 0.f, 0.7f));
        float sweep = easeOut (stage (presence, 0.25f, 0.9f));
        float label = stage (presence, 0.6f, 1.f);
        float fill = easeOut (mono);
        
        // grows in from smaller, and sinks slightly while held down
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.7f + 0.3f * pop) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        // flat face, a touch darker on hover
        g.setColour ((isOver ? faceHover : face).withAlpha (fade));
        g.fillEllipse (disc);
        
        // red spreads out from the centre for mono
        if (fill > 0.f) {
            g.setColour (red.withAlpha (fade));
            g.fillEllipse (inner.withSizeKeepingCentre (inner.getWidth() * fill, inner.getHeight() * fill));
        }
        
        // ring traces on clockwise from the top
        g.setColour (ringGrey.interpolatedWith (red, fill).withAlpha (fade));
        if (sweep >= 1.f) {
            g.strokePath (ringPath, ringStroke);
        }
        else if (sweep > 0.f) {
            juce::Path arc;
            arc.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.f, 0.f, juce::MathConstants<float>::twoPi * sweep, true);
            g.strokePath (arc, ringStroke);
        }
        
        // labels swap as the red comes in
        if (label > 0.f) {
            g.setColour (textGrey.withAlpha (label * (1.f - fill)));
            g.fillPath (stereoTextFitted);
            g.setColour (juce::Colours::white.withAlpha (label * fill * fill));
            g.fillPath (monoTextFitted);
        }
    }
    
private:
    const juce::Colour red { 0xffe5341f };
    const juce::Colour face { 0xffe8e8e8 };
    const juce::Colour faceHover { 0xffe1e1e1 };
    const juce::Colour ringGrey { 0xffc2c2c2 };
    const juce::Colour textGrey { 0xff8c8c8c };
    
    float size = 0.f, ringRadius = 0.f;
    juce::Point<float> centre;
    juce::Rectangle<float> disc, inner;
    juce::Path ringPath;
    juce::PathStrokeType ringStroke { 1.f };
    juce::Path stereoText, monoText, stereoTextFitted, monoTextFitted;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CleanStyle)
};

/* ============================================================================== */
// blueprint: a technical drawing on a blue grid. stereo is two overlapping circles (L and R),
// mono slides them together into one hatched circle. comes in like it's being drafted: the
// sheet opens out, the grid fades up, the rings and ticks are drawn, then the labels type on
class BlueprintStyle : public ButtonStyle {
public:
    BlueprintStyle() {}
    
    void resized (juce::Rectangle<float> bounds) override {
        size = bounds.getWidth();
        centre = bounds.getCentre();
        radius = size * 0.44f;
        circleRadius = radius * 0.34f;
        circleOffset = circleRadius * 0.55f;
        thin = juce::jmax (1.f, size * 0.003f);
        thick = juce::jmax (1.5f, size * 0.006f);
        
        // grid lines cut to the edge of the sheet, with a brighter one every fourth
        minorGrid.clear();
        majorGrid.clear();
        float spacing = size * 0.025f;
        for (int i = -17; i <= 17; ++i) {
            float d = (float) i * spacing;
            float h = std::sqrt (juce::jmax (0.f, radius * radius - d * d));
            auto& grid = (i % 4 == 0) ? majorGrid : minorGrid;
            grid.startNewSubPath (centre.x + d, centre.y - h);
            grid.lineTo (centre.x + d, centre.y + h);
            grid.startNewSubPath (centre.x - h, centre.y + d);
            grid.lineTo (centre.x + h, centre.y + d);
        }
        
        // 60 ticks around the inside of the rings, longer every fifth
        tickPath.clear();
        for (int i = 0; i < 60; ++i) {
            float angle = juce::MathConstants<float>::twoPi * (float) i / 60.f;
            ticks[(size_t) i] = { centre.getPointOnCircumference (radius * (i % 5 == 0 ? 0.76f : 0.8f), angle),
                                  centre.getPointOnCircumference (radius * 0.85f, angle) };
            tickPath.addLineSegment (ticks[(size_t) i], 0.f);
        }
        
        // dashed centre lines: long, gap, short, gap
        juce::Path cross;
        float reach = radius * 0.7f;
        cross.startNewSubPath (centre.x - reach, centre.y);
        cross.lineTo (centre.x + reach, centre.y);
        cross.startNewSubPath (centre.x, centre.y - reach);
        cross.lineTo (centre.x, centre.y + reach);
        float dashes[] = { size * 0.03f, size * 0.012f, size * 0.006f, size * 0.012f };
        crosshair.clear();
        juce::PathStrokeType (thin).createDashedStroke (crosshair, cross, dashes, 4);
        
        // 45 degree hatching across the merged mono circle
        hatch.clear();
        float hatchSpacing = size * 0.018f;
        for (float d = -circleRadius + hatchSpacing * 0.5f; d < circleRadius; d += hatchSpacing) {
            float h = std::sqrt (circleRadius * circleRadius - d * d);
            juce::Point<float> mid { centre.x + d * 0.7071f, centre.y + d * 0.7071f };
            hatch.startNewSubPath (mid.x - h * 0.7071f, mid.y + h * 0.7071f);
            hatch.lineTo (mid.x + h * 0.7071f, mid.y - h * 0.7071f);
        }
        
        labelFont = BIGMONO::Fonts::museoSans().withHeight (size * 0.042f).withExtraKerningFactor (0.25f);
        smallFont = BIGMONO::Fonts::museoSans().withHeight (size * 0.026f).withExtraKerningFactor (0.15f);
        
        // full widths, so text types on from a fixed left edge instead of sliding as it grows
        stereoWidth = juce::GlyphArrangement::getStringWidth (labelFont, "STEREO");
        monoWidth = juce::GlyphArrangement::getStringWidth (labelFont, "MONO");
        scaleWidth = juce::GlyphArrangement::getStringWidth (smallFont, "SCALE 1:1");
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float open = easeOut (stage (presence, 0.f, 0.35f));
        float gridIn = stage (presence, 0.15f, 0.45f);
        float ringSweep = easeOut (stage (presence, 0.25f, 0.7f));
        float tickCount = stage (presence, 0.35f, 0.75f) * 60.f;
        float crossIn = stage (presence, 0.45f, 0.7f);
        float circleSweep = easeOut (stage (presence, 0.5f, 0.9f));
        float typed = stage (presence, 0.7f, 1.f);
        float merge = easeOut (mono);
        float ink = isOver ? 1.f : 0.88f;
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        // sheet opens out from the centre, and everything on it stays inside it
        juce::Path sheet;
        sheet.addEllipse (circleBounds (centre, radius * open));
        g.setColour (blue);
        g.fillPath (sheet);
        if (open < 1.f)
            g.reduceClipRegion (sheet);
        
        g.setColour (juce::Colours::white.withAlpha (0.07f * gridIn));
        g.strokePath (minorGrid, juce::PathStrokeType (thin * 0.75f));
        g.setColour (juce::Colours::white.withAlpha (0.14f * gridIn));
        g.strokePath (majorGrid, juce::PathStrokeType (thin));
        
        // rings trace on from the top, then the ticks are drawn round one by one
        g.setColour (juce::Colours::white.withAlpha (ink));
        strokeArc (g, centre, radius * 0.93f, ringSweep, thick);
        strokeArc (g, centre, radius * 0.89f, ringSweep, thin);
        
        if (tickCount >= 60.f) {
            g.strokePath (tickPath, juce::PathStrokeType (thin));
        }
        else if (tickCount > 0.f) {
            juce::Path someTicks;
            for (int i = 0; i < (int) tickCount; ++i)
                someTicks.addLineSegment (ticks[(size_t) i], 0.f);
            g.strokePath (someTicks, juce::PathStrokeType (thin));
        }
        
        g.setColour (juce::Colours::white.withAlpha (0.45f * crossIn * ink));
        g.fillPath (crosshair);
        
        // L and R slide together for mono, and the hatching comes in once they've met
        float offset = circleOffset * (1.f - merge);
        
        if (merge > 0.f) {
            g.setColour (juce::Colours::white.withAlpha (0.35f * merge * merge * merge * circleSweep * ink));
            g.strokePath (hatch, juce::PathStrokeType (thin));
        }
        
        g.setColour (juce::Colours::white.withAlpha (ink));
        strokeArc (g, centre.translated (-offset, 0.f), circleRadius, circleSweep, thick);
        strokeArc (g, centre.translated (offset, 0.f), circleRadius, circleSweep, thick);
        
        if (typed <= 0.f)
            return;
        
        // dimension line between the two centres, shrinking to nothing as they merge
        float dimY = centre.y - circleRadius - size * 0.05f;
        if (offset > 0.5f) {
            float end = size * 0.012f;
            juce::Path dimension;
            dimension.startNewSubPath (centre.x - offset, dimY);
            dimension.lineTo (centre.x + offset, dimY);
            dimension.startNewSubPath (centre.x - offset, dimY - end);
            dimension.lineTo (centre.x - offset, dimY + end);
            dimension.startNewSubPath (centre.x + offset, dimY - end);
            dimension.lineTo (centre.x + offset, dimY + end);
            g.setColour (juce::Colours::white.withAlpha (0.7f * typed * ink));
            g.strokePath (dimension, juce::PathStrokeType (thin));
        }
        
        // L and R at its ends, joining into L+R
        g.setFont (smallFont);
        auto letter = [&] (const juce::String& text, float x) {
            g.drawText (text, juce::Rectangle<float> (size * 0.08f, size * 0.04f).withCentre ({ x, dimY - size * 0.03f }),
                        juce::Justification::centred, false);
        };
        g.setColour (juce::Colours::white.withAlpha (typed * (1.f - merge) * ink));
        letter ("L", centre.x - offset);
        letter ("R", centre.x + offset);
        g.setColour (juce::Colours::white.withAlpha (typed * merge * ink));
        letter ("L+R", centre.x);
        
        // annotation off to the side
        g.setColour (juce::Colours::white.withAlpha (0.7f * ink));
        typeOn (g, "SCALE 1:1", typed, centre.x + radius * 0.46f - scaleWidth * 0.5f, centre.y + radius * 0.12f, scaleWidth);
        
        // main label under the circles
        g.setFont (labelFont);
        float labelY = centre.y + circleRadius + size * 0.075f;
        g.setColour (juce::Colours::white.withAlpha ((1.f - merge) * ink));
        typeOn (g, "STEREO", typed, centre.x - stereoWidth * 0.5f, labelY, stereoWidth);
        g.setColour (juce::Colours::white.withAlpha (merge * ink));
        typeOn (g, "MONO", typed, centre.x - monoWidth * 0.5f, labelY, monoWidth);
    }
    
private:
    const juce::Colour blue { 0xff1f4aa0 };
    
    float size = 0.f, radius = 0.f, circleRadius = 0.f, circleOffset = 0.f, thin = 1.f, thick = 1.f;
    float stereoWidth = 0.f, monoWidth = 0.f, scaleWidth = 0.f;
    juce::Point<float> centre;
    juce::Path minorGrid, majorGrid, tickPath, crosshair, hatch;
    std::array<juce::Line<float>, 60> ticks;
    juce::Font labelFont { juce::FontOptions() }, smallFont { juce::FontOptions() };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    
    // a circle drawn clockwise from the top, sweep of the way round
    static void strokeArc (juce::Graphics& g, juce::Point<float> c, float r, float sweep, float width) {
        if (sweep <= 0.f)
            return;
        
        juce::Path arc;
        if (sweep >= 1.f)
            arc.addEllipse (circleBounds (c, r));
        else
            arc.addCentredArc (c.x, c.y, r, r, 0.f, 0.f, juce::MathConstants<float>::twoPi * sweep, true);
        g.strokePath (arc, juce::PathStrokeType (width));
    }
    
    // draws as much of the text as has been typed so far, from a fixed left edge (current font)
    static void typeOn (juce::Graphics& g, const juce::String& text, float typed, float x, float centreY, float width) {
        int count = (int) std::ceil (typed * (float) text.length());
        g.drawText (text.substring (0, count), juce::Rectangle<float> (x, centreY - width, width * 1.2f, width * 2.f),
                    juce::Justification::centredLeft, false);
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlueprintStyle)
};
