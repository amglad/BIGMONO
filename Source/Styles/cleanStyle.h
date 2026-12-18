/*
  ==============================================================================

    cleanStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// clean default: flat off-white disc with a thin ring. mono fills it red from the centre.
// comes in by popping up, tracing the ring on from the top, then showing the label
class CleanStyle : public ButtonStyle {
public:
    CleanStyle() {
        stereoText = createTextPath ("stereo");
        monoText = createTextPath ("mono");
    }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::clean; }
    float buttonRadius() const override { return 0.38f; }
    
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
    // the face is the window's own warm off-white, so at rest it's just the ring and the word;
    // hover dims it to a soft grey-white. ring and text stay neutral silver-grey
    const juce::Colour face { BIGMONO::Colours::StyleBackgrounds::clean };
    const juce::Colour faceHover { 0xffe7e6e3 };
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
