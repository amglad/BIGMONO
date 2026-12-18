/*
  ==============================================================================

    arrowButton.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Assets.h"

/* ============================================================================== */
// edge strip of the window, only shows its arrow while the mouse is over it
class ArrowButton : public juce::Button {
public:
    ArrowButton (bool pointsRight) : juce::Button (pointsRight ? "NextStyle" : "PreviousStyle"), isRight (pointsRight) {}
    
    ~ArrowButton () {}
    
    void resized() override {
        // the arrow sits in the outer edge strip (37 of the 400 tall window), though the button
        // reaches further in to be easier to hit
        auto bounds = getLocalBounds().toFloat();
        float strip = bounds.getHeight() * (37.f / 400.f);
        bounds = isRight ? bounds.removeFromRight (strip) : bounds.removeFromLeft (strip);
        // sized for a 37 wide strip: the chevron is 7.2 across and 16 tall, nudged 3 in from the
        // window edge
        float unit = bounds.getWidth() / 37.f;
        float w = 7.2f * unit, h = 16.f * unit;
        float x = bounds.getCentreX() + (isRight ? -w : w) * 0.5f + (isRight ? -3.f : 3.f) * unit, y = bounds.getCentreY();
        float tip = isRight ? x + w : x - w;
        
        chevron.clear();
        chevron.startNewSubPath (x, y - h * 0.5f);
        chevron.lineTo (tip, y);
        chevron.lineTo (x, y + h * 0.5f);
        
        stroke = 2.4f * unit;
    }
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        if (! isOver && ! isDown)
            return;
        
        g.setColour (ink.withAlpha (isDown ? 0.9f : 0.55f));
        g.strokePath (chevron, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    
    // dark on a light window, light on a dark one
    static juce::Colour inkFor (juce::Colour background) {
        float t = juce::jlimit (0.f, 1.f, (0.62f - background.getPerceivedBrightness()) / 0.2f);
        return BIGMONO::Colours::arrowDark.interpolatedWith (BIGMONO::Colours::arrowLight, t);
    }
    
    void setBackground (juce::Colour background) {
        auto newInk = inkFor (background);
        if (newInk != ink) {
            ink = newInk;
            repaint();
        }
    }
    
private:
    bool isRight;
    juce::Colour ink { BIGMONO::Colours::arrowDark };
    juce::Path chevron;
    float stroke = 0.f;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArrowButton)
};
