/*
  ==============================================================================

    radarStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// radar: a green phosphor scope with range rings and a beam sweeping round once every few
// seconds. stereo is two blips (L and R) out to either side, mono pulls them in to one bright
// contact, and each contact flares and pings as the beam passes over it. comes in like a CRT warming up: a bright
// line opens out into the scope, the rings ripple out, the ticks fade up and the beam sweeps
// into its steady sweep.
// it never fully sits still: scan lines, a rolling refresh band, flicker, faint clutter and
// the sweep keep it alive. everything drawn in phosphor goes to its own
// layer first, which is blurred with melatonin and laid under the sharp copy for the glow
class RadarStyle : public ButtonStyle {
public:
    RadarStyle() {
        // clutter specks: fixed spots near the middle that each fade in and out on their own beat
        juce::Random random (1234);
        for (auto& speck : clutter)
            speck = { random.nextFloat() * juce::MathConstants<float>::twoPi, 0.15f + 0.6f * random.nextFloat(),
                      random.nextFloat() * juce::MathConstants<float>::twoPi, 0.6f + 1.4f * random.nextFloat() };
    }
    
    bool isAmbient() const override { return true; }
    void advance (float seconds) override { time += seconds; }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::radar; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        radius = size * 0.44f;
        screenRadius = radius * 0.93f;
        blipRadius = size * 0.016f;
        thin = juce::jmax (1.f, size * 0.003f);
        thick = juce::jmax (1.5f, size * 0.006f);
        
        // crosshair through the middle, dotted
        juce::Path cross;
        cross.startNewSubPath (centre.x - screenRadius, centre.y);
        cross.lineTo (centre.x + screenRadius, centre.y);
        cross.startNewSubPath (centre.x, centre.y - screenRadius);
        cross.lineTo (centre.x, centre.y + screenRadius);
        float dots[] = { size * 0.004f, size * 0.012f };
        crosshair.clear();
        juce::PathStrokeType (thin).createDashedStroke (crosshair, cross, dots, 2);
        
        // 72 bearing ticks round the rim, longer every 30 degrees
        tickPath.clear();
        for (int i = 0; i < 72; ++i) {
            float angle = juce::MathConstants<float>::twoPi * (float) i / 72.f;
            float inner = screenRadius * (i % 6 == 0 ? 0.9f : 0.95f);
            tickPath.addLineSegment ({ centre.getPointOnCircumference (inner, angle),
                                       centre.getPointOnCircumference (screenRadius, angle) }, 0.f);
        }
        
        // horizontal scan lines over the whole screen
        scanLines.clear();
        float lineGap = juce::jmax (2.f, size * 0.008f);
        for (float y = centre.y - screenRadius; y < centre.y + screenRadius; y += lineGap)
            scanLines.addRectangle (centre.x - screenRadius, y, screenRadius * 2.f, lineGap * 0.4f);
        
        screenPath.clear();
        screenPath.addEllipse (circleBounds (centre, screenRadius));
        beamSprite = {};
        staticPhosphor.reset();
        overlay.reset();
        
        // where the two contacts sit in stereo, and where they meet for mono, in the bottom half
        leftBlip = centre.translated (-screenRadius * 0.46f, screenRadius * 0.2f);
        rightBlip = centre.translated (screenRadius * 0.46f, screenRadius * 0.2f);
        monoBlip = centre.translated (0.f, screenRadius * 0.2f);
        
        // terminal mono, like a scope readout
        labelFont = BIGMONO::Fonts::agave().withHeight (size * 0.05f).withExtraKerningFactor (0.25f);
        smallFont = BIGMONO::Fonts::agave().withHeight (size * 0.032f).withExtraKerningFactor (0.1f);

    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        Frame f;
        f.warm = easeOut (stage (presence, 0.f, 0.3f));
        f.rings = stage (presence, 0.2f, 0.6f);
        f.ticks = stage (presence, 0.4f, 0.7f);
        f.beam = stage (presence, 0.3f, 0.5f);
        f.blips = stage (presence, 0.55f, 0.85f);
        f.label = stage (presence, 0.75f, 1.f);
        f.merge = easeOut (mono);
        f.ink = isOver ? 1.f : 0.85f;
        
        // steady sweep, with an extra quick turn while the style comes in
        f.beamAngle = juce::MathConstants<float>::twoPi * (time / sweepSeconds + easeOut (presence));
        
        // slow uneven flicker, like a tired tube
        f.flicker = 0.93f + 0.04f * std::sin (time * 13.f) + 0.03f * std::sin (time * 31.7f + 1.3f);
        
        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.97f, 0.97f, centre.x, centre.y));
        
        // dark bezel with a faint rim
        g.setColour (bezel.withAlpha (stage (presence, 0.f, 0.15f)));
        g.fillEllipse (circleBounds (centre, radius));
        g.setColour (phosphor.withAlpha (0.2f * f.warm));
        g.drawEllipse (circleBounds (centre, radius - thin), thin);
        
        // the screen opens out from a bright horizontal line, like an old CRT warming up
        auto screen = circleBounds (centre, screenRadius);
        juce::Path clip;
        clip.addEllipse (screen.withSizeKeepingCentre (screen.getWidth(), juce::jmax (thick, screen.getHeight() * f.warm)));
        g.reduceClipRegion (clip);
        
        juce::ColourGradient face (screenCentre, centre, screenEdge, centre.translated (screenRadius, 0.f), true);
        g.setGradientFill (face);
        g.fillEllipse (screen);
        
        // refresh band rolling down the screen
        float bandY = centre.y - screenRadius * 1.3f + std::fmod (time * 0.22f, 1.f) * screenRadius * 2.6f;
        juce::ColourGradient band (phosphor.withAlpha (0.f), centre.x, bandY - size * 0.08f,
                                   phosphor.withAlpha (0.f), centre.x, bandY + size * 0.08f, false);
        band.addColour (0.7, phosphor.withAlpha (0.07f * f.warm));
        g.setGradientFill (band);
        g.fillRect (screen.withY (bandY - size * 0.08f).withHeight (size * 0.16f));
        
        // the parts of the phosphor that sit still (rings, ticks, labels) are drawn with their glow
        // once and reused until one of them changes; the flicker just dims the stored picture
        auto staticKey = GlowLayer::keyFor ({ f.rings, f.ticks, f.blips, f.label, f.merge, f.ink });
        staticPhosphor.draw (g, area, staticKey, [&] (juce::Graphics& lg) {
            glow.draw (lg, area, size * 0.03f, [&] (juce::Graphics& gg) { drawStatic (gg, f); });
        }, f.flicker);
        
        drawBeam (g, f);
        drawContacts (g, f);
        
        // scan lines, dark edge and a soft reflection on the glass, all drawn once
        overlay.draw (g, area, 1, [&] (juce::Graphics& lg) {
            lg.setColour (juce::Colours::black.withAlpha (0.28f));
            lg.fillPath (scanLines);
            
            juce::ColourGradient vignette (juce::Colours::transparentBlack, centre, juce::Colours::black.withAlpha (0.55f),
                                           centre.translated (screenRadius, 0.f), true);
            vignette.addColour (0.7, juce::Colours::transparentBlack);
            lg.setGradientFill (vignette);
            lg.fillEllipse (screen);
            
            auto glass = centre.translated (-screenRadius * 0.35f, -screenRadius * 0.45f);
            juce::ColourGradient shine (juce::Colours::white.withAlpha (0.07f), glass, juce::Colours::white.withAlpha (0.f),
                                        glass.translated (screenRadius * 0.6f, 0.f), true);
            lg.setGradientFill (shine);
            lg.fillEllipse (screen);
        });
        
        innerShadow.render (g, screenPath);
        
        // flash while the line is still thin
        if (f.warm < 1.f) {
            g.setColour (phosphor.brighter (0.5f).withAlpha (0.8f * (1.f - f.warm)));
            g.fillEllipse (screen);
        }
    }
    
private:
    const juce::Colour bezel { 0xff111412 };
    const juce::Colour screenCentre { 0xff0d361f };
    const juce::Colour screenEdge { 0xff031009 };
    const juce::Colour phosphor { 0xff6dffa6 };
    
    // one frame's animation values, worked out in paint
    struct Frame {
        float warm = 0.f, rings = 0.f, ticks = 0.f, beam = 0.f, blips = 0.f, label = 0.f;
        float merge = 0.f, ink = 1.f, beamAngle = 0.f, flicker = 1.f;
    };
    
    struct Speck { float angle, distance, phase, speed; };
    
    float size = 0.f, radius = 0.f, screenRadius = 0.f, blipRadius = 0.f, thin = 1.f, thick = 1.f;
    static constexpr float sweepSeconds = 3.f;   // one turn of the beam
    float time = 0.f;
    juce::Rectangle<float> area;
    juce::Point<float> centre, leftBlip, rightBlip, monoBlip;
    juce::Path crosshair, tickPath, scanLines, screenPath;
    juce::Font labelFont { juce::FontOptions() }, smallFont { juce::FontOptions() };
    std::array<Speck, 14> clutter;
    
    GlowLayer glow { 2 };
    CachedLayer staticPhosphor, overlay;
    juce::Image beamSprite;
    float beamSpriteScale = 0.f;
    melatonin::InnerShadow innerShadow { juce::Colours::black.withAlpha (0.8f), 18 };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    
    // rings, crosshair, ticks, the L/R tags and the label: the phosphor that doesn't move
    void drawStatic (juce::Graphics& g, const Frame& f) const {
        float ink = f.ink;
        
        // range rings ripple out from the middle one after another
        for (int i = 1; i <= 3; ++i) {
            float grow = easeOut (stage (f.rings, (float) (i - 1) * 0.2f, 0.6f + (float) (i - 1) * 0.2f));
            if (grow > 0.f) {
                g.setColour (phosphor.withAlpha (0.3f * ink * grow));
                g.drawEllipse (circleBounds (centre, screenRadius * 0.25f * (float) i * grow), thin);
            }
        }
        
        g.setColour (phosphor.withAlpha (0.25f * f.ticks * ink));
        g.fillPath (crosshair);
        g.setColour (phosphor.withAlpha (0.55f * f.ticks * ink));
        g.strokePath (tickPath, juce::PathStrokeType (thin));
        
        // L and R tags beside the contacts, swapping for L+R once they've met
        if (f.blips > 0.f) {
            auto left = leftBlip + (monoBlip - leftBlip) * f.merge;
            auto right = rightBlip + (monoBlip - rightBlip) * f.merge;
            g.setFont (smallFont);
            auto tag = [&] (const juce::String& text, juce::Point<float> at) {
                g.drawText (text, juce::Rectangle<float> (size * 0.1f, size * 0.04f).withCentre (at.translated (0.f, -size * 0.045f)),
                            juce::Justification::centred, false);
            };
            g.setColour (phosphor.withAlpha (0.8f * f.blips * (1.f - f.merge) * ink));
            tag ("L", left);
            tag ("R", right);
            g.setColour (phosphor.withAlpha (0.8f * f.blips * f.merge * ink));
            tag ("L+R", monoBlip);
        }
        
        // label flickers on like a readout, and swaps as the contacts merge
        if (f.label > 0.f) {
            float on = f.label >= 1.f ? 1.f : (std::fmod (f.label * 7.f, 1.f) > 0.35f ? f.label : f.label * 0.3f);
            auto box = juce::Rectangle<float> (screenRadius * 1.2f, size * 0.07f).withCentre (centre.translated (0.f, screenRadius * 0.62f));
            g.setFont (labelFont);
            g.setColour (phosphor.withAlpha (on * (1.f - f.merge) * ink));
            g.drawText ("STEREO", box, juce::Justification::centred, false);
            g.setColour (phosphor.withAlpha (on * f.merge * ink));
            g.drawText ("MONO", box, juce::Justification::centred, false);
        }
    }
    
    // the beam and its fading trail, glow and all, are drawn once pointing straight up and then
    // just turned into place each frame
    void drawBeam (juce::Graphics& g, const Frame& f) {
        if (f.beam <= 0.f)
            return;
        
        float scale = juce::jmax (1.f, std::ceil (g.getInternalContext().getPhysicalPixelScaleFactor() * 4.f) / 4.f);
        if (! beamSprite.isValid() || beamSpriteScale != scale)
            makeBeamSprite (scale);
        
        auto place = juce::AffineTransform::scale (1.f / scale)
                         .translated (-screenRadius, -screenRadius)
                         .rotated (f.beamAngle)
                         .translated (centre);
        g.setOpacity (f.beam * f.flicker);
        g.drawImageTransformed (beamSprite, place);
        g.setOpacity (1.f);
    }
    
    void makeBeamSprite (float scale) {
        beamSpriteScale = scale;
        int d = juce::jmax (1, juce::roundToInt (screenRadius * 2.f * scale));
        juce::Image sharp (juce::Image::ARGB, d, d, true);
        {
            juce::Graphics sg (sharp);
            sg.addTransform (juce::AffineTransform::scale (scale));
            juce::Rectangle<float> disc (0.f, 0.f, screenRadius * 2.f, screenRadius * 2.f);
            juce::Point<float> c = disc.getCentre();
            
            const int slices = 36;
            const float trail = juce::MathConstants<float>::pi * 0.45f;
            for (int i = 0; i < slices; ++i) {
                float t = 1.f - (float) i / (float) slices;
                juce::Path slice;
                slice.addPieSegment (disc, -trail * (float) (i + 1) / (float) slices, -trail * (float) i / (float) slices, 0.f);
                sg.setColour (phosphor.withAlpha (0.2f * t * t));
                sg.fillPath (slice);
            }
            sg.setColour (phosphor.brighter (0.3f));
            sg.drawLine ({ c, c.getPointOnCircumference (screenRadius, 0.f) }, thick);
        }
        
        melatonin::CachedBlur blur ((size_t) juce::jmax (1, juce::roundToInt (size * 0.03f * scale)));
        auto& blurred = blur.render (sharp);
        beamSprite = juce::Image (juce::Image::ARGB, d, d, true);
        {
            juce::Graphics bg (beamSprite);
            bg.drawImageAt (blurred, 0, 0);
            bg.drawImageAt (blurred, 0, 0);
            bg.drawImageAt (sharp, 0, 0);
        }
        
        // only the top-left quarter has anything in it (the beam points up and the trail runs back
        // to the left), so keep just that and turning it each frame costs a quarter as much
        int keep = juce::jmin (d, juce::roundToInt ((screenRadius + size * 0.03f * 3.f + thick) * scale));
        beamSprite = beamSprite.getClippedImage ({ 0, 0, keep, keep }).createCopy();
    }
    
    // what moves with the beam: clutter, the contacts and their pings. drawn live, with soft
    // halos instead of a blur
    void drawContacts (juce::Graphics& g, const Frame& f) const {
        float ink = f.ink * f.flicker;
        
        // clutter: faint specks that come and go
        float clutterIn = f.ticks * f.warm;
        for (auto& speck : clutter) {
            float a = juce::jmax (0.f, std::sin (time * speck.speed + speck.phase));
            if (a <= 0.f)
                continue;
            auto p = centre.getPointOnCircumference (screenRadius * speck.distance, speck.angle);
            g.setColour (phosphor.withAlpha (0.35f * a * a * clutterIn * ink));
            g.fillEllipse (circleBounds (p, thin * 1.2f));
        }
        
        if (f.blips <= 0.f)
            return;
        
        // contacts slide together for mono and grow into one bigger return
        auto left = leftBlip + (monoBlip - leftBlip) * f.merge;
        auto right = rightBlip + (monoBlip - rightBlip) * f.merge;
        float r = blipRadius * (1.f + 0.5f * f.merge * f.merge);
        
        // sonar ping: a ring spreads off each contact just after the beam passes it, with a wider
        // faint ring under it standing in for the glow
        for (auto p : { left, right }) {
            float ping = sinceBeam (p, f.beamAngle) / (juce::MathConstants<float>::twoPi * 0.4f);
            if (ping < 1.f) {
                float alpha = 0.6f * (1.f - ping) * (1.f - ping) * f.blips * ink;
                auto ring = circleBounds (p, r * (1.5f + 7.f * easeOut (ping)));
                g.setColour (phosphor.withAlpha (alpha * 0.25f));
                g.drawEllipse (ring, thin * 4.f);
                g.setColour (phosphor.withAlpha (alpha));
                g.drawEllipse (ring, thin);
            }
        }
        
        float pulse = 0.85f + 0.15f * std::sin (time * 4.f);
        drawBlip (g, left, r, f.blips * pulse * glowFromBeam (left, f.beamAngle) * ink);
        drawBlip (g, right, r, f.blips * pulse * glowFromBeam (right, f.beamAngle) * ink);
    }
    
    // contacts are brightest just after the beam passes over them, then fade like phosphor
    float glowFromBeam (juce::Point<float> p, float beamAngle) const {
        return 0.3f + 0.7f * std::exp (-sinceBeam (p, beamAngle) * 1.2f);
    }
    
    // how far round (radians) the beam has gone since it last passed over a point
    float sinceBeam (juce::Point<float> p, float beamAngle) const {
        float pointAngle = std::atan2 (p.x - centre.x, centre.y - p.y);
        float behind = std::fmod (beamAngle - pointAngle, juce::MathConstants<float>::twoPi);
        return behind < 0.f ? behind + juce::MathConstants<float>::twoPi : behind;
    }
    
    // a bright dot with a soft halo
    void drawBlip (juce::Graphics& g, juce::Point<float> p, float r, float brightness) const {
        juce::ColourGradient halo (phosphor.withAlpha (0.5f * brightness), p, phosphor.withAlpha (0.f), p.translated (r * 3.5f, 0.f), true);
        g.setGradientFill (halo);
        g.fillEllipse (circleBounds (p, r * 3.5f));
        g.setColour (phosphor.brighter (0.5f).withAlpha (brightness));
        g.fillEllipse (circleBounds (p, r));
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RadarStyle)
};
