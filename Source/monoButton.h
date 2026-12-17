/*
  ==============================================================================

    monoButton.h
    Created: 21 Jun 2024 6:16:30pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "CappedVBlank.h"
#include "Styles/cleanStyle.h"
#include "Styles/blueprintStyle.h"
#include "Styles/radarStyle.h"

/* ============================================================================== */
// draws whichever style is chosen, and animates both switching styles and stereo/mono.
// steps once per display refresh (up to MAX_FPS, 120 by default), but only while something
// is moving or an ambient style is showing - otherwise each refresh just returns
class MonoButton : public juce::Button {
public:
    MonoButton() : juce::Button ("MonoButton") {
        setClickingTogglesState (true);
        
        styles.push_back (std::make_unique<CleanStyle>());
        styles.push_back (std::make_unique<BlueprintStyle>());
        styles.push_back (std::make_unique<RadarStyle>());
    }
    
    ~MonoButton () {}
    
    int getNumStyles() const noexcept { return (int) styles.size(); }
    int getStyle() const noexcept { return targetStyle; }
    
    // current style animates out, then the new one animates in
    void setStyle (int index) {
        targetStyle = juce::jlimit (0, getNumStyles() - 1, index);
        
        // no animation while the editor is still opening
        if (! isShowing()) {
            shownStyle = targetStyle;
            presence = 1.f;
            styles[(size_t) shownStyle]->resized (square);
            repaint();
            return;
        }
        
        startAnimating();
    }
    
    void resized() override {
        // styles always get a square, centred in whatever space the button is given
        float size = (float) juce::jmin (getWidth(), getHeight());
        square = getLocalBounds().toFloat().withSizeKeepingCentre (size, size);
        
        styles[(size_t) shownStyle]->resized (square);
    }
    
    // only the round button responds to the mouse, not the whole window
    bool hitTest (int x, int y) override {
        return square.getCentre().getDistanceFrom ({ (float) x, (float) y }) <= square.getWidth() * 0.38f;
    }
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        // ambient styles keep it stepping once they're on screen
        if (styles[(size_t) shownStyle]->isAmbient())
            startAnimating();
        
        styles[(size_t) shownStyle]->paint (g, presence, mono, isOver, isDown);
    }
    
    // also called when the toggle state changes, from a click or from the parameter
    void buttonStateChanged() override {
        float monoTarget = getToggleState() ? 1.f : 0.f;
        
        if (! isShowing())
            mono = monoTarget;
        else if (mono != monoTarget)
            startAnimating();
    }
    
private:
    std::vector<std::unique_ptr<ButtonStyle>> styles;
    
    juce::Rectangle<float> square;
    int shownStyle = 0, targetStyle = 0;
    float presence = 1.f, mono = 0.f;
    bool animating = false;
    
    void startAnimating() { animating = true; }
    
    void onFrame() {
        if (! animating)
            return;
        
        float elapsed = (float) vBlank.getFrameSeconds();
        
        // leaving takes 0.25s, coming in takes 0.5s
        if (shownStyle != targetStyle) {
            presence -= elapsed / 0.25f;
            
            if (presence <= 0.f) {
                presence = 0.f;
                shownStyle = targetStyle;
                styles[(size_t) shownStyle]->resized (square);
            }
        }
        else {
            presence = juce::jmin (1.f, presence + elapsed / 0.5f);
        }
        
        // stereo/mono change takes 0.2s
        float monoTarget = getToggleState() ? 1.f : 0.f;
        mono += juce::jlimit (-elapsed / 0.2f, elapsed / 0.2f, monoTarget - mono);
        
        auto& style = *styles[(size_t) shownStyle];
        style.advance (elapsed);
        
        repaint();
        
        if (shownStyle == targetStyle && presence >= 1.f && mono == monoTarget && ! style.isAmbient())
            animating = false;
    }
    
    BIGMONO::UI::CappedVBlank vBlank { this, [this] (double) { onFrame(); } };   // last, so it's destroyed first
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonoButton)
};
