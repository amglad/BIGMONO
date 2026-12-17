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
// layer at screen resolution, blurs it with melatonin, then lays the blurred copy down `passes`
// times (more = stronger bloom) with the sharp copy on top. the layer is remade when the size
// or screen scale changes, otherwise it's reused every frame
class GlowLayer {
public:
    explicit GlowLayer (int passesToDraw = 2) : passes (passesToDraw) {}
    
    // radius is in component pixels; draw is called with a Graphics in component coordinates
    template <typename DrawFn>
    void draw (juce::Graphics& g, juce::Rectangle<float> area, float radius, DrawFn&& drawFn) {
        float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        int w = juce::roundToInt (area.getWidth() * scale), h = juce::roundToInt (area.getHeight() * scale);
        if (w <= 0 || h <= 0)
            return;
        
        size_t blurRadius = (size_t) juce::jmax (2, juce::roundToInt (radius * scale));
        if (! layer.isValid() || layer.getWidth() != w || layer.getHeight() != h || blurRadius != lastRadius) {
            layer = juce::Image (juce::Image::ARGB, w, h, true);
            blur.setRadius (blurRadius);
            lastRadius = blurRadius;
        }
        
        layer.clear (layer.getBounds());
        {
            juce::Graphics lg (layer);
            lg.addTransform (juce::AffineTransform::translation (-area.getX(), -area.getY()).scaled (scale));
            drawFn (lg);
        }
        
        blur.update (layer);
        auto toScreen = juce::AffineTransform::scale (1.f / scale).translated (area.getX(), area.getY());
        for (int i = 0; i < passes; ++i)
            g.drawImageTransformed (blur.render(), toScreen);
        g.drawImageTransformed (layer, toScreen);
    }
    
private:
    int passes;
    size_t lastRadius = 0;
    juce::Image layer;
    melatonin::CachedBlur blur { 2 };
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
    
    // how long this style takes to come in (presence 0 -> 1). leaving is always quick
    virtual float entranceSeconds() const { return 0.5f; }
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
