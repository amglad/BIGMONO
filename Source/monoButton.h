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
#include "Styles/splitStyle.h"
#include "Styles/neonStyle.h"
#include "Styles/blueprintStyle.h"
#include "Styles/radarStyle.h"
#include "Styles/ramsStyle.h"
#include "Styles/eamesStyle.h"
#include "Styles/clusterStyle.h"
#include "Styles/retroMacStyle.h"
#include "Styles/scopeStyle.h"
#include "Styles/railwayClockStyle.h"
#include "Styles/crayonStyle.h"

/* ============================================================================== */
// draws whichever style is chosen, and animates both switching styles and stereo/mono.
// steps once per display refresh (up to MAX_FPS, 120 by default), but only while something
// is moving or an ambient style is showing - otherwise each refresh just returns
class MonoButton : public juce::Button {
public:
    // scope is the processor's output, for the styles that draw the audio (can be null)
    explicit MonoButton (const ScopeBuffer* scope = nullptr) : juce::Button ("MonoButton") {
        setClickingTogglesState (true);
        styles = makeStyles (scope);
    }
    
    // every style, in order. the style picker grid makes its own set for its previews
    static std::vector<std::unique_ptr<ButtonStyle>> makeStyles (const ScopeBuffer* scope) {
        std::vector<std::unique_ptr<ButtonStyle>> list;
        list.push_back (std::make_unique<CleanStyle>());
        list.push_back (std::make_unique<SplitStyle>());
        list.push_back (std::make_unique<BlueprintStyle>());
        list.push_back (std::make_unique<RadarStyle>());
        list.push_back (std::make_unique<NeonStyle>());
        list.push_back (std::make_unique<RamsStyle>());
        list.push_back (std::make_unique<EamesStyle>());
        list.push_back (std::make_unique<ScopeStyle> (scope));
        list.push_back (std::make_unique<RailwayClockStyle>());
        list.push_back (std::make_unique<ClusterStyle>());
        list.push_back (std::make_unique<RetroMacStyle>());
        list.push_back (std::make_unique<CrayonStyle>());
        return list;
    }
    
    ~MonoButton () {}
    
    int getNumStyles() const noexcept { return (int) styles.size(); }
    int getStyle() const noexcept { return targetStyle; }
    
    // the window colour behind the button: eases from one style's colour to the next as they
    // swap. onBackgroundChanged is called whenever it moves
    juce::Colour getBackground() const noexcept { return background; }
    std::function<void()> onBackgroundChanged;
    
    // current style animates out, then the new one animates in
    void setStyle (int index) {
        targetStyle = juce::jlimit (0, getNumStyles() - 1, index);
        backgroundFrom = background;
        backgroundTo = styles[(size_t) targetStyle]->backgroundColour();
        backgroundMix = 0.f;
        
        // no animation while the editor is still opening
        if (! isShowing()) {
            shownStyle = targetStyle;
            presence = 1.f;
            setBackground (backgroundTo);
            backgroundMix = 1.f;
            styles[(size_t) shownStyle]->resized (square);
            repaint();
            return;
        }
        
        startAnimating();
    }
    
    // skips the current style's exit: the new style starts its entrance straight away, on its
    // own window colour (used by the style picker grid, where that colour was already showing)
    void enterStyle (int index) {
        targetStyle = shownStyle = juce::jlimit (0, getNumStyles() - 1, index);
        backgroundTo = backgroundFrom = styles[(size_t) targetStyle]->backgroundColour();
        backgroundMix = 1.f;
        setBackground (backgroundTo);
        styles[(size_t) shownStyle]->resized (square);
        
        presence = isShowing() ? 0.f : 1.f;
        unsteppedSeconds = 0.f;
        repaint();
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
        return square.getCentre().getDistanceFrom ({ (float) x, (float) y }) <= square.getWidth() * styles[(size_t) shownStyle]->buttonRadius();
    }
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        // ambient styles keep it stepping once they're on screen
        if (styles[(size_t) shownStyle]->isAmbient())
            startAnimating();
        
