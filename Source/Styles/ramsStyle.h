/*
  ==============================================================================

    ramsStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// rams: an off-white face like a 60s radio. a perforated speaker grille in the top half and a
// two-position slide switch below it, with a dark knob that slides from stereo to mono and
// shows a small orange dot when it gets there. the knob can also be grabbed and slid by hand. comes in quietly: the face settles up from a
// little smaller, the grille fills in row by row, then the switch, the knob and the labels
class RamsStyle : public ButtonStyle {
public:
    RamsStyle() {}
    
    // the knob, with a bit of room round it so it's easy to grab
    bool canDrag (juce::Point<float> point, float mono) const override {
        return point.getDistanceFrom (knobAt (mono)) <= knobRadius * 1.6f;
    }
    
    // follows the mouse sideways from wherever the knob was grabbed
    float dragTo (juce::Point<float> start, float startMono, juce::Point<float> now) const override {
        float x = knobAt (startMono).x + (now.x - start.x);
        float along = juce::jlimit (0.f, 1.f, (x - knobLeft) / (knobRight - knobLeft));
        return unsmooth (along);   // paint eases mono into a position, so undo that here
    }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::rams; }
    float buttonRadius() const override { return 0.4f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        // the button calls this every time the style comes back in, so keep everything drawn
        // so far unless the size really changed
        if (bounds == area && size > 0.f)
            return;
        
        area = bounds;
        faceLayer.reset();
        shadowLayer.reset();
        size = bounds.getWidth();
        centre = bounds.getCentre();
        faceRadius = size * 0.4f;
        
        // grille: a square grid of holes, kept inside a circle, top half only
        grilleRows.clear();
        float spacing = size * 0.032f, holeRadius = size * 0.0065f, reach = size * 0.29f;
        float top = centre.y - reach, bottom = centre.y - size * 0.025f;
        for (float y = top + spacing * 0.5f; y < bottom; y += spacing) {
            juce::Path row;
            float dy = y - centre.y;
            for (float dx = -reach; dx <= reach; dx += spacing)
                if (dx * dx + dy * dy < reach * reach)
                    row.addEllipse (circleBounds ({ centre.x + dx, y }, holeRadius));
            if (! row.isEmpty())
                grilleRows.push_back (row);
        }
        
        slot = juce::Rectangle<float> (size * 0.26f, size * 0.052f).withCentre (centre.translated (0.f, size * 0.1f));
        knobRadius = size * 0.034f;
        knobLeft = slot.getX() + slot.getHeight() * 0.5f;
        knobRight = slot.getRight() - slot.getHeight() * 0.5f;
        
        labelFont = BIGMONO::Fonts::albertSans().withHeight (size * 0.034f);
        
        // melatonin shadows are blurred once and reused, even as the knob slides about. its radius
        // is tighter than juce::DropShadow's for the same number, so these are wider and lighter
        // to match the softer look the JUCE ones had
        faceShadow.setRadius (size * 0.075f).setOffset (0.f, size * 0.012f);
        knobShadow.setRadius (size * 0.022f).setOffset (0.f, size * 0.004f);
        labelY = slot.getBottom() + size * 0.045f;
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float face = easeOut (stage (presence, 0.f, 0.4f));
        float grilleIn = stage (presence, 0.2f, 0.65f);
        float slotIn = easeOut (stage (presence, 0.45f, 0.7f));
        float knobIn = easeOutBack (stage (presence, 0.6f, 0.85f));
        float labels = stage (presence, 0.75f, 1.f);
        float slide = smooth (mono);
        
        // screen pixels per point, taken before the zoom so the zoom doesn't redraw anything
        float pixelScale = CachedLayer::pixelScaleOf (g);
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.88f + 0.12f * face) * (isDown ? 0.98f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        if (face >= 1.f && grilleIn >= 1.f) {
            // settled: the face, its shadow and the grille only change on hover, so they're
            // drawn once (for each hover look) and reused while the knob moves
            faceLayer.draw (g, area, isOver ? 1 : 0, [&] (juce::Graphics& lg) {
                faceShadow.setOpacity (0.3f);
                faceShadow.render (lg, facePath());
                drawFace (lg, 1.f, 1.f, isOver);
            }, 1.f, pixelScale);
        } else {
            // coming in or going out: the shadow is stored once and faded, the face and grille
            // are drawn straight in as they build
            shadowLayer.draw (g, area, 1, [&] (juce::Graphics& lg) {
                faceShadow.setOpacity (0.3f);
                faceShadow.render (lg, facePath());
            }, face, pixelScale);
            drawFace (g, face, grilleIn, isOver);
        }
        
        // switch slot opens out sideways from the middle
        if (slotIn > 0.f) {
            auto s = slot.withSizeKeepingCentre (juce::jmax (slot.getHeight(), slot.getWidth() * slotIn), slot.getHeight());
            float corner = s.getHeight() * 0.5f;
            g.setColour (slotColour.withAlpha (slotIn));
            g.fillRoundedRectangle (s, corner);
            g.setColour (rim.darker (0.15f).withAlpha (slotIn));
            g.drawRoundedRectangle (s.reduced (size * 0.002f), corner, juce::jmax (1.f, size * 0.003f));
        }
        
        // knob drops into place, then slides across for mono
        if (knobIn > 0.f) {
            auto knob = knobAt (mono);
            float r = knobRadius * knobIn;
            juce::Path knobPath;
            knobPath.addEllipse (circleBounds (knob, r));
            knobShadow.render (g, knobPath);
            g.setColour (isOver ? knobColour.brighter (0.075f) : knobColour);
            g.fillPath (knobPath);
            
            // orange dot on the knob once it's at mono
            float dot = stage (mono, 0.5f, 1.f);
            if (dot > 0.f) {
                g.setColour (orange.withAlpha (dot));
                g.fillEllipse (circleBounds (knob, r * 0.32f * (0.6f + 0.4f * dot)));
            }
        }
        
        // labels under each end, the chosen one darker
        if (labels > 0.f) {
            g.setFont (labelFont);
            auto label = [&] (const juce::String& text, float x, float chosen) {
                g.setColour (labelGrey.interpolatedWith (knobColour, chosen).withAlpha (labels));
                g.drawText (text, juce::Rectangle<float> (size * 0.2f, size * 0.05f).withCentre ({ x, labelY }),
                            juce::Justification::centred, false);
            };
            label ("stereo", knobLeft, 1.f - slide);
            label ("mono", knobRight, slide);
        }
    }
    
private:
    const juce::Colour faceColour { 0xffefece5 };
    const juce::Colour faceHover { 0xffece9e1 };
    const juce::Colour rim { 0xffd3cec5 };
    const juce::Colour hole { 0xff8f8a81 };
    const juce::Colour slotColour { 0xffdcd7ce };
    const juce::Colour knobColour { 0xff2b2a28 };
    const juce::Colour labelGrey { 0xffa29d94 };
    const juce::Colour orange { 0xffef6a1f };
    
    float size = 0.f, faceRadius = 0.f, knobRadius = 0.f, knobLeft = 0.f, knobRight = 0.f, labelY = 0.f;
    juce::Point<float> centre;
    juce::Rectangle<float> area, slot;
    std::vector<juce::Path> grilleRows;
    juce::Font labelFont { juce::FontOptions() };
    CachedLayer faceLayer { 2 }, shadowLayer;
    melatonin::DropShadow faceShadow { juce::Colours::black.withAlpha (0.16f), 16 };
    melatonin::DropShadow knobShadow { juce::Colours::black.withAlpha (0.16f), 5 };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    static float unsmooth (float y) { return 0.5f - std::sin (std::asin (1.f - 2.f * y) / 3.f); }
    
    juce::Path facePath() const {
        juce::Path path;
        path.addEllipse (circleBounds (centre, faceRadius));
        return path;
    }
    
    // face with a fine rim, then the grille filling in from the top, a row at a time
    void drawFace (juce::Graphics& g, float face, float grilleIn, bool isOver) const {
        auto faceBounds = circleBounds (centre, faceRadius);
        g.setColour ((isOver ? faceHover : faceColour).withAlpha (face));
        g.fillEllipse (faceBounds);
        g.setColour (rim.withAlpha (face));
        g.drawEllipse (faceBounds.reduced (size * 0.002f), juce::jmax (1.f, size * 0.004f));
        
        int rows = (int) grilleRows.size();
        for (int i = 0; i < rows; ++i) {
            float row = stage (grilleIn, (float) i / (float) rows * 0.7f, (float) i / (float) rows * 0.7f + 0.3f);
            if (row <= 0.f)
                continue;
            g.setColour (hole.withAlpha (row));
            g.fillPath (grilleRows[(size_t) i]);
        }
    }
    
    juce::Point<float> knobAt (float mono) const { return { knobLeft + (knobRight - knobLeft) * smooth (mono), slot.getCentreY() }; }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RamsStyle)
};
