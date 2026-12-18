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
// neon: a bar's window sign on a dark purple backing, in cocktail-bar colours. a hot pink ring
// with a periwinkle ring inside it, BIGMONO arched across the top in small warm yellow capitals
// with a little star at each end, and the words "stereo" (periwinkle) and "mono" (pink) in
// script on a slant, with a yellow swash underneath. between the words sit three small
// overlapping rings (OOO): the outer two light up with stereo, the middle one with mono.
// only the word you're on is lit; the other
// sits there as dark glass, like a real sign in daylight. switching, the old word sputters out
// and the new one buzzes on a moment later. comes in like the sign being switched on: the
// backing fades up, then each tube strikes in turn with a flicker. it hums while it sits
// there: a slight shimmer, and every few seconds one of the tubes stutters, like there's a
// loose connection somewhere.
//
// everything is laid out on a 360 x 360 sign (centre 180, 180, backing radius 176), then scaled
// to the button. the lettering is drawn shapes, so no font files are needed: "stereo" and
// "mono" are traced from Neonderthaw and BIGMONO from Tilt Neon (both SIL Open Font License,
// copyright The Neonderthaw Project Authors and The Tilt Project Authors)
class NeonStyle : public ButtonStyle {
public:
    NeonStyle() {
        stereoShape = juce::Drawable::parseSVGPath (stereoPathData());
        monoShape = juce::Drawable::parseSVGPath (monoPathData());
        nameShape = juce::Drawable::parseSVGPath (namePathData());
        
        outerRingShape.addEllipse (180.f - 160.f, 180.f - 160.f, 320.f, 320.f);
        innerRingShape.addEllipse (180.f - 151.f, 180.f - 151.f, 302.f, 302.f);
        
        // a four-point star at each end of BIGMONO, spaced like another letter and turned to
        // follow the arc. they sit a touch further out than the letters' middle, which reads as
        // in line (dead centre on the arc looks low, since the arc is falling away there)
        for (auto at : { juce::Point<float> (99.79f, 80.24f), juce::Point<float> (260.21f, 80.24f) }) {
            const float r = 7.f;
            juce::Path star;
            star.startNewSubPath (at.x, at.y - r);
            star.quadraticTo (at, { at.x + r, at.y });
            star.quadraticTo (at, { at.x, at.y + r });
            star.quadraticTo (at, { at.x - r, at.y });
            star.quadraticTo (at, { at.x, at.y - r });
            star.closeSubPath();
            float turn = std::atan2 (at.y - 180.f, at.x - 180.f) + juce::MathConstants<float>::halfPi;
            starsShape.addPath (star, juce::AffineTransform::rotation (turn, at.x, at.y));
        }
        
        // the swash runs at the same slant as the words, just under mono
        swashShape.startNewSubPath (119.9f, 288.7f);
        swashShape.cubicTo (168.3f, 268.3f, 224.4f, 289.4f, 264.4f, 265.8f);
        
        // three small overlapping rings between the words, like OOO: the outer two light with
        // stereo, the middle one with mono
        outerRingsShape.addEllipse (167.f - 10.f, 189.f - 10.f, 20.f, 20.f);
        outerRingsShape.addEllipse (193.f - 10.f, 189.f - 10.f, 20.f, 20.f);
        middleRingShape.addEllipse (180.f - 10.f, 189.f - 10.f, 20.f, 20.f);
    }
    
    bool isAmbient() const override { return true; }
    void advance (float seconds) override { time += seconds; }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::neon; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        radius = size * 0.44f;
        
        // sign units to the button
        unit = radius / 176.f;
        auto toButton = juce::AffineTransform::translation (-180.f, -180.f).scaled (unit).translated (centre);
        auto place = [&] (const juce::Path& p) { auto placed = p; placed.applyTransform (toButton); return placed; };
        outerRing = place (outerRingShape);
        innerRing = place (innerRingShape);
        name = place (nameShape);
        stars = place (starsShape);
        swash = place (swashShape);
        stereoWord = place (stereoShape);
        monoWord = place (monoShape);
        outerRings = place (outerRingsShape);
        middleRing = place (middleRingShape);
        
        spriteScale = 0.f;
        still.reset();
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        if (mono > lastMono)
            switchingToMono = true;
        else if (mono < lastMono)
            switchingToMono = false;
        lastMono = mono;
        
        float board = stage (presence, 0.f, 0.2f);
        float hover = isOver ? 1.f : 0.94f;
        float hum = 0.97f + 0.02f * std::sin (time * 9.f) + 0.01f * std::sin (time * 23.f);
        
        // how lit each tube is: each strikes in turn as the sign comes on
        Lit lit;
        lit.outer = strike (stage (presence, 0.12f, 0.4f)) * stutter (0);
        lit.inner = strike (stage (presence, 0.18f, 0.46f)) * stutter (1);
        lit.name = strike (stage (presence, 0.28f, 0.55f)) * stutter (2);
        lit.stars = strike (stage (presence, 0.34f, 0.6f)) * stutter (3);
        lit.swash = strike (stage (presence, 0.4f, 0.7f)) * stutter (4);
        float words = strike (stage (presence, 0.55f, 1.f));
        
        // the old word sputters out quickly and the new one buzzes on a moment later,
        // whichever way it's going
        float toMono = switchingToMono ? mono : 1.f - mono;
        float outgoing = words * (1.f - strike (stage (toMono, 0.f, 0.5f)));
        float incoming = words * strike (stage (toMono, 0.3f, 1.f));
        lit.stereo = (switchingToMono ? outgoing : incoming) * stutter (5);
        lit.mono = (switchingToMono ? incoming : outgoing) * stutter (6);
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        auto boardBounds = juce::Rectangle<float> (radius * 2.f, radius * 2.f).withCentre (centre);
        juce::Path boardPath;
        boardPath.addEllipse (boardBounds);
        
        float scale = juce::jmax (1.f, std::ceil (g.getInternalContext().getPhysicalPixelScaleFactor() * 4.f) / 4.f);
        if (spriteScale != scale)
            makeSprites (scale);
        
        // the whole sign, at a given brightness for the lit tubes
        auto drawSign = [&] (juce::Graphics& sg, float glow) {
            // the board and the unlit glass of every tube, drawn once
            backdrop.draw (sg, area, GlowLayer::keyFor ({ board }), [&] (juce::Graphics& bg) {
                // dark backing board, a bit of purple in it, with a soft edge
                juce::ColourGradient backing (backingCentre.withAlpha (board), centre, backingEdge.withAlpha (board),
                                              centre.translated (radius, 0.f), true);
                bg.setGradientFill (backing);
                bg.fillEllipse (boardBounds);
                
                glass (bg, outerRing, pink, outerWidth(), board);
                glass (bg, innerRing, ice, innerWidth(), board);
                glassFill (bg, name, yellow, board);
                glass (bg, stars, yellow, starWidth(), board);
                glass (bg, swash, yellow, swashWidth(), board);
                glassFill (bg, stereoWord, blue, board);
                glassFill (bg, monoWord, pink, board);
                glass (bg, outerRings, blue, smallRingWidth(), board);
                glass (bg, middleRing, pink, smallRingWidth(), board);
            });
            
            juce::Graphics::ScopedSaveState clip (sg);
            sg.reduceClipRegion (boardPath);
            
            // the tubes that are always on: a wide soft bloom, a tighter halo, then the tubes
            // sharp on top, only redrawn while they strike or stutter or the hover changes
            auto drawFrame = [&] (juce::Graphics& tg, bool forGlow) {
                lightUp (tg, outerRing, pink, outerWidth(), lit.outer * hover, forGlow);
                lightUp (tg, innerRing, ice, innerWidth(), lit.inner * hover, forGlow);
                lightUpFill (tg, name, yellow, lit.name * hover, forGlow);
                lightUp (tg, stars, yellow, starWidth(), lit.stars * hover, forGlow);
                lightUp (tg, swash, yellow, swashWidth(), lit.swash * hover, forGlow);
            };
            auto key = GlowLayer::keyFor ({ lit.outer, lit.inner, lit.name, lit.stars, lit.swash, hover });
            bloom.draw (sg, area, size * 0.07f, [&] (juce::Graphics& tg) { drawFrame (tg, true); }, false, key, 0.4f * glow);
            halo.draw (sg, area, size * 0.018f, [&] (juce::Graphics& tg) { drawFrame (tg, false); }, false, key, 0.75f * glow);
            tubes.draw (sg, area, key, [&] (juce::Graphics& tg) { drawFrame (tg, false); }, glow);
            
            // each word and its rings are lit once, glow and all, into their own picture, then just faded
            auto drawSprite = [&] (const Sprite& sprite, float amount) {
                if (amount <= 0.f)
                    return;
                sg.setOpacity (juce::jmin (1.f, amount * hover * glow));
                sg.drawImageTransformed (sprite.image, juce::AffineTransform::scale (1.f / spriteScale).translated (sprite.origin));
                sg.setOpacity (1.f);
            };
            drawSprite (stereoSprite, lit.stereo);
            drawSprite (monoSprite, lit.mono);
        };
        
