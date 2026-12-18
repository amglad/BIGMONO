/*
  ==============================================================================

    eamesStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// eames: mid-century. a walnut ring round a cream face, with flat coloured balls on thin black
// stems, like a coat rack from the 50s. stereo is two balls (teal L, mustard R) leaning apart,
// mono swings them together into one bigger orange ball. comes in like it's being put
// together: the wood ring, then the face, then the stems grow up and the balls pop on
class EamesStyle : public ButtonStyle {
public:
    EamesStyle() {}
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::eames; }
    float buttonRadius() const override { return 0.385f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        size = bounds.getWidth();
        centre = bounds.getCentre();
        woodRadius = size * 0.385f;
        faceRadius = size * 0.355f;
        
        pivot = centre.translated (0.f, size * 0.17f);
        leftBall = centre.translated (-size * 0.12f, -size * 0.07f);
        rightBall = centre.translated (size * 0.12f, -size * 0.07f);
        monoBall = centre.translated (0.f, -size * 0.1f);
        ballRadius = size * 0.07f;
        stem = juce::jmax (1.f, size * 0.006f);
        
        labelFont = BIGMONO::Fonts::albertSans().withHeight (size * 0.036f).withExtraKerningFactor (0.05f);
        labelY = centre.y + size * 0.255f;
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float wood = easeOut (stage (presence, 0.f, 0.35f));
        float face = easeOut (stage (presence, 0.12f, 0.42f));
        float stems = easeOut (stage (presence, 0.35f, 0.65f));
        float leftPop = easeOutBack (stage (presence, 0.5f, 0.78f));
        float rightPop = easeOutBack (stage (presence, 0.58f, 0.86f));
        float label = stage (presence, 0.75f, 1.f);
        float swing = smooth (mono);
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        // walnut ring, with a few faint grain lines round it
        g.setColour (walnut.withAlpha (wood));
        g.fillEllipse (circleBounds (centre, woodRadius * (0.85f + 0.15f * wood)));
        g.setColour (walnut.darker (0.35f).withAlpha (0.35f * wood));
        for (int i = 0; i < 3; ++i) {
            float r = faceRadius + (woodRadius - faceRadius) * (0.3f + 0.2f * (float) i);
            g.drawEllipse (circleBounds (centre.translated (size * 0.003f * (float) (i - 1), 0.f), r), juce::jmax (0.75f, size * 0.0025f));
        }
        
        // cream face opens out inside it
        if (face > 0.f) {
            g.setColour (isOver ? creamHover : cream);
            g.fillEllipse (circleBounds (centre, faceRadius * face));
        }
        
        // stems grow up from the pivot to wherever the balls are
        auto left = leftBall + (monoBall - leftBall) * swing;
        auto right = rightBall + (monoBall - rightBall) * swing;
        if (stems > 0.f) {
            g.setColour (ink);
            for (auto end : { left, right })
                g.drawLine ({ pivot, pivot + (end - pivot) * stems }, stem);
            g.fillEllipse (circleBounds (pivot, stem * 1.6f));
        }
        
        // balls: teal and mustard apart, both turning orange as they meet, and a touch bigger
        float r = ballRadius * (1.f + 0.3f * swing);
        auto ball = [&] (juce::Point<float> at, juce::Colour colour, float pop) {
            if (pop <= 0.f)
                return;
            g.setColour (colour.interpolatedWith (orange, swing));
            g.fillEllipse (circleBounds (at, r * pop));
        };
        ball (left, teal, leftPop);
        ball (right, mustard, rightPop);
        
        if (label > 0.f) {
            g.setFont (labelFont);
            auto box = juce::Rectangle<float> (size * 0.3f, size * 0.05f).withCentre ({ centre.x, labelY });
            g.setColour (walnut.withAlpha (label * (1.f - swing)));
            g.drawText ("stereo", box, juce::Justification::centred, false);
            g.setColour (walnut.withAlpha (label * swing));
            g.drawText ("mono", box, juce::Justification::centred, false);
        }
    }
    
private:
    const juce::Colour walnut { 0xff6a4430 };
    const juce::Colour cream { 0xfff3ead7 };
    const juce::Colour creamHover { 0xfff0e6d2 };
    const juce::Colour ink { 0xff2a2420 };
    const juce::Colour teal { 0xff2d8a83 };
    const juce::Colour mustard { 0xffe4a833 };
    const juce::Colour orange { 0xffdf5a2a };
    
    float size = 0.f, woodRadius = 0.f, faceRadius = 0.f, ballRadius = 0.f, stem = 1.f, labelY = 0.f;
    juce::Point<float> centre, pivot, leftBall, rightBall, monoBall;
    juce::Font labelFont { juce::FontOptions() };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EamesStyle)
};
