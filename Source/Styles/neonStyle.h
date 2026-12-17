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
        
        needleShape.clear();
        needleShape.startNewSubPath (0.f, needleLength * 0.18f);
        needleShape.lineTo (0.f, -needleLength);
        spriteScale = 0.f;
        still.reset();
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
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        auto boardBounds = juce::Rectangle<float> (radius * 2.f, radius * 2.f).withCentre (centre);
        juce::Path boardPath;
        boardPath.addEllipse (boardBounds);
        
        float scale = juce::jmax (1.f, std::ceil (g.getInternalContext().getPhysicalPixelScaleFactor() * 4.f) / 4.f);
        if (spriteScale != scale)
            makeSprites (scale);
        
        auto turn = juce::AffineTransform::rotation (needleAngle).translated (pivot);
        
        // the whole sign, at a given brightness for the lit tubes
        auto drawSign = [&] (juce::Graphics& sg, float glow) {
            // the board and the unlit glass of the tubes that don't move, drawn once
            backdrop.draw (sg, area, GlowLayer::keyFor ({ board }), [&] (juce::Graphics& bg) {
                // dark backing board, a bit of purple in it, with a soft edge
                juce::ColourGradient backing (backingCentre.withAlpha (board), centre, backingEdge.withAlpha (board),
                                              centre.translated (radius, 0.f), true);
                bg.setGradientFill (backing);
                bg.fillEllipse (boardBounds);
                
                glass (bg, arcPath, pink, tube, board);
                for (auto& t : ticks)
                    glass (bg, t, ice, tube * 0.8f, board);
                glass (bg, stereoWord, blue, wordTube, board);
                glass (bg, monoWord, pink, wordTube, board);
            });
            
            juce::Graphics::ScopedSaveState clip (sg);
            sg.reduceClipRegion (boardPath);
            
            // the arc and ticks: a wide soft bloom, a tighter halo, then the tubes sharp on top,
            // only redrawn while they strike or the hover changes
            auto drawDial = [&] (juce::Graphics& tg, bool forGlow) {
                lightUp (tg, arcPath, pink, tube, lit.arc * hover, forGlow);
                for (int i = 0; i < numTicks; ++i)
                    lightUp (tg, ticks[(size_t) i], ice, tube * 0.8f, lit.ticks[(size_t) i] * hover, forGlow);
            };
            auto key = GlowLayer::keyFor ({ lit.arc, hover, lit.ticks[0], lit.ticks[1], lit.ticks[2], lit.ticks[3],
                                            lit.ticks[4], lit.ticks[5], lit.ticks[6] });
            bloom.draw (sg, area, size * 0.07f, [&] (juce::Graphics& tg) { drawDial (tg, true); }, false, key, 0.4f * glow);
            halo.draw (sg, area, size * 0.018f, [&] (juce::Graphics& tg) { drawDial (tg, false); }, false, key, 0.75f * glow);
            tubes.draw (sg, area, key, [&] (juce::Graphics& tg) { drawDial (tg, false); }, glow);
            
            // the words and the needle are each lit once, glow and all, into their own picture:
            // the words just fade, and the needle's picture is turned to wherever it points
            auto drawSprite = [&] (const Sprite& sprite, float amount, juce::AffineTransform placement) {
                if (amount <= 0.f)
                    return;
                sg.setOpacity (juce::jmin (1.f, amount * hover * glow));
                sg.drawImageTransformed (sprite.image, juce::AffineTransform::scale (1.f / spriteScale)
                                                           .translated (sprite.origin).followedBy (placement));
                sg.setOpacity (1.f);
            };
            drawSprite (stereoSprite, lit.stereo, {});
            drawSprite (monoSprite, lit.mono, {});
            
            // the needle's own unlit glass goes round with it
            sg.setColour (yellow.interpolatedWith (juce::Colours::grey, 0.6f).withAlpha (0.18f * board));
            sg.strokePath (needleShape, rounded (tube), turn);
            drawSprite (needleSprite, lit.needle, turn);
        };
        
        // while nothing's switching, the whole sign is one stored picture (redrawn only when a tube
        // strikes, stutters or the hover changes) and the hum just dims it. while the needle is
        // moving it's drawn live, which only turns the needle's picture: nothing gets re-blurred
        bool moving = mono > 0.f && mono < 1.f;
        if (moving) {
            drawSign (g, hum);
        }
        else {
            auto key = GlowLayer::keyFor ({ board, hover, needleAngle, lit.arc, lit.needle, lit.stereo, lit.mono,
                                            lit.ticks[0], lit.ticks[1], lit.ticks[2], lit.ticks[3], lit.ticks[4], lit.ticks[5], lit.ticks[6] });
            still.draw (g, area, key, [&] (juce::Graphics& sg) { drawSign (sg, 1.f); }, hum);
        }
        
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
    CachedLayer backdrop, tubes;   // the board and unlit glass, and the lit arc and ticks drawn sharp
    
    // a lit picture of one part of the sign (the words, the needle) with its bloom and halo baked
    // in, drawn once and then only faded or turned
    struct Sprite { juce::Image image; juce::Point<float> origin; };
    Sprite stereoSprite, monoSprite, needleSprite;
    CachedLayer still;   // the whole sign, while nothing is switching
    float spriteScale = 0.f;
    juce::Path needleShape;   // pointing straight up from the pivot, which is at 0, 0
    
    static juce::PathStrokeType rounded (float width) {
        return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    }
    
    // a tube's unlit glass
    void glass (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float board) const {
        g.setColour (c.interpolatedWith (juce::Colours::grey, 0.6f).withAlpha (0.18f * board));
        g.strokePath (p, rounded (width));
    }
    
    // a tube lit up. forGlow also lays a wide, soft stroke under it, so the blur has more light to spread
    void lightUp (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float amount, bool forGlow) const {
        if (amount <= 0.f)
            return;
        if (forGlow) {
            g.setColour (c.withAlpha (0.55f * amount));
            g.strokePath (p, rounded (width * 2.6f));
        }
        g.setColour (c.withAlpha (amount));
        g.strokePath (p, rounded (width));
        // brighter core down the middle of the tube, still clearly its own colour
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.35f).withAlpha (amount));
        g.strokePath (p, rounded (width * 0.5f));
    }
    
    // bloom (wide, 0.4), halo (tight, 0.75) and the sharp tube, the same mix the arc gets
    template <typename DrawFn>
    Sprite litSprite (juce::Rectangle<float> bounds, float scale, DrawFn&& draw) const {
        auto b = bounds.expanded (size * 0.07f * 1.3f);   // enough for the wide blur to fade out
        int w = juce::jmax (1, juce::roundToInt (b.getWidth() * scale)), h = juce::jmax (1, juce::roundToInt (b.getHeight() * scale));
        auto layer = [&] (bool forGlow) {
            juce::Image image (juce::Image::ARGB, w, h, true);
            juce::Graphics lg (image);
            lg.addTransform (juce::AffineTransform::translation (-b.getX(), -b.getY()).scaled (scale));
            draw (lg, forGlow);
            return image;
        };
        auto glowSource = layer (true);
        auto sharp = layer (false);
        melatonin::CachedBlur wide ((size_t) juce::jmax (1, juce::roundToInt (size * 0.07f * scale)));
        melatonin::CachedBlur tight ((size_t) juce::jmax (1, juce::roundToInt (size * 0.018f * scale)));
        
        Sprite sprite { juce::Image (juce::Image::ARGB, w, h, true), b.getTopLeft() };
        juce::Graphics sg (sprite.image);
        sg.setOpacity (0.4f);
        sg.drawImageAt (wide.render (glowSource), 0, 0);
        sg.setOpacity (0.75f);
        sg.drawImageAt (tight.render (sharp), 0, 0);
        sg.setOpacity (1.f);
        sg.drawImageAt (sharp, 0, 0);
        return sprite;
    }
    
    void makeSprites (float scale) {
        spriteScale = scale;
        stereoSprite = litSprite (stereoWord.getBounds(), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUp (g, stereoWord, blue, wordTube * 1.6f, 1.f, forGlow);
        });
        monoSprite = litSprite (monoWord.getBounds(), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUp (g, monoWord, pink, wordTube * 1.6f, 1.f, forGlow);
        });
        needleSprite = litSprite (needleShape.getBounds().expanded (size * 0.02f), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUp (g, needleShape, yellow, tube, 1.f, forGlow);
            float r = size * 0.02f;
            g.setColour (yellow.interpolatedWith (juce::Colours::white, 0.3f));
            g.fillEllipse (juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre ({}));
        });
    }
    
    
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
