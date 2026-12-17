/*
  ==============================================================================

    splitStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// split: clean dark alternative to the default. a charcoal disc with a ring in two halves,
// L on the left and R on the right, with gaps top and bottom. mono turns the ring a quarter
// and closes the gaps into one mint ring, and the label slides up to the new word. comes in
// by popping up, then each half of the ring grows out from its middle, then the label
class SplitStyle : public ButtonStyle {
public:
    SplitStyle() {}
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::split; }
    
    void resized (juce::Rectangle<float> bounds) override {
        size = bounds.getWidth();
        centre = bounds.getCentre();
        discRadius = size * 0.38f;
        ringRadius = size * 0.3f;
        ringWidth = size * 0.022f;
        labelFont = BIGMONO::Fonts::albertSans().withHeight (size * 0.055f);
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float pop = easeOutBack (stage (presence, 0.f, 0.6f));
        float fade = stage (presence, 0.f, 0.25f);
        float grow = easeOut (stage (presence, 0.3f, 0.85f));
        float label = stage (presence, 0.6f, 1.f);
        float join = smooth (mono);
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.75f + 0.25f * pop) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        g.setColour ((isOver ? discHover : disc).withAlpha (fade));
        g.fillEllipse (circleBounds (centre, discRadius));
        
        // each half grows out from its middle; the gaps close and the ring turns for mono
        if (grow > 0.f) {
            const float pi = juce::MathConstants<float>::pi;
            float half = (pi * 5.f / 12.f + pi / 12.f * join) * grow;   // 75 degrees each side of the middle, up to 90
            float turn = pi * 0.5f * join;
            juce::PathStrokeType stroke (ringWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            g.setColour (grey.interpolatedWith (mint, join).withAlpha (fade));
            for (float middle : { pi * 1.5f, pi * 0.5f }) {
                juce::Path arc;
                arc.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.f, middle + turn - half, middle + turn + half, true);
                g.strokePath (arc, stroke);
            }
        }
        
        // label slides up and out as the new one slides up into place
        if (label > 0.f) {
            g.setFont (labelFont);
            float lift = size * 0.04f;
            auto box = juce::Rectangle<float> (ringRadius * 1.6f, size * 0.08f).withCentre (centre);
            g.setColour (juce::Colours::white.withAlpha (label * (1.f - join) * (1.f - join)));
            g.drawText ("stereo", box.translated (0.f, -lift * join), juce::Justification::centred, false);
            g.setColour (juce::Colours::white.withAlpha (label * join * join));
            g.drawText ("mono", box.translated (0.f, lift * (1.f - join)), juce::Justification::centred, false);
        }
    }
    
private:
    const juce::Colour disc { 0xff18181a };
    const juce::Colour discHover { 0xff202023 };
    const juce::Colour grey { 0xff5c5c63 };
    const juce::Colour mint { 0xff45d6a2 };
    
    float size = 0.f, discRadius = 0.f, ringRadius = 0.f, ringWidth = 1.f;
    juce::Point<float> centre;
    juce::Font labelFont { juce::FontOptions() };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitStyle)
};
