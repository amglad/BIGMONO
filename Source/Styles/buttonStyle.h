/*
  ==============================================================================

    buttonStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../Assets.h"

/* ============================================================================== */
// glow for anything that should light up (phosphor, neon...). draw() paints into an offscreen
// layer at half the screen's resolution (a blur looks the same either way, and it's a quarter of
// the work), blurs it with melatonin, lays the blurred copy down `passes` times (more = stronger
// bloom), then draws the sharp version straight on screen on top.
// pass a contentKey that changes whenever what's drawn changes, and the layer is only redrawn
// and re-blurred when it does; leave it at -1 to redraw every frame. area can be just the part
// of the button that glows, which keeps the layer small
class GlowLayer {
public:
    explicit GlowLayer (int passesToDraw = 2) : passes (passesToDraw) {}
    
    // radius is in component pixels; drawFn is called with a Graphics in component coordinates
    template <typename DrawFn>
    void draw (juce::Graphics& g, juce::Rectangle<float> area, float radius, DrawFn&& drawFn,
               bool drawSharp = true, juce::int64 contentKey = -1, float opacity = 1.f) {
        float scale = 0.5f * g.getInternalContext().getPhysicalPixelScaleFactor();
        int w = juce::roundToInt (area.getWidth() * scale), h = juce::roundToInt (area.getHeight() * scale);
        if (w <= 0 || h <= 0)
            return;
        
        size_t blurRadius = (size_t) juce::jmax (1, juce::roundToInt (radius * scale));
        bool remade = false;
        if (! layer.isValid() || layer.getWidth() != w || layer.getHeight() != h || blurRadius != lastRadius || area != lastArea) {
            layer = juce::Image (juce::Image::ARGB, w, h, true);
            blur.setRadius (blurRadius);
            lastRadius = blurRadius;
            lastArea = area;
            remade = true;
        }
        
        if (remade || contentKey < 0 || contentKey != lastKey) {
            layer.clear (layer.getBounds());
            {
                juce::Graphics lg (layer);
                lg.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
                drawFn (lg);
            }
            blur.update (layer);
            lastKey = contentKey;
        }
        
        auto toScreen = juce::AffineTransform::scale (1.f / scale).translated (area.getX(), area.getY());
        g.setOpacity (opacity);
        for (int i = 0; i < passes; ++i)
            g.drawImageTransformed (blur.render(), toScreen);
        g.setOpacity (1.f);
        
        if (drawSharp)
            drawFn (g);
    }
    
    // a cheap key from a handful of values, for draw()'s contentKey
    static juce::int64 keyFor (std::initializer_list<float> values) {
        juce::uint64 key = 1469598103934665603ull;
        for (float v : values)
            key = (key ^ (juce::uint64) (juce::int64) std::round (v * 2048.f)) * 1099511628211ull;
        return (juce::int64) (key >> 1);
    }
    
private:
    int passes;
    size_t lastRadius = 0;
    juce::int64 lastKey = -1;
    juce::Rectangle<float> lastArea;
    juce::Image layer;
    melatonin::CachedBlur blur { 2 };
};

/* ============================================================================== */
// a picture of part of a style, drawn once and reused. for anything that doesn't change from
// frame to frame (a dial face, a glass overlay, static glowing parts): draw() only calls drawFn
// again when the key, the area or the screen scale changes, otherwise it just draws the stored
// image, at the given opacity
class CachedLayer {
public:
    template <typename DrawFn>
    void draw (juce::Graphics& g, juce::Rectangle<float> area, juce::int64 key, DrawFn&& drawFn, float opacity = 1.f) {
        // whole and quarter steps, so a small animated scale (like a press) doesn't redraw every frame
        float scale = juce::jmax (1.f, std::ceil (g.getInternalContext().getPhysicalPixelScaleFactor() * 4.f) / 4.f);
        int w = juce::roundToInt (area.getWidth() * scale), h = juce::roundToInt (area.getHeight() * scale);
        if (w <= 0 || h <= 0)
            return;
        
        if (! image.isValid() || image.getWidth() != w || image.getHeight() != h || key != lastKey || area != lastArea || scale != lastScale) {
            if (image.isValid() && image.getWidth() == w && image.getHeight() == h)
                image.clear (image.getBounds());
            else
                image = juce::Image (juce::Image::ARGB, w, h, true);
            
            juce::Graphics lg (image);
            lg.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
            drawFn (lg);
            lastKey = key;
            lastArea = area;
            lastScale = scale;
        }
        
        g.setOpacity (opacity);
        g.drawImageTransformed (image, juce::AffineTransform::scale (1.f / scale).translated (area.getX(), area.getY()));
        g.setOpacity (1.f);
    }
    
    void reset() { image = {}; }
    
private:
    juce::Image image;
    juce::int64 lastKey = 0;
    juce::Rectangle<float> lastArea;
    float lastScale = 0.f;
};

/* ============================================================================== */
// one look for the mono button. a style can draw itself at any point of its own
// entrance (presence 0 -> 1, played backwards when it leaves) and of the
// stereo/mono change (mono 0 -> 1), so each one animates in and out its own way
class ButtonStyle {
public:
    virtual ~ButtonStyle() {}
    
    // bounds is always square
    virtual void resized (juce::Rectangle<float> bounds) = 0;
    virtual void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) = 0;
    
    // a style that keeps moving while it sits there (ambient) gets advance() every frame it's shown
    virtual bool isAmbient() const { return false; }
    
    // the window colour behind this style (the arrows turn dark or light to suit it)
    virtual juce::Colour backgroundColour() const { return BIGMONO::Colours::background; }
    
    // how long this style takes to come in (presence 0 -> 1). leaving is always quick
    virtual float entranceSeconds() const { return 0.5f; }
    
    // a style that plays its own longer stereo/mono animation says it's still busy, so the
    // button keeps stepping (advance and repaint) until it's done
    virtual bool isBusy() const { return false; }
    virtual void advance (float /*seconds*/) {}
    
    // a style with a part you can grab and drag between stereo (0) and mono (1), like a switch.
    // canDrag says whether a point is on that part, and dragTo where a drag that started at
    // `start` with the button at `startMono` has got to now that the mouse is at `now`
    virtual bool canDrag (juce::Point<float> /*point*/, float /*mono*/) const { return false; }
    virtual float dragTo (juce::Point<float> /*start*/, float startMono, juce::Point<float> /*now*/) const { return startMono; }
    
protected:
    // how far t is through the part of the animation between start and end, 0 to 1
    static float stage (float t, float start, float end) { return juce::jlimit (0.f, 1.f, (t - start) / (end - start)); }
    
    static float easeOut (float t) { return 1.f - (1.f - t) * (1.f - t) * (1.f - t); }
    static float easeOutBack (float t) { float u = t - 1.f; return 1.f + u * u * (2.7f * u + 1.7f); }
    
    static juce::Path createTextPath (const juce::String& text, const juce::Font& font = BIGMONO::Fonts::museoSansBold()) {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font.withHeight (100.f), text, 0.f, 0.f);
        juce::Path path;
        glyphs.createPath (path);
        return path;
    }
    
    // scales a text path to the given width and centres it on a point
    static juce::Path fitText (const juce::Path& text, float width, juce::Point<float> centre) {
        auto fitted = text;
        float scale = width / text.getBounds().getWidth();
        fitted.applyTransform (juce::AffineTransform::scale (scale));
        auto b = fitted.getBounds();
        fitted.applyTransform (juce::AffineTransform::translation (centre.x - b.getCentreX(), centre.y - b.getCentreY()));
        return fitted;
    }
};
