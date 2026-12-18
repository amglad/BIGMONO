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
// script on a slant, with a yellow swash underneath. only the word you're on is lit; the other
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
        swashShape.startNewSubPath (119.9f, 280.2f);
        swashShape.cubicTo (168.3f, 259.8f, 224.4f, 280.9f, 264.4f, 257.3f);
        
        // nudge the words (and the swash with them) to look centred. measured dead centre reads
        // too high, because BIGMONO already fills the top and the swash weighs down the bottom,
        // so they sit about halfway between that and where they were traced
        auto centreWords = juce::AffineTransform::translation (-5.75f, -8.f);
        stereoShape.applyTransform (centreWords);
        monoShape.applyTransform (centreWords);
        swashShape.applyTransform (centreWords);
    }
    
    bool isAmbient() const override { return true; }
    void advance (float seconds) override { time += seconds; }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::neon; }
    float buttonRadius() const override { return 0.44f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        // it's told its size again every time it's switched to: if that hasn't changed, the sign
        // drawn last time is still good, so coming back to it doesn't have to light it all again
        if (bounds == area && size > 0.f)
            return;
        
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
        
        boardBounds = juce::Rectangle<float> (radius * 2.f, radius * 2.f).withCentre (centre);
        boardPath.clear();
        boardPath.addEllipse (boardBounds);
        
        spriteScale = 0.f;
        backdrop.reset();
        sign.reset();
        glow = {};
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
        float hover = isOver ? 0.97f : 0.94f;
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
        
        // the screen's own resolution, before the press below: everything stored is kept at this,
        // so pressing just draws it scaled rather than lighting it all again
        pixelScale = CachedLayer::pixelScaleOf (g);
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        if (spriteScale != pixelScale)
            makeSprites (pixelScale);
        
        // the board, the dark glass and every tube but the two words (bloom, halo and the tubes
        // sharp on top), as one stored picture that the hum just dims. once the sign's settled
        // it's kept (hovered and not, the other drawn ahead of time a moment after it settles);
        // while tubes strike or stutter it changes from frame to frame, so it's drawn straight onto
        // the screen rather than into a picture first
        bool settled = board >= 1.f && lit.outer >= 1.f && lit.inner >= 1.f && lit.name >= 1.f && lit.stars >= 1.f && lit.swash >= 1.f;
        auto layerArea = boardBounds.expanded (2.f);
        if (settled) {
            sign.draw (g, layerArea, isOver ? 1 : 0, [&] (juce::Graphics& sg) { drawFrame (sg, board, lit, hover); }, hum, pixelScale);
            
            if (presence < 1.f || settledAt < 0.f)
                settledAt = time;
            if (time - settledAt > 0.6f) {
                float otherHover = isOver ? 0.94f : 0.97f;
                sign.prepare (layerArea, isOver ? 0 : 1, pixelScale, [&] (juce::Graphics& sg) { drawFrame (sg, board, lit, otherHover); });
            }
        }
        else {
            settledAt = -1.f;
            drawFrame (g, board, lit, hover, hum);
        }
        
        // the words are each lit once, glow and all, into their own picture, then just faded
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (boardPath);
            auto drawSprite = [&] (const Sprite& sprite, float amount) {
                if (amount <= 0.f)
                    return;
                g.setOpacity (juce::jmin (1.f, amount * hover * hum));
                g.drawImageTransformed (sprite.image, juce::AffineTransform::scale (1.f / spriteScale).translated (sprite.origin));
                g.setOpacity (1.f);
            };
            drawSprite (stereoSprite, lit.stereo);
            drawSprite (monoSprite, lit.mono);
        }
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
    
    float size = 0.f, radius = 0.f, unit = 1.f, pixelScale = 1.f;
    float time = 0.f, lastMono = 0.f, settledAt = -1.f;
    bool switchingToMono = true;
    juce::Rectangle<float> area, boardBounds;
    juce::Point<float> centre;
    juce::Path boardPath;
    
    // the sign's parts in sign units, then placed on the button
    juce::Path outerRingShape, innerRingShape, nameShape, starsShape, swashShape, stereoShape, monoShape;
    juce::Path outerRing, innerRing, name, stars, swash, stereoWord, monoWord;
    
    // tube widths, in sign units scaled to the button
    float outerWidth() const { return 3.f * unit; }
    float innerWidth() const { return 2.f * unit; }
    float starWidth() const { return 2.f * unit; }
    float swashWidth() const { return 3.5f * unit; }
    
    CachedLayer backdrop;           // the board and the unlit glass
    CachedLayer sign { 2 };         // the settled sign without the words, hovered and not
    
    // the glow, worked out at half the screen's resolution (a blur looks the same either way):
    // the wide bloom and the tight halo, laid one over the other into a single picture, so the
    // screen takes one soft layer
    juce::Image bloomSource, haloSource, glow;
    juce::int64 glowKey = -1;
    melatonin::CachedBlur bloomBlur { 2 }, haloBlur { 2 };
    
    // a lit picture of one word with its bloom and halo baked in, drawn once and then only faded
    struct Sprite { juce::Image image; juce::Point<float> origin; };
    Sprite stereoSprite, monoSprite;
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
    // (dim fades the whole tube, for when it's drawn straight onto the screen)
    void lightUp (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float amount, bool forGlow, float dim = 1.f) const {
        if (amount <= 0.f)
            return;
        amount *= dim;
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
    
    void lightUpFill (juce::Graphics& g, const juce::Path& p, juce::Colour c, float amount, bool forGlow, float dim = 1.f) const {
        if (amount <= 0.f)
            return;
        amount *= dim;
        if (forGlow) {
            g.setColour (c.withAlpha (0.55f * amount));
            g.strokePath (p, rounded (2.5f * unit));
        }
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.2f).withAlpha (amount));
        g.fillPath (p);
    }
    
    // the sign without the words: board, dark glass, then the lit tubes' bloom (wide, 0.4), halo
    // (tight, 0.75) and the tubes sharp on top
    // (hum dims it all, for when it's drawn straight onto the screen)
    void drawFrame (juce::Graphics& g, float board, const Lit& lit, float hover, float hum = 1.f) {
        backdrop.draw (g, area, GlowLayer::keyFor ({ board }), [&] (juce::Graphics& bg) {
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
        }, hum, pixelScale);
        
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (boardPath);
        
        auto tubes = [&] (juce::Graphics& tg, bool forGlow, float dim) {
            lightUp (tg, outerRing, pink, outerWidth(), lit.outer * hover, forGlow, dim);
            lightUp (tg, innerRing, ice, innerWidth(), lit.inner * hover, forGlow, dim);
            lightUpFill (tg, name, yellow, lit.name * hover, forGlow, dim);
            lightUp (tg, stars, yellow, starWidth(), lit.stars * hover, forGlow, dim);
            lightUp (tg, swash, yellow, swashWidth(), lit.swash * hover, forGlow, dim);
        };
        auto key = GlowLayer::keyFor ({ hover, lit.outer, lit.inner, lit.name, lit.stars, lit.swash });
        if (lit.outer > 0.f || lit.inner > 0.f || lit.name > 0.f || lit.stars > 0.f || lit.swash > 0.f)   // nothing lit, no glow
            drawGlow (g, [&] (juce::Graphics& tg, bool forGlow) { tubes (tg, forGlow, 1.f); }, key, hum);
        tubes (g, false, hum);
    }
    
    template <typename DrawFn>
    void drawGlow (juce::Graphics& g, DrawFn&& tubes, juce::int64 key, float opacity) {
        float scale = 0.5f * pixelScale;
        auto glowArea = CachedLayer::snap (area, scale);
        int w = juce::roundToInt (glowArea.getWidth() * scale), h = juce::roundToInt (glowArea.getHeight() * scale);
        if (w <= 0 || h <= 0)
            return;
        
        if (! glow.isValid() || glow.getWidth() != w || glow.getHeight() != h) {
            bloomSource = juce::Image (juce::Image::ARGB, w, h, true);
            haloSource = juce::Image (juce::Image::ARGB, w, h, true);
            glow = juce::Image (juce::Image::ARGB, w, h, true);
            glowKey = -1;
        }
        
        // only worked out again when a tube's brightness changes
        if (key != glowKey) {
            glowKey = key;
            makeGlow (glowArea, scale, tubes);
        }
        
        g.setOpacity (opacity);
        g.drawImageTransformed (glow, juce::AffineTransform::scale (1.f / scale).translated (glowArea.getX(), glowArea.getY()));
        g.setOpacity (1.f);
    }
    
    template <typename DrawFn>
    void makeGlow (juce::Rectangle<float> glowArea, float scale, DrawFn&& tubes) {
        auto source = [&] (juce::Image& image, bool forGlow) {
            image.clear (image.getBounds());
            juce::Graphics lg (image);
            lg.addTransform (juce::AffineTransform::translation (-glowArea.getX(), -glowArea.getY()).scaled (scale));
            tubes (lg, forGlow);
        };
        source (bloomSource, true);
        source (haloSource, false);
        bloomBlur.setRadius ((size_t) juce::jmax (1, juce::roundToInt (size * 0.07f * scale)));
        haloBlur.setRadius ((size_t) juce::jmax (1, juce::roundToInt (size * 0.018f * scale)));
        bloomBlur.update (bloomSource);
        haloBlur.update (haloSource);
        
        // the halo laid over the bloom here comes out the same as laying them on the sign one
        // after the other, but it's only one picture to scale up
        glow.clear (glow.getBounds());
        {
            juce::Graphics lg (glow);
            lg.setOpacity (0.4f);
            lg.drawImageAt (bloomBlur.render(), 0, 0);
            lg.setOpacity (0.75f);
            lg.drawImageAt (haloBlur.render(), 0, 0);
        }
    }
    
    // bloom (wide, 0.4), halo (tight, 0.75) and the sharp tube, the same mix the frame gets
    template <typename DrawFn>
    Sprite litSprite (juce::Rectangle<float> bounds, float scale, DrawFn&& draw) const {
        // enough for the wide blur to fade out, lined up with the screen's pixels
        auto b = CachedLayer::snap (bounds.expanded (size * 0.07f * 1.3f), scale);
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
            lightUpFill (g, stereoWord, blue, 1.f, forGlow);
        });
        monoSprite = litSprite (monoWord.getBounds(), scale, [&] (juce::Graphics& g, bool forGlow) {
            lightUpFill (g, monoWord, pink, 1.f, forGlow);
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
        "M91.8 179.9Q90.8 180 90.6 179.2Q90.6 178.7 90.9 178.2Q93 175 93.3 171.7Q93.5 168.4 93 165.3Q92.6 163.1 92.2 161.2Q91.7 159.2 91.4 157.6Q91 154.7 91.6 153.3Q91.8 152.8 93 152.1Q94.1 151.4 95.1 150.3Q96.1 149.3 95.9 147.9Q95.8 147.3 95.4 146.8Q95.2 146.4 94.6 146Q94 145.7 93 145.9Q91.9 146.1 90.4 147Q88.8 147.9 86.8 150Q83.6 153.3 79.2 158.5Q74.8 163.8 68.8 172.9Q68.5 173.2 68.1 173.3Q67.6 173.4 67.2 172.9Q66.7 172.4 67.1 171.7Q68.2 170.1 70.2 166.9Q72.3 163.7 75.1 159.9Q77.9 156.1 81 152.5Q84.2 149 87.2 146.5Q90.2 144 92.8 143.6Q95.5 143.2 97.1 145.6Q97.4 146 97.6 146.5Q97.7 146.9 97.8 147.4Q98.1 149.3 97 151.2Q95.9 153.2 93.4 154.5Q93.2 155.4 93.5 157.4Q93.8 159.1 94.2 161.1Q94.7 163 94.9 164Q95.4 166.9 95.4 170.1Q95.4 173.3 94.1 176.7Q96.9 174.9 99.4 172.2Q101.9 169.5 103.6 166Q103.9 165.5 104.3 165.5Q104.8 165.4 105.2 165.9Q105.7 166.5 105.4 167.1Q103.9 170.2 101.4 173Q98.8 175.8 96.3 177.7Q93.7 179.6 91.8 179.9ZM79.7 185.1Q77.2 185.3 75.2 183.9Q73.3 182.4 72.8 179.7Q72.5 177.7 73.2 175.4Q74 172.5 76 168.7Q78 165 80.7 161.4Q83.5 157.7 86.3 155.2Q86.7 154.9 86.9 154.9Q87.8 154.7 88 155.7Q88.1 156.2 87.6 156.6Q84.9 159 82.4 162.5Q79.8 166 78 169.6Q76.1 173.2 75.3 176Q75 176.9 74.9 177.8Q74.9 178.7 75 179.4Q75.3 181.3 76.7 182.3Q78.1 183.2 79.8 182.9Q82.1 182.6 84.2 179.9Q86.3 177.2 86.2 171.8Q86.2 168.2 86 166.6Q85.9 164.9 85.6 162.5Q85.4 161.5 86.4 161.3Q87.5 161.2 87.6 162.2Q87.9 164.8 88.2 168.5Q88.4 172.2 87.8 175.9Q87.2 179.5 85.3 182.1Q83.4 184.7 79.7 185.1ZM80.8 191.3Q79.5 191.5 77.5 191.5Q75.5 191.4 73.4 190.8Q71.3 190.2 69.7 188.6Q68.1 187.1 67.7 184.4Q67.6 184 67.6 183.7Q67.5 183.3 67.5 182.9Q67.5 182 68.4 181.9Q69.5 181.7 69.6 182.6Q69.7 183.1 69.7 183.4Q69.7 183.8 69.7 184Q70.1 186.6 72 187.8Q73.9 189 76.3 189.3Q78.7 189.5 80.5 189.2Q85.2 188.5 88.8 186.7Q92.5 184.9 95.1 182.8Q97.6 180.7 98.9 179.1Q99.2 178.7 99.6 178.6Q100.2 178.5 100.7 179.1Q101.1 179.7 100.6 180.3Q99.2 182.1 96.4 184.4Q93.5 186.7 89.6 188.6Q85.7 190.5 80.8 191.3ZM126 143.1Q125.4 143.2 124.9 142.7Q124.5 142.2 124.9 141.5L130.9 132.4Q131.4 131.8 131.2 131Q131.1 130.1 130.1 129.5Q129.1 128.9 128 129.1Q127 129.2 126 130.3Q124.9 131.6 122.8 134.8Q120.7 138.1 118 142.7Q118 142.8 117.8 143Q117.5 143.2 117.4 143.2L109.3 144.5Q108.2 144.6 108.1 143.6Q107.9 142.6 108.9 142.4L116.5 141.2Q119 136.8 121.1 133.6Q123.2 130.4 124.3 129Q125.6 127.3 127.7 127Q129.7 126.7 131.4 127.7Q133 128.8 133.3 130.6Q133.5 132.1 132.7 133.4Q132.5 133.7 131.5 135.2Q130.6 136.8 129.2 138.8Q127.8 140.8 126.7 142.7Q126.4 143 126 143.1ZM104.5 167.6Q103.6 167.8 103.4 166.9Q103.4 166.6 103.8 165.8Q105.9 162 108.7 157Q111.5 151.9 114.2 146.4Q114.4 146 114.9 145.9Q115.5 145.8 115.9 146.3Q116.4 146.8 116 147.4Q113.3 152.9 110.6 158Q107.8 163.1 105.4 167.1Q105 167.6 104.5 167.6ZM118 178.6Q114.2 179.2 111.9 176.5Q111.4 175.7 110.9 174.9Q110.5 174.1 110.3 173Q110 171.3 110.5 168.8Q111 166.4 112.6 163.4Q113.4 161.6 115.2 158.6Q116.9 155.7 118.9 152.4Q120.8 149.1 122.2 146.3Q122.2 146.2 122.5 146Q122.8 145.8 1"
        "22.9 145.8L131.8 144.4Q132.8 144.2 133 145.2Q133.1 146.3 132.1 146.4L123.8 147.7Q122.4 150.5 120.6 153.7Q118.7 156.9 117 159.8Q115.3 162.7 114.4 164.4Q113.1 167.2 112.7 169.2Q112.2 171.3 112.5 172.7Q112.7 174.2 113.5 175.1Q115 176.9 117.7 176.5Q120.4 176.1 122.9 173.8Q125.5 171.6 127.8 168.3Q130.1 165.1 131.9 161.6Q132.1 161.2 132.6 161.1Q133.1 161 133.6 161.5Q134.1 161.9 133.7 162.6Q130.8 168.5 126.6 173.2Q122.3 177.9 118 178.6ZM115.7 185.2Q111.7 185.9 108.9 183.9Q106.2 182 105.7 177.7Q105.5 176.7 106.6 176.6Q107 176.5 107.4 176.7Q107.8 176.9 107.7 177.5Q108.1 180.3 110.2 182.1Q112.3 183.8 115.8 183.2Q118.3 182.8 121.3 181Q124.3 179.2 127.7 175.8Q127.9 175.5 128.3 175.5Q129.3 175.3 129.5 176.3Q129.5 176.8 129.2 177.2Q125.8 180.7 122.3 182.7Q118.8 184.8 115.7 185.2ZM146.3 164.1Q144.4 164.4 143 163.8Q142.3 163.6 142.2 163Q142.1 162.5 142.5 162.1Q142.9 161.7 143.6 161.9Q144.9 162.2 145.9 162Q148.1 161.7 150.5 160Q152.8 158.3 154.9 155.9Q156.9 153.4 158 150.9Q159.1 148.3 158.8 146.1Q158.1 141.9 153.8 142.6Q149 143.3 145.2 146.5Q141.5 149.7 138.6 154Q135.8 158.3 133.7 162.6Q133.5 163.2 133 163.2Q132.5 163.3 132 162.9Q131.6 162.4 131.9 161.7Q133.9 157.4 136.9 152.8Q139.9 148.3 144 144.8Q148.1 141.4 153.5 140.5Q156.3 140.1 158.3 141.4Q160.4 142.8 160.8 145.8Q161.3 148.5 160 151.5Q158.8 154.5 156.5 157.3Q154.3 160 151.5 161.8Q148.7 163.7 146.3 164.1ZM145.4 174Q142.6 174.5 140.1 173.4Q137.6 172.3 137 168.8Q136.6 165.9 138.1 162.3Q139.7 158.7 142.4 155.2Q145 151.6 148 148.9Q150.9 146.1 153.1 145Q153.2 145 153.3 144.9Q153.3 144.9 153.4 144.8Q154.5 144.7 154.6 145.8Q154.7 146.4 154.1 146.8Q151.9 147.9 149.2 150.6Q146.5 153.2 144.1 156.5Q141.6 159.8 140.1 162.9Q138.7 166.1 139.1 168.5Q139.4 170.7 141.1 171.5Q142.7 172.3 145.1 172Q151.2 171 156.9 166.8Q162.6 162.6 166.1 156.1Q166.3 155.6 166.7 155.6Q167.3 155.5 167.8 156Q168.2 156.5 167.8 157.2Q164.1 163.9 158.1 168.4Q152 173 145.4 174ZM145.9 180.3Q143.2 180.7 140.3 180.3Q137.4 179.9 135.2 178.3Q133 176.7 132.5 173.5Q132.3 172.4 133.3 172.2Q134.4 172.1 134.6 173.2Q134.9 175.2 135.8 176.2Q136.8 177.2 138.9 177.8Q140.5 178.3 142.4 178.3Q144.2 178.4 145.6 178.2Q149.4 177.6 152.8 175.6Q156.2 173.6 158.9 170.8Q159.1 170.6 159.5 170.5Q160.5 170.4 160.7 171.4Q160.8 171.9 160.4 172.3Q157.5 175.3 153.8 177.4Q150.1 179.6 145.9 180.3ZM167.1 157.7Q166.5 157.8 166.1 157.4Q165.7 156.9 166 156.2Q167.9 152.8 169.6 148.7Q171.3 144.5 172.5 141Q173.7 137.5 174 136Q175.1 131.7 177 129.7Q179 127.6 181.1 127.3Q183.3 126.9 185.2 128.2Q187 129.5 187.4 131.9Q187.6 133.1 187.1 135.1Q186.9 135.8 186.2 135.9Q185.7 135.9 185.3 135.6Q184.9 135.2 185.1 134.6Q185.4 133.2 185.3 132.3Q185 130.9 183.9 130Q182.9 129.1 181.4 129.4Q179.9 129.6 178.4 131.3Q176.9 133 176 136.5Q175.6 138.2 174.4 141.7Q173.2 145.3 171.4 149.5Q169.7 153.6 167.8 157.2Q167.6 157.7 167.1 157.7ZM192.5 166.2Q191.2 166.4 190.2 166Q188.2 165.1 187.9 163Q187.5 160.7 188.6 157.9Q189.7 155 191.1 152.4Q192.6 149.8 193.1 148.4Q193.7 146.9 194.3 145.4Q194.9 144 194.6 142.4Q194.5 1"
        "41.6 193.9 140.8Q193.2 140 191.5 139.6Q189.7 139.2 186.1 139.8Q185.4 139.9 184.5 140.1Q183.6 140.4 182.5 140.6L182.3 140.6Q181.3 140.7 181.2 139.7Q181 138.7 181.9 138.5Q182.7 138.3 183.6 138.1Q184.6 137.9 185.4 137.8Q189.4 137.1 192.8 137.8Q196.2 138.5 196.8 141.8Q197.1 143.8 196 146.6Q194.8 150.4 192.8 153.8Q190.9 157.2 189.9 161.1Q189.9 161.4 189.9 161.7Q189.9 162 189.9 162.3Q190.1 163.7 191 164.1Q191.6 164.3 192.2 164.2Q193.7 163.9 195.7 162.1Q197.7 160.3 199.7 157.8Q201.6 155.3 203.2 153.1Q204.7 150.9 205.3 149.9Q205.5 149.4 206 149.4Q206.5 149.3 207 149.8Q207.5 150.3 207.1 151Q206.2 152.6 203.6 156.1Q201 159.6 198.1 162.7Q195.2 165.8 192.5 166.2ZM167.8 166.9Q167.2 167 166.7 166.4Q166.2 165.9 166.8 165.3Q169.6 161.4 172.1 156.9Q174.5 152.3 176.2 148.6Q177.9 144.9 178.2 143.4Q178.4 142.8 179 142.7Q179.5 142.6 179.9 143Q180.3 143.3 180.2 144Q179.9 145.5 178.2 149.3Q176.5 153.2 173.9 157.9Q171.4 162.5 168.4 166.5Q168.2 166.8 167.8 166.9ZM188.7 174.6Q185.2 175.2 182.3 173.9Q179.4 172.5 178.8 168.4Q178.2 165.1 179.5 160.9Q180.7 156.6 182.6 152.5Q184.4 148.4 186 145.4Q186.2 144.9 186.7 144.8Q187.2 144.8 187.7 145.2Q188.2 145.6 187.8 146.3Q186.4 149.1 184.6 153.1Q182.7 157 181.5 161.1Q180.3 165.1 180.8 168.1Q181.3 170.9 183.2 172Q185.1 173.1 188 172.6Q191.7 172.1 195.7 169.4Q199.8 166.8 201.7 163.4Q201.9 163 202.4 162.9Q202.9 162.8 203.4 163.3Q203.9 163.8 203.5 164.4Q201.2 168.1 197.1 171Q192.9 174 188.7 174.6ZM219.6 152.5Q217.8 152.8 216.3 152.2Q215.6 151.9 215.6 151.4Q215.5 150.9 215.9 150.5Q216.3 150 216.9 150.3Q218.3 150.6 219.3 150.4Q221.4 150.1 223.8 148.4Q226.2 146.7 228.2 144.3Q230.2 141.8 231.4 139.2Q232.5 136.6 232.1 134.5Q231.5 130.3 227.2 131Q222.3 131.7 218.6 134.9Q214.8 138.1 212 142.4Q209.1 146.7 207.1 151Q206.8 151.5 206.3 151.6Q205.8 151.7 205.4 151.2Q204.9 150.8 205.2 150.1Q207.3 145.8 210.2 141.2Q213.2 136.6 217.3 133.2Q221.5 129.7 226.8 128.9Q229.6 128.5 231.7 129.8Q233.7 131.2 234.2 134.2Q234.6 136.9 233.4 139.9Q232.1 142.9 229.8 145.6Q227.6 148.4 224.8 150.2Q222.1 152.1 219.6 152.5ZM218.8 162.4Q216 162.8 213.5 161.8Q210.9 160.7 210.4 157.2Q209.9 154.3 211.5 150.7Q213.1 147.1 215.7 143.6Q218.4 140 221.3 137.2Q224.2 134.5 226.5 133.4Q226.6 133.4 226.6 133.3Q226.7 133.2 226.8 133.2Q227.8 133.1 228 134.2Q228.1 134.8 227.4 135.2Q225.3 136.3 222.6 138.9Q219.9 141.6 217.4 144.9Q214.9 148.2 213.5 151.3Q212 154.5 212.4 156.9Q212.8 159.1 214.4 159.9Q216.1 160.7 218.4 160.3Q224.5 159.4 230.2 155.2Q235.9 150.9 239.4 144.5Q239.7 144 240.1 144Q240.7 143.9 241.1 144.4Q241.6 144.9 241.2 145.6Q237.5 152.3 231.4 156.8Q225.3 161.4 218.8 162.4ZM219.2 168.6Q216.6 169.1 213.7 168.7Q210.7 168.3 208.5 166.7Q206.3 165.1 205.8 161.9Q205.7 160.8 206.7 160.6Q207.7 160.5 207.9 161.6Q208.2 163.5 209.2 164.5Q210.1 165.6 212.2 166.2Q213.9 166.6 215.7 166.7Q217.6 166.8 218.9 166.6Q222.7 166 226.1 164Q229.5 162 232.3 159.2Q232.4 159 232.8 158.9Q233.9 158.7 234 159.8Q234.1 160.3 233.8 160.7Q230.9 163.6 227.1 165.8Q223.4 168 219.2 168.6ZM267.1 142.5Q266.5 142.6 2"
        "66 142.2Q265.6 141.7 265.9 141Q268.3 136 267.6 131.8Q267.1 128.8 265 127.2Q263 125.6 259.4 126.2Q254 127 249.7 132.5Q245.3 138 241.1 145.8Q240.8 146.2 240.5 146.2Q240 146.3 239.6 145.7Q239.1 145.2 239.4 144.5Q242.2 139.3 245.1 135Q247.9 130.6 251.3 127.8Q254.7 124.9 258.8 124.2Q264 123.4 266.5 125.6Q269.1 127.7 269.6 131.2Q270 133.7 269.5 136.6Q269 139.4 267.8 142Q267.5 142.5 267.1 142.5ZM250.6 158.2Q248.5 158.5 247.1 157.2Q245.6 155.9 245.3 153.6Q244.8 150.5 246 146.5Q247.3 142.5 249.7 138.7Q252.1 134.9 254.9 132.2Q257.8 129.6 260.4 129.2Q261.8 128.9 262 130Q262 130.4 261.8 130.8Q261.5 131.2 261 131.2Q258.8 131.3 256.3 133.7Q253.8 136.1 251.6 139.6Q249.4 143.1 248.2 146.8Q246.9 150.6 247.3 153.3Q247.6 154.7 248.2 155.5Q248.9 156.4 250.3 156.1Q252 155.9 253.6 154.5Q255.3 153.1 256.6 151.3Q257.9 149.6 258.4 148.1Q258.6 147.6 259.1 147.5Q259.7 147.4 260.1 147.8Q260.6 148.2 260.3 148.9Q259.6 150.6 258.2 152.6Q256.7 154.7 254.8 156.3Q252.8 157.8 250.6 158.2ZM266.6 147.2Q263.2 147.8 260.4 146.1Q257.6 144.4 257.1 141Q256.9 139.7 257 138.3Q257.1 136.8 257.6 135.2Q257.8 134.5 258.5 134.4Q259 134.3 259.4 134.7Q259.8 135 259.6 135.7Q259.2 137 259.1 138.2Q259 139.4 259.2 140.4Q259.6 143.2 261.7 144.4Q263.8 145.6 266.4 145.2Q268.6 144.8 270.8 143.3Q273 141.8 274.6 139Q274.8 138.6 275.2 138.5Q275.7 138.4 276.2 138.9Q276.7 139.4 276.4 140Q274.5 143.3 271.9 145Q269.3 146.8 266.6 147.2ZM251.5 164.7Q247 165.4 243.6 162.9Q240.2 160.5 239.9 156.4Q239.8 155.4 240.8 155.2Q241.2 155.2 241.6 155.5Q242 155.8 242 156.3Q242.2 159 244.9 161.1Q247.7 163.3 251.2 162.7Q253.6 162.4 256.1 160.5Q258.5 158.6 260.6 154.8Q260.6 154.8 261.2 153.9Q261.7 153 262.4 151.9Q263 150.7 263.2 150.1Q263.5 149.4 264 149.3Q264.5 149.3 264.9 149.7Q265.4 150.1 265.1 150.7Q264.7 152.1 263.9 153.4Q263 154.6 262.4 155.9Q260.1 160.1 257.2 162.1Q254.3 164.2 251.5 164.7Z";
    }

    static const char* monoPathData()
    {
        return
        "M83.2 245.7Q82.6 245.7 82.1 245.1Q81.6 244.5 82 243.8Q86.5 236.6 90.7 229.4Q94.8 222.1 99.7 215.1Q101 213.3 102.4 212.4Q103.9 211.5 105.5 211.3Q107.9 210.9 109.9 211.8Q111.9 212.8 112.2 214.5Q112.3 215.4 111.6 216.7Q111.3 217.2 110.8 217.2Q110.1 217.3 109.6 216.8Q109.1 216.2 109.5 215.4Q109.7 215.1 109.7 214.9Q109.6 213.9 107.8 213.6Q107.4 213.5 107 213.5Q106.6 213.5 106 213.6Q104.9 213.8 103.7 214.5Q102.6 215.1 101.6 216.5Q96.8 223.3 92.7 230.6Q88.6 237.9 84.1 245Q83.8 245.6 83.2 245.7ZM97.6 239Q97 239.1 96.5 238.5Q96 237.9 96.5 237.2Q98.8 233.4 102.3 228.9Q105.7 224.4 110.2 220.9Q114.6 217.5 119.7 216.7Q121.4 216.4 123.2 216.6Q125 216.8 126.6 217.5Q127.3 217.8 127.4 218.4Q127.5 219 127 219.5Q126.4 220 125.5 219.6Q124.3 219.1 122.9 219Q121.4 218.8 120.1 219Q115.6 219.8 111.5 222.9Q107.3 226 104.1 230.2Q100.8 234.4 98.5 238.4Q98.2 238.9 97.6 239ZM150.7 248.7Q148.6 249 146.9 248Q145.2 246.9 144.8 244.7Q144.5 243 145.7 239.5Q147 236 148.6 232Q150.3 227.9 151.5 224.5Q152.7 221 152.5 219.6Q152.1 216.9 149.5 215.8Q146.9 214.8 143.9 215.3Q139.4 216 135.3 219.1Q131.3 222.3 128 226.5Q124.7 230.7 122.4 234.6Q122.1 235.1 121.6 235.2Q121 235.3 120.4 234.7Q119.9 234.1 120.3 233.5Q122.6 229.6 126.1 225.1Q129.6 220.6 134 217.1Q138.4 213.7 143.5 212.9Q145.7 212.6 148.2 213Q150.6 213.4 152.5 214.9Q154.4 216.4 154.9 219.2Q155.1 221 154 224.6Q152.8 228.2 151.1 232.3Q149.4 236.4 148.2 239.7Q147 243 147.2 244.3Q147.6 246.8 150.3 246.3Q153 245.9 155.6 243.1Q158.2 240.2 160.2 236.7Q162.3 233.1 163.4 230.9Q163.7 230.4 164.1 230.3Q164.7 230.2 165.4 230.7Q166 231.2 165.5 232Q164.2 234.6 162 238.4Q159.7 242.2 156.8 245.2Q154 248.2 150.7 248.7ZM114.4 263.2Q112.1 263.6 110.6 262.1Q109.2 260.6 108.9 258.7Q108.6 256.8 109.2 254.1Q109.9 251.3 110.8 248.5Q111.8 245.7 112.3 243.8Q112.6 243.1 113.3 243Q113.9 242.9 114.4 243.3Q114.9 243.8 114.6 244.6Q114.2 246.1 113.3 248.8Q112.3 251.5 111.7 254.2Q111 256.8 111.2 258.4Q111.7 261.2 114.1 260.8Q116.4 260.4 118 257Q119.6 253.6 121.5 248.5Q123.3 243.3 126.1 237.7Q128.8 232 133.3 227Q137.7 222.1 144.7 219L145.1 219Q146.3 218.8 146.5 220Q146.6 220.8 145.7 221.2Q138.6 224.2 134 229.9Q129.4 235.6 126.3 242.5Q123.2 249.5 120.7 256.7Q120.1 258.5 118.7 260.6Q117.2 262.8 114.4 263.2ZM90.6 267Q88.1 267.4 86.7 265.9Q85.4 264.4 85 262.5Q84.7 260.6 85.4 257.8Q86.1 255 87 252.3Q88 249.5 88.5 247.6Q88.8 246.8 89.5 246.7Q90.1 246.6 90.6 247.1Q91.1 247.6 90.8 248.3Q90.3 249.9 89.4 252.6Q88.5 255.3 87.8 257.9Q87.2 260.6 87.4 262.1Q87.9 265 90.2 264.6Q92.6 264.2 94.2 260.8Q95.8 257.4 97.6 252.2Q99.5 247.1 102.2 241.4Q105 235.8 109.4 230.8Q113.9 225.9 120.9 222.8L121.3 222.7Q122.5 222.6 122.6 223.7Q122.8 224.6 121.9 225Q114.8 228 110.2 233.7Q105.6 239.3 102.5 246.3Q99.4 253.3 96.9 260.5Q96.3 262.3 94.8 264.4Q93.3 266.5 90.6 267ZM146 258.3Q143.5 258.7 140.9 258.5Q138.3 258.2 136.3 256.6Q134.3 255.1 133.7 251.6Q133.1 247.8 134.5 243.1Q135.8 238.4 137.9 234Q140 229.5 141.7 226.6Q142 226 142.4 226Q143.2 225.8 143.7 226.5Q144.2 227.1 143.7 227.8Q142 230.8 14"
        "0 235.1Q138 239.4 136.8 243.7Q135.6 248.1 136.1 251.3Q136.7 254.7 139.3 255.6Q141.9 256.5 145.6 255.9Q149.4 255.3 152.8 253.2Q156.1 251.1 158.9 248.4Q159.1 248.1 159.5 248Q160.7 247.8 160.9 249Q161 249.6 160.6 250Q157.7 253.1 154 255.4Q150.3 257.6 146 258.3ZM195.4 228.5Q194.7 228.6 194.2 228.1Q193.7 227.5 194.1 226.8Q196.8 221 196 216.1Q195.5 212.7 193.1 210.8Q190.7 209 186.5 209.6Q180.3 210.6 175.3 216.9Q170.3 223.2 165.4 232.3Q165.1 232.7 164.8 232.7Q164.2 232.8 163.7 232.2Q163.1 231.5 163.5 230.8Q166.7 224.8 170 219.8Q173.3 214.7 177.3 211.4Q181.2 208.2 185.9 207.4Q191.8 206.5 194.8 208.9Q197.7 211.4 198.4 215.4Q198.8 218.4 198.2 221.6Q197.7 224.9 196.2 227.9Q195.9 228.4 195.4 228.5ZM176.4 246.6Q174 247 172.3 245.5Q170.7 244 170.3 241.2Q169.7 237.7 171.1 233.1Q172.6 228.5 175.4 224.1Q178.1 219.7 181.4 216.6Q184.7 213.5 187.7 213.1Q189.3 212.8 189.5 214Q189.6 214.5 189.3 214.9Q189 215.4 188.4 215.4Q185.9 215.5 183 218.3Q180.1 221.1 177.5 225.1Q175 229.2 173.6 233.5Q172.1 237.8 172.6 241Q172.9 242.5 173.6 243.5Q174.4 244.5 176.1 244.2Q178 243.9 179.9 242.3Q181.8 240.7 183.3 238.7Q184.8 236.6 185.4 234.9Q185.7 234.3 186.3 234.2Q186.9 234.1 187.4 234.6Q188 235 187.6 235.8Q186.8 237.8 185.1 240.1Q183.5 242.5 181.2 244.4Q178.9 246.2 176.4 246.6ZM194.9 233.9Q190.9 234.5 187.7 232.6Q184.5 230.7 183.9 226.7Q183.6 225.3 183.8 223.6Q184 221.9 184.5 220Q184.8 219.2 185.5 219.1Q186.1 219 186.5 219.5Q187 219.9 186.8 220.6Q186.3 222.2 186.2 223.5Q186.1 224.9 186.3 226Q186.8 229.2 189.2 230.6Q191.6 232 194.6 231.5Q197.2 231.1 199.7 229.4Q202.2 227.7 204 224.5Q204.3 223.9 204.8 223.9Q205.4 223.8 206 224.3Q206.5 224.9 206.2 225.6Q204 229.3 200.9 231.4Q197.9 233.4 194.9 233.9ZM177.4 254.1Q172.3 254.9 168.3 252Q164.3 249.2 164.1 244.5Q163.9 243.3 165.1 243.1Q165.6 243.1 166 243.4Q166.5 243.8 166.5 244.4Q166.7 247.5 169.9 250Q173 252.5 177.1 251.8Q179.9 251.4 182.7 249.2Q185.5 247.1 188 242.7Q188 242.7 188.6 241.6Q189.2 240.5 190 239.3Q190.8 238 191 237.2Q191.2 236.4 191.8 236.4Q192.4 236.3 192.9 236.7Q193.4 237.2 193.2 238Q192.7 239.5 191.7 241Q190.7 242.5 190 243.9Q187.4 248.7 184 251.1Q180.7 253.5 177.4 254.1ZM205.3 226.3Q204.7 226.4 204.2 225.8Q203.7 225.1 204 224.5Q207.1 219.7 209.2 216Q211.4 212.4 213.3 208.7Q215.2 205 217.4 200.5Q218.4 198.5 219.9 197.5Q221.5 196.4 223 196.2Q225.5 195.8 227.6 196.9Q229.6 198 229.9 199.8Q230.1 200.9 229.4 202Q229.1 202.4 228.6 202.5Q228 202.6 227.5 202Q227 201.4 227.5 200.6Q227.6 200.4 227.5 200.1Q227.5 199.7 227 199.3Q226.6 198.9 225.2 198.6Q224.3 198.4 223.4 198.6Q222.3 198.7 221.3 199.4Q220.2 200.1 219.5 201.6Q217.2 206.1 215.3 209.8Q213.4 213.5 211.3 217.2Q209.2 221 206.2 225.7Q205.9 226.2 205.3 226.3ZM248.8 233.2Q246.9 233.5 245.2 232.8Q243.4 232.2 243.1 230.4Q242.9 229.2 243.4 228.1Q244 226.4 245.2 223Q246.5 219.6 247.9 215.8Q249.2 212 250 208.7Q250.9 205.5 250.6 204.1Q250.2 201.4 247.7 200.3Q245.1 199.2 242.2 199.7Q237.5 200.4 233.9 203.6Q230.3 206.8 227.5 210.9Q224.8 215 222.6 218.7Q222.3 219.3 221.7 219.4Q221.1 219."
        "4 220.6 218.9Q220.1 218.3 220.5 217.6Q223 213.4 225.9 209.1Q228.9 204.7 232.8 201.4Q236.7 198.1 241.8 197.3Q243.9 197 246.4 197.4Q248.8 197.8 250.7 199.3Q252.5 200.9 253 203.7Q253.3 205.5 252.4 208.8Q251.6 212.2 250.2 216.1Q248.9 220 247.6 223.5Q246.4 227 245.7 228.9Q245.4 229.4 245.5 229.9Q245.6 230.7 246.6 230.8Q247.6 230.9 248.4 230.8Q251.1 230.4 253.7 227.5Q256.3 224.7 258.4 221.1Q260.5 217.6 261.6 215.3Q261.9 214.8 262.4 214.7Q263 214.6 263.6 215.1Q264.2 215.6 263.8 216.5Q262.5 219.1 260.2 222.8Q258 226.6 255 229.6Q252.1 232.6 248.8 233.2ZM212.7 247.6Q210.2 248 208.8 246.5Q207.4 245.1 207.1 243.2Q206.9 241.6 207.8 238.7Q208.6 235.8 210 232.4Q211.3 229 212.6 226Q213.8 223 214.3 221.2Q214.6 220.5 215.3 220.4Q215.9 220.3 216.4 220.7Q216.9 221.1 216.6 221.9Q216.1 223.4 215 226.4Q213.8 229.3 212.5 232.7Q211.1 236.1 210.2 238.8Q209.3 241.6 209.5 242.8Q209.9 245.6 212.3 245.3Q214.7 244.9 216.2 242.4Q217.8 239.9 219.1 236Q220.5 232.2 222.2 227.7Q223.9 223.1 226.4 218.5Q229 213.9 233 210Q237 206 243 203.5L243.4 203.4Q244.5 203.2 244.7 204.4Q244.9 205.2 243.9 205.6Q238.1 208.1 234.3 212Q230.5 215.9 228.1 220.5Q225.6 225 224 229.7Q222.4 234.3 220.9 238.2Q219.5 242.1 217.6 244.6Q215.7 247.2 212.7 247.6ZM244.1 242.8Q240.4 243.4 237.3 241.5Q234.2 239.7 233.5 235.5Q233.4 235 233.3 234.6Q233.3 234.2 233.3 233.7Q233.2 230.9 234.2 227.2Q235.1 223.5 236.6 219.9Q238 216.3 239.2 213.8Q239.4 213.1 240 213Q240.6 213 241.1 213.5Q241.6 214 241.3 214.9Q241.3 214.9 240.4 216.8Q239.5 218.7 238.5 221.7Q237.2 225.2 236.3 228.8Q235.4 232.5 235.8 235Q236.3 238.2 238.6 239.5Q240.8 240.9 243.7 240.4Q247.5 239.8 251 237.7Q254.4 235.6 257 232.8Q257.2 232.6 257.7 232.5Q258.9 232.3 259.1 233.5Q259.1 234.1 258.7 234.5Q255.8 237.5 252.2 239.8Q248.5 242.1 244.1 242.8ZM293.7 212.9Q293 213 292.5 212.5Q292 212 292.3 211.2Q295.1 205.4 294.3 200.6Q293.8 197.1 291.3 195.3Q288.9 193.4 284.8 194.1Q278.6 195 273.6 201.4Q268.6 207.7 263.7 216.7Q263.4 217.1 263 217.2Q262.4 217.3 261.9 216.6Q261.4 216 261.7 215.2Q264.9 209.2 268.3 204.2Q271.6 199.2 275.5 195.9Q279.4 192.6 284.2 191.8Q290.1 190.9 293 193.4Q296 195.8 296.6 199.8Q297.1 202.8 296.5 206Q295.9 209.3 294.5 212.3Q294.2 212.9 293.7 212.9ZM274.7 231Q272.2 231.4 270.6 229.9Q268.9 228.4 268.5 225.7Q267.9 222.1 269.4 217.5Q270.9 212.9 273.6 208.5Q276.4 204.1 279.7 201.1Q283 198 285.9 197.5Q287.6 197.3 287.8 198.4Q287.8 198.9 287.5 199.4Q287.3 199.9 286.6 199.8Q284.1 200 281.2 202.8Q278.3 205.5 275.8 209.6Q273.3 213.6 271.8 217.9Q270.4 222.2 270.9 225.4Q271.1 227 271.9 227.9Q272.7 228.9 274.3 228.6Q276.2 228.3 278.2 226.8Q280.1 225.2 281.6 223.1Q283.1 221 283.7 219.4Q283.9 218.7 284.5 218.6Q285.1 218.5 285.7 219Q286.2 219.5 285.9 220.2Q285.1 222.2 283.4 224.6Q281.7 227 279.5 228.8Q277.2 230.6 274.7 231ZM293.1 218.4Q289.2 219 286 217.1Q282.8 215.1 282.1 211.1Q281.9 209.7 282.1 208Q282.2 206.4 282.8 204.5Q283 203.7 283.7 203.6Q284.3 203.5 284.8 203.9Q285.3 204.3 285 205.1Q284.6 206.6 284.5 208Q284.4 209.3 284.6 210.5Q285.1 213.7 287.5 215.1Q2"
        "89.9 216.4 292.9 216Q295.5 215.6 298 213.8Q300.5 212.1 302.3 208.9Q302.6 208.4 303.1 208.3Q303.6 208.2 304.2 208.8Q304.8 209.3 304.4 210Q302.2 213.8 299.2 215.8Q296.2 217.9 293.1 218.4ZM275.6 238.5Q270.5 239.3 266.6 236.5Q262.6 233.6 262.3 229Q262.2 227.8 263.3 227.6Q263.8 227.5 264.3 227.9Q264.8 228.2 264.8 228.8Q265 231.9 268.1 234.4Q271.3 236.9 275.4 236.2Q278.1 235.8 280.9 233.7Q283.8 231.5 286.2 227.1Q286.2 227.1 286.9 226Q287.5 225 288.2 223.7Q289 222.4 289.3 221.7Q289.5 220.9 290.1 220.8Q290.7 220.7 291.2 221.2Q291.7 221.6 291.4 222.4Q291 223.9 290 225.4Q289 226.9 288.3 228.4Q285.6 233.2 282.3 235.6Q279 238 275.6 238.5Z";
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
