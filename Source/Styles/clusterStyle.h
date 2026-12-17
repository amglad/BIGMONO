/*
  ==============================================================================

    clusterStyle.h
    Created: 16 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// cluster: after the late-70s Golf GTI's tachometer, and looking its age. speckled grey plastic
// housing, a deep black cowl, and a charcoal dial with slightly yellowed markings 0 to 7, fine
// crosshair lines, an orange redline block with hash marks, a long white needle on a chrome hub,
// and the two little sub-gauge arcs at the bottom. the glass has dust on it and catches a glare.
// in the middle, an odometer-style drum reads STEREO or MONO, and below it both green indicator
// arrows light for stereo (L and R), the blue lamp for mono.
// stereo idles at about 900 rpm and mono revs it up into the red, bouncing gently off the
// limiter. the needle has some weight to it (a damped spring), so it eases and settles rather
// than snapping, and at idle it only drifts a little. comes in at the pace of a real start:
// key on, the dial lights and every lamp comes on for the bulb check, the starter cranks, the
// engine catches with a flare of revs, then settles down to idle
class ClusterStyle : public ButtonStyle {
public:
    ClusterStyle() {}
    
    bool isAmbient() const override { return true; }
    float entranceSeconds() const override { return 3.2f; }
    
    // steps the needle towards where it should be, as a slightly underdamped spring
    void advance (float seconds) override {
        time += seconds;
        hasStepped = true;
        
        const int steps = juce::jmax (1, (int) std::ceil (seconds / 0.004f));
        const float dt = seconds / (float) steps, w = 10.5f, damping = 0.72f;   // w sets how quick it is
        for (int i = 0; i < steps; ++i) {
            needleVelocity += (w * w * (targetRpm - needleRpm) - 2.f * damping * w * needleVelocity) * dt;
            needleRpm += needleVelocity * dt;
        }
    }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::cluster; }
    
    void resized (juce::Rectangle<float> bounds) override {
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        housingRadius = size * 0.44f;
        cowlRadius = size * 0.405f;
        dialRadius = size * 0.335f;
        
        // ticks every 500 rpm, the thousands longer and heavier
        ticks.clear();
        for (int i = 0; i <= 14; ++i) {
            float rpm = (float) i * 0.5f;
            if (rpm > redLine)
                break;
            bool major = i % 2 == 0;
            float angle = angleFor (rpm);
            ticks.addLineSegment ({ centre.getPointOnCircumference (dialRadius * (major ? 0.76f : 0.82f), angle),
                                    centre.getPointOnCircumference (dialRadius * 0.95f, angle) },
                                  major ? size * 0.009f : size * 0.0045f);
        }
        
        // redline: an orange block with fine black hash marks, running into red past 7
        redBlock.clear();
        redBlock.addPieSegment (circleBounds (centre, dialRadius * 0.95f), angleFor (redLine), angleFor (7.f), 0.84f);
        redEnd.clear();
        redEnd.addPieSegment (circleBounds (centre, dialRadius * 0.95f), angleFor (7.f), angleFor (7.25f), 0.84f);
        hashes.clear();
        for (float rpm = redLine + 0.1f; rpm < 7.f; rpm += 0.1f)
            hashes.addLineSegment ({ centre.getPointOnCircumference (dialRadius * 0.85f, angleFor (rpm)),
                                     centre.getPointOnCircumference (dialRadius * 0.92f, angleFor (rpm)) }, size * 0.0018f);
        
        // the two little sub-gauge arcs at the bottom (temperature and fuel on the real one)
        subGauges.clear();
        float subR = dialRadius * 0.8f;
        auto subArc = [&] (float from, float to) {
            subGauges.addCentredArc (centre.x, centre.y, subR, subR, 0.f, from, to, true);
            for (auto a : { from, to }) {
                subGauges.startNewSubPath (centre.getPointOnCircumference (subR, a));
                subGauges.lineTo (centre.getPointOnCircumference (subR * 0.9f, a));
            }
        };
        subArc (degrees (205.f), degrees (240.f));
        subArc (degrees (120.f), degrees (155.f));
        tempDot = centre.getPointOnCircumference (subR * 0.86f, degrees (212.f));
        fuelBlock.clear();
        fuelBlock.addPieSegment (circleBounds (centre, subR), degrees (147.f), degrees (155.f), 0.9f);
        
        numeralFont = BIGMONO::Fonts::roboto().withHeight (size * 0.048f);
        smallFont = BIGMONO::Fonts::roboto().withHeight (size * 0.022f);
        drumFont = BIGMONO::Fonts::commitMono().withHeight (size * 0.032f).withExtraKerningFactor (0.12f);
        
        drum = juce::Rectangle<float> (size * 0.16f, size * 0.046f).withCentre (centre.translated (0.f, size * 0.135f));
        
        float lampY = centre.y + size * 0.225f;
        leftLamp = centre.translated (-size * 0.06f, 0.f).withY (lampY);
        monoLamp = centre.withY (lampY);
        rightLamp = centre.translated (size * 0.06f, 0.f).withY (lampY);
        
        makeTexture();
        makeDust();
        housingLayer.reset();
        dialLayer.reset();
        glassLayer.reset();
        needleShadow = {};   // remade at the right size on the next paint
        hubShadow.setRadius (size * 0.01f).setOffset (0.f, size * 0.006f);
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        // a real start, over the 3.2s entrance: key on and bulb check, crank, catch, settle
        float housing = easeOut (stage (presence, 0.f, 0.1f));
        float lightsOn = stage (presence, 0.06f, 0.14f);
        float bulbCheck = presence < 0.4f ? stage (presence, 0.08f, 0.1f) : 1.f - stage (presence, 0.4f, 0.48f);
        float cranking = presence > 0.32f && presence < 0.5f ? 1.f : 0.f;
        float caught = stage (presence, 0.5f, 1.f);
        float drumIn = stage (presence, 0.55f, 0.75f);
        float lit = lightsOn * (isOver ? 1.f : 0.92f);
        
        // where the needle is heading: idle for stereo, the red for mono, with a slow drift at idle
        // and a lazy bounce off the limiter up top
        float running = idleRpm + (monoRpm - idleRpm) * smooth (mono);
        running += 0.025f * std::sin (time * 3.1f) + 0.015f * std::sin (time * 5.3f + 1.1f);
        float limiter = std::fmod (time * 2.5f, 1.f);
        running -= mono * mono * 0.25f * (limiter < 0.25f ? limiter / 0.25f : 1.f - (limiter - 0.25f) / 0.75f);
        
        if (presence >= 1.f)
            targetRpm = running;
        else if (presence < 0.32f)
            targetRpm = 0.f;                                                    // key on, engine off
        else if (cranking > 0.f)
            targetRpm = 0.2f + 0.08f * std::sin (time * 22.f);                  // starter turning it over
        else
            targetRpm = running + 1.1f * std::exp (-caught * 6.f);                // catches with a flare, then settles
        
        // jump straight to the right place if we're drawn without having been stepped (opening the editor)
        if (presence >= 1.f && ! hasStepped) {
            needleRpm = targetRpm;
            needleVelocity = 0.f;
        }
        float rpm = juce::jlimit (-0.1f, 7.3f, needleRpm);
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.95f + 0.05f * housing) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        // speckled plastic housing, drawn once (it only changes as it fades in)
        housingLayer.draw (g, area, GlowLayer::keyFor ({ housing }), [&] (juce::Graphics& g) {
            juce::Path housingPath;
            housingPath.addEllipse (circleBounds (centre, housingRadius));
            
            // a light, soft shadow so the gauge sits on the window instead of looking cut out
            housingShadow.setRadius (size * 0.045f).setOffset (0.f, size * 0.01f);
            housingShadow.setOpacity (housing);
            housingShadow.render (g, housingPath);
            {
                juce::Graphics::ScopedSaveState clip (g);
                g.reduceClipRegion (housingPath);
                g.setOpacity (housing);
                g.drawImage (texture, area);
            }
            g.setColour (juce::Colours::black.withAlpha (0.5f * housing));
            g.drawEllipse (circleBounds (centre, housingRadius - size * 0.002f), juce::jmax (1.f, size * 0.004f));
        });
        
        // everything inside the housing fades up together, just behind it
        float dialIn = stage (presence, 0.04f, 0.12f);
        if (dialIn <= 0.f)
            return;
        bool fading = dialIn < 1.f;
        if (fading)
            g.beginTransparencyLayer (dialIn);
        
        // the cowl and the whole dial face with its markings: drawn once, and again only while the
        // dial lights come up, the lamps check, or the hover changes
        dialLayer.draw (g, area, GlowLayer::keyFor ({ lit, bulbCheck }), [&] (juce::Graphics& g) {
            // deep black cowl, worn a little lighter round the lip at the top
            auto cowl = circleBounds (centre, cowlRadius);
            juce::ColourGradient tube (juce::Colour (0xff050505), centre, juce::Colour (0xff1d1e20), centre.translated (cowlRadius, 0.f), true);
            tube.addColour (dialRadius / cowlRadius, juce::Colour (0xff070707));
            g.setGradientFill (tube);
            g.fillEllipse (cowl);
            juce::ColourGradient lip (juce::Colours::white.withAlpha (0.14f), centre.x - cowlRadius * 0.5f, cowl.getY(),
                                      juce::Colours::white.withAlpha (0.f), centre.x, centre.y, false);
            g.setGradientFill (lip);
            g.drawEllipse (cowl.reduced (size * 0.004f), size * 0.008f);
        
            // charcoal dial, faded a little towards grey
            juce::ColourGradient face (faceCentre, centre, faceEdge, centre.translated (dialRadius, 0.f), true);
            g.setGradientFill (face);
            g.fillEllipse (circleBounds (centre, dialRadius));
        
            // fine crosshair lines through the middle
            auto white = markings.withAlpha (lit);
            g.setColour (markings.withAlpha (0.5f * lit));
            float hair = juce::jmax (0.6f, size * 0.0015f);
            g.drawLine (centre.x, centre.y - dialRadius * 0.62f, centre.x, centre.y + dialRadius * 0.62f, hair);
            g.drawLine (centre.x - dialRadius * 0.55f, centre.y, centre.x + dialRadius * 0.6f, centre.y, hair);
        
            g.setColour (white);
            g.fillPath (ticks);
            g.setColour (orange.withAlpha (lit));
            g.fillPath (redBlock);
            g.setColour (red.withAlpha (lit));
            g.fillPath (redEnd);
            g.setColour (juce::Colours::black.withAlpha (0.8f * lit));
            g.fillPath (hashes);
        
            g.setFont (numeralFont);
            g.setColour (white);
            for (int i = 1; i <= 7; ++i) {
                auto at = centre.getPointOnCircumference (dialRadius * 0.63f, angleFor ((float) i));
                g.drawText (juce::String (i), juce::Rectangle<float> (size * 0.07f, size * 0.06f).withCentre (at), juce::Justification::centred, false);
            }
        
            g.setFont (smallFont);
            g.setColour (markings.withAlpha (0.85f * lit));
            g.drawText ("1/min x 1000", juce::Rectangle<float> (size * 0.25f, size * 0.03f).withCentre (centre.translated (0.f, size * 0.075f)),
                        juce::Justification::centred, false);
        
            // sub-gauges, with the red warning dot and the orange reserve block
            g.setColour (markings.withAlpha (0.85f * lit));
            g.strokePath (subGauges, juce::PathStrokeType (juce::jmax (1.f, size * 0.004f)));
            g.setColour (juce::Colour (0xff8a1a14).interpolatedWith (red, bulbCheck));
            g.fillEllipse (circleBounds (tempDot, size * 0.007f));
            g.setColour (orange.withAlpha (lit));
            g.fillPath (fuelBlock);
        
        });
        
        drawDrum (g, mono, drumIn, lit);
        drawLamps (g, mono, bulbCheck, lightsOn);
        drawNeedle (g, rpm, lit);
        drawGlass (g);
        
        if (fading)
            g.endTransparencyLayer();
    }
    
private:
    const juce::Colour faceCentre { 0xff232426 };
    const juce::Colour faceEdge { 0xff141516 };
    const juce::Colour markings { 0xffe9e3d2 };     // a bit yellowed
    const juce::Colour orange { 0xfff39a1c };
    const juce::Colour red { 0xffd23a26 };
    const juce::Colour needleWhite { 0xffe4e1d8 };
    const juce::Colour green { 0xff52e86e };
    const juce::Colour blue { 0xff4f84ff };
    
    static constexpr float redLine = 6.5f, idleRpm = 0.9f, monoRpm = 6.95f;
    
    struct Speck { juce::Point<float> at; float radius, alpha; };
    
    float size = 0.f, housingRadius = 0.f, cowlRadius = 0.f, dialRadius = 0.f;
    float time = 0.f, targetRpm = 0.f, needleRpm = 0.f, needleVelocity = 0.f;
    bool hasStepped = false;
    juce::Rectangle<float> area, drum;
    juce::Point<float> centre, leftLamp, monoLamp, rightLamp, tempDot;
    juce::Path ticks, redBlock, redEnd, hashes, subGauges, fuelBlock;
    juce::Font numeralFont { juce::FontOptions() }, smallFont { juce::FontOptions() }, drumFont { juce::FontOptions() };
    juce::Image texture;
    std::vector<Speck> dust;
    std::vector<juce::Line<float>> scuffs;
    GlowLayer lampGlow { 2 };
    CachedLayer housingLayer, dialLayer, glassLayer;
    melatonin::DropShadow housingShadow { juce::Colours::black.withAlpha (0.3f), 12 };
    juce::Image needleShadow;
    float needleShadowScale = 0.f;
    melatonin::DropShadow hubShadow { juce::Colours::black.withAlpha (0.6f), 4 };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float degrees (float d) { return juce::degreesToRadians (d); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    
    // 0 rpm just below nine o'clock round to 7000 at about half past three
    static float angleFor (float rpm) { return degrees (-100.f + rpm * 200.f / 7.f); }
    
    // grey plastic with a sandy speckle, like the moulded dash
    void makeTexture() {
        int w = juce::jmax (1, juce::roundToInt (size)), h = w;
        texture = juce::Image (juce::Image::RGB, w, h, false);
        juce::Random random (77);
        juce::Image::BitmapData pixels (texture, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                float shade = 0.5f - 0.35f * (float) y / (float) h;   // lighter at the top
                int v = 40 + juce::roundToInt (22.f * shade + 16.f * random.nextFloat());
                if (random.nextFloat() < 0.04f)
                    v += 30 + random.nextInt (35);   // bright fleck
                else if (random.nextFloat() < 0.05f)
                    v -= 18;                         // dark pit
                auto c = (juce::uint8) juce::jlimit (0, 255, v);
                pixels.setPixelColour (x, y, juce::Colour (c, c, (juce::uint8) juce::jmin (255, c + 3)));
            }
        }
    }
    
    // dust and a few scuffs on the glass, the same every time
    void makeDust() {
        juce::Random random (2024);
        dust.clear();
        for (int i = 0; i < 70; ++i) {
            float r = dialRadius * std::sqrt (random.nextFloat());
            float a = random.nextFloat() * juce::MathConstants<float>::twoPi;
            dust.push_back ({ centre.getPointOnCircumference (r, a), size * (0.0012f + 0.003f * random.nextFloat() * random.nextFloat()),
                              0.08f + 0.3f * random.nextFloat() });
        }
        scuffs.clear();
        for (int i = 0; i < 6; ++i) {
            auto start = centre.getPointOnCircumference (dialRadius * (0.3f + 0.6f * random.nextFloat()), random.nextFloat() * juce::MathConstants<float>::twoPi);
            float a = random.nextFloat() * juce::MathConstants<float>::twoPi;
            scuffs.push_back ({ start, start.getPointOnCircumference (size * (0.02f + 0.04f * random.nextFloat()), a) });
        }
    }
    
    // odometer-style drum: the words roll past a little window as it changes
    void drawDrum (juce::Graphics& g, float mono, float drumIn, float lit) const {
        if (drumIn <= 0.f)
            return;
        
        g.setColour (juce::Colour (0xff0c0c0c));
        g.fillRect (drum);
        g.setColour (juce::Colour (0xff4a4a48).withAlpha (drumIn));
        g.drawRect (drum.expanded (size * 0.003f), juce::jmax (1.f, size * 0.003f));
        
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (drum.toNearestInt());
        
        // rolls up from below as it comes in, then up again for mono
        float roll = (1.f - easeOut (drumIn)) - easeOut (mono);
        float pitch = drum.getHeight() * 1.1f;
        g.setFont (drumFont);
        g.setColour (markings.withAlpha (lit));
        g.drawText ("STEREO", drum.translated (0.f, roll * pitch), juce::Justification::centred, false);
        g.drawText ("MONO", drum.translated (0.f, (roll + 1.f) * pitch), juce::Justification::centred, false);
        
        // shading top and bottom, so it reads as a drum
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.85f), drum.getX(), drum.getY(),
                                    juce::Colours::black.withAlpha (0.85f), drum.getX(), drum.getBottom(), false);
        shade.addColour (0.35, juce::Colours::transparentBlack);
        shade.addColour (0.65, juce::Colours::transparentBlack);
        g.setGradientFill (shade);
        g.fillRect (drum);
    }
    
    // warning lamps: both indicator arrows for stereo, the blue lamp for mono. everything lights
    // for a moment while the style comes in, like a bulb check
    void drawLamps (juce::Graphics& g, float mono, float bulbCheck, float lightsOn) {
        float arrows = juce::jmax (bulbCheck, (1.f - mono) * lightsOn);
        float monoLit = juce::jmax (bulbCheck, mono * lightsOn);
        float w = size * 0.028f;
        
        auto arrow = [&] (juce::Point<float> at, bool pointsLeft) {
            float d = pointsLeft ? -1.f : 1.f;
            juce::Path p;
            p.startNewSubPath (at.x + d * w * 0.6f, at.y);
            p.lineTo (at.x, at.y - w * 0.5f);
            p.lineTo (at.x, at.y - w * 0.22f);
            p.lineTo (at.x - d * w * 0.55f, at.y - w * 0.22f);
            p.lineTo (at.x - d * w * 0.55f, at.y + w * 0.22f);
            p.lineTo (at.x, at.y + w * 0.22f);
            p.lineTo (at.x, at.y + w * 0.5f);
            p.closeSubPath();
            return p;
        };
        auto left = arrow (leftLamp, true), right = arrow (rightLamp, false);
        auto monoDot = circleBounds (monoLamp, w * 0.36f);
        
        // unlit lenses, tinted like old coloured plastic
        g.setColour (juce::Colour (0xff1d2a1f));
        g.fillPath (left);
        g.fillPath (right);
        g.setColour (juce::Colour (0xff1c2233));
        g.fillEllipse (monoDot);
        
        // only the strip round the lamps glows, and it's only re-blurred when a lamp changes
        auto lampArea = left.getBounds().getUnion (right.getBounds()).expanded (size * 0.05f);
        lampGlow.draw (g, lampArea, size * 0.018f, [&] (juce::Graphics& lg) {
            lg.setColour (green.withAlpha (0.9f * arrows));
            lg.fillPath (left);
            lg.fillPath (right);
            lg.setColour (blue.withAlpha (0.9f * monoLit));
            lg.fillEllipse (monoDot);
        }, true, GlowLayer::keyFor ({ arrows, monoLit }));
    }
    
    // thick white plastic needle with a short point at the tip, on a brushed aluminium hub
    void drawNeedle (juce::Graphics& g, float rpm, float lit) {
        float angle = angleFor (rpm);
        float length = dialRadius * 0.92f, tail = dialRadius * 0.14f, width = size * 0.022f, point = size * 0.03f;
        auto toDial = juce::AffineTransform::rotation (angle).translated (centre);
        
        // straight bar, then a short point
        juce::Path needle;
        needle.startNewSubPath (0.f, -length);
        needle.lineTo (width * 0.5f, -length + point);
        needle.lineTo (width * 0.5f, tail);
        needle.lineTo (-width * 0.5f, tail);
        needle.lineTo (-width * 0.5f, -length + point);
        needle.closeSubPath();
        needle.applyTransform (toDial);
        
        drawNeedleShadow (g, angle, length, tail, width, point);
        auto plastic = needleWhite.interpolatedWith (juce::Colour (0xff6a6862), 1.f - (0.4f + 0.6f * lit));
        g.setColour (plastic);
        g.fillPath (needle);
        
        // bevelled down the middle: two facets meeting in a ridge, the left catching the light
        auto facet = [&] (float side) {
            juce::Path p;
            p.startNewSubPath (0.f, -length);
            p.lineTo (side * width * 0.5f, -length + point);
            p.lineTo (side * width * 0.5f, tail);
            p.lineTo (0.f, tail);
            p.closeSubPath();
            p.applyTransform (toDial);
            return p;
        };
        g.setColour (juce::Colours::white.withAlpha (0.3f * lit));
        g.fillPath (facet (-1.f));
        g.setColour (juce::Colours::black.withAlpha (0.16f));
        g.fillPath (facet (1.f));
        g.setColour (juce::Colours::white.withAlpha (0.5f * lit));
        g.drawLine ({ juce::Point<float> (0.f, -length).transformedBy (toDial), juce::Point<float> (0.f, tail).transformedBy (toDial) },
                    juce::jmax (0.5f, size * 0.0012f));
        
        // brushed aluminium hub: a cool grey disc with fine concentric brushing and a dark centre
        float hub = size * 0.045f;
        auto hubBounds = circleBounds (centre, hub);
        juce::Path hubPath;
        hubPath.addEllipse (hubBounds);
        hubShadow.render (g, hubPath);
        juce::ColourGradient metal (juce::Colour (0xffc9cbcc), centre.translated (-hub * 0.5f, -hub * 0.6f),
                                    juce::Colour (0xff6c6f72), centre.translated (hub * 0.7f, hub * 0.8f), false);
        metal.addColour (0.5, juce::Colour (0xffa4a7a9));
        g.setGradientFill (metal);
        g.fillEllipse (hubBounds);
        
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        for (float r = hub * 0.3f; r < hub; r += juce::jmax (1.f, size * 0.003f))
            g.drawEllipse (circleBounds (centre, r), juce::jmax (0.5f, size * 0.001f));
        
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (hubBounds, juce::jmax (0.75f, size * 0.002f));
        g.setColour (juce::Colour (0xff2a2b2c));
        g.fillEllipse (circleBounds (centre, hub * 0.18f));
    }
    
    // the needle's shadow is blurred once, pointing straight up, then just rotated into place each
    // frame (re-blurring a turning shape every frame is what made it heavy). the offset stays the
    // same way round, down and to the right, as if the light's fixed above the dash
    void drawNeedleShadow (juce::Graphics& g, float angle, float length, float tail, float width, float point) {
        float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        float blurRadius = size * 0.012f, pad = blurRadius * 3.f;
        
        if (! needleShadow.isValid() || needleShadowScale != scale) {
            needleShadowScale = scale;
            int w = juce::roundToInt ((width + pad * 2.f) * scale), h = juce::roundToInt ((length + tail + pad * 2.f) * scale);
            juce::Image silhouette (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
            {
                juce::Graphics sg (silhouette);
                sg.addTransform (juce::AffineTransform::translation (width * 0.5f + pad, length + pad).scaled (scale));
                juce::Path p;
                p.startNewSubPath (0.f, -length);
                p.lineTo (width * 0.5f, -length + point);
                p.lineTo (width * 0.5f, tail);
                p.lineTo (-width * 0.5f, tail);
                p.lineTo (-width * 0.5f, -length + point);
                p.closeSubPath();
                sg.setColour (juce::Colours::black.withAlpha (0.75f));
                sg.fillPath (p);
            }
            melatonin::CachedBlur blur ((size_t) juce::jmax (1, juce::roundToInt (blurRadius * scale)));
            needleShadow = blur.render (silhouette).createCopy();
        }
        
        // image space -> needle space (pivot at the origin, pointing up) -> rotated onto the dial
        auto placement = juce::AffineTransform::scale (1.f / scale)
                             .translated (-(width * 0.5f + pad), -(length + pad))
                             .rotated (angle)
                             .translated (centre + juce::Point<float> (size * 0.005f, size * 0.01f));
        g.drawImageTransformed (needleShadow, placement);
    }
    
    // the glass: a soft glare across it, dust, a few fine scuffs
    void drawGlass (juce::Graphics& outer) {
        glassLayer.draw (outer, area, 1, [&] (juce::Graphics& g) { drawGlassOnce (g); });
    }
    
    void drawGlassOnce (juce::Graphics& g) const {
        juce::Graphics::ScopedSaveState clip (g);
        juce::Path glass;
        glass.addEllipse (circleBounds (centre, dialRadius * 1.02f));
        g.reduceClipRegion (glass);
        
        // glare: a broad soft streak from the top right in towards the middle
        juce::ColourGradient glare (juce::Colours::white.withAlpha (0.f), centre.x + dialRadius * 0.2f, centre.y - dialRadius * 0.9f,
                                    juce::Colours::white.withAlpha (0.f), centre.x + dialRadius * 0.9f, centre.y - dialRadius * 0.1f, false);
        glare.addColour (0.5, juce::Colours::white.withAlpha (0.09f));
        g.setGradientFill (glare);
        g.fillEllipse (circleBounds (centre, dialRadius));
        
        for (auto& speck : dust) {
            g.setColour (juce::Colour (0xffcfcac0).withAlpha (speck.alpha));
            g.fillEllipse (circleBounds (speck.at, speck.radius));
        }
        
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        for (auto& scuff : scuffs)
            g.drawLine (scuff, juce::jmax (0.5f, size * 0.0012f));
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClusterStyle)
};