        auto start = juce::Time::getMillisecondCounterHiRes();
        styles[(size_t) shownStyle]->paint (g, presence, mono, isOver, isDown);
        lastPaintStart = start;
        lastPaintMs = juce::Time::getMillisecondCounterHiRes() - start;
    }
    
    // some styles have a part you can drag (like a switch knob). grabbing it drags instead of
    // clicking; anywhere else, or a grab that barely moves, still toggles as a normal click
    void mouseMove (const juce::MouseEvent& e) override {
        setMouseCursor (canDragAt (e.position) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        juce::Button::mouseMove (e);
    }
    
    void mouseDown (const juce::MouseEvent& e) override {
        dragging = canDragAt (e.position);
        if (! dragging) {
            juce::Button::mouseDown (e);
            return;
        }
        
        dragStart = e.position;
        dragStartMono = mono;
        dragMoved = false;
    }
    
    void mouseDrag (const juce::MouseEvent& e) override {
        if (! dragging) {
            juce::Button::mouseDrag (e);
            return;
        }
        
        if (e.position.getDistanceFrom (dragStart) > 3.f)
            dragMoved = true;
        
        if (dragMoved) {
            mono = styles[(size_t) shownStyle]->dragTo (dragStart, dragStartMono, e.position);
            repaint();
        }
    }
    
    void mouseUp (const juce::MouseEvent& e) override {
        if (! dragging) {
            juce::Button::mouseUp (e);
            return;
        }
        
        dragging = false;
        
        // a grab that didn't go anywhere is just a click; otherwise land on whichever side it's
        // nearer, and the usual animation carries it the rest of the way
        bool toMono = dragMoved ? mono >= 0.5f : ! getToggleState();
        if (toMono != getToggleState())
            setToggleState (toMono, juce::sendNotificationSync);   // tells the MONO parameter too
        
        startAnimating();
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
    juce::Colour background { BIGMONO::Colours::background }, backgroundFrom { background }, backgroundTo { background };
    float backgroundMix = 1.f;
    
    void setBackground (juce::Colour c) {
        if (c == background)
            return;
        background = c;
        if (onBackgroundChanged)
            onBackgroundChanged();
    }
    float unsteppedSeconds = 0.f;                     // time since the last step, while frames are skipped
    double lastPaintStart = 0.0, lastPaintMs = 0.0;
    bool dragging = false, dragMoved = false;
    juce::Point<float> dragStart;
    float dragStartMono = 0.f;
    
    bool canDragAt (juce::Point<float> p) const {
        return shownStyle == targetStyle && presence >= 1.f && styles[(size_t) shownStyle]->canDrag (p, mono);
    }
    
    void startAnimating() { animating = true; }
    
    void onFrame() {
        if (! animating)
            return;
        
        // if a style is slow to draw (a huge window, a debug build) it gets fewer frames rather
        // than eating the host's whole UI thread: painting takes at most about 70% of it
        unsteppedSeconds += (float) vBlank.getFrameSeconds();
        if (juce::Time::getMillisecondCounterHiRes() - lastPaintStart < lastPaintMs * 1.4)
            return;
        
        float elapsed = juce::jmin (unsteppedSeconds, 0.1f);
        unsteppedSeconds = 0.f;
        
        // leaving takes 0.25s, coming in takes as long as the style asks (0.5s unless it says otherwise)
        if (shownStyle != targetStyle) {
            presence -= elapsed / 0.25f;
            
            if (presence <= 0.f) {
                presence = 0.f;
                shownStyle = targetStyle;
                styles[(size_t) shownStyle]->resized (square);
            }
        }
        else {
            presence = juce::jmin (1.f, presence + elapsed / styles[(size_t) shownStyle]->entranceSeconds());
        }
        
        // stereo/mono change takes 0.2s, unless it's being dragged by hand
        float monoTarget = getToggleState() ? 1.f : 0.f;
        if (! dragging)
            mono += juce::jlimit (-elapsed / 0.2f, elapsed / 0.2f, monoTarget - mono);
        
        // window colour eases across over the whole swap
        if (backgroundMix < 1.f) {
            backgroundMix = juce::jmin (1.f, backgroundMix + elapsed / 0.5f);
            float t = backgroundMix * backgroundMix * (3.f - 2.f * backgroundMix);
            setBackground (backgroundFrom.interpolatedWith (backgroundTo, t));
        }
        
        auto& style = *styles[(size_t) shownStyle];
        style.advance (elapsed);
        
        repaint();
        
        if (shownStyle == targetStyle && presence >= 1.f && mono == monoTarget && backgroundMix >= 1.f && ! style.isAmbient() && ! style.isBusy())
            animating = false;
    }
    
    BIGMONO::UI::CappedVBlank vBlank { this, [this] (double) { onFrame(); } };   // last, so it's destroyed first
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonoButton)
};
