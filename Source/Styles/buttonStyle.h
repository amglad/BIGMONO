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
    virtual void advance (float /*seconds*/) {}
    
protected:
    // how far t is through the part of the animation between start and end, 0 to 1
    static float stage (float t, float start, float end) { return juce::jlimit (0.f, 1.f, (t - start) / (end - start)); }
    
    static float easeOut (float t) { return 1.f - (1.f - t) * (1.f - t) * (1.f - t); }
    static float easeOutBack (float t) { float u = t - 1.f; return 1.f + u * u * (2.7f * u + 1.7f); }
    
    static juce::Path createTextPath (const juce::String& text) {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (BIGMONO::Fonts::museoSansBold().withHeight (100.f), text, 0.f, 0.f);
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
