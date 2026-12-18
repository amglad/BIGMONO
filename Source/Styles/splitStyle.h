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
// L on the left and R on the right, with gaps top and bottom. mono spins the halves round
// with a swirl of fading trails behind them, stretching as they go, and they land closed into
// one mint ring; the label swaps over as they pass halfway. stereo spins
// them back apart the other way. the switch runs on its own clock (longer than the button's
// own 0.2s), so it has time to be fun. comes in by popping up, then each half of the ring
// grows out from its middle, then the label
class SplitStyle : public ButtonStyle {
public:
    SplitStyle() {}
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::split; }
    float buttonRadius() const override { return 0.38f; }
    
    // keeps going until the spin has landed
    bool isBusy() const override { return spin != target; }
    
    void advance (float seconds) override {
        spin += juce::jlimit (-seconds / spinSeconds, seconds / spinSeconds, target - spin);
    }
    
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
        
        // the button's own mono value says which way to go; the spin follows on its own clock.
        // while the style is still coming in, it just sits wherever the button is
        // (it sets off the moment the button starts moving, whichever way that is)
        float newTarget = mono > lastMono ? 1.f : (mono < lastMono ? 0.f : (mono >= 1.f ? 1.f : (mono <= 0.f ? 0.f : target)));
        lastMono = mono;
        if (newTarget != target)
            heading = newTarget > target ? 1.f : -1.f;
        target = newTarget;
        if (presence < 1.f)
            spin = target;
        
        float pop = easeOutBack (stage (presence, 0.f, 0.6f));
        float fade = stage (presence, 0.f, 0.25f);
        float grow = easeOut (stage (presence, 0.3f, 0.85f));
        float label = stage (presence, 0.6f, 1.f);
        float p = spin;
        float moving = std::sin (juce::MathConstants<float>::pi * p);   // 0 at rest, 1 mid-spin
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.75f + 0.25f * pop) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        g.setColour ((isOver ? discHover : disc).withAlpha (fade));
        g.fillEllipse (circleBounds (centre, discRadius));
        
        if (grow > 0.f) {
            // a few fading copies trailing behind the halves while they spin, for the swirl
            for (int ghost = 4; ghost >= 1; --ghost) {
                float lag = juce::jlimit (0.f, 1.f, p - heading * 0.045f * (float) ghost);
                float alpha = 0.22f * moving * (1.f - (float) ghost / 5.f);
                if (alpha > 0.001f)
                    drawHalves (g, lag, grow, alpha * fade, ringWidth * (1.f - 0.12f * (float) ghost));
            }
            drawHalves (g, p, grow, fade, ringWidth);
        }
        
        // label swaps as the halves pass halfway: the old word spins down and out, the new one
        // drops in from above
        if (label > 0.f) {
            g.setFont (labelFont);
            // timed off the turn going to mono, so the word changes as the halves visibly swing
            // round; back to stereo it keeps its own timing, which already felt right
            float swap = smooth (stage (heading > 0.f ? easedTurn (p) : p, 0.3f, 0.75f));
            float lift = size * 0.05f;
            auto box = juce::Rectangle<float> (ringRadius * 1.6f, size * 0.08f).withCentre (centre);
            g.setColour (juce::Colours::white.withAlpha (label * (1.f - swap) * (1.f - swap)));
            g.drawText ("stereo", box.translated (0.f, lift * swap), juce::Justification::centred, false);
            g.setColour (juce::Colours::white.withAlpha (label * swap * swap));
            g.drawText ("mono", box.translated (0.f, -lift * (1.f - swap)), juce::Justification::centred, false);
        }
    }
    
private:
    const juce::Colour disc { 0xff18181a };
    const juce::Colour discHover { 0xff1c1c1f };
    const juce::Colour grey { 0xff5c5c63 };
    const juce::Colour mint { 0xff45d6a2 };
    
    static constexpr float spinSeconds = 0.75f;   // how long the switch takes either way
    
    float size = 0.f, discRadius = 0.f, ringRadius = 0.f, ringWidth = 1.f;
    float spin = 0.f, target = 0.f, heading = 1.f, lastMono = 0.f;   // 0 stereo, 1 mono
    juce::Point<float> centre;
    juce::Font labelFont { juce::FontOptions() };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    static float spinOut (float t) { return 1.f - std::pow (1.f - t, 2.6f); }
    
    // how far round the turn is at a point p of the spin. back to stereo it sets off quickly and
    // eases into place; out to mono it ramps in a little more gently first (half a smoothstep
    // mixed in), then eases into place the same way
    float easedTurn (float p) const {
        if (heading < 0.f)
            return 1.f - spinOut (1.f - p);
        return 0.5f * (spinOut (p) + smooth (p));
    }
    
    // the two halves at a point p of the spin (0 stereo, 1 mono)
    void drawHalves (juce::Graphics& g, float p, float grow, float alpha, float width) const {
        const float pi = juce::MathConstants<float>::pi;
        
        // a turn and a quarter on the way to mono, unwinding on the way back
        float eased = easedTurn (p);
        float turn = (pi * 0.5f + pi * 2.f) * eased;
        
        // 50 degrees each side of the middle in stereo, closing to 90 for mono, and stretched out
        // mid-spin like they're being flung round. the length follows the turn itself (not the
        // clock), so the halves are back to size exactly as they come to rest, either way
        float join = smooth (stage (eased, 0.4f, 1.f));
        float half = juce::jmin (pi * 0.5f, pi * 5.f / 18.f + pi * 4.f / 18.f * join + 0.45f * std::sin (pi * eased)) * grow;
        
        juce::PathStrokeType stroke (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (grey.interpolatedWith (mint, join).withAlpha (alpha));
        for (float middle : { pi * 1.5f, pi * 0.5f }) {
            juce::Path arc;
            arc.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.f, middle + turn - half, middle + turn + half, true);
            g.strokePath (arc, stroke);
        }
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SplitStyle)
};
