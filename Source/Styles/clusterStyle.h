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
// crosshair lines, a plain orange redline block feathered with fine dark lines, a long white needle on a chrome hub,
// and the two little temperature and fuel gauges sunk into recessed pockets at the bottom of the
// face (their needles hide under the face plate). the glass has dust on it and catches a glare.
// in the middle, an odometer-style drum reads STEREO or MONO, and below it both green indicator
// arrows light for stereo (L and R), the blue lamp for mono. the drum's window is there from
// the start; its word and the lamps only come on once the engine has caught.
// stereo idles at about 900 rpm and mono revs it up into the red, bouncing gently off the
// limiter. the needle has some weight to it (a damped spring), so it eases and settles rather
// than snapping, and at idle it only drifts a little. comes in at the pace of a real start:
// key on and the dial lights, the starter cranks (every lamp flickers as it drags the battery
// down), the engine catches with a flare of revs, then settles down to idle
class ClusterStyle : public ButtonStyle {
public:
    ClusterStyle() {}
    
    bool isAmbient() const override { return true; }
    float entranceSeconds() const override { return 3.2f - (keyOnSeconds - quickKeyOn); }
    
    // steps the needle towards where it should be, as a slightly underdamped spring
    void advance (float seconds) override {
        time += seconds;
        hasStepped = true;
        
        const int steps = juce::jmax (1, (int) std::ceil (seconds / 0.004f));
        const float dt = seconds / (float) steps, w = 10.5f, damping = 0.72f;   // w sets how quick it is
        for (int i = 0; i < steps; ++i) {
            needleVelocity += (w * w * (targetRpm - needleRpm) - 2.f * damping * w * needleVelocity) * dt;
            needleRpm += needleVelocity * dt;
            if (needleRpm < 0.f) {          // it rests on a stop pin at 0, it can't swing below it
                needleRpm = 0.f;
                needleVelocity = juce::jmax (0.f, needleVelocity);
            }
        }
    }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::cluster; }
    float buttonRadius() const override { return 0.44f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        // (it's told this as it comes in, so it's never leaving at that point)
        leaving = false;
        lastPresence = 0.f;
        
        // it's told its size again every time it's switched to: if that hasn't changed, everything
        // drawn last time is still good, so coming back to it doesn't have to draw it all again
        if (bounds == area && size > 0.f)
            return;
        
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        housingRadius = size * 0.44f;
        cowlRadius = size * 0.405f;
        dialRadius = size * 0.335f;
        
        // ticks every 500 rpm from 1000 to 7000, all the same length, the thousands twice as heavy,
        // plus a thin one at 0 where the needle rests. 6500 and 7000 run right across the redline block
        const float tickIn = dialRadius * 0.76f, tickOut = dialRadius * 0.95f;
        ticks.clear();
        ticks.addLineSegment ({ centre.getPointOnCircumference (tickIn, angleFor (0.f)), centre.getPointOnCircumference (tickOut, angleFor (0.f)) },
                              size * 0.003f);
        for (int i = 2; i <= 14; ++i) {
            bool major = i % 2 == 0;
            float angle = angleFor ((float) i * 0.5f);
            ticks.addLineSegment ({ centre.getPointOnCircumference (tickIn, angle), centre.getPointOnCircumference (tickOut, angle) },
                                  major ? size * 0.009f : size * 0.0045f);
        }
        
        // redline: one plain orange block from 6250 to 7000, the full depth of the ticks, split into
        // forks by five fine cut-outs that run along the scale from 6250 to 6750
        redBlock.clear();
        redBlock.addPieSegment (circleBounds (centre, tickOut), angleFor (redLine), angleFor (7.f), tickIn / tickOut);
        juce::Path hashLines;
        // five cuts spaced so the six forks between them come out exactly the same width
        const float cut = dialRadius * 0.009f, fork = (tickOut - tickIn - 5.f * cut) / 6.f;
        for (int k = 1; k <= 5; ++k) {
            float r = tickIn + (float) k * fork + ((float) k - 0.5f) * cut;
            juce::Path line;
            line.addCentredArc (centre.x, centre.y, r, r, 0.f, angleFor (redLine), angleFor (6.75f), true);
            hashLines.addPath (line);
        }
        hashes.clear();
        juce::PathStrokeType (cut).createStrokedPath (hashes, hashLines);
        
        // the lines are cut right out of the block (even-odd fill makes them holes), so the dial
        // shows through between the orange forks
        redBlock.addPath (hashes);
        redBlock.setUsingNonZeroWinding (false);
        
        // the two recessed pockets at the bottom of the face, temperature on the left and fuel on
        // the right: a band cut out of the face plate from its edge in to about 70% of the way.
        // built from short lines so the corners can be rounded off like the moulding
        auto pocket = [&] (float from, float to) {
            float inner = dialRadius * 0.7f, outer = dialRadius * 1.05f;
            juce::Path p;
            const int segments = 40;
            for (int i = 0; i <= segments; ++i) {
                auto at = centre.getPointOnCircumference (outer, from + (to - from) * (float) i / (float) segments);
                if (i == 0)
                    p.startNewSubPath (at);
                else
                    p.lineTo (at);
            }
            for (int i = segments; i >= 0; --i)
                p.lineTo (centre.getPointOnCircumference (inner, from + (to - from) * (float) i / (float) segments));
            p.closeSubPath();
            return p.createPathWithRoundedCorners (size * 0.014f);
        };
        leftPocket = pocket (degrees (203.f), degrees (249.f));   // stops short of the 0 tick
        rightPocket = pocket (degrees (108.f), degrees (157.f));
        
        // the scales printed on the pocket floors, measured off the real dial. both run the same 38
        // degrees end to end (temperature 207-245, fuel 113-151), centred in their pockets. temperature: a thin
        // arc with a heavy bar at the cold end and a little box at the hot end, half of it filled
        // solid. fuel: a thin arc with two heavy bars at the full end, a thin tick three quarters of
        // the way down, and a two-tone orange reserve block sitting over the end of the arc
        const float stroke = juce::jmax (1.f, size * 0.004f), heavy = dialRadius * 0.03f;
        auto bar = [&] (juce::Path& p, float angle, float outer, float length, float thickness) {
            p.addLineSegment ({ centre.getPointOnCircumference (outer, degrees (angle)),
                                centre.getPointOnCircumference (outer - dialRadius * length, degrees (angle)) }, thickness);
        };
        auto band = [&] (float from, float to, float inner, float outer) {
            juce::Path p;
            p.addPieSegment (circleBounds (centre, outer), degrees (from), degrees (to), inner / outer);
            return p;
        };
        subGauges.clear();
        subMarks.clear();
        
        float tempR = dialRadius * 0.91f, boxIn = dialRadius * 0.8f;          // centred in the pocket
        subGauges.addCentredArc (centre.x, centre.y, tempR, tempR, 0.f, degrees (218.f), degrees (245.f), true);
        bar (subMarks, 245.f, tempR + stroke * 0.5f, 0.11f, heavy);
        subGauges.addPath (band (207.f, 218.f, boxIn, tempR));                 // the box, outlined
        subMarks.addPath (band (207.f, 212.5f, boxIn, tempR + stroke * 0.5f)); // and its hot half solid
        
        float fuelR = dialRadius * 0.91f;
        subGauges.addCentredArc (centre.x, centre.y, fuelR, fuelR, 0.f, degrees (113.f), degrees (149.f), true);
        bar (subMarks, 113.f, fuelR + stroke * 0.5f, 0.11f, heavy);
        bar (subMarks, 125.f, fuelR + stroke * 0.5f, 0.09f, heavy * 0.85f);
        subGauges.startNewSubPath (centre.getPointOnCircumference (fuelR, degrees (137.f)));                 // the thin one, stroked with the arcs
        subGauges.lineTo (centre.getPointOnCircumference (fuelR - dialRadius * 0.07f, degrees (137.f)));
        // the reserve block: deeper orange on its bottom (empty) end, lighter above it
        float blockIn = dialRadius * 0.8f, blockOut = fuelR + stroke * 0.5f;      // flush with the arc's outside
        fuelBlockLight = band (141.f, 146.2f, blockIn, blockOut);
        fuelBlockDark = band (146.f, 151.f, blockIn, blockOut);
        
        // the thin lines are turned into outlines once, then filled in the same solid colour as the
        // bars (separately, so overlapping pieces can't cancel each other out where they meet)
        juce::Path lines;
        juce::PathStrokeType (stroke, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (lines, subGauges);
        subGauges = lines;
        
        // the red warning lamp sits in the temperature pocket, just inside the scale
        tempDot = centre.getPointOnCircumference (dialRadius * 0.82f, degrees (233.f));
        pocketShadow.setRadius (size * 0.014f).setOffset (0.f, size * 0.006f);
        
        numeralFont = BIGMONO::Fonts::roboto().withHeight (size * 0.048f);
        smallFont = BIGMONO::Fonts::roboto().withHeight (size * 0.022f);
        drumFont = BIGMONO::Fonts::commitMono().withHeight (size * 0.032f).withExtraKerningFactor (0.12f);
        
        drum = juce::Rectangle<float> (size * 0.16f, size * 0.046f).withCentre (centre.translated (0.f, size * 0.135f));
        
        float lampY = centre.y + size * 0.225f;
        leftLamp = centre.translated (-size * 0.06f, 0.f).withY (lampY);
        monoLamp = centre.withY (lampY);
        rightLamp = centre.translated (size * 0.06f, 0.f).withY (lampY);
        
        // the parts that are stored as pictures only cover what they need to
        dialArea = circleBounds (centre, cowlRadius).expanded (size * 0.005f);
        glassArea = circleBounds (centre, dialRadius * 1.02f).expanded (1.f);
        
        makeTexture();
        makeDust();
        staticLayer.reset();
        shadowLayer.reset();
        plasticLayer.reset();
        dialLayer.reset();
        glassLayer.reset();
        needleShadow = {};   // remade at the right size on the next paint
        hubShadow.setRadius (size * 0.01f).setOffset (0.f, size * 0.006f);
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        // leaving has its own, calmer version rather than the start-up backwards: key off. the
        // word rolls away and the lamps go out, the needle sinks smoothly back to its pin (no
        // starter, no snap), the dial lights dim, then the dial and the housing fade away
        if (presence >= 1.f)
            leaving = false;
        else if (presence < lastPresence)
            leaving = true;
        else if (presence > lastPresence)
            leaving = false;
        lastPresence = presence;
        
        // the start-up below is laid out over 3.2s, with about a second of key-on before the
        // starter cranks. that wait is squeezed to half a second; everything after plays as it was
        if (! leaving)
            presence = startUpTime (presence);
        
        // a real start, over the 3.2s entrance: key on and bulb check, crank, catch, settle
        float housing = easeOut (stage (presence, 0.f, 0.1f));
        float lightsOn = stage (presence, 0.06f, 0.14f);
        float cranking = ! leaving && presence > 0.32f && presence < 0.5f ? 1.f : 0.f;
        float caught = stage (presence, 0.5f, 1.f);
        float drumIn = stage (presence, 0.55f, 0.75f);
        float lampsOn = stage (presence, 0.52f, 0.6f);                         // indicators wake once it's running
        float crankFlicker = cranking > 0.f ? flicker (0.f) : 0.f;
        float needleFall = 1.f;
        if (leaving) {
            float out = 1.f - presence;
            drumIn = 1.f - stage (out, 0.f, 0.4f);
            lampsOn = 1.f - stage (out, 0.f, 0.35f);
            needleFall = 1.f - smooth (stage (out, 0.f, 0.75f));
            lightsOn = 1.f - stage (out, 0.35f, 0.7f);
            housing = 1.f - smooth (stage (out, 0.75f, 1.f));
        }
        float lit = lightsOn * (isOver ? 0.96f : 0.92f);
        
        // where the needle is heading: idle for stereo, the red for mono, with a slow drift at idle
        // and a lazy bounce off the limiter up top
        float running = idleRpm + (monoRpm - idleRpm) * smooth (mono);
        running += 0.025f * std::sin (time * 3.1f) + 0.015f * std::sin (time * 5.3f + 1.1f);
        float limiter = std::fmod (time * 2.5f, 1.f);
        running -= mono * mono * 0.25f * (limiter < 0.25f ? limiter / 0.25f : 1.f - (limiter - 0.25f) / 0.75f);
        
        if (presence >= 1.f || leaving)
            targetRpm = running;
        else if (presence < 0.32f)
            targetRpm = 0.f;                                                    // key on, engine off
        else if (cranking > 0.f)
            targetRpm = 0.2f + 0.08f * std::sin (time * 22.f);                  // starter turning it over
        else
            targetRpm = running + 1.1f * std::exp (-caught * 6.f);                // catches with a flare, then settles
        
        // jump straight to the right place if we're drawn without having been stepped (opening the
        // editor), and with the key on but the engine off, sit dead still on the stop pin
        if ((presence >= 1.f && ! hasStepped) || (presence < 0.32f && ! leaving)) {
            needleRpm = targetRpm;
            needleVelocity = 0.f;
        }
        float rpm = juce::jlimit (0.f, 7.3f, needleRpm) * needleFall;
        
        // the screen's own resolution, before the zoom below: the stored pictures are kept at this,
        // so zooming in (and pressing) just draws them scaled rather than drawing them again
        pixelScale = CachedLayer::pixelScaleOf (g);
        
        juce::Graphics::ScopedSaveState state (g);
        float scale = (0.95f + 0.05f * housing) * (isDown ? 0.97f : 1.f);
        g.addTransform (juce::AffineTransform::scale (scale, scale, centre.x, centre.y));
        
        // everything inside the housing fades up together, just behind it
        float dialIn = leaving ? 1.f - stage (1.f - presence, 0.6f, 0.9f) : stage (presence, 0.04f, 0.12f);
        
        // once it's all in and lit, the housing and the dial are one stored picture (two, hovered and
        // not, kept when it's switched away); while it comes in they're separate, as the dial fades
        // up on its own and its lights come up
        if (housing >= 1.f && dialIn >= 1.f && lightsOn >= 1.f) {
            staticLayer.draw (g, area, staticKey (lit), [&] (juce::Graphics& lg) { drawHousing (lg, 1.f); drawDial (lg, lit); }, 1.f, pixelScale);
            
            // the other hover look gets drawn ahead of time, a moment after it's settled, so
            // moving onto the button doesn't stall a frame
            if (presence >= 1.f && settledAt < 0.f)
                settledAt = time;
            if (settledAt >= 0.f && time - settledAt > 0.6f) {
                float other = isOver ? 0.92f : 0.96f;
                staticLayer.prepare (area, staticKey (other), pixelScale, [&] (juce::Graphics& lg) { drawHousing (lg, 1.f); drawDial (lg, other); });
            }
        }
        else {
            // coming in: the shadow and the plastic are each a stored picture, faded up together,
            // so nothing's drawn again while it fades (the dark edge is just a line, drawn as it goes)
            settledAt = -1.f;
            shadowLayer.draw (g, area, 1, [&] (juce::Graphics& lg) { drawHousingShadow (lg); }, housing, pixelScale);
            plasticLayer.draw (g, circleBounds (centre, housingRadius).expanded (1.f), 1, [&] (juce::Graphics& lg) { drawPlastic (lg); }, housing, pixelScale);
            drawHousingEdge (g, housing);
        }
        
        if (presence < 1.f)
            settledAt = -1.f;
        if (dialIn <= 0.f)
            return;
        
        bool separate = ! (housing >= 1.f && dialIn >= 1.f && lightsOn >= 1.f);
        // (everything faded here is inside the cowl, so the fade only needs to cover that)
        bool fading = dialIn < 1.f;
        if (fading) {
            g.saveState();
            g.reduceClipRegion (dialArea.getSmallestIntegerContainer());
            g.beginTransparencyLayer (dialIn);
        }
        if (separate) {
            // the bare dial is stored and the markings drawn on it as they light up
            dialLayer.draw (g, dialArea, 1, [&] (juce::Graphics& lg) { drawDialFace (lg); }, 1.f, pixelScale);
            drawMarkings (g, lit);
        }
        
        drawDrum (g, mono, drumIn, lit);
        g.setColour (juce::Colour (0xff8a1a14).interpolatedWith (red, crankFlicker));
        g.fillEllipse (circleBounds (tempDot, size * 0.009f));
        drawLamps (g, mono, lampsOn, cranking > 0.f);
        drawNeedle (g, rpm, lit);
        drawGlass (g);
        
        if (fading) {
            g.endTransparencyLayer();
            g.restoreState();
        }
    }
    
private:
    // speckled plastic housing, with a light, soft shadow so the gauge sits on the window instead
    // of looking cut out
    void drawHousing (juce::Graphics& g, float housing) {
        drawHousingShadow (g);
        drawPlastic (g);
        drawHousingEdge (g, housing);
    }
    
    void drawHousingShadow (juce::Graphics& g) {
        juce::Path housingPath;
        housingPath.addEllipse (circleBounds (centre, housingRadius));
        housingShadow.setRadius (size * 0.045f).setOffset (0.f, size * 0.01f);
        housingShadow.setOpacity (1.f);   // (melatonin's opacity is the shadow colour's alpha, so this is the full shadow)
        housingShadow.render (g, housingPath);
    }
    
    void drawPlastic (juce::Graphics& g) const {
        juce::Path housingPath;
        housingPath.addEllipse (circleBounds (centre, housingRadius));
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (housingPath);
        g.setOpacity (1.f);
        g.drawImage (texture, area);
    }
    
    void drawHousingEdge (juce::Graphics& g, float housing) const {
        g.setColour (juce::Colours::black.withAlpha (0.5f * housing));
        g.drawEllipse (circleBounds (centre, housingRadius - size * 0.002f), juce::jmax (1.f, size * 0.004f));
    }
    
    static juce::int64 staticKey (float lit) { return GlowLayer::keyFor ({ lit, 7.f }); }
    
    // the cowl and the whole dial face with its markings
    void drawDial (juce::Graphics& g, float lit) {
        drawDialFace (g);
        drawMarkings (g, lit);
    }
    
    // the cowl and the bare dial with its pockets
    void drawDialFace (juce::Graphics& g) {
        {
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
        
            // the recessed pockets: a darker floor in shadow under the face plate's edge, and a
            // faint light catching that edge
            {
                juce::Graphics::ScopedSaveState clip (g);
                juce::Path facePath;
                facePath.addEllipse (circleBounds (centre, dialRadius));
                g.reduceClipRegion (facePath);
                for (auto* pocket : { &leftPocket, &rightPocket }) {
                    g.setColour (pocketFloor);
                    g.fillPath (*pocket);
                    pocketShadow.render (g, *pocket);
                    g.setColour (juce::Colours::white.withAlpha (0.07f));
                    g.strokePath (*pocket, juce::PathStrokeType (juce::jmax (0.75f, size * 0.002f)));
                }
            }
        }
    }
    
    // everything printed on the dial, as bright as the dial lights are
    void drawMarkings (juce::Graphics& g, float lit) const {
        {
            // fine crosshair lines through the middle
            auto white = markings.withAlpha (lit);
            g.setColour (markings.withAlpha (0.5f * lit));
            float hair = juce::jmax (0.6f, size * 0.0015f);
            g.drawLine (centre.x, centre.y - dialRadius * 0.62f, centre.x, centre.y + dialRadius * 0.62f, hair);
            g.drawLine (centre.x - dialRadius * 0.55f, centre.y, centre.x + dialRadius * 0.6f, centre.y, hair);
        
            g.setColour (orange.withAlpha (lit));
            g.fillPath (redBlock);
            g.setColour (white);
            g.fillPath (ticks);
        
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
        
            // sub-gauges and the orange reserve block (the red warning dot is drawn on top, as it flickers)
            // all solid colours (mixed against the pocket floor rather than see-through), so the
            // marks are one even colour and the orange block properly hides the arc under it
            g.setColour (pocketFloor.interpolatedWith (markings, lit));
            g.fillPath (subGauges);
            g.fillPath (subMarks);
            g.setColour (pocketFloor.interpolatedWith (juce::Colour (0xfff7a04a), lit));
            g.fillPath (fuelBlockLight);
            g.setColour (pocketFloor.interpolatedWith (juce::Colour (0xffe8741e), lit));
            g.fillPath (fuelBlockDark);
        }
    }
    
    const juce::Colour faceCentre { 0xff232426 };
    const juce::Colour faceEdge { 0xff141516 };
    const juce::Colour markings { 0xffe9e3d2 };     // a bit yellowed
    const juce::Colour pocketFloor { 0xff0b0b0c };
    const juce::Colour orange { 0xfff39a1c };
    const juce::Colour red { 0xffd23a26 };
    const juce::Colour needleWhite { 0xffe4e1d8 };
    const juce::Colour green { 0xff52e86e };
    const juce::Colour blue { 0xff4f84ff };
    
    static constexpr float redLine = 6.25f, idleRpm = 0.9f, monoRpm = 6.95f;
    
    struct Speck { juce::Point<float> at; float radius, alpha; };
    
    float size = 0.f, housingRadius = 0.f, cowlRadius = 0.f, dialRadius = 0.f;
    float time = 0.f, targetRpm = 0.f, needleRpm = 0.f, needleVelocity = 0.f;
    float pixelScale = 1.f, settledAt = -1.f, lastPresence = 0.f;
    bool leaving = false;
    bool hasStepped = false;
    juce::Rectangle<float> area, drum, dialArea, glassArea;
    juce::Point<float> centre, leftLamp, monoLamp, rightLamp, tempDot;
    juce::Path ticks, redBlock, hashes, subGauges, subMarks, fuelBlockLight, fuelBlockDark, leftPocket, rightPocket;
    juce::Font numeralFont { juce::FontOptions() }, smallFont { juce::FontOptions() }, drumFont { juce::FontOptions() };
    juce::Image texture;
    std::vector<Speck> dust;
    std::vector<juce::Line<float>> scuffs;
    GlowLayer lampGlow { 2 };
    CachedLayer staticLayer { 2 }, shadowLayer, plasticLayer, dialLayer, glassLayer;
    melatonin::DropShadow housingShadow { juce::Colours::black.withAlpha (0.3f), 12 };
    juce::Image needleShadow;
    float needleShadowScale = 0.f;
    melatonin::DropShadow hubShadow { juce::Colours::black.withAlpha (0.6f), 4 };
    melatonin::InnerShadow pocketShadow { juce::Colours::black.withAlpha (0.85f), 5 };
    
    static juce::Rectangle<float> circleBounds (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    static float degrees (float d) { return juce::degreesToRadians (d); }
    static float smooth (float t) { return t * t * (3.f - 2.f * t); }
    
    // key-on before cranking (0.32 of the 3.2s start-up), and how long it actually takes now
    static constexpr float keyOnSeconds = 0.32f * 3.2f, quickKeyOn = 0.15f;
    
    // how far through the 3.2s start-up we are, from how far through the quicker entrance
    float startUpTime (float presence) const {
        if (presence >= 1.f)
            return 1.f;   // exactly, as the sum below can land a hair under 1 and it'd never count as settled
        float seconds = presence * entranceSeconds();
        if (seconds < quickKeyOn)
            return 0.32f * seconds / quickKeyOn;
        return juce::jmin (1.f, (seconds - quickKeyOn + keyOnSeconds) / 3.2f);
    }
    
    // how bright a lamp is while the starter cranks: it sags in time with the starter's pull (the
    // same beat the needle shakes to) and drops out now and then, each lamp a little differently
    float flicker (float seed) const {
        auto noise = [] (float n) { float x = std::sin (n * 12.9898f) * 43758.5453f; return x - std::floor (x); };
        float step = std::floor (time * 19.f);
        float sag = 0.62f + 0.28f * std::sin (time * 22.f + seed);
        float common = noise (step + 3.1f), own = noise (step * 1.7f + seed * 91.f);
        if (common < 0.18f)
            return 0.05f + 0.1f * own;   // all of them nearly out together
        return juce::jlimit (0.f, 1.f, sag * (0.75f + 0.25f * own));
    }
    
    // 1000 rpm at about twenty to ten round to 7000 just past three o'clock, measured off the real one
    static float angleFor (float rpm) { return degrees (-104.f + rpm * 201.5f / 7.f); }
    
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
    // the window is part of the dial, so it's always there; the words roll in once the engine's running
    void drawDrum (juce::Graphics& g, float mono, float drumIn, float lit) const {
        g.setColour (juce::Colour (0xff0c0c0c));
        g.fillRect (drum);
        g.setColour (juce::Colour (0xff4a4a48));
        g.drawRect (drum.expanded (size * 0.003f), juce::jmax (1.f, size * 0.003f));
        
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (drum.toNearestInt());
        
        // rolls up from below as it comes in, then up again for mono
        if (drumIn > 0.f) {
            float roll = (1.f - easeOut (drumIn)) - easeOut (mono);
            float pitch = drum.getHeight() * 1.1f;
            g.setFont (drumFont);
            g.setColour (markings.withAlpha (lit));
            g.drawText ("STEREO", drum.translated (0.f, roll * pitch), juce::Justification::centred, false);
            g.drawText ("MONO", drum.translated (0.f, (roll + 1.f) * pitch), juce::Justification::centred, false);
        }
        
        // shading top and bottom, so it reads as a drum
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.85f), drum.getX(), drum.getY(),
                                    juce::Colours::black.withAlpha (0.85f), drum.getX(), drum.getBottom(), false);
        shade.addColour (0.35, juce::Colours::transparentBlack);
        shade.addColour (0.65, juce::Colours::transparentBlack);
        g.setGradientFill (shade);
        g.fillRect (drum);
    }
    
    // indicator lamps: both arrows for stereo, the blue lamp for mono. dark at key on, flickering
    // while the starter cranks, then only the ones for the current mode come on
    void drawLamps (juce::Graphics& g, float mono, float lampsOn, bool cranking) {
        float arrows = cranking ? flicker (0.37f) : (1.f - mono) * lampsOn;
        float monoLit = cranking ? flicker (0.71f) : mono * lampsOn;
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
        float scale = pixelScale;   // the screen's own, so a zoom or a press doesn't blur it again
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
        glassLayer.draw (outer, glassArea, 1, [&] (juce::Graphics& g) { drawGlassOnce (g); }, 1.f, pixelScale);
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
