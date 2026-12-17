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
        auto bounds = getLocalBounds().toFloat();
        // sized for a 37 wide strip: the chevron is 7.2 across and 16 tall
        float w = bounds.getWidth() * (7.2f / 37.f), h = bounds.getWidth() * (16.f / 37.f);
        float x = bounds.getCentreX() + (isRight ? -w : w) * 0.5f, y = bounds.getCentreY();
        float tip = isRight ? x + w : x - w;
        
        chevron.clear();
        chevron.startNewSubPath (x, y - h * 0.5f);
        chevron.lineTo (tip, y);
        chevron.lineTo (x, y + h * 0.5f);
        
        stroke = bounds.getWidth() * (2.4f / 37.f);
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
