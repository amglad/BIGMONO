/*
  ==============================================================================

    retroMacStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// retro mac: early-80s computer gear. a beige plastic case with a recessed little screen, a
// floppy slot and vent grooves. on the screen, six horizontal stripes. stereo shows them in 1-bit
// dither patterns, black and white like the first compact machines; mono wipes each stripe into
// the six-colour rainbow of the old badge (green, yellow, orange, red, purple, blue), one after
// another top to bottom, like the screen going from black and white to colour. the label sits in
// a little dialog box with a hard 1-bit shadow. comes in like it's being switched on: the case
// pops up, the screen brightens, the stripes draw in from the top, then the dialog box appears
class RetroMacStyle : public ButtonStyle {
public:
    RetroMacStyle() {}
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::retroMac; }
    float buttonRadius() const override { return 0.4f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        caseRadius = size * 0.4f;
        
        bezel = juce::Rectangle<float> (size * 0.44f, size * 0.34f).withCentre (centre.translated (0.f, -size * 0.045f));
        screen = bezel.reduced (size * 0.026f);
        slot = juce::Rectangle<float> (size * 0.13f, size * 0.013f).withCentre (centre.translated (size * 0.085f, size * 0.2f));
        
        vents.clear();
        for (int i = 0; i < 4; ++i) {
            float y = centre.y + size * (0.18f + 0.02f * (float) i);
            vents.addLineSegment ({ centre.x - size * 0.17f, y, centre.x - size * 0.05f, y }, juce::jmax (1.f, size * 0.005f));
        }
        
        labelFont = BIGMONO::Fonts::chicago().withHeight (size * 0.045f);
        labelBox = juce::Rectangle<float> (screen.getWidth() * 0.5f, size * 0.075f).withCentre (screen.getCentre());
        
        makeTiles();
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        float pop = easeOutBack (stage (presence, 0.f, 0.5f));
        float fade = stage (presence, 0.f, 0.2f);
        float screenOn = stage (presence, 0.25f, 0.45f);
        float stripesIn = stage (presence, 0.35f, 0.8f);
        float boxIn = easeOutBack (stage (presence, 0.75f, 1.f));
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.8f + 0.2f * pop) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        // beige case, lit from the top left
        auto caseBounds = circleBounds (centre, caseRadius);
        g.setColour ((isOver ? beigeHover : beige).withAlpha (fade));
        g.fillEllipse (caseBounds);
        juce::ColourGradient edge (juce::Colours::white.withAlpha (0.6f * fade), caseBounds.getX(), caseBounds.getY(),
                                   juce::Colour (0xff9c927a).withAlpha (fade), caseBounds.getRight(), caseBounds.getBottom(), false);
        g.setGradientFill (edge);
        g.drawEllipse (caseBounds.reduced (size * 0.004f), size * 0.008f);
        
        if (fade < 1.f)
            return;
        
        // vents and the floppy slot
        g.setColour (groove);
        g.fillPath (vents);
        g.setColour (juce::Colour (0xff35322c));
        g.fillRoundedRectangle (slot, slot.getHeight() * 0.5f);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawLine (slot.getX(), slot.getBottom() + size * 0.003f, slot.getRight(), slot.getBottom() + size * 0.003f, juce::jmax (0.75f, size * 0.002f));
        
        // recessed bezel round the screen: darker beige, shaded top and left
        float corner = size * 0.03f;
        g.setColour (bezelColour);
        g.fillRoundedRectangle (bezel, corner);
        juce::ColourGradient recess (juce::Colour (0xff8f866f), bezel.getX(), bezel.getY(),
                                     juce::Colours::white.withAlpha (0.7f), bezel.getRight(), bezel.getBottom(), false);
        g.setGradientFill (recess);
        g.drawRoundedRectangle (bezel.reduced (size * 0.002f), corner, size * 0.005f);
        
        // the screen itself, dark until it's switched on
        juce::Path screenPath;
        screenPath.addRoundedRectangle (screen, corner * 0.7f);
        g.setColour (juce::Colour (0xff2a2b28));
        g.fillPath (screenPath);
        
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (screenPath);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);   // keep the pixels hard-edged
        
        if (screenOn > 0.f && stripesIn < 1.f) {   // only seen until the stripes cover it
            g.setColour (paper.withAlpha (screenOn));
            g.fillRect (screen);
        }
        
        // stripes draw in from the top, then each wipes from 1-bit to colour for mono, in turn.
        // drawn as exact shapes, not snapped to pixels, and each one runs a pixel into the next
        // (which is drawn over it), so there are no seams between them at any window size
        float stripeHeight = screen.getHeight() / 6.f;
        float overlap = 1.f / juce::jmax (1.f, g.getInternalContext().getPhysicalPixelScaleFactor());
        for (int i = 0; i < 6; ++i) {
            float drawn = stage (stripesIn, (float) i * 0.12f, (float) i * 0.12f + 0.4f);
            if (drawn <= 0.f)
                continue;
            
            // the outer stripes also run a pixel past the screen's edges, so the rounded clip is
            // the only edge and nothing light shows round it
            float top = screen.getY() + stripeHeight * (float) i - (i == 0 ? overlap : 0.f);
            float bottom = screen.getY() + stripeHeight * (float) (i + 1) + overlap;
            juce::Rectangle<float> band (screen.getX() - overlap, top, screen.getWidth() + overlap * 2.f, bottom - top);
            auto shown = band.withWidth (band.getWidth() * easeOut (drawn));
            float wipe = easeOut (stage (mono, (float) i * 0.08f, (float) i * 0.08f + 0.6f));
            
            // the dither tiles from the screen's corner, so the pattern lines up across stripes
            g.setFillType (juce::FillType (ditherTiles[(size_t) i], juce::AffineTransform::scale (1.f / tileScale).translated (screen.getX(), screen.getY())));
            g.fillRect (shown);
            if (wipe > 0.f) {
                g.setColour (rainbow[(size_t) i]);
                g.fillRect (shown.withWidth (juce::jmin (shown.getWidth(), band.getWidth() * wipe)));
            }
        }
        
        // little dialog box with a hard shadow, the label inside
        if (boxIn > 0.f) {
            auto box = labelBox.withSizeKeepingCentre (labelBox.getWidth() * boxIn, labelBox.getHeight() * boxIn);
            float px = juce::jmax (1.f, size * 0.005f);
            g.setColour (juce::Colours::black);
            g.fillRect (box.translated (px * 1.5f, px * 1.5f));
            g.setColour (paper);
            g.fillRect (box);
            g.setColour (juce::Colours::black);
            g.drawRect (box, px);
            
            if (boxIn >= 0.9f) {
                g.setFont (labelFont);
                g.drawText (mono >= 0.5f ? "mono" : "stereo", box, juce::Justification::centred, false);
            }
        }
        
        // faint glass sheen
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.12f), screen.getX(), screen.getY(),
                                    juce::Colours::white.withAlpha (0.f), screen.getCentreX(), screen.getCentreY(), false);
        g.setGradientFill (sheen);
        g.fillRect (screen);
    }
    
private:
    const juce::Colour beige { 0xffe6dfca };
    const juce::Colour beigeHover { 0xffe3dbc5 };
    const juce::Colour bezelColour { 0xffd3cab1 };
    const juce::Colour groove { 0xffbdb399 };
    const juce::Colour paper { 0xfff3f2ea };
    const juce::Colour ink { 0xff141414 };
    
    // the six colours of the old rainbow badge, top to bottom
    const std::array<juce::Colour, 6> rainbow { juce::Colour (0xff61bb46), juce::Colour (0xfffdb827), juce::Colour (0xfff5821f),
                                                juce::Colour (0xffe03a3e), juce::Colour (0xff963d97), juce::Colour (0xff009ddc) };
    
    float size = 0.f, caseRadius = 0.f;
    juce::Point<float> centre;
    juce::Rectangle<float> area, bezel, screen, slot, labelBox;
    juce::Path vents;
    juce::Font labelFont { juce::FontOptions() };
    static constexpr float tileScale = 2.f;
    std::array<juce::Image, 6> ditherTiles;
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    
    // one small repeating tile per stripe: a 4x4 ordered dither at that stripe's density, with
    // chunky "pixels" a few screen pixels across. made at twice the size so it stays crisp
    void makeTiles() {
        static constexpr int bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
        const float density[6] = { 0.125f, 0.25f, 0.5f, 0.75f, 0.5f, 0.25f };
        int cell = juce::jmax (2, juce::roundToInt (size * 0.0055f * tileScale));
        int tile = cell * 4;
        
        for (int i = 0; i < 6; ++i) {
            ditherTiles[(size_t) i] = juce::Image (juce::Image::RGB, tile, tile, false);
            juce::Image::BitmapData pixels (ditherTiles[(size_t) i], juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < tile; ++y)
                for (int x = 0; x < tile; ++x) {
                    bool black = ((float) bayer[y / cell][x / cell] + 0.5f) / 16.f < density[i];
                    pixels.setPixelColour (x, y, black ? ink : paper);
                }
        }
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroMacStyle)
};
