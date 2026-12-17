/*
  ==============================================================================

    neonStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// neon: a bar sign on a dark purple backing, in cocktail-bar colours. a hot pink tube arc with
// periwinkle tick tubes round it, a warm yellow needle on a pivot, and the words STEREO
// (periwinkle) and MONO (pink) as outlined tubes in the gap at
// the bottom of the arc. the needle rests on the first tick for stereo and swings to the last
// for mono, with a bit of overshoot, while the old word sputters out and the new one buzzes on.
// the unlit glass always shows faintly, like a real sign in daylight. comes in like the sign
// being switched on: the backing fades up, then each tube strikes in turn with a flicker. it
// hums while it sits there: a slight shimmer, and every few seconds one of the tubes stutters,
// like there's a loose connection somewhere
class NeonStyle : public ButtonStyle {
public:
    NeonStyle() {
        stereoText = createTextPath ("STEREO", BIGMONO::Fonts::nexaBold());
        monoText = createTextPath ("MONO", BIGMONO::Fonts::nexaBold());
    }
    
    bool isAmbient() const override { return true; }
    void advance (float seconds) override { time += seconds; }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::neon; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        radius = size * 0.44f;
        tube = size * 0.019f;
        
        // big arc, open at the bottom like a gauge
        arcPath.clear();
        arcPath.addCentredArc (centre.x, centre.y, size * 0.36f, size * 0.36f, 0.f, -arcAngle, arcAngle, true);
        
        // seven tick tubes inside it, one every 45 degrees
        for (int i = 0; i < numTicks; ++i) {
            float angle = -arcAngle + 2.f * arcAngle * (float) i / (float) (numTicks - 1);
            ticks[(size_t) i].clear();
            ticks[(size_t) i].startNewSubPath (centre.getPointOnCircumference (size * 0.27f, angle));
            ticks[(size_t) i].lineTo (centre.getPointOnCircumference (size * 0.31f, angle));
        }
        
        pivot = centre.translated (0.f, -size * 0.02f);
        needleLength = size * 0.2f;
        
        // words as outlined tubes, both at one scale so the letters match
        float wordHeight = size * 0.04f;
        auto fitHeight = [&] (const juce::Path& text, juce::Point<float> at) {
            auto fitted = text;
            float scale = wordHeight / text.getBounds().getHeight();
            fitted.applyTransform (juce::AffineTransform::scale (scale));
            auto b = fitted.getBounds();
            fitted.applyTransform (juce::AffineTransform::translation (at.x - b.getCentreX(), at.y - b.getCentreY()));
            return fitted;
        };
        stereoWord = fitHeight (stereoText, centre.translated (-size * 0.112f, size * 0.3f));
        monoWord = fitHeight (monoText, centre.translated (size * 0.122f, size * 0.3f));
        wordTube = juce::jmax (1.2f, size * 0.006f);
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        // the needle overshoots the way it's heading, whichever way that is
        if (mono > lastMono)
            swingingToMono = true;
        else if (mono < lastMono)
            swingingToMono = false;
        lastMono = mono;
        float swing = swingingToMono ? easeOutBack (mono) : 1.f - easeOutBack (1.f - mono);
        
        float board = stage (presence, 0.f, 0.2f);
        float hover = isOver ? 1.f : 0.94f;
        float hum = 0.97f + 0.02f * std::sin (time * 9.f) + 0.01f * std::sin (time * 23.f);
        
        // how lit each tube is: each strikes in turn as the sign comes on
        Lit lit;
        lit.arc = strike (stage (presence, 0.12f, 0.45f)) * stutter (0);
        for (int i = 0; i < numTicks; ++i)
            lit.ticks[(size_t) i] = strike (stage (presence, 0.3f + 0.04f * (float) i, 0.45f + 0.04f * (float) i)) * stutter (i + 1);
        lit.needle = strike (stage (presence, 0.55f, 0.8f)) * stutter (numTicks + 1);
        float words = strike (stage (presence, 0.7f, 1.f));
        
        // the old word sputters out quickly and the new one buzzes on a moment later,
        // whichever way it's going
        float toMono = swingingToMono ? mono : 1.f - mono;
        float outgoing = words * (1.f - strike (stage (toMono, 0.f, 0.5f)));
        float incoming = words * strike (stage (toMono, 0.3f, 1.f));
        lit.stereo = (swingingToMono ? outgoing : incoming) * stutter (numTicks + 2);
        lit.mono = (swingingToMono ? incoming : outgoing) * stutter (numTicks + 3);
        
        float needleAngle = -needleSweep + 2.f * needleSweep * swing;
        auto tip = pivot.getPointOnCircumference (needleLength, needleAngle);
        auto tail = pivot.getPointOnCircumference (needleLength * 0.18f, needleAngle + juce::MathConstants<float>::pi);
        juce::Path needle;
        needle.startNewSubPath (tail);
        needle.lineTo (tip);
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        auto boardBounds = juce::Rectangle<float> (radius * 2.f, radius * 2.f).withCentre (centre);
        juce::Path boardPath;
        boardPath.addEllipse (boardBounds);
        
        // the board and the unlit glass of every tube only change while the sign comes in or the
        // needle moves, so they're drawn once and reused the rest of the time
        backdrop.draw (g, area, GlowLayer::keyFor ({ board, swing }), [&] (juce::Graphics& bg) {
            // dark backing board, a bit of purple in it, with a soft edge
            juce::ColourGradient backing (backingCentre.withAlpha (board), centre, backingEdge.withAlpha (board),
                                          centre.translated (radius, 0.f), true);
            bg.setGradientFill (backing);
            bg.fillEllipse (boardBounds);
            
            auto glass = [&] (const juce::Path& p, juce::Colour c, float width) {
                bg.setColour (c.interpolatedWith (juce::Colours::grey, 0.6f).withAlpha (0.18f * board));
                bg.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };
            glass (arcPath, pink, tube);
            for (auto& t : ticks)
                glass (t, ice, tube * 0.8f);
            glass (needle, yellow, tube);
            glass (stereoWord, blue, wordTube);
            glass (monoWord, pink, wordTube);
        });
        
        g.saveState();
        g.reduceClipRegion (boardPath);
        
        // then whatever's lit. forGlow also lays a wide, soft stroke under each tube, so the blur
        // has more light to spread
        auto drawLit = [&] (juce::Graphics& tg, bool forGlow, float ink) {
            auto lightUp = [&] (const juce::Path& p, juce::Colour c, float width, float amount) {
                if (amount <= 0.f)
                    return;
                auto rounded = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
                if (forGlow) {
                    tg.setColour (c.withAlpha (0.55f * amount * ink));
                    tg.strokePath (p, rounded (width * 2.6f));
                }
                tg.setColour (c.withAlpha (amount * ink));
                tg.strokePath (p, rounded (width));
                // brighter core down the middle of the tube, still clearly its own colour
                tg.setColour (c.interpolatedWith (juce::Colours::white, 0.35f).withAlpha (amount * ink));
                tg.strokePath (p, rounded (width * 0.5f));
            };
        
            lightUp (arcPath, pink, tube, lit.arc);
            for (int i = 0; i < numTicks; ++i)
                lightUp (ticks[(size_t) i], ice, tube * 0.8f, lit.ticks[(size_t) i]);
            lightUp (stereoWord, blue, wordTube * 1.6f, lit.stereo);
            lightUp (monoWord, pink, wordTube * 1.6f, lit.mono);
            lightUp (needle, yellow, tube, lit.needle);
        
            // pivot cap
            if (lit.needle > 0.f) {
                float r = size * 0.02f;
                tg.setColour (yellow.interpolatedWith (juce::Colours::white, 0.3f).withAlpha (lit.needle * ink));
                tg.fillEllipse (juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (pivot));
            }
        };
        // a wide soft bloom, a tighter halo, then the tubes sharp on top. the glow layers are only
        // redrawn when something about the tubes changes; the hum just dims them as they're drawn
        auto key = GlowLayer::keyFor ({ lit.arc, lit.needle, lit.stereo, lit.mono, swing, hover,
                                        lit.ticks[0], lit.ticks[1], lit.ticks[2], lit.ticks[3], lit.ticks[4], lit.ticks[5], lit.ticks[6] });
        bloom.draw (g, area, size * 0.07f, [&] (juce::Graphics& tg) { drawLit (tg, true, hover); }, false, key, 0.4f * hum);
        halo.draw (g, area, size * 0.018f, [&] (juce::Graphics& tg) { drawLit (tg, false, hover); }, false, key, 0.75f * hum);
        tubes.draw (g, area, key, [&] (juce::Graphics& tg) { drawLit (tg, false, hover); }, hum);
        
        g.restoreState();
        
        // the board's rim catches a little of the light
        g.setColour (pink.withAlpha (0.3f * lit.arc * board));
        g.drawEllipse (boardBounds.reduced (size * 0.004f), juce::jmax (1.f, size * 0.003f));
    }
    
private:
    const juce::Colour backingCentre { 0xff241036 };
    const juce::Colour backingEdge { 0xff0d0616 };
    const juce::Colour pink { 0xffff4fd2 };    // arc and MONO
    const juce::Colour ice { 0xffa8c4ff };     // ticks
    const juce::Colour blue { 0xff8fa8ff };    // STEREO
    const juce::Colour yellow { 0xffffd43c };  // needle
    
    static constexpr int numTicks = 7;
    static constexpr float arcAngle = juce::MathConstants<float>::pi * 0.75f;     // gauge arc, each side of the top
    static constexpr float needleSweep = arcAngle;                                 // needle rests on the end ticks
    
    struct Lit {
        float arc = 0.f, needle = 0.f, stereo = 0.f, mono = 0.f;
        std::array<float, numTicks> ticks {};
    };
    
    float size = 0.f, radius = 0.f, tube = 1.f, wordTube = 1.f, needleLength = 0.f;
    float time = 0.f, lastMono = 0.f;
    bool swingingToMono = true;
    juce::Rectangle<float> area;
    juce::Point<float> centre, pivot;
    juce::Path arcPath, stereoText, monoText, stereoWord, monoWord;
    std::array<juce::Path, numTicks> ticks;
    GlowLayer bloom { 1 }, halo { 1 };
    CachedLayer backdrop, tubes;   // the board and unlit glass, and the lit tubes drawn sharp
    
    // a tube striking: a few flickers, then on. 0 is off, 1 is fully lit
    static float strike (float t) {
        if (t <= 0.f) return 0.f;
        if (t >= 1.f) return 1.f;
        if (t < 0.1f) return 0.6f;
        if (t < 0.25f) return 0.f;
        if (t < 0.35f) return 0.9f;
        if (t < 0.5f) return 0.1f;
        if (t < 0.6f) return 0.7f;
        if (t < 0.7f) return 0.2f;
        return 0.8f + 0.2f * (t - 0.7f) / 0.3f;
    }
    
    // every few seconds one tube (picked in turn) stutters for a moment
    float stutter (int tubeIndex) const {
        const float every = 4.5f, length = 0.35f;
        const int numTubes = numTicks + 4;
        int turn = (int) std::floor (time / every);
        if ((turn * 5) % numTubes != tubeIndex)   // steps through the tubes in a jumbled order
            return 1.f;
        float t = (time - (float) turn * every) / length;
        if (t >= 1.f)
            return 1.f;
        return t < 0.15f ? 0.2f : t < 0.3f ? 1.f : t < 0.5f ? 0.1f : t < 0.6f ? 0.8f : t < 0.75f ? 0.3f : 1.f;
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonStyle)
};
