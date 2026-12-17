/*
  ==============================================================================

    monoButton.h
    Created: 21 Jun 2024 6:16:30pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyles.h"

/* ============================================================================== */
// draws whichever style is chosen, and animates both switching styles and stereo/mono.
// the timer only runs while something is moving
class MonoButton : public juce::Button, private juce::Timer {
public:
    MonoButton() : juce::Button ("MonoButton") {
        setClickingTogglesState (true);
        
        styles.push_back (std::make_unique<CleanStyle>());
        styles.push_back (std::make_unique<BlueprintStyle>());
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
    double lastTime = 0.0;
    
    void startAnimating() {
        if (isTimerRunning())
            return;
        
        lastTime = juce::Time::getMillisecondCounterHiRes();
        startTimerHz (60);
    }
    
    void timerCallback() override {
        auto now = juce::Time::getMillisecondCounterHiRes();
        float elapsed = (float) (now - lastTime) * 0.001f;
        lastTime = now;
        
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
        
        repaint();
        
        if (shownStyle == targetStyle && presence >= 1.f && mono == monoTarget)
            stopTimer();
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonoButton)
};
