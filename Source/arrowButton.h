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
        float w = bounds.getWidth() * 0.18f, h = bounds.getWidth() * 0.4f;
        float x = bounds.getCentreX() + (isRight ? -w : w) * 0.5f, y = bounds.getCentreY();
        float tip = isRight ? x + w : x - w;
        
        chevron.clear();
        chevron.startNewSubPath (x, y - h * 0.5f);
        chevron.lineTo (tip, y);
        chevron.lineTo (x, y + h * 0.5f);
        
        stroke = bounds.getWidth() * 0.06f;
    }
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        if (! isOver && ! isDown)
            return;
        
        g.setColour (BIGMONO::Colours::arrow.withAlpha (isDown ? 0.9f : 0.55f));
        g.strokePath (chevron, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    
private:
    bool isRight;
    juce::Path chevron;
    float stroke = 0.f;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArrowButton)
};
