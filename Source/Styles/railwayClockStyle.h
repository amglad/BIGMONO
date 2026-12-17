/*
  ==============================================================================

    railwayClockStyle.h
    Created: 17 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// railway station clock: white face, plain black bar markers, square-ended black hands and
// a red second hand with a round disc at its end. it keeps the real time and moves the way
// those clocks do: the second hand goes round a little faster than a minute, waits at 12 for
// a moment and the minute hand jumps on (with a small bounce) as it sets off again.
// the hour and minute hands are L and R: for mono the minute hand swings over onto the
// hour hand, so the two read as one, and the word under 12 flips from STEREO to MONO.
// comes in with the case growing in, the markers ticking on round the face and the hands
// sweeping from 12 to the time. the face is drawn once, and each hand's shadow is blurred
// once and just turned with it
class RailwayClockStyle : public ButtonStyle {
public:
    RailwayClockStyle() = default;
    
    bool isAmbient() const override { return true; }
    float entranceSeconds() const override { return 0.8f; }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::railwayClock; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        caseRadius = size * 0.42f;
        faceRadius = size * 0.375f;
        float r = faceRadius;
        
        hourHand = bar (0.24f * r, -0.64f * r, 0.105f * r, 0.085f * r);
        minuteHand = bar (0.24f * r, -0.92f * r, 0.085f * r, 0.062f * r);
        secondHand = bar (0.3f * r, -0.6f * r, 0.022f * r, 0.022f * r);
        secondHand.addEllipse (circle ({ 0.f, -0.62f * r }, 0.08f * r));
        secondHand.addEllipse (circle ({}, 0.035f * r));
        
        auto labelCentre = juce::Point<float> (centre.x, centre.y - 0.4f * r);
        stereoText = fitText (createTextPath ("STEREO", BIGMONO::Fonts::albertSans()), 0.36f * r, labelCentre);
        monoText = fitText (createTextPath ("MONO", BIGMONO::Fonts::albertSans()), 0.27f * r, labelCentre);
        labelHeight = stereoText.getBounds().getHeight();
        labelClip = stereoText.getBounds().expanded (0.1f * r, labelHeight * 0.4f).withCentre (labelCentre);
        
        caseShadow.setRadius (size * 0.05f).setOffset (0.f, size * 0.012f);
        
        face.reset();
        glass.reset();
        for (auto& s : shadows)
            s = {};
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float caseIn = stage (presence, 0.f, 0.35f);
        float marks = stage (presence, 0.15f, 0.6f);
        float handsIn = easeOutBack (stage (presence, 0.4f, 0.85f));
        float secondIn = stage (presence, 0.7f, 1.f);
        float label = stage (presence, 0.55f, 0.9f);
        float merge = easeOut (mono);
        
        juce::Graphics::ScopedSaveState state (g);
        float grow = 0.85f + 0.15f * easeOutBack (caseIn);
        if (isDown)
            grow *= 0.98f;
        g.addTransform (juce::AffineTransform::scale (grow, grow, centre.x, centre.y));
        
        bool fading = caseIn < 1.f;
        if (fading)
            g.beginTransparencyLayer (caseIn);
        
        face.draw (g, area, GlowLayer::keyFor ({ marks, isOver ? 1.f : 0.f }), [&] (juce::Graphics& lg) { drawFace (lg, marks, isOver); });
        drawLabel (g, label, merge);
        
        // where the hands are now, from the clock on this computer
        auto now = juce::Time::getCurrentTime();
        float seconds = (float) now.getSeconds() + (float) now.getMilliseconds() * 0.001f;
        float minutes = (float) now.getMinutes(), hours = (float) (now.getHours() % 12);
        
        // the minute hand jumps on as the second hand leaves 12, overshoots a touch and settles
        float bounce = 0.3f * std::exp (-seconds * 16.f) * std::sin (seconds * 40.f);
        float twoPi = juce::MathConstants<float>::twoPi;
        float minuteAngle = twoPi * (minutes + bounce) / 60.f;
        float hourAngle = twoPi * (hours + (minutes + bounce) / 60.f) / 12.f;
        float secondAngle = twoPi * juce::jmin (1.f, seconds / sweepSeconds);
        
        // mono: the minute hand swings the short way round onto the hour hand
        float toHour = std::remainder (hourAngle - minuteAngle, twoPi);
        minuteAngle += toHour * merge;
        
        drawHand (g, 0, hourHand, hourAngle * handsIn, juce::Colour (0xff141414), size * 0.008f, handsIn > 0.f ? 1.f : 0.f);
        drawHand (g, 1, minuteHand, minuteAngle * handsIn, juce::Colour (0xff141414), size * 0.011f, handsIn > 0.f ? 1.f : 0.f);
        
        g.setColour (juce::Colour (0xff141414));
        if (handsIn > 0.f)
            g.fillEllipse (circle (centre, 0.06f * faceRadius));
        
        drawHand (g, 2, secondHand, secondAngle * secondIn, red, size * 0.016f, secondIn);
        
        // dome of the glass over everything
        glass.draw (g, circle (centre, faceRadius + 1.f), 1, [&] (juce::Graphics& lg) { drawGlass (lg); });
        
        if (fading)
            g.endTransparencyLayer();
    }
    
private:
    const juce::Colour red { 0xffd62218 };
    static constexpr float sweepSeconds = 58.5f;   // once round, then a pause at 12
    
    float size = 0.f, caseRadius = 0.f, faceRadius = 0.f, labelHeight = 0.f;
    juce::Rectangle<float> area, labelClip;
    juce::Point<float> centre;
    juce::Path hourHand, minuteHand, secondHand, stereoText, monoText;
    
    CachedLayer face, glass;
    melatonin::DropShadow caseShadow { juce::Colours::black.withAlpha (0.35f), 14 };
    
    // each hand's shadow, blurred once pointing at 12
    struct Sprite { juce::Image image; float scale = 0.f; juce::Point<float> origin; };
    std::array<Sprite, 3> shadows;
    
    static juce::Rectangle<float> circle (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    
    // a straight tapered bar about the centre, pointing up, from `tail` (below) to `tip` (above)
    static juce::Path bar (float tail, float tip, float tailWidth, float tipWidth) {
        juce::Path p;
        p.startNewSubPath (-tailWidth * 0.5f, tail);
        p.lineTo (tailWidth * 0.5f, tail);
        p.lineTo (tipWidth * 0.5f, tip);
        p.lineTo (-tipWidth * 0.5f, tip);
        p.closeSubPath();
        return p;
    }
    
    void drawFace (juce::Graphics& g, float marks, bool isOver) {
        // case: a satin black ring with a soft shadow under it
        juce::Path rim;
        rim.addEllipse (circle (centre, caseRadius));
        caseShadow.render (g, rim);
        
        juce::ColourGradient body (juce::Colour (0xff4a4c50), centre.translated (0.f, -caseRadius), juce::Colour (0xff121314), centre.translated (0.f, caseRadius), false);
        g.setGradientFill (body);
        g.fillPath (rim);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawEllipse (circle (centre, caseRadius - 0.75f), 1.f);
        g.setColour (juce::Colour (0xff0b0b0c));
        g.fillEllipse (circle (centre, faceRadius + size * 0.008f));
        
        // white face, a little warmer round the edge
        juce::ColourGradient paper (juce::Colour (isOver ? 0xffffffff : 0xfffbfbf8), centre, juce::Colour (0xffe9e7e1),
                                    centre.translated (faceRadius, 0.f), true);
        g.setGradientFill (paper);
        g.fillEllipse (circle (centre, faceRadius));
        
        // markers tick on round the face, starting at 12
        g.setColour (juce::Colour (0xff141414));
        float r = faceRadius;
        for (int i = 0; i < 60; ++i) {
            if ((float) i / 60.f >= marks)
                break;
            bool hour = i % 5 == 0;
            auto mark = hour ? juce::Rectangle<float> (0.07f * r, 0.24f * r).withCentre ({ 0.f, -0.82f * r })
                             : juce::Rectangle<float> (0.024f * r, 0.075f * r).withCentre ({ 0.f, -0.905f * r });
            juce::Path p;
            p.addRectangle (mark);
            g.fillPath (p, juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi * (float) i / 60.f).translated (centre));
        }
    }
    
    void drawLabel (juce::Graphics& g, float label, float merge) const {
        if (label <= 0.f)
            return;
        
        // the word flips over like a card: stereo rolls up and out as mono rolls up into place
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (labelClip.toNearestInt());
        float roll = labelHeight * 1.4f;
        g.setColour (juce::Colour (0xff141414).withAlpha (label * (1.f - merge)));
        g.fillPath (stereoText, juce::AffineTransform::translation (0.f, -roll * merge));
        g.setColour (juce::Colour (0xff141414).withAlpha (label * merge));
        g.fillPath (monoText, juce::AffineTransform::translation (0.f, roll * (1.f - merge)));
    }
    
    // a hand turned to its angle, over its blurred shadow. `lift` is how far the shadow falls
    // (further for the hands that sit higher off the face)
    void drawHand (juce::Graphics& g, int index, const juce::Path& hand, float angle, juce::Colour colour, float lift, float alpha) {
        if (alpha <= 0.f)
            return;
        
        auto& sprite = shadows[(size_t) index];
        float scale = juce::jmax (1.f, std::ceil (g.getInternalContext().getPhysicalPixelScaleFactor() * 4.f) / 4.f);
        if (! sprite.image.isValid() || sprite.scale != scale)
            makeShadow (sprite, hand, scale);
        
        g.setOpacity (0.32f * alpha);
        g.drawImageTransformed (sprite.image, juce::AffineTransform::scale (1.f / scale).translated (sprite.origin)
                                                  .rotated (angle).translated (centre.translated (lift * 0.5f, lift)));
        g.setOpacity (1.f);
        
        g.setColour (colour.withMultipliedAlpha (alpha));
        g.fillPath (hand, juce::AffineTransform::rotation (angle).translated (centre));
    }
    
    void makeShadow (Sprite& sprite, const juce::Path& hand, float scale) {
        // just big enough for the hand and its blur, so turning it each frame stays cheap
        auto bounds = hand.getBounds().expanded (size * 0.012f * 3.f);
        juce::Image sharp (juce::Image::ARGB, juce::jmax (1, juce::roundToInt (bounds.getWidth() * scale)),
                           juce::jmax (1, juce::roundToInt (bounds.getHeight() * scale)), true);
        {
            juce::Graphics sg (sharp);
            sg.addTransform (juce::AffineTransform::translation (-bounds.getX(), -bounds.getY()).scaled (scale));
            sg.setColour (juce::Colours::black);
            sg.fillPath (hand);
        }
        melatonin::CachedBlur blur ((size_t) juce::jmax (1, juce::roundToInt (size * 0.012f * scale)));
        sprite.image = blur.render (sharp).createCopy();
        sprite.scale = scale;
        sprite.origin = bounds.getTopLeft();
    }
    
    // domed glass: a soft highlight top left, and the face darkening a little under the rim
    void drawGlass (juce::Graphics& g) const {
        auto faceArea = circle (centre, faceRadius);
        juce::ColourGradient edge (juce::Colours::transparentBlack, centre, juce::Colours::black.withAlpha (0.14f),
                                   centre.translated (faceRadius, 0.f), true);
        edge.addColour (0.82, juce::Colours::transparentBlack);
        g.setGradientFill (edge);
        g.fillEllipse (faceArea);
        
        juce::Path shine;
        shine.addPieSegment (faceArea.reduced (faceRadius * 0.04f), -1.75f, -0.15f, 0.82f);
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.28f), centre.translated (-faceRadius * 0.5f, -faceRadius * 0.7f),
                                    juce::Colours::white.withAlpha (0.f), centre.translated (0.f, -faceRadius * 0.1f), false);
        g.setGradientFill (sheen);
        g.fillPath (shine);
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RailwayClockStyle)
};