        // while nothing's switching, the whole sign is one stored picture (redrawn only when a tube
        // strikes, stutters or the hover changes) and the hum just dims it. while the words are
        // switching it's drawn live, which only fades the words' pictures: nothing gets re-blurred
        bool switching = mono > 0.f && mono < 1.f;
        if (switching) {
            drawSign (g, hum);
        }
        else {
            auto key = GlowLayer::keyFor ({ board, hover, lit.outer, lit.inner, lit.name, lit.stars, lit.swash, lit.stereo, lit.mono });
            still.draw (g, area, key, [&] (juce::Graphics& sg) { drawSign (sg, 1.f); }, hum);
        }
        
        // the board's rim catches a little of the light
        g.setColour (pink.withAlpha (0.22f * lit.outer * board));
        g.drawEllipse (boardBounds.reduced (size * 0.004f), juce::jmax (1.f, size * 0.003f));
    }
    
private:
    const juce::Colour backingCentre { 0xff241036 };
    const juce::Colour backingEdge { 0xff0d0616 };
    const juce::Colour pink { 0xffff4fd2 };    // outer ring and mono
    const juce::Colour ice { 0xffa8c4ff };     // inner ring
    const juce::Colour blue { 0xff8fa8ff };    // stereo
    const juce::Colour yellow { 0xffffd43c };  // BIGMONO, stars and swash
    
    struct Lit {
        float outer = 0.f, inner = 0.f, name = 0.f, stars = 0.f, swash = 0.f, stereo = 0.f, mono = 0.f;
    };
    
    float size = 0.f, radius = 0.f, unit = 1.f;
    float time = 0.f, lastMono = 0.f;
    bool switchingToMono = true;
    juce::Rectangle<float> area;
    juce::Point<float> centre;
    
    // the sign's parts in sign units, then placed on the button
    juce::Path outerRingShape, innerRingShape, nameShape, starsShape, swashShape, stereoShape, monoShape, outerRingsShape, middleRingShape;
    juce::Path outerRing, innerRing, name, stars, swash, stereoWord, monoWord, outerRings, middleRing;
    
    // tube widths, in sign units scaled to the button
    float outerWidth() const { return 3.f * unit; }
    float innerWidth() const { return 2.f * unit; }
    float starWidth() const { return 2.f * unit; }
    float swashWidth() const { return 3.5f * unit; }
    float smallRingWidth() const { return 2.5f * unit; }
    
    GlowLayer bloom { 1 }, halo { 1 };
    CachedLayer backdrop, tubes;   // the board and unlit glass, and the lit frame drawn sharp
    
    // a lit picture of one word and its rings, with its bloom and halo baked in, drawn once and then only faded
    struct Sprite { juce::Image image; juce::Point<float> origin; };
    Sprite stereoSprite, monoSprite;
    CachedLayer still;   // the whole sign, while nothing is switching
    float spriteScale = 0.f;
    
    static juce::PathStrokeType rounded (float width) {
        return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    }
    
    static juce::Colour unlit (juce::Colour c, float board) {
        return c.interpolatedWith (juce::Colours::grey, 0.6f).withAlpha (0.2f * board);
    }
    
    // a tube's unlit glass
    void glass (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float board) const {
        g.setColour (unlit (c, board));
        g.strokePath (p, rounded (width));
    }
    
    // the lettering is filled rather than stroked: the letter shapes are already tube-thick
    void glassFill (juce::Graphics& g, const juce::Path& p, juce::Colour c, float board) const {
        g.setColour (unlit (c, board));
        g.fillPath (p);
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
        g.strokePath (p, rounded (width * 0.45f));
    }
    
    void lightUpFill (juce::Graphics& g, const juce::Path& p, juce::Colour c, float amount, bool forGlow) const {
        if (amount <= 0.f)
            return;
        if (forGlow) {
            g.setColour (c.withAlpha (0.55f * amount));
            g.strokePath (p, rounded (2.5f * unit));
        }
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.2f).withAlpha (amount));
        g.fillPath (p);
    }
    
    // bloom (wide, 0.4), halo (tight, 0.75) and the sharp tube, the same mix the frame gets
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
        stereoSprite = litSprite (stereoWord.getBounds().getUnion (outerRings.getBounds()), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUpFill (g, stereoWord, blue, 1.f, forGlow);
            lightUp (g, outerRings, blue, smallRingWidth(), 1.f, forGlow);
        });
        monoSprite = litSprite (monoWord.getBounds().getUnion (middleRing.getBounds()), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUpFill (g, monoWord, pink, 1.f, forGlow);
            lightUp (g, middleRing, pink, smallRingWidth(), 1.f, forGlow);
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
        const int numTubes = 7;
        int turn = (int) std::floor (time / every);
        if ((turn * 3) % numTubes != tubeIndex)   // steps through the tubes in a jumbled order
            return 1.f;
        float t = (time - (float) turn * every) / length;
        if (t >= 1.f)
            return 1.f;
        return t < 0.15f ? 0.2f : t < 0.3f ? 1.f : t < 0.5f ? 0.1f : t < 0.6f ? 0.8f : t < 0.75f ? 0.3f : 1.f;
    }
    
    // the lettering, traced from the fonts and laid out on the 360 x 360 sign

    static const char* stereoPathData()
    {
        return
        "M91.8 171.4Q90.8 171.5 90.6 170.7Q90.6 170.2 90.9 169.7Q93 166.5 93.3 163.2Q93.5 159.9 93 156.8Q92.6 154.6 92.2 152.7Q91.7 150.7 91.4 149.1Q91 146.2 91.6 144.8Q91.8 144.3 93 143.6Q94.1 142.9 95.1 141.8Q96.1 140.8 95.9 139.4Q95.8 138.8 95.4 138.3Q95.2 137.9 94.6 137.5Q94 137.2 93 137.4Q91.9 137.6 90.4 138.5Q88.8 139.4 86.8 141.5Q83.6 144.8 79.2 150Q74.8 155.3 68.8 164.4Q68.5 164.7 68.1 164.8Q67.6 164.9 67.2 164.4Q66.7 163.9 67.1 163.2Q68.2 161.6 70.2 158.4Q72.3 155.2 75.1 151.4Q77.9 147.6 81 144Q84.2 140.5 87.2 138Q90.2 135.5 92.8 135.1Q95.5 134.7 97.1 137.1Q97.4 137.5 97.6 138Q97.7 138.4 97.8 138.9Q98.1 140.8 97 142.7Q95.9 144.7 93.4 146Q93.2 146.9 93.5 148.9Q93.8 150.6 94.2 152.6Q94.7 154.5 94.9 155.5Q95.4 158.4 95.4 161.6Q95.4 164.8 94.1 168.2Q96.9 166.4 99.4 163.7Q101.9 161 103.6 157.5Q103.9 157 104.3 157Q104.8 156.9 105.2 157.4Q105.7 158 105.4 158.6Q103.9 161.7 101.4 164.5Q98.8 167.3 96.3 169.2Q93.7 171.1 91.8 171.4ZM79.7 176.6Q77.2 176.8 75.2 175.4Q73.3 173.9 72.8 171.2Q72.5 169.2 73.2 166.9Q74 164 76 160.2Q78 156.5 80.7 152.9Q83.5 149.2 86.3 146.7Q86.7 146.4 86.9 146.4Q87.8 146.2 88 147.2Q88.1 147.7 87.6 148.1Q84.9 150.5 82.4 154Q79.8 157.5 78 161.1Q76.1 164.7 75.3 167.5Q75 168.4 74.9 169.3Q74.9 170.2 75 170.9Q75.3 172.8 76.7 173.8Q78.1 174.7 79.8 174.4Q82.1 174.1 84.2 171.4Q86.3 168.7 86.2 163.3Q86.2 159.7 86 158.1Q85.9 156.4 85.6 154Q85.4 153 86.4 152.8Q87.5 152.7 87.6 153.7Q87.9 156.3 88.2 160Q88.4 163.7 87.8 167.4Q87.2 171 85.3 173.6Q83.4 176.2 79.7 176.6ZM80.8 182.8Q79.5 183 77.5 183Q75.5 182.9 73.4 182.3Q71.3 181.7 69.7 180.1Q68.1 178.6 67.7 175.9Q67.6 175.5 67.6 175.2Q67.5 174.8 67.5 174.4Q67.5 173.5 68.4 173.4Q69.5 173.2 69.6 174.1Q69.7 174.6 69.7 174.9Q69.7 175.3 69.7 175.5Q70.1 178.1 72 179.3Q73.9 180.5 76.3 180.8Q78.7 181 80.5 180.7Q85.2 180 88.8 178.2Q92.5 176.4 95.1 174.3Q97.6 172.2 98.9 170.6Q99.2 170.2 99.6 170.1Q100.2 170 100.7 170.6Q101.1 171.2 100.6 171.8Q99.2 173.6 96.4 175.9Q93.5 178.2 89.6 180.1Q85.7 182 80.8 182.8ZM126 134.6Q125.4 134.7 124.9 134.2Q124.5 133.7 124.9 133L130.9 123.9Q131.4 123.3 131.2 122.5Q131.1 121.6 130.1 121Q129.1 120.4 128 120.6Q127 120.7 126 121.8Q124.9 123.1 122.8 126.3Q120.7 129.6 118 134.2Q118 134.3 117.8 134.5Q117.5 134.7 117.4 134.7L109.3 136Q108.2 136.1 108.1 135.1Q107.9 134.1 108.9 133.9L116.5 132.7Q119 128.3 121.1 125.1Q123.2 121.9 124.3 120.5Q125.6 118.8 127.7 118.5Q129.7 118.2 131.4 119.2Q133 120.3 133.3 122.1Q133.5 123.6 132.7 124.9Q132.5 125.2 131.5 126.7Q130.6 128.3 129.2 130.3Q127.8 132.3 126.7 134.2Q126.4 134.5 126 134.6ZM104.5 159.1Q103.6 159.3 103.4 158.4Q103.4 158.1 103.8 157.3Q105.9 153.5 108.7 148.5Q111.5 143.4 114.2 137.9Q114.4 137.5 114.9 137.4Q115.5 137.3 115.9 137.8Q116.4 138.3 116 138.9Q113.3 144.4 110.6 149.5Q107.8 154.6 105.4 158.6Q105 159.1 104.5 159.1ZM118 170.1Q114.2 170.7 111.9 168Q111.4 167.2 110.9 166.4Q110.5 165.6 110.3 164.5Q110 162.8 110.5 160.3Q111 157.9 112.6 154.9Q113.4 153.1 115.2 150.1Q116.9 147.2 118.9 143.9Q120.8 140.6 122.2 137.8Q122.2 137.7 122.5 137.5Q1"
        "22.8 137.3 122.9 137.3L131.8 135.9Q132.8 135.7 133 136.7Q133.1 137.8 132.1 137.9L123.8 139.2Q122.4 142 120.6 145.2Q118.7 148.4 117 151.3Q115.3 154.2 114.4 155.9Q113.1 158.7 112.7 160.7Q112.2 162.8 112.5 164.2Q112.7 165.7 113.5 166.6Q115 168.4 117.7 168Q120.4 167.6 122.9 165.3Q125.5 163.1 127.8 159.8Q130.1 156.6 131.9 153.1Q132.1 152.7 132.6 152.6Q133.1 152.5 133.6 153Q134.1 153.4 133.7 154.1Q130.8 160 126.6 164.7Q122.3 169.4 118 170.1ZM115.7 176.7Q111.7 177.4 108.9 175.4Q106.2 173.5 105.7 169.2Q105.5 168.2 106.6 168.1Q107 168 107.4 168.2Q107.8 168.4 107.7 169Q108.1 171.8 110.2 173.6Q112.3 175.3 115.8 174.7Q118.3 174.3 121.3 172.5Q124.3 170.7 127.7 167.3Q127.9 167 128.3 167Q129.3 166.8 129.5 167.8Q129.5 168.3 129.2 168.7Q125.8 172.2 122.3 174.2Q118.8 176.3 115.7 176.7ZM146.3 155.6Q144.4 155.9 143 155.3Q142.3 155.1 142.2 154.5Q142.1 154 142.5 153.6Q142.9 153.2 143.6 153.4Q144.9 153.7 145.9 153.5Q148.1 153.2 150.5 151.5Q152.8 149.8 154.9 147.4Q156.9 144.9 158 142.4Q159.1 139.8 158.8 137.6Q158.1 133.4 153.8 134.1Q149 134.8 145.2 138Q141.5 141.2 138.6 145.5Q135.8 149.8 133.7 154.1Q133.5 154.7 133 154.7Q132.5 154.8 132 154.4Q131.6 153.9 131.9 153.2Q133.9 148.9 136.9 144.3Q139.9 139.8 144 136.3Q148.1 132.9 153.5 132Q156.3 131.6 158.3 132.9Q160.4 134.3 160.8 137.3Q161.3 140 160 143Q158.8 146 156.5 148.8Q154.3 151.5 151.5 153.3Q148.7 155.2 146.3 155.6ZM145.4 165.5Q142.6 166 140.1 164.9Q137.6 163.8 137 160.3Q136.6 157.4 138.1 153.8Q139.7 150.2 142.4 146.7Q145 143.1 148 140.4Q150.9 137.6 153.1 136.5Q153.2 136.5 153.3 136.4Q153.3 136.4 153.4 136.3Q154.5 136.2 154.6 137.3Q154.7 137.9 154.1 138.3Q151.9 139.4 149.2 142.1Q146.5 144.7 144.1 148Q141.6 151.3 140.1 154.4Q138.7 157.6 139.1 160Q139.4 162.2 141.1 163Q142.7 163.8 145.1 163.5Q151.2 162.5 156.9 158.3Q162.6 154.1 166.1 147.6Q166.3 147.1 166.7 147.1Q167.3 147 167.8 147.5Q168.2 148 167.8 148.7Q164.1 155.4 158.1 159.9Q152 164.5 145.4 165.5ZM145.9 171.8Q143.2 172.2 140.3 171.8Q137.4 171.4 135.2 169.8Q133 168.2 132.5 165Q132.3 163.9 133.3 163.7Q134.4 163.6 134.6 164.7Q134.9 166.7 135.8 167.7Q136.8 168.7 138.9 169.3Q140.5 169.8 142.4 169.8Q144.2 169.9 145.6 169.7Q149.4 169.1 152.8 167.1Q156.2 165.1 158.9 162.3Q159.1 162.1 159.5 162Q160.5 161.9 160.7 162.9Q160.8 163.4 160.4 163.8Q157.5 166.8 153.8 168.9Q150.1 171.1 145.9 171.8ZM167.1 149.2Q166.5 149.3 166.1 148.9Q165.7 148.4 166 147.7Q167.9 144.3 169.6 140.2Q171.3 136 172.5 132.5Q173.7 129 174 127.5Q175.1 123.2 177 121.2Q179 119.1 181.1 118.8Q183.3 118.4 185.2 119.7Q187 121 187.4 123.4Q187.6 124.6 187.1 126.6Q186.9 127.3 186.2 127.4Q185.7 127.4 185.3 127.1Q184.9 126.7 185.1 126.1Q185.4 124.7 185.3 123.8Q185 122.4 183.9 121.5Q182.9 120.6 181.4 120.9Q179.9 121.1 178.4 122.8Q176.9 124.5 176 128Q175.6 129.7 174.4 133.2Q173.2 136.8 171.4 141Q169.7 145.1 167.8 148.7Q167.6 149.2 167.1 149.2ZM192.5 157.7Q191.2 157.9 190.2 157.5Q188.2 156.6 187.9 154.5Q187.5 152.2 188.6 149.4Q189.7 146.5 191.1 143.9Q192.6 141.3 193.1 139.9Q193.7 138.4 194.3 136.9Q194.9 135.5 194.6 133.9Q1"
        "94.5 133.1 193.9 132.3Q193.2 131.5 191.5 131.1Q189.7 130.7 186.1 131.3Q185.4 131.4 184.5 131.6Q183.6 131.9 182.5 132.1L182.3 132.1Q181.3 132.2 181.2 131.2Q181 130.2 181.9 130Q182.7 129.8 183.6 129.6Q184.6 129.4 185.4 129.3Q189.4 128.6 192.8 129.3Q196.2 130 196.8 133.3Q197.1 135.3 196 138.1Q194.8 141.9 192.8 145.3Q190.9 148.7 189.9 152.6Q189.9 152.9 189.9 153.2Q189.9 153.5 189.9 153.8Q190.1 155.2 191 155.6Q191.6 155.8 192.2 155.7Q193.7 155.4 195.7 153.6Q197.7 151.8 199.7 149.3Q201.6 146.8 203.2 144.6Q204.7 142.4 205.3 141.4Q205.5 140.9 206 140.9Q206.5 140.8 207 141.3Q207.5 141.8 207.1 142.5Q206.2 144.1 203.6 147.6Q201 151.1 198.1 154.2Q195.2 157.3 192.5 157.7ZM167.8 158.4Q167.2 158.5 166.7 157.9Q166.2 157.4 166.8 156.8Q169.6 152.9 172.1 148.4Q174.5 143.8 176.2 140.1Q177.9 136.4 178.2 134.9Q178.4 134.3 179 134.2Q179.5 134.1 179.9 134.5Q180.3 134.8 180.2 135.5Q179.9 137 178.2 140.8Q176.5 144.7 173.9 149.4Q171.4 154 168.4 158Q168.2 158.3 167.8 158.4ZM188.7 166.1Q185.2 166.7 182.3 165.4Q179.4 164 178.8 159.9Q178.2 156.6 179.5 152.4Q180.7 148.1 182.6 144Q184.4 139.9 186 136.9Q186.2 136.4 186.7 136.3Q187.2 136.3 187.7 136.7Q188.2 137.1 187.8 137.8Q186.4 140.6 184.6 144.6Q182.7 148.5 181.5 152.6Q180.3 156.6 180.8 159.6Q181.3 162.4 183.2 163.5Q185.1 164.6 188 164.1Q191.7 163.6 195.7 160.9Q199.8 158.3 201.7 154.9Q201.9 154.5 202.4 154.4Q202.9 154.3 203.4 154.8Q203.9 155.3 203.5 155.9Q201.2 159.6 197.1 162.5Q192.9 165.5 188.7 166.1ZM219.6 144Q217.8 144.3 216.3 143.7Q215.6 143.4 215.6 142.9Q215.5 142.4 215.9 142Q216.3 141.5 216.9 141.8Q218.3 142.1 219.3 141.9Q221.4 141.6 223.8 139.9Q226.2 138.2 228.2 135.8Q230.2 133.3 231.4 130.7Q232.5 128.1 232.1 126Q231.5 121.8 227.2 122.5Q222.3 123.2 218.6 126.4Q214.8 129.6 212 133.9Q209.1 138.2 207.1 142.5Q206.8 143 206.3 143.1Q205.8 143.2 205.4 142.7Q204.9 142.3 205.2 141.6Q207.3 137.3 210.2 132.7Q213.2 128.1 217.3 124.7Q221.5 121.2 226.8 120.4Q229.6 120 231.7 121.3Q233.7 122.7 234.2 125.7Q234.6 128.4 233.4 131.4Q232.1 134.4 229.8 137.1Q227.6 139.9 224.8 141.7Q222.1 143.6 219.6 144ZM218.8 153.9Q216 154.3 213.5 153.3Q210.9 152.2 210.4 148.7Q209.9 145.8 211.5 142.2Q213.1 138.6 215.7 135.1Q218.4 131.5 221.3 128.7Q224.2 126 226.5 124.9Q226.6 124.9 226.6 124.8Q226.7 124.7 226.8 124.7Q227.8 124.6 228 125.7Q228.1 126.3 227.4 126.7Q225.3 127.8 222.6 130.4Q219.9 133.1 217.4 136.4Q214.9 139.7 213.5 142.8Q212 146 212.4 148.4Q212.8 150.6 214.4 151.4Q216.1 152.2 218.4 151.8Q224.5 150.9 230.2 146.7Q235.9 142.4 239.4 136Q239.7 135.5 240.1 135.5Q240.7 135.4 241.1 135.9Q241.6 136.4 241.2 137.1Q237.5 143.8 231.4 148.3Q225.3 152.9 218.8 153.9ZM219.2 160.1Q216.6 160.6 213.7 160.2Q210.7 159.8 208.5 158.2Q206.3 156.6 205.8 153.4Q205.7 152.3 206.7 152.1Q207.7 152 207.9 153.1Q208.2 155 209.2 156Q210.1 157.1 212.2 157.7Q213.9 158.1 215.7 158.2Q217.6 158.3 218.9 158.1Q222.7 157.5 226.1 155.5Q229.5 153.5 232.3 150.7Q232.4 150.5 232.8 150.4Q233.9 150.2 234 151.3Q234.1 151.8 233.8 152.2Q230.9 155.1 227.1 157.3Q223.4 159.5 219.2 160.1ZM267.1 134Q266"
        ".5 134.1 266 133.7Q265.6 133.2 265.9 132.5Q268.3 127.5 267.6 123.3Q267.1 120.3 265 118.7Q263 117.1 259.4 117.7Q254 118.5 249.7 124Q245.3 129.5 241.1 137.3Q240.8 137.7 240.5 137.7Q240 137.8 239.6 137.2Q239.1 136.7 239.4 136Q242.2 130.8 245.1 126.5Q247.9 122.1 251.3 119.3Q254.7 116.4 258.8 115.7Q264 114.9 266.5 117.1Q269.1 119.2 269.6 122.7Q270 125.2 269.5 128.1Q269 130.9 267.8 133.5Q267.5 134 267.1 134ZM250.6 149.7Q248.5 150 247.1 148.7Q245.6 147.4 245.3 145.1Q244.8 142 246 138Q247.3 134 249.7 130.2Q252.1 126.4 254.9 123.7Q257.8 121.1 260.4 120.7Q261.8 120.4 262 121.5Q262 121.9 261.8 122.3Q261.5 122.7 261 122.7Q258.8 122.8 256.3 125.2Q253.8 127.6 251.6 131.1Q249.4 134.6 248.2 138.3Q246.9 142.1 247.3 144.8Q247.6 146.2 248.2 147Q248.9 147.9 250.3 147.6Q252 147.4 253.6 146Q255.3 144.6 256.6 142.8Q257.9 141.1 258.4 139.6Q258.6 139.1 259.1 139Q259.7 138.9 260.1 139.3Q260.6 139.7 260.3 140.4Q259.6 142.1 258.2 144.1Q256.7 146.2 254.8 147.8Q252.8 149.3 250.6 149.7ZM266.6 138.7Q263.2 139.3 260.4 137.6Q257.6 135.9 257.1 132.5Q256.9 131.2 257 129.8Q257.1 128.3 257.6 126.7Q257.8 126 258.5 125.9Q259 125.8 259.4 126.2Q259.8 126.5 259.6 127.2Q259.2 128.5 259.1 129.7Q259 130.9 259.2 131.9Q259.6 134.7 261.7 135.9Q263.8 137.1 266.4 136.7Q268.6 136.3 270.8 134.8Q273 133.3 274.6 130.5Q274.8 130.1 275.2 130Q275.7 129.9 276.2 130.4Q276.7 130.9 276.4 131.5Q274.5 134.8 271.9 136.5Q269.3 138.3 266.6 138.7ZM251.5 156.2Q247 156.9 243.6 154.4Q240.2 152 239.9 147.9Q239.8 146.9 240.8 146.7Q241.2 146.7 241.6 147Q242 147.3 242 147.8Q242.2 150.5 244.9 152.6Q247.7 154.8 251.2 154.2Q253.6 153.9 256.1 152Q258.5 150.1 260.6 146.3Q260.6 146.3 261.2 145.4Q261.7 144.5 262.4 143.4Q263 142.2 263.2 141.6Q263.5 140.9 264 140.8Q264.5 140.8 264.9 141.2Q265.4 141.6 265.1 142.2Q264.7 143.6 263.9 144.9Q263 146.1 262.4 147.4Q260.1 151.6 257.2 153.6Q254.3 155.7 251.5 156.2Z";
    }

    static const char* monoPathData()
    {
        return
        "M83.2 254.2Q82.6 254.2 82.1 253.6Q81.6 253 82 252.3Q86.5 245.1 90.7 237.9Q94.8 230.6 99.7 223.6Q101 221.8 102.4 220.9Q103.9 220 105.5 219.8Q107.9 219.4 109.9 220.3Q111.9 221.3 112.2 223Q112.3 223.9 111.6 225.2Q111.3 225.7 110.8 225.7Q110.1 225.8 109.6 225.3Q109.1 224.7 109.5 223.9Q109.7 223.6 109.7 223.4Q109.6 222.4 107.8 222.1Q107.4 222 107 222Q106.6 222 106 222.1Q104.9 222.3 103.7 223Q102.6 223.6 101.6 225Q96.8 231.8 92.7 239.1Q88.6 246.4 84.1 253.5Q83.8 254.1 83.2 254.2ZM97.6 247.5Q97 247.6 96.5 247Q96 246.4 96.5 245.7Q98.8 241.9 102.3 237.4Q105.7 232.9 110.2 229.4Q114.6 226 119.7 225.2Q121.4 224.9 123.2 225.1Q125 225.3 126.6 226Q127.3 226.3 127.4 226.9Q127.5 227.5 127 228Q126.4 228.5 125.5 228.1Q124.3 227.6 122.9 227.5Q121.4 227.3 120.1 227.5Q115.6 228.3 111.5 231.4Q107.3 234.5 104.1 238.7Q100.8 242.9 98.5 246.9Q98.2 247.4 97.6 247.5ZM150.7 257.2Q148.6 257.5 146.9 256.5Q145.2 255.4 144.8 253.2Q144.5 251.5 145.7 248Q147 244.5 148.6 240.5Q150.3 236.4 151.5 233Q152.7 229.5 152.5 228.1Q152.1 225.4 149.5 224.3Q146.9 223.3 143.9 223.8Q139.4 224.5 135.3 227.6Q131.3 230.8 128 235Q124.7 239.2 122.4 243.1Q122.1 243.6 121.6 243.7Q121 243.8 120.4 243.2Q119.9 242.6 120.3 242Q122.6 238.1 126.1 233.6Q129.6 229.1 134 225.6Q138.4 222.2 143.5 221.4Q145.7 221.1 148.2 221.5Q150.6 221.9 152.5 223.4Q154.4 224.9 154.9 227.7Q155.1 229.5 154 233.1Q152.8 236.7 151.1 240.8Q149.4 244.9 148.2 248.2Q147 251.5 147.2 252.8Q147.6 255.3 150.3 254.8Q153 254.4 155.6 251.6Q158.2 248.7 160.2 245.2Q162.3 241.6 163.4 239.4Q163.7 238.9 164.1 238.8Q164.7 238.7 165.4 239.2Q166 239.7 165.5 240.5Q164.2 243.1 162 246.9Q159.7 250.7 156.8 253.7Q154 256.7 150.7 257.2ZM114.4 271.7Q112.1 272.1 110.6 270.6Q109.2 269.1 108.9 267.2Q108.6 265.3 109.2 262.6Q109.9 259.8 110.8 257Q111.8 254.2 112.3 252.3Q112.6 251.6 113.3 251.5Q113.9 251.4 114.4 251.8Q114.9 252.3 114.6 253.1Q114.2 254.6 113.3 257.3Q112.3 260 111.7 262.7Q111 265.3 111.2 266.9Q111.7 269.7 114.1 269.3Q116.4 268.9 118 265.5Q119.6 262.1 121.5 257Q123.3 251.8 126.1 246.2Q128.8 240.5 133.3 235.5Q137.7 230.6 144.7 227.5L145.1 227.5Q146.3 227.3 146.5 228.5Q146.6 229.3 145.7 229.7Q138.6 232.7 134 238.4Q129.4 244.1 126.3 251Q123.2 258 120.7 265.2Q120.1 267 118.7 269.1Q117.2 271.3 114.4 271.7ZM90.6 275.5Q88.1 275.9 86.7 274.4Q85.4 272.9 85 271Q84.7 269.1 85.4 266.3Q86.1 263.5 87 260.8Q88 258 88.5 256.1Q88.8 255.3 89.5 255.2Q90.1 255.1 90.6 255.6Q91.1 256.1 90.8 256.8Q90.3 258.4 89.4 261.1Q88.5 263.8 87.8 266.4Q87.2 269.1 87.4 270.6Q87.9 273.5 90.2 273.1Q92.6 272.7 94.2 269.3Q95.8 265.9 97.6 260.7Q99.5 255.6 102.2 249.9Q105 244.3 109.4 239.3Q113.9 234.4 120.9 231.3L121.3 231.2Q122.5 231.1 122.6 232.2Q122.8 233.1 121.9 233.5Q114.8 236.5 110.2 242.2Q105.6 247.8 102.5 254.8Q99.4 261.8 96.9 269Q96.3 270.8 94.8 272.9Q93.3 275 90.6 275.5ZM146 266.8Q143.5 267.2 140.9 267Q138.3 266.7 136.3 265.1Q134.3 263.6 133.7 260.1Q133.1 256.3 134.5 251.6Q135.8 246.9 137.9 242.5Q140 238 141.7 235.1Q142 234.5 142.4 234.5Q143.2 234.3 143.7 235Q144.2 235.6 143.7 236.3Q"
        "142 239.3 140 243.6Q138 247.9 136.8 252.2Q135.6 256.6 136.1 259.8Q136.7 263.2 139.3 264.1Q141.9 265 145.6 264.4Q149.4 263.8 152.8 261.7Q156.1 259.6 158.9 256.9Q159.1 256.6 159.5 256.5Q160.7 256.3 160.9 257.5Q161 258.1 160.6 258.5Q157.7 261.6 154 263.9Q150.3 266.1 146 266.8ZM195.4 237Q194.7 237.1 194.2 236.6Q193.7 236 194.1 235.3Q196.8 229.5 196 224.6Q195.5 221.2 193.1 219.3Q190.7 217.5 186.5 218.1Q180.3 219.1 175.3 225.4Q170.3 231.7 165.4 240.8Q165.1 241.2 164.8 241.2Q164.2 241.3 163.7 240.7Q163.1 240 163.5 239.3Q166.7 233.3 170 228.3Q173.3 223.2 177.3 219.9Q181.2 216.7 185.9 215.9Q191.8 215 194.8 217.4Q197.7 219.9 198.4 223.9Q198.8 226.9 198.2 230.1Q197.7 233.4 196.2 236.4Q195.9 236.9 195.4 237ZM176.4 255.1Q174 255.5 172.3 254Q170.7 252.5 170.3 249.7Q169.7 246.2 171.1 241.6Q172.6 237 175.4 232.6Q178.1 228.2 181.4 225.1Q184.7 222 187.7 221.6Q189.3 221.3 189.5 222.5Q189.6 223 189.3 223.4Q189 223.9 188.4 223.9Q185.9 224 183 226.8Q180.1 229.6 177.5 233.6Q175 237.7 173.6 242Q172.1 246.3 172.6 249.5Q172.9 251 173.6 252Q174.4 253 176.1 252.7Q178 252.4 179.9 250.8Q181.8 249.2 183.3 247.2Q184.8 245.1 185.4 243.4Q185.7 242.8 186.3 242.7Q186.9 242.6 187.4 243.1Q188 243.5 187.6 244.3Q186.8 246.3 185.1 248.6Q183.5 251 181.2 252.9Q178.9 254.7 176.4 255.1ZM194.9 242.4Q190.9 243 187.7 241.1Q184.5 239.2 183.9 235.2Q183.6 233.8 183.8 232.1Q184 230.4 184.5 228.5Q184.8 227.7 185.5 227.6Q186.1 227.5 186.5 228Q187 228.4 186.8 229.1Q186.3 230.7 186.2 232Q186.1 233.4 186.3 234.5Q186.8 237.7 189.2 239.1Q191.6 240.5 194.6 240Q197.2 239.6 199.7 237.9Q202.2 236.2 204 233Q204.3 232.4 204.8 232.4Q205.4 232.3 206 232.8Q206.5 233.4 206.2 234.1Q204 237.8 200.9 239.9Q197.9 241.9 194.9 242.4ZM177.4 262.6Q172.3 263.4 168.3 260.5Q164.3 257.7 164.1 253Q163.9 251.8 165.1 251.6Q165.6 251.6 166 251.9Q166.5 252.3 166.5 252.9Q166.7 256 169.9 258.5Q173 261 177.1 260.3Q179.9 259.9 182.7 257.7Q185.5 255.6 188 251.2Q188 251.2 188.6 250.1Q189.2 249 190 247.8Q190.8 246.5 191 245.7Q191.2 244.9 191.8 244.9Q192.4 244.8 192.9 245.2Q193.4 245.7 193.2 246.5Q192.7 248 191.7 249.5Q190.7 251 190 252.4Q187.4 257.2 184 259.6Q180.7 262 177.4 262.6ZM205.3 234.8Q204.7 234.9 204.2 234.3Q203.7 233.6 204 233Q207.1 228.2 209.2 224.5Q211.4 220.9 213.3 217.2Q215.2 213.5 217.4 209Q218.4 207 219.9 206Q221.5 204.9 223 204.7Q225.5 204.3 227.6 205.4Q229.6 206.5 229.9 208.3Q230.1 209.4 229.4 210.5Q229.1 210.9 228.6 211Q228 211.1 227.5 210.5Q227 209.9 227.5 209.1Q227.6 208.9 227.5 208.6Q227.5 208.2 227 207.8Q226.6 207.4 225.2 207.1Q224.3 206.9 223.4 207.1Q222.3 207.2 221.3 207.9Q220.2 208.6 219.5 210.1Q217.2 214.6 215.3 218.3Q213.4 222 211.3 225.7Q209.2 229.5 206.2 234.2Q205.9 234.7 205.3 234.8ZM248.8 241.7Q246.9 242 245.2 241.3Q243.4 240.7 243.1 238.9Q242.9 237.7 243.4 236.6Q244 234.9 245.2 231.5Q246.5 228.1 247.9 224.3Q249.2 220.5 250 217.2Q250.9 214 250.6 212.6Q250.2 209.9 247.7 208.8Q245.1 207.7 242.2 208.2Q237.5 208.9 233.9 212.1Q230.3 215.3 227.5 219.4Q224.8 223.5 222.6 227.2Q222.3 227.8 221.7 227.9Q221.1 227.9 22"
        "0.6 227.4Q220.1 226.8 220.5 226.1Q223 221.9 225.9 217.6Q228.9 213.2 232.8 209.9Q236.7 206.6 241.8 205.8Q243.9 205.5 246.4 205.9Q248.8 206.3 250.7 207.8Q252.5 209.4 253 212.2Q253.3 214 252.4 217.3Q251.6 220.7 250.2 224.6Q248.9 228.5 247.6 232Q246.4 235.5 245.7 237.4Q245.4 237.9 245.5 238.4Q245.6 239.2 246.6 239.3Q247.6 239.4 248.4 239.3Q251.1 238.9 253.7 236Q256.3 233.2 258.4 229.6Q260.5 226.1 261.6 223.8Q261.9 223.3 262.4 223.2Q263 223.1 263.6 223.6Q264.2 224.1 263.8 225Q262.5 227.6 260.2 231.3Q258 235.1 255 238.1Q252.1 241.1 248.8 241.7ZM212.7 256.1Q210.2 256.5 208.8 255Q207.4 253.6 207.1 251.7Q206.9 250.1 207.8 247.2Q208.6 244.3 210 240.9Q211.3 237.5 212.6 234.5Q213.8 231.5 214.3 229.7Q214.6 229 215.3 228.9Q215.9 228.8 216.4 229.2Q216.9 229.6 216.6 230.4Q216.1 231.9 215 234.9Q213.8 237.8 212.5 241.2Q211.1 244.6 210.2 247.3Q209.3 250.1 209.5 251.3Q209.9 254.1 212.3 253.8Q214.7 253.4 216.2 250.9Q217.8 248.4 219.1 244.5Q220.5 240.7 222.2 236.2Q223.9 231.6 226.4 227Q229 222.4 233 218.5Q237 214.5 243 212L243.4 211.9Q244.5 211.7 244.7 212.9Q244.9 213.7 243.9 214.1Q238.1 216.6 234.3 220.5Q230.5 224.4 228.1 229Q225.6 233.5 224 238.2Q222.4 242.8 220.9 246.7Q219.5 250.6 217.6 253.1Q215.7 255.7 212.7 256.1ZM244.1 251.3Q240.4 251.9 237.3 250Q234.2 248.2 233.5 244Q233.4 243.5 233.3 243.1Q233.3 242.7 233.3 242.2Q233.2 239.4 234.2 235.7Q235.1 232 236.6 228.4Q238 224.8 239.2 222.3Q239.4 221.6 240 221.5Q240.6 221.5 241.1 222Q241.6 222.5 241.3 223.4Q241.3 223.4 240.4 225.3Q239.5 227.2 238.5 230.2Q237.2 233.7 236.3 237.3Q235.4 241 235.8 243.5Q236.3 246.7 238.6 248Q240.8 249.4 243.7 248.9Q247.5 248.3 251 246.2Q254.4 244.1 257 241.3Q257.2 241.1 257.7 241Q258.9 240.8 259.1 242Q259.1 242.6 258.7 243Q255.8 246 252.2 248.3Q248.5 250.6 244.1 251.3ZM293.7 221.4Q293 221.5 292.5 221Q292 220.5 292.3 219.7Q295.1 213.9 294.3 209.1Q293.8 205.6 291.3 203.8Q288.9 201.9 284.8 202.6Q278.6 203.5 273.6 209.9Q268.6 216.2 263.7 225.2Q263.4 225.6 263 225.7Q262.4 225.8 261.9 225.1Q261.4 224.5 261.7 223.7Q264.9 217.7 268.3 212.7Q271.6 207.7 275.5 204.4Q279.4 201.1 284.2 200.3Q290.1 199.4 293 201.9Q296 204.3 296.6 208.3Q297.1 211.3 296.5 214.5Q295.9 217.8 294.5 220.8Q294.2 221.4 293.7 221.4ZM274.7 239.5Q272.2 239.9 270.6 238.4Q268.9 236.9 268.5 234.2Q267.9 230.6 269.4 226Q270.9 221.4 273.6 217Q276.4 212.6 279.7 209.6Q283 206.5 285.9 206Q287.6 205.8 287.8 206.9Q287.8 207.4 287.5 207.9Q287.3 208.4 286.6 208.3Q284.1 208.5 281.2 211.3Q278.3 214 275.8 218.1Q273.3 222.1 271.8 226.4Q270.4 230.7 270.9 233.9Q271.1 235.5 271.9 236.4Q272.7 237.4 274.3 237.1Q276.2 236.8 278.2 235.3Q280.1 233.7 281.6 231.6Q283.1 229.5 283.7 227.9Q283.9 227.2 284.5 227.1Q285.1 227 285.7 227.5Q286.2 228 285.9 228.7Q285.1 230.7 283.4 233.1Q281.7 235.5 279.5 237.3Q277.2 239.1 274.7 239.5ZM293.1 226.9Q289.2 227.5 286 225.6Q282.8 223.6 282.1 219.6Q281.9 218.2 282.1 216.5Q282.2 214.9 282.8 213Q283 212.2 283.7 212.1Q284.3 212 284.8 212.4Q285.3 212.8 285 213.6Q284.6 215.1 284.5 216.5Q284.4 217.8 284.6 219Q285.1 222.2 287.5 223"
        ".6Q289.9 224.9 292.9 224.5Q295.5 224.1 298 222.3Q300.5 220.6 302.3 217.4Q302.6 216.9 303.1 216.8Q303.6 216.7 304.2 217.3Q304.8 217.8 304.4 218.5Q302.2 222.3 299.2 224.3Q296.2 226.4 293.1 226.9ZM275.6 247Q270.5 247.8 266.6 245Q262.6 242.1 262.3 237.5Q262.2 236.3 263.3 236.1Q263.8 236 264.3 236.4Q264.8 236.7 264.8 237.3Q265 240.4 268.1 242.9Q271.3 245.4 275.4 244.7Q278.1 244.3 280.9 242.2Q283.8 240 286.2 235.6Q286.2 235.6 286.9 234.5Q287.5 233.5 288.2 232.2Q289 230.9 289.3 230.2Q289.5 229.4 290.1 229.3Q290.7 229.2 291.2 229.7Q291.7 230.1 291.4 230.9Q291 232.4 290 233.9Q289 235.4 288.3 236.9Q285.6 241.7 282.3 244.1Q279 246.5 275.6 247Z";
    }

    static const char* namePathData()
    {
        return
        "M120.3 75.9Q119.8 76.2 119.7 76.6Q119.6 77 119.8 77.3Q120 77.7 120.4 77.8Q120.8 77.9 121.3 77.7Q122 77.2 122.5 76.9Q123 76.6 123.5 76.3Q123.9 75.9 124.2 75.3Q124.7 74.7 124.8 73.9Q125 73.2 124.9 72.4Q124.8 71.6 124.4 70.9Q123.9 70.1 123.1 69.5Q122.4 69 121.5 68.9Q120.6 68.7 119.6 68.9Q119.4 69 119.1 69.1Q118.8 69.2 118.4 69.4Q118.1 69.6 117.7 69.8Q117.3 69.9 117 70.1Q116.6 70.3 116.5 70.7Q116.3 71 116.4 71.3Q116.5 71.6 116.7 71.8Q116.9 72 117.3 72Q117.6 72.1 118 71.9Q118.8 71.4 119.4 70.9Q120 70.4 120.4 69.9Q120.7 69.4 121 68.7Q121.3 68 121.2 67.3Q121.2 66.5 120.7 65.6Q120.2 64.8 119.6 64.3Q118.9 63.8 118.1 63.6Q117.3 63.4 116.4 63.6Q115.5 63.7 114.6 64.2Q114.4 64.4 114 64.6Q113.7 64.7 113.3 64.9Q112.5 65.4 112.1 66Q111.7 66.6 111.8 67.2Q111.8 67.9 112.3 68.8Q112.9 69.8 113.4 70.8Q114 71.7 114.5 72.6Q114.9 73.4 115.4 74.2Q115.8 75 116.2 75.7Q116.6 76.3 117 77.1Q117.4 77.8 117.8 78.5Q118.1 79 118.5 79.1Q118.9 79.2 119.2 79Q119.6 78.8 119.7 78.4Q119.8 78 119.5 77.5Q119.1 76.7 118.7 76.1Q118.4 75.4 117.9 74.7Q117.4 73.6 116.8 72.7Q116.3 71.8 115.8 70.9Q115.3 70 114.9 69.3Q114.5 68.5 114.1 67.8Q113.9 67.5 113.8 67.3Q113.7 67.1 113.8 67Q114 66.9 114.3 66.7Q114.6 66.5 114.9 66.3Q115.2 66.2 115.6 65.9Q116.3 65.6 116.9 65.5Q117.6 65.4 118.1 65.7Q118.6 66 119 66.6Q119.4 67.3 119.3 67.9Q119.2 68.4 118.9 68.8Q118.7 69 118.5 69.2Q118.2 69.4 117.8 69.7Q117.4 69.9 117 70.1Q116.5 70.4 116.4 70.8Q116.3 71.2 116.5 71.5Q116.7 71.9 117.1 72Q117.5 72.1 118 71.9Q118.5 71.5 118.9 71.3Q119.3 71.1 119.6 71Q119.9 70.9 120.2 70.8Q120.7 70.7 121.2 70.8Q121.6 70.9 122 71.1Q122.4 71.4 122.6 71.9Q122.9 72.3 122.9 72.7Q123 73.1 122.9 73.5Q122.8 73.9 122.6 74.2Q122.2 74.8 121.6 75.2Q121.1 75.5 120.3 75.9ZM134.1 70.3Q134.3 70.9 134.7 71Q135.1 71.2 135.4 71Q135.8 70.9 136 70.5Q136.1 70.1 135.9 69.6Q135.6 68.9 135.4 68.4Q135.2 67.8 135 67.4Q134.8 66.9 134.7 66.5Q134.3 65.5 133.8 64.5Q133.4 63.5 133 62.5Q132.6 61.4 132.2 60.5Q132 60 131.8 59.6Q131.6 59.1 131.4 58.6Q131.2 58 130.9 57.4Q130.7 56.9 130.3 56.7Q130 56.6 129.6 56.7Q129.2 56.9 129.1 57.2Q128.9 57.6 129.1 58.1Q129.4 58.8 129.6 59.3Q129.8 59.9 130 60.3Q130.2 60.8 130.4 61.2Q130.8 62.2 131.2 63.2Q131.6 64.2 132 65.3Q132.4 66.3 132.8 67.3Q133 67.7 133.2 68.1Q133.4 68.6 133.6 69.1Q133.8 69.7 134.1 70.3ZM151.6 52.6Q152.2 52.6 152.5 52.4Q152.8 52.1 152.9 51.7Q152.9 51.3 152.7 51Q152.5 50.7 151.9 50.6Q151.1 50.5 150.4 50.5Q149.7 50.4 149 50.5Q148.4 50.6 147.8 50.7Q145.7 51.3 144.4 52.7Q143.1 54.1 142.7 56Q142.3 57.9 142.8 60Q143.2 61.6 144 62.8Q144.8 64 146 64.8Q147.1 65.6 148.5 65.9Q149.9 66.1 151.5 65.7Q152.5 65.5 153.3 65Q154.1 64.6 154.6 64.1Q155.2 63.6 155.4 63.1Q155.7 62.6 155.8 62.2Q155.8 61.7 155.7 61.2Q155.7 60.8 155.5 60.2Q155.4 59.7 155.2 58.9Q154.9 57.9 154.5 57.5Q154.2 57 153.6 56.9Q153.1 56.8 152.5 56.9Q152 57.1 151.2 57.3Q150.5 57.5 150 57.6Q149.4 57.7 149.2 58.1Q149 58.5 149.1 58.8Q149.2 59.2 149.6 59.4Q149.9 59.7 150.4 59.5Q150.8 59.4 151.4 59.3Q152.1 59.1 152.9 58.9Q153 58.9 153.1 59Q153.2 59.2 153.3 59.6Q153.5 "
        "60.3 153.7 60.9Q153.8 61.5 153.8 62.1Q153.8 62.3 153.5 62.6Q153.2 62.9 152.6 63.2Q152 63.5 151 63.8Q149.8 64.1 148.8 63.9Q147.8 63.7 147 63.1Q146.2 62.5 145.6 61.6Q145 60.7 144.7 59.5Q144.4 58.3 144.5 57.2Q144.6 56.2 145 55.2Q145.5 54.3 146.3 53.7Q147.1 53 148.3 52.7Q149 52.5 149.8 52.4Q150.7 52.4 151.6 52.6ZM177.5 61Q177.5 61.6 177.9 61.8Q178.2 62.1 178.6 62.1Q179 62.1 179.2 61.8Q179.5 61.5 179.5 60.9Q179.5 60.4 179.4 60Q179.4 59.6 179.4 59.2Q179.3 58.8 179.3 58.3Q179.3 57.6 179.2 56.9Q179.2 56.3 179.1 55.6Q179.1 54.9 179 54.1Q179 53.8 179 53.3Q179 52.8 178.9 52.2Q178.9 51.6 178.8 50.7Q178.8 49.9 178.7 48.8Q178.6 48 178.4 47.5Q178.1 47 177.6 46.8Q177.2 46.6 176.7 46.8Q176.3 46.9 175.8 47.5Q175.4 48 175.1 48.9Q174.8 49.8 174.5 50.9Q174.2 51.9 173.9 53Q173.6 54.1 173.3 55.2Q172.9 56.3 172.6 57.4Q172.3 58.3 172 58.8Q171.7 59.3 171.4 59.6Q171.2 59.8 171 59.9Q170.8 60.1 170.8 60.3Q170.8 60.5 170.9 60.9Q171.2 61.4 171.5 61.8Q171.8 62.1 172.2 62.2Q172.5 62.3 172.8 62.2Q173.1 62 173.3 61.6Q173.6 61.2 173.8 60.5Q174 59.9 173.9 59.7Q173.9 59.5 173.6 59.4Q173.4 59.3 173.1 59.2Q172.8 59.1 172.4 58.7Q172 58.3 171.6 57.3Q171.1 56.3 170.7 55.3Q170.2 54.3 169.8 53.2Q169.3 52.2 168.9 51.3Q168.5 50.3 168.1 49.5Q167.7 48.6 167.2 48.1Q166.7 47.6 166.2 47.5Q165.7 47.4 165.3 47.6Q164.9 47.8 164.6 48.4Q164.4 49 164.5 49.8Q164.6 50.9 164.6 51.6Q164.6 52.4 164.7 52.9Q164.7 53.5 164.8 54Q164.8 54.5 164.8 55.1Q164.9 55.7 164.9 56.4Q165 57.2 165 58Q165.1 58.8 165.1 59.4Q165.1 59.7 165.1 60.2Q165.2 60.6 165.2 61Q165.2 61.4 165.3 61.8Q165.3 62.4 165.6 62.6Q165.9 62.9 166.3 62.9Q166.7 62.9 167 62.5Q167.3 62.2 167.2 61.7Q167.2 61.2 167.2 60.9Q167.2 60.5 167.1 60.1Q167.1 59.7 167.1 59.2Q167 58.7 167 58.3Q167 57.9 167 57.5Q166.9 57.1 166.9 56.7Q166.9 56.3 166.9 55.9Q166.8 55.5 166.8 54.9Q166.8 54.7 166.8 54.4Q166.7 54.1 166.7 53.8Q166.7 53.5 166.7 53.2Q166.7 52.9 166.6 52.6Q166.6 52.3 166.6 52.1Q166.6 51.9 166.6 51.7Q166.6 51.5 166.6 51.4Q166.6 51.3 166.6 51.2Q166.6 51.2 166.6 51.2Q166.7 51.3 166.7 51.4Q166.8 51.5 166.8 51.6Q167 51.8 167.1 52.1Q167.2 52.4 167.4 52.7Q167.5 53.1 167.7 53.5Q167.9 53.8 168 54.2Q168.2 54.6 168.4 55Q168.5 55.3 168.7 55.7Q168.8 56 168.9 56.3Q169.2 56.8 169.3 57.2Q169.5 57.6 169.7 58.1Q169.9 58.5 170.2 59.2Q170.5 59.8 170.9 60.9Q171.2 61.4 171.5 61.8Q171.8 62.1 172.2 62.2Q172.5 62.3 172.8 62.2Q173.1 62 173.3 61.6Q173.6 61.2 173.8 60.5Q174.1 59.5 174.3 58.8Q174.5 58.1 174.6 57.7Q174.7 57.2 174.9 56.8Q175 56.3 175.2 55.8Q175.3 55.5 175.4 55.1Q175.5 54.8 175.6 54.4Q175.7 54 175.8 53.6Q175.9 53.2 176 52.8Q176.1 52.5 176.2 52.1Q176.4 51.8 176.4 51.5Q176.5 51.2 176.6 50.9Q176.6 50.8 176.7 50.7Q176.7 50.6 176.8 50.5Q176.8 50.5 176.8 50.5Q176.8 50.5 176.8 50.6Q176.8 50.7 176.9 50.9Q176.9 51.2 176.9 51.5Q176.9 51.7 176.9 51.9Q176.9 52.1 176.9 52.4Q177 52.6 177 52.8Q177 53 177 53.3Q177 53.5 177 53.7Q177.1 54 177.1 54.3Q177.1 54.7 177.1 55.1Q177.2 55.5 177.2 55.9Q177.2 56.4 177.2 56.8Q177.3 57.3 177.3 57.7Q177.3 58.1 177.3 58.5Q177.4 59 177.4 59.8Q177.5 60.5 177.5"
        " 61ZM193.9 62.9Q194.4 63 194.8 62.8Q195.1 62.6 195.2 62.3Q195.4 61.9 195.2 61.5Q195 61.2 194.5 61Q194 60.8 193.6 60.6Q193.2 60.4 192.8 60Q192.2 59.5 191.8 58.7Q191.4 57.9 191.2 56.9Q191.1 55.9 191.3 54.9Q191.4 53.7 191.9 52.7Q192.4 51.7 193.2 51Q194 50.4 194.9 50.1Q195.9 49.8 197.1 49.9Q198.2 50.1 199.1 50.6Q199.9 51.1 200.5 52Q201 52.8 201.3 53.9Q201.5 55 201.3 56.2Q201.2 57.2 200.8 58.1Q200.5 59 199.9 59.6Q199.3 60.3 198.6 60.7Q198.1 61 197.7 61.1Q197.2 61.2 196.7 61.3Q196.2 61.3 195.9 61.6Q195.7 61.9 195.7 62.3Q195.7 62.7 196 63Q196.3 63.3 196.9 63.2Q197.6 63.2 198.2 63Q198.9 62.8 199.6 62.4Q200.5 61.9 201.3 61Q202.1 60.2 202.6 59Q203.1 57.9 203.3 56.5Q203.6 54.3 202.9 52.4Q202.2 50.6 200.8 49.4Q199.4 48.2 197.3 48Q195.3 47.7 193.6 48.4Q191.9 49.2 190.7 50.8Q189.6 52.4 189.3 54.6Q189.1 56.1 189.3 57.3Q189.5 58.6 190.1 59.7Q190.7 60.7 191.5 61.5Q192.1 62 192.6 62.3Q193.2 62.6 193.9 62.9ZM211.1 65.1Q211 65.6 211.2 66Q211.4 66.3 211.7 66.5Q212.1 66.6 212.5 66.4Q212.8 66.3 213 65.7Q213.2 65.2 213.3 64.8Q213.4 64.4 213.6 64Q213.7 63.6 213.8 63.1Q214.1 62.4 214.3 61.8Q214.5 61.2 214.7 60.6Q214.9 60 215.1 59.4Q215.2 58.8 215.4 58.2Q215.5 57.9 215.6 57.7Q215.7 57.4 215.8 57.2Q215.8 57 215.9 56.8Q215.9 56.7 216 56.5Q216 56.4 216.1 56.2Q216.1 56.1 216.2 56Q216.2 55.9 216.2 55.9Q216.2 55.8 216.2 55.8Q216.3 55.9 216.3 55.9Q216.3 56 216.4 56.2Q216.4 56.3 216.5 56.5Q216.5 56.6 216.6 56.9Q216.6 57.1 216.7 57.4Q216.8 57.7 217 58.1Q217.1 58.7 217.3 59.3Q217.5 60 217.7 60.7Q218 61.4 218.2 62.1Q218.4 62.9 218.6 63.5Q218.8 64.2 219 64.8Q219.1 65.2 219.2 65.5Q219.3 65.8 219.4 66.1Q219.4 66.4 219.5 66.7Q219.6 67 219.7 67.3Q219.8 67.6 220 68.1Q220.1 68.5 220.4 68.9Q220.6 69.2 220.9 69.4Q221.1 69.5 221.4 69.5Q221.6 69.4 221.9 69.2Q222.1 69 222.2 68.6Q222.3 68.2 222.4 67.9Q222.5 67.6 222.6 67.3Q222.7 67 222.8 66.8Q222.9 66.5 223 66.2Q223.1 65.9 223.2 65.6Q223.4 65 223.6 64.2Q223.9 63.3 224.2 62.4Q224.5 61.4 224.8 60.5Q225.1 59.7 225.3 59Q225.5 58.4 225.7 57.9Q225.8 57.5 226 57Q226.1 56.6 226.2 56.1Q226.4 55.6 226.2 55.2Q226 54.9 225.6 54.8Q225.3 54.6 224.9 54.8Q224.5 55 224.4 55.5Q224.2 56 224.1 56.5Q223.9 56.9 223.8 57.4Q223.6 57.8 223.5 58.3Q223.4 58.6 223.2 59.2Q223 59.8 222.7 60.5Q222.5 61.3 222.3 62Q222 62.8 221.8 63.5Q221.5 64.2 221.4 64.8Q221.1 65.5 220.8 65.9Q220.5 66.3 220.3 66.6Q220 66.9 219.9 67.2Q219.8 67.5 220 68.1Q220.1 68.5 220.4 68.9Q220.6 69.2 220.9 69.4Q221.1 69.5 221.4 69.5Q221.6 69.4 221.9 69.2Q222.1 69 222.2 68.6Q222.4 68.2 222.2 67.7Q222.1 67.2 221.9 66.6Q221.6 66 221.3 65.3Q221.1 64.6 220.8 63.9Q220.6 63.1 220.3 62.2Q220 61.2 219.7 60.2Q219.4 59.2 219.1 58.3Q218.8 57.5 218.6 56.8Q218.5 56.4 218.3 55.9Q218.2 55.5 218.1 55Q217.9 54.6 217.8 54.1Q217.6 53.6 217.4 53.1Q217.3 52.6 217 52.3Q216.8 51.9 216.5 51.8Q216.2 51.7 216 51.8Q215.7 51.8 215.5 52.1Q215.3 52.4 215.1 52.8Q214.9 53.4 214.8 53.9Q214.6 54.4 214.5 54.8Q214.3 55.3 214.1 55.8Q214 56.3 213.8 56.9Q213.6 57.4 213.4 58Q213.2 58.6 213 59.3Q212.8 59.9 212.6 60.5Q212.4 61.1 212.3 61.6Q212.1 62.1"
        " 212 62.5Q211.8 62.9 211.7 63.3Q211.6 63.8 211.4 64.2Q211.3 64.7 211.1 65.1ZM234.9 75.6Q235.4 76 235.8 75.9Q236.1 75.8 236.4 75.5Q236.6 75.2 236.6 74.8Q236.6 74.4 236.2 74.1Q235.8 73.7 235.5 73.4Q235.2 73.1 235 72.6Q234.6 71.8 234.5 70.9Q234.4 70.1 234.6 69.1Q234.8 68.2 235.3 67.2Q235.9 66.1 236.7 65.4Q237.6 64.6 238.5 64.3Q239.5 64 240.5 64Q241.5 64.1 242.5 64.7Q243.6 65.2 244.2 66Q244.8 66.8 245 67.8Q245.2 68.8 245 69.9Q244.9 71 244.3 72.1Q243.8 73 243.1 73.7Q242.5 74.4 241.7 74.8Q240.9 75.2 240.1 75.3Q239.6 75.4 239.1 75.3Q238.6 75.3 238.1 75.1Q237.6 75 237.3 75.2Q236.9 75.4 236.8 75.8Q236.7 76.1 236.9 76.5Q237 76.9 237.6 77Q238.3 77.3 238.9 77.3Q239.6 77.4 240.4 77.3Q241.5 77.1 242.5 76.6Q243.6 76 244.5 75.1Q245.3 74.2 246 73Q247.1 71.1 247.1 69.1Q247.1 67.2 246.2 65.5Q245.3 63.9 243.5 62.9Q241.7 62 239.8 62.1Q237.9 62.1 236.3 63.2Q234.7 64.3 233.6 66.3Q232.9 67.6 232.6 68.8Q232.4 70.1 232.5 71.3Q232.7 72.5 233.2 73.5Q233.5 74.1 234 74.6Q234.4 75.1 234.9 75.6Z";
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonStyle)
};
