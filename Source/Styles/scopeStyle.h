/*
  ==============================================================================

    scopeStyle.h
    Created: 17 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"
#include "../ScopeBuffer.h"

/* ============================================================================== */
// round oscilloscope tube in X-Y mode, set into a panel behind a domed glass cover, drawing the
// plugin's own output as a Lissajous figure. it's turned 45 degrees like a goniometer, so the
// middle (L+R) goes up and down and the sides (L-R) go across: wide stereo fills the screen,
// and mono collapses to one vertical line.
// with nothing playing it draws a slowly turning 3:2 figure instead, so it's never blank.
// it tries to behave like a real tube: the beam is brighter where it moves slowly, the
// phosphor fades out over a few frames, the trace blooms and hazes, it powers on as a dot that
// opens out of focus into the figure and collapses back to a dot when it leaves. the graticule
// sits on the glass in front of the trace, with the L and R diagonals dotted in.
// the trace is drawn into its own picture each frame, which is faded rather than cleared (the
// persistence); the bezel and the glass are drawn once and reused
class ScopeStyle : public ButtonStyle {
public:
    explicit ScopeStyle (const ScopeBuffer* bufferToShow) : scope (bufferToShow) {}
    
    bool isAmbient() const override { return true; }
    float entranceSeconds() const override { return 1.1f; }
    int previewWarmUpFrames() const override { return 12; }   // enough for the figure to trace out and glow
    
    void advance (float seconds) override {
        time += seconds;
        unpainted += seconds;
        synthPhase = std::fmod (synthPhase + seconds, 1.f);   // a whole number of 55 Hz cycles, so it wraps cleanly
        
        // the host stops calling the audio (stopped transport, suspended plugin): let it go quiet
        // rather than freeze on the last figure
        auto written = scope != nullptr ? scope->getWritten() : 0;
        stalledFor = written != lastWritten ? 0.f : stalledFor + seconds;
        lastWritten = written;
    }
    
    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::scope; }
    float buttonRadius() const override { return 0.44f; }
    
    void resized (juce::Rectangle<float> bounds) override {
        // it's told its size again every time it's switched to: if that hasn't changed, the bezel
        // and glass drawn last time are still good, and only the old trace needs wiping
        if (bounds == area && size > 0.f) {
            std::fill (energy.begin(), energy.end(), 0.f);
            hasLastPoint = false;
            energyEmpty = true;
            return;
        }
        
        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        
        bezelRadius = size * 0.44f;
        innerRadius = size * 0.37f;
        screenRadius = size * 0.35f;
        screen = circle (centre, screenRadius);
        division = screenRadius * 0.22f;
        
        screenPath.clear();
        screenPath.addEllipse (screen);
        bezelPath.clear();
        bezelPath.addEllipse (circle (centre, bezelRadius));
        
        // mode name engraved round the bottom of the bezel
        float textRadius = (bezelRadius + innerRadius) * 0.5f;
        stereoText = arcText ("STEREO", textRadius, size * 0.032f);
        monoText = arcText ("MONO", textRadius, size * 0.032f);
        
        bezelShadow.setRadius (size * 0.06f).setOffset (0.f, size * 0.014f);
        
        energyWidth = energyHeight = 0;
        hasLastPoint = false;
        chassis.reset();
        glass.reset();
    }
    
    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;
        
        Frame f;
        f.bezel = stage (presence, 0.f, 0.3f);
        f.glass = stage (presence, 0.1f, 0.35f);
        f.graticule = stage (presence, 0.3f, 0.6f);
        f.beam = stage (presence, 0.35f, 0.5f);
        f.open = easeOut (stage (presence, 0.45f, 0.85f));
        f.focus = stage (presence, 0.45f, 0.95f);
        f.label = stage (presence, 0.6f, 0.9f);
        f.mono = mono;
        f.intensity = (isOver ? 0.94f : 0.88f) * (0.97f + 0.03f * std::sin (time * 9.3f));
        
        // the screen's own resolution, before the zoom below: the bezel, the glass and the trace are
        // all kept at this, so the zoom (and a press) just draws them scaled
        pixelScale = CachedLayer::pixelScaleOf (g);
        
        juce::Graphics::ScopedSaveState state (g);
        float grow = (0.9f + 0.1f * easeOutBack (f.bezel)) * (isDown ? 0.98f : 1.f);
        g.addTransform (juce::AffineTransform::scale (grow, grow, centre.x, centre.y));
        
        bool fading = f.bezel < 1.f;
        if (fading)
            g.beginTransparencyLayer (f.bezel);
        
        // bezel ring and the dark tube face, drawn once (and the face dimmed while it warms up,
        // rather than redrawing it)
        Frame settled = f;
        settled.glass = settled.graticule = 1.f;
        chassis.draw (g, area, 1, [&] (juce::Graphics& lg) { drawChassis (lg, settled); }, 1.f, pixelScale);
        if (f.glass < 1.f) {
            g.setColour (juce::Colours::black.withAlpha (0.6f * (1.f - f.glass)));
            g.fillEllipse (screen);
        }
        drawLabel (g, f);
        drawTrace (g, f);
        
        // graticule, grain, vignette, the dome and the bezel's shadow on top of the trace
        glass.draw (g, circle (centre, innerRadius + 1.f), 1, [&] (juce::Graphics& lg) { drawGlass (lg, settled); }, f.graticule, pixelScale);
        
        if (fading)
            g.endTransparencyLayer();
    }
    
private:
    const ScopeBuffer* scope = nullptr;
    
    const juce::Colour phosphor { 0xff45ff86 };     // P31 green
    const juce::Colour hot { 0xffdcffe6 };          // where the beam sits, nearly white
    const juce::Colour graticuleInk { 0xffbfe6cc };
    
    struct Frame {
        float bezel = 0.f, glass = 0.f, graticule = 0.f, beam = 0.f, open = 0.f, focus = 0.f;
        float label = 0.f, mono = 0.f, intensity = 1.f;
    };
    
    static constexpr int maxSamples = 4096;   // most samples drawn in one frame
    
    float pixelScale = 1.f;
    float size = 0.f, bezelRadius = 0.f, innerRadius = 0.f, screenRadius = 0.f, division = 0.f;
    float time = 0.f, unpainted = 0.f, synthPhase = 0.f;
    float stalledFor = 0.f, live = 0.f, envelope = 0.f;
    double readPosition = -1.0;
    juce::uint64 lastWritten = 0;
    juce::Rectangle<float> area, screen;
    juce::Point<float> centre;
    juce::Path screenPath, bezelPath, stereoText, monoText;
    
    std::vector<float> left = std::vector<float> (maxSamples), right = std::vector<float> (maxSamples);
    juce::Random jitter { 31 };
    
    std::vector<float> energy;              // beam energy on each pixel of the face
    int energyWidth = 0, energyHeight = 0;
    float energyScale = 0.f;
    juce::Point<float> lastPoint;
    bool hasLastPoint = false, energyEmpty = true;
    juce::Image trace, glowSource, glowSum;
    std::vector<int> columnIndex, columnWeight;
    melatonin::CachedBlur bloomBlur { 2 }, hazeBlur { 8 };
    CachedLayer chassis, glass;
    melatonin::DropShadow bezelShadow { juce::Colours::black.withAlpha (0.4f), 20 };
    melatonin::InnerShadow tubeShadow { juce::Colours::black.withAlpha (0.9f), 14 };
    
    static juce::Rectangle<float> circle (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }
    
    // a word set round the bottom of a circle, reading left to right, tops towards the middle
    juce::Path arcText (const juce::String& text, float radius, float height) const {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (BIGMONO::Fonts::museoSansBold().withHeight (height).withExtraKerningFactor (0.25f), text, 0.f, 0.f);
        
        float width = glyphs.getBoundingBox (0, -1, true).getWidth();
        float baseline = height * 0.35f;   // so the letters sit centred on the circle
        juce::Path path;
        for (int i = 0; i < glyphs.getNumGlyphs(); ++i) {
            auto& glyph = glyphs.getGlyph (i);
            juce::Path shape;
            glyph.createPath (shape);
            if (shape.isEmpty())
                continue;
            
            float middle = glyph.getLeft() + glyph.getBounds().getWidth() * 0.5f;
            float angle = juce::MathConstants<float>::pi + (width * 0.5f - middle) / radius;
            auto at = centre.getPointOnCircumference (radius, angle);
            shape.applyTransform (juce::AffineTransform::translation (-middle, baseline)
                                      .rotated (angle - juce::MathConstants<float>::pi)
                                      .translated (at));
            path.addPath (shape);
        }
        return path;
    }
    
    void drawChassis (juce::Graphics& g, const Frame& f) {
        // dark satin bezel ring, lit from above, standing off the window a little
        bezelShadow.render (g, bezelPath);
        juce::ColourGradient ring (juce::Colour (0xff4b5056), centre.translated (0.f, -bezelRadius), juce::Colour (0xff15171a),
                                   centre.translated (0.f, bezelRadius), false);
        g.setGradientFill (ring);
        g.fillPath (bezelPath);
        
        // fine turned grain round the ring
        juce::Random grain (7);
        for (float r = innerRadius; r < bezelRadius; r += juce::jmax (1.f, size * 0.0035f)) {
            g.setColour (juce::Colours::white.withAlpha (0.01f + 0.025f * grain.nextFloat()));
            g.drawEllipse (circle (centre, r), 0.6f);
        }
        
        // bright outer edge, and a chamfer down into the tube that's lit along the bottom
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.drawEllipse (circle (centre, bezelRadius - 0.75f), 1.f);
        juce::ColourGradient chamfer (juce::Colour (0xff08090a), centre.translated (0.f, -innerRadius), juce::Colour (0xff5a6066),
                                      centre.translated (0.f, innerRadius), false);
        g.setGradientFill (chamfer);
        g.fillEllipse (circle (centre, innerRadius + size * 0.01f));
        g.setColour (juce::Colour (0xff040505));
        g.fillEllipse (circle (centre, innerRadius));
        
        // four screws holding the ring on
        float screwRing = (bezelRadius + innerRadius) * 0.5f;
        for (float a : { 0.25f, 0.75f, 1.25f, 1.75f }) {
            auto p = centre.getPointOnCircumference (screwRing, a * juce::MathConstants<float>::pi);
            float r = size * 0.011f;
            juce::ColourGradient head (juce::Colour (0xff8c9298), p.translated (0.f, -r), juce::Colour (0xff2a2d31), p.translated (0.f, r), false);
            g.setGradientFill (head);
            g.fillEllipse (circle (p, r));
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawLine ({ p.getPointOnCircumference (r * 0.75f, a + 0.6f), p.getPointOnCircumference (r * 0.75f, a + 0.6f + juce::MathConstants<float>::pi) },
                        juce::jmax (1.f, size * 0.003f));
        }
        
        // unlit phosphor: a dull grey-green, slightly lighter in the middle
        juce::ColourGradient face (juce::Colour (0xff18231c).withMultipliedBrightness (0.4f + 0.6f * f.glass), centre,
                                   juce::Colour (0xff070a08), centre.translated (screenRadius, 0.f), true);
        g.setGradientFill (face);
        g.fillPath (screenPath);
    }
    
    // engraved into the bezel: a dark cut with a light lower edge, swapping as the button changes
    void drawLabel (juce::Graphics& g, const Frame& f) const {
        if (f.label <= 0.f)
            return;
        
        auto engrave = [&] (const juce::Path& text, float alpha) {
            if (alpha <= 0.f)
                return;
            g.setColour (juce::Colours::white.withAlpha (0.18f * alpha));
            g.fillPath (text, juce::AffineTransform::translation (0.f, size * 0.002f));
            g.setColour (juce::Colour (0xffd8dde2).withAlpha (0.75f * alpha));
            g.fillPath (text);
        };
        engrave (stereoText, f.label * (1.f - f.mono));
        engrave (monoText, f.label * f.mono);
    }
    
    // the beam, done the way a tube does it: every sample leaves the same amount of energy on the
    // phosphor, spread along the path to the next one, so where the beam moves slowly it's bright
    // and where it flies (noise, high treble) it's a faint haze. the energy lives in a float per
    // pixel that's faded each frame (persistence) and turned into colour, green going to white
    // where it piles up. the cost is fixed by the number of samples, however wild the signal
    void drawTrace (juce::Graphics& g, const Frame& f) {
        float elapsed = juce::jlimit (0.f, 0.1f, unpainted);
        unpainted = 0.f;
        
        // the face is worked out at the screen's own resolution, so laying it down is a straight
        // copy rather than a resample, up to 768 pixels across (past that, the window's so big a
        // slightly softer beam doesn't show)
        float scale = juce::jmin (pixelScale, 768.f / screen.getWidth());
        int w = juce::roundToInt (screen.getWidth() * scale), h = juce::roundToInt (screen.getHeight() * scale);
        if (w <= 0 || h <= 0)
            return;
        
        if (w != energyWidth || h != energyHeight || scale != energyScale) {
            energyWidth = w;
            energyHeight = h;
            energyScale = scale;
            energy.assign ((size_t) (w * h), 0.f);
            trace = juce::Image (juce::Image::ARGB, w, h, true);
            glowSource = juce::Image (juce::Image::ARGB, juce::jmax (1, w / 2), juce::jmax (1, h / 2), true);
            glowSum = juce::Image (juce::Image::ARGB, glowSource.getWidth(), glowSource.getHeight(), true);
            hasLastPoint = false;
            energyEmpty = true;
        }
        
        if (f.beam > 0.f) {
            depositBeam (f, elapsed, scale);
            energyEmpty = false;
        }
        else {
            hasLastPoint = false;
        }
        
        // nothing on the face at all (it's warming up, or the beam's off): nothing to draw
        if (energyEmpty)
            return;
        if (! fadeAndColour (elapsed, f.intensity)) {
            energyEmpty = true;
            return;
        }
        
        // glow: the trace at half size, blurred tight for the bloom and wide for the haze, then
        // the two added into one picture so the screen only takes one soft layer and the sharp trace
        halveInto (glowSource);
        float glowScale = scale * (float) glowSource.getWidth() / (float) w;
        bloomBlur.setRadius ((size_t) juce::jmax (1, juce::roundToInt (size * 0.009f * glowScale)));   // was 0.012: a tighter bloom hugs the line
        hazeBlur.setRadius ((size_t) juce::jmax (1, juce::roundToInt (size * 0.045f * glowScale)));
        bloomBlur.update (glowSource);
        hazeBlur.update (glowSource);
        addGlows (bloomBlur.render(), hazeBlur.render());
        glowUnderTrace();
        
        // the trace, its glow and the round edge are all in the one picture now, so it goes
        // down in one go with no clipping
        // lined up with the screen's pixels, so when it's at full resolution it's a straight copy
        auto origin = CachedLayer::snap (screen, pixelScale).getPosition();
        g.drawImageTransformed (trace, juce::AffineTransform::scale (1.f / scale).translated (origin));
    }
    
    // the per-pixel passes below work on packed 0xAARRGGBB words (premultiplied, the way JUCE
    // keeps ARGB images) with plain integer maths, so they stay quick in a debug build too
    static juce::uint32 pack (juce::uint32 a, juce::uint32 r, juce::uint32 g, juce::uint32 b) noexcept {
        return (a << 24) | (r << 16) | (g << 8) | b;
    }
    
    static juce::uint32* rowOf (juce::Image::BitmapData& data, int y) noexcept {
        return reinterpret_cast<juce::uint32*> (data.getLinePointer (y));
    }
    
    // the trace shrunk to half size, each pixel the average of four
    void halveInto (juce::Image& half) const {
        juce::Image::BitmapData from (trace, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData to (half, juce::Image::BitmapData::writeOnly);
        const int hw = half.getWidth(), hh = half.getHeight();
        for (int y = 0; y < hh; ++y) {
            const auto* a = rowOf (from, y * 2);
            const auto* b = rowOf (from, juce::jmin (y * 2 + 1, energyHeight - 1));
            auto* out = rowOf (to, y);
            for (int x = 0; x < hw; ++x) {
                const int x0 = x * 2, x1 = juce::jmin (x * 2 + 1, energyWidth - 1);
                const juce::uint32 p0 = a[x0], p1 = a[x1], p2 = b[x0], p3 = b[x1];
                if ((p0 | p1 | p2 | p3) == 0) {
                    out[x] = 0;
                    continue;
                }
                // average each byte: alternate bytes are done two at a time
                const juce::uint32 lo = ((p0 & 0x00ff00ffu) + (p1 & 0x00ff00ffu) + (p2 & 0x00ff00ffu) + (p3 & 0x00ff00ffu)) >> 2;
                const juce::uint32 hi = (((p0 >> 8) & 0x00ff00ffu) + ((p1 >> 8) & 0x00ff00ffu) + ((p2 >> 8) & 0x00ff00ffu) + ((p3 >> 8) & 0x00ff00ffu)) >> 2;
                out[x] = (lo & 0x00ff00ffu) | ((hi & 0x00ff00ffu) << 8);
            }
        }
    }
    
    // bloom (2.5 times, it's the strong part) plus the haze (0.75 times), into glowSum
    void addGlows (const juce::Image& bloom, const juce::Image& hazeImage) {
        juce::Image::BitmapData b (bloom, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData h (hazeImage, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData out (glowSum, juce::Image::BitmapData::writeOnly);
        const int gw = glowSum.getWidth();
        for (int y = 0; y < glowSum.getHeight(); ++y) {
            const auto* bl = rowOf (b, y);
            const auto* hl = rowOf (h, y);
            auto* ol = rowOf (out, y);
            for (int x = 0; x < gw; ++x) {
                const juce::uint32 strong = bl[x], soft = hl[x];
                if ((strong | soft) == 0) {
                    ol[x] = 0;
                    continue;
                }
                juce::uint32 result = 0;
                for (int shift = 0; shift < 32; shift += 8) {
                    const juce::uint32 v = (((strong >> shift) & 0xffu) * 20u + ((soft >> shift) & 0xffu) * 6u) >> 3;   // haze was 8: a little less fog round it
                    result |= (v > 255u ? 255u : v) << shift;
                }
                ol[x] = result;
            }
        }
    }
    
    // the round face: for each row of the face pictures, the first and last pixel inside it
    std::pair<int, int> rowSpan (int y, int width, int height) const {
        float r = (float) width * 0.5f, dy = (float) y + 0.5f - (float) height * 0.5f;
        float half = std::sqrt (juce::jmax (0.f, r * r - dy * dy));
        return { juce::jlimit (0, width, (int) std::floor (r - half)), juce::jlimit (0, width, (int) std::ceil (r + half)) };
    }
    
    // the glow (at half size) laid under the trace, smoothly scaled up, and nothing outside the
    // round face
    void glowUnderTrace() {
        const int gw = glowSum.getWidth(), gh = glowSum.getHeight();
        const float toGlowX = (float) gw / (float) energyWidth, toGlowY = (float) gh / (float) energyHeight;
        const int next = gw > 1 ? 1 : 0;
        
        // where each column falls in the glow picture, and how far (0-256) towards the next pixel
        columnIndex.resize ((size_t) energyWidth);
        columnWeight.resize ((size_t) energyWidth);
        for (int x = 0; x < energyWidth; ++x) {
            const float gx = juce::jlimit (0.f, (float) (gw - 1), ((float) x + 0.5f) * toGlowX - 0.5f);
            const int c = juce::jmin ((int) gx, juce::jmax (0, gw - 2));
            columnIndex[(size_t) x] = c;
            columnWeight[(size_t) x] = (int) ((gx - (float) c) * 256.f);
        }
        
        juce::Image::BitmapData glowData (glowSum, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData data (trace, juce::Image::BitmapData::readWrite);
        const int* columns = columnIndex.data();
        const int* weights = columnWeight.data();
        
        for (int y = 0; y < energyHeight; ++y) {
            auto* line = rowOf (data, y);
            const auto span = rowSpan (y, energyWidth, energyHeight);
            for (int x = 0; x < span.first; ++x) line[x] = 0;
            for (int x = span.second; x < energyWidth; ++x) line[x] = 0;
            
            const float gy = juce::jlimit (0.f, (float) (gh - 1), ((float) y + 0.5f) * toGlowY - 0.5f);
            const int row0 = juce::jmin ((int) gy, juce::jmax (0, gh - 2));
            const int row1 = juce::jmin (row0 + 1, gh - 1);
            const juce::uint32 wy = (juce::uint32) ((gy - (float) row0) * 256.f);
            const auto* top = rowOf (glowData, row0);
            const auto* bottom = rowOf (glowData, row1);
            
            for (int x = span.first; x < span.second; ++x) {
                const int c = columns[x];
                const juce::uint32 t0 = top[c], t1 = top[c + next], b0 = bottom[c], b1 = bottom[c + next];
                if ((t0 | t1 | b0 | b1) == 0)
                    continue;
                
                // glow goes behind the trace: it only shows through as much as the trace lets it
                const juce::uint32 wx = (juce::uint32) weights[x];
                const juce::uint32 p = line[x];
                const juce::uint32 under = 255u - (p >> 24);
                juce::uint32 result = 0;
                for (int shift = 0; shift < 32; shift += 8) {
                    const juce::uint32 upper = ((t0 >> shift) & 0xffu) * (256u - wx) + ((t1 >> shift) & 0xffu) * wx;
                    const juce::uint32 lower = ((b0 >> shift) & 0xffu) * (256u - wx) + ((b1 >> shift) & 0xffu) * wx;
                    const juce::uint32 glow = (upper * (256u - wy) + lower * wy) >> 16;
                    const juce::uint32 v = ((p >> shift) & 0xffu) + ((glow * under) >> 8);
                    result |= (v > 255u ? 255u : v) << shift;
                }
                line[x] = result;
            }
        }
    }
    
    // takes the samples that have played since last frame (or makes up the stand-in figure) and
    // lays their energy into the face
    void depositBeam (const Frame& f, float elapsed, float scale) {
        int count = takeNewSamples (elapsed);
        
        live += juce::jlimit (-elapsed / 0.3f, elapsed / 0.1f, (count > 0 ? 1.f : 0.f) - live);
        
        // scope gain follows the level (fast up, slow down), so quiet material still fills it
        float peak = 0.f;
        for (int i = 0; i < count; ++i)
            peak = juce::jmax (peak, std::abs (left[(size_t) i] + right[(size_t) i]), std::abs (left[(size_t) i] - right[(size_t) i]));
        peak *= 0.5f * live;
        envelope = juce::jmax (peak, envelope * std::exp (-elapsed / 1.2f));
        float gain = 0.8f / juce::jmax (envelope, 0.06f) * live;
        
        // stand-in figure when it's quiet, fading out as real signal comes up
        float synth = 1.f - stage (envelope, 0.002f, 0.02f);
        int points = count > 0 ? count : juce::jlimit (1, maxSamples, juce::roundToInt (elapsed * 48000.f));
        
        // where each sample lands: up for L+R, across for R-L, 3.6 divisions to full scale
        float unit = division * 3.6f * f.open * scale;
        float cx = (float) energyWidth * 0.5f, cy = (float) energyHeight * 0.5f;
        
        // the same energy every second whatever the sample rate; a stationary spot piles up white
        float radiusPixels = screenRadius * scale;
        float perSample = 150.f * radiusPixels * elapsed / (float) points * f.beam;   // was 110: a brighter beam
        
        // out of focus while it warms up: each bit of energy lands on a little square, not a point
        int spread = juce::roundToInt (4.f * (1.f - f.focus) * (1.f - f.focus));
        
        for (int i = 0; i < points; ++i) {
            float mid = 0.f, side = 0.f;
            if (i < count) {
                mid = 0.5f * (left[(size_t) i] + right[(size_t) i]) * gain;
                side = 0.5f * (right[(size_t) i] - left[(size_t) i]) * gain;
            }
            
            if (synth > 0.f) {
                // 3:2 figure, about a 55 Hz base, drifting slowly round. the side part is the stereo
                // width, so it folds to a line for mono
                float t = synthPhase - elapsed * (1.f - (float) (i + 1) / (float) points);
                float base = juce::MathConstants<float>::twoPi * 55.f * t;
                mid += synth * 0.78f * std::sin (3.f * base);
                side += synth * 0.78f * (1.f - f.mono) * std::sin (2.f * base + 0.37f * time);
            }
            
            juce::Point<float> p { cx + side * unit + 0.35f * (jitter.nextFloat() - 0.5f),
                                   cy - mid * unit + 0.35f * (jitter.nextFloat() - 0.5f) };
            
            if (! hasLastPoint) {
                lastPoint = p;
                hasLastPoint = true;
            }
            
            // spread this sample's energy along the way from the last one: a pixel apart when it
            // moves slowly, further apart (but never more than 24 dabs) when it's flying, which the
            // bloom then smooths into haze
            float distance = p.getDistanceFrom (lastPoint);
            int dabs = juce::jlimit (1, 24, (int) std::ceil (distance));
            float each = perSample / (float) dabs;
            for (int d = 1; d <= dabs; ++d) {
                auto q = lastPoint + (p - lastPoint) * ((float) d / (float) dabs);
                if (spread > 0)
                    dabSoft (q, each, spread);
                else
                    dab (q, each);
            }
            lastPoint = p;
        }
    }
    
    // the output samples played since last frame, into left/right; how many there were (0 when
    // the audio isn't running). the read position moves on at the real sample rate and trails
    // the newest audio by about a block and a half, so samples arrive smoothly every frame even
    // though the host hands them over a block at a time
    int takeNewSamples (float elapsed) {
        double rate = scope != nullptr ? scope->getSampleRate() : 0.0;
        if (rate <= 0.0 || stalledFor > 0.15f)
            return 0;
        
        auto written = (double) scope->getWritten();
        double trail = 1.5 * (double) scope->getLastBlockSize() + 0.5 * (double) elapsed * rate;
        double target = written - trail;
        double step = (double) elapsed * rate;
        
        if (readPosition < 0.0 || std::abs (target - readPosition) > (double) ScopeBuffer::capacity * 0.5)
            readPosition = juce::jmax (0.0, target - step);
        
        double next = readPosition + step + 0.1 * (target - (readPosition + step));
        next = juce::jlimit (readPosition, written, next);
        
        int count = scope->read ((juce::uint64) readPosition, (juce::uint64) next, left.data(), right.data(), maxSamples);
        readPosition = next;
        return count;
    }
    
    void dab (juce::Point<float> q, float amount) {
        int x = (int) std::floor (q.x), y = (int) std::floor (q.y);
        if (x < 0 || y < 0 || x + 1 >= energyWidth || y + 1 >= energyHeight)
            return;
        float fx = q.x - (float) x, fy = q.y - (float) y;
        auto* row = energy.data() + (size_t) (y * energyWidth + x);
        row[0] += amount * (1.f - fx) * (1.f - fy);
        row[1] += amount * fx * (1.f - fy);
        row[energyWidth] += amount * (1.f - fx) * fy;
        row[energyWidth + 1] += amount * fx * fy;
    }
    
    void dabSoft (juce::Point<float> q, float amount, int spread) {
        int x0 = juce::roundToInt (q.x), y0 = juce::roundToInt (q.y);
        float each = amount / (float) ((2 * spread + 1) * (2 * spread + 1));
        for (int y = juce::jmax (0, y0 - spread); y <= juce::jmin (energyHeight - 1, y0 + spread); ++y)
            for (int x = juce::jmax (0, x0 - spread); x <= juce::jmin (energyWidth - 1, x0 + spread); ++x)
                energy[(size_t) (y * energyWidth + x)] += each;
    }
    
    // fade the energy (the phosphor's persistence, about a tenth of a second) and turn it into
    // colour: a soft curve so faint haze still shows, green going towards white where it piles up.
    // only the round face is worked on; the corners outside it are never shown
    // says whether anything's left on the face
    bool fadeAndColour (float elapsed, float intensity) {
        bool any = false;
        const float fade = std::exp (-elapsed / 0.045f);
        const float pr = phosphor.getFloatRed() * 255.f, pg = phosphor.getFloatGreen() * 255.f, pb = phosphor.getFloatBlue() * 255.f;
        const float dr = hot.getFloatRed() * 255.f - pr, dg = hot.getFloatGreen() * 255.f - pg, db = hot.getFloatBlue() * 255.f - pb;
        
        juce::Image::BitmapData data (trace, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < energyHeight; ++y) {
            float* row = energy.data() + (size_t) (y * energyWidth);
            auto* line = rowOf (data, y);
            const auto span = rowSpan (y, energyWidth, energyHeight);
            for (int x = 0; x < span.first; ++x) row[x] = 0.f;
            for (int x = span.second; x < energyWidth; ++x) row[x] = 0.f;
            for (int x = span.first; x < span.second; ++x) {
                const float e = row[x] * fade;
                if (e < 0.0005f) {
                    row[x] = 0.f;
                    line[x] = 0;
                    continue;
                }
                row[x] = e;
                any = true;
                
                const float s = std::sqrt (e);
                const float alpha = intensity * s / (s + 0.09f);   // was 0.15: the line itself comes up nearer full strength
                float t = (e - 1.5f) * 0.15f;
                t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
                line[x] = pack ((juce::uint32) (alpha * 255.f), (juce::uint32) (alpha * (pr + dr * t)),
                                (juce::uint32) (alpha * (pg + dg * t)), (juce::uint32) (alpha * (pb + db * t)));
            }
        }
        return any;
    }
    
    void drawGlass (juce::Graphics& g, const Frame& f) {
        {
            juce::Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (screenPath);
            
            // graticule: a grid of divisions, the middle lines ticked in fifths, and the L and R
            // diagonals dotted in (a left-only signal runs up the L one)
            if (f.graticule > 0.f) {
                float line = juce::jmax (1.f, size * 0.0022f);
                float reach = screenRadius;
                g.setColour (graticuleInk.withAlpha (0.18f * f.graticule));
                for (int i = -4; i <= 4; ++i) {
                    g.fillRect (juce::Rectangle<float> (line, reach * 2.f).withCentre (centre.translated (division * (float) i, 0.f)));
                    g.fillRect (juce::Rectangle<float> (reach * 2.f, line).withCentre (centre.translated (0.f, division * (float) i)));
                }
                
                g.setColour (graticuleInk.withAlpha (0.3f * f.graticule));
                float tick = division * 0.12f;
                for (int i = -22; i <= 22; ++i) {
                    g.fillRect (juce::Rectangle<float> (line, tick).withCentre (centre.translated (division * 0.2f * (float) i, 0.f)));
                    g.fillRect (juce::Rectangle<float> (tick, line).withCentre (centre.translated (0.f, division * 0.2f * (float) i)));
                }
                
                g.setColour (graticuleInk.withAlpha (0.22f * f.graticule));
                for (float a : { -0.25f, 0.25f })
                    for (float d = division * 0.5f; d < screenRadius; d += division * 0.12f)
                        g.fillEllipse (circle (centre.getPointOnCircumference (d, a * juce::MathConstants<float>::pi), line * 0.55f));
                
                g.setFont (BIGMONO::Fonts::museoSansBold().withHeight (size * 0.03f));
                g.setColour (graticuleInk.withAlpha (0.35f * f.graticule));
                for (auto [text, a] : { std::pair { "L", -0.25f }, std::pair { "R", 0.25f } }) {
                    auto p = centre.getPointOnCircumference (screenRadius * 0.72f, a * juce::MathConstants<float>::pi)
                                 .translated (a < 0.f ? -size * 0.022f : size * 0.022f, 0.f);
                    g.drawText (text, juce::Rectangle<float> (size * 0.04f, size * 0.04f).withCentre (p), juce::Justification::centred, false);
                }
            }
            
            // faint grain in the phosphor coating
            juce::Random grain (99);
            g.setColour (juce::Colours::white.withAlpha (0.025f * f.glass));
            for (int i = 0; i < 500; ++i)
                g.fillRect (juce::Rectangle<float> (1.f, 1.f).withCentre ({ screen.getX() + grain.nextFloat() * screen.getWidth(),
                                                                            screen.getY() + grain.nextFloat() * screen.getHeight() }));
            
            // the tube face curving away at the edge
            juce::ColourGradient vignette (juce::Colours::transparentBlack, centre, juce::Colours::black.withAlpha (0.65f),
                                           centre.translated (screenRadius, 0.f), true);
            vignette.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (vignette);
            g.fillPath (screenPath);
        }
        
        // the face sits down inside the bezel
        tubeShadow.render (g, screenPath);
        
        // domed glass over the lot. a broad soft reflection over the top left...
        auto dome = circle (centre, innerRadius);
        juce::Path crescent;
        crescent.addEllipse (dome.reduced (size * 0.012f));
        juce::Path cut;
        cut.addEllipse (dome.reduced (size * 0.012f).translated (size * 0.05f, size * 0.07f).expanded (size * 0.02f));
        {
            juce::Graphics::ScopedSaveState state (g);
            // everything except an offset circle, which leaves a crescent of the dome
            juce::Path outside;
            outside.addRectangle (area.expanded (size));
            outside.addPath (cut);
            outside.setUsingNonZeroWinding (false);
            g.reduceClipRegion (outside);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.2f * f.glass), centre.translated (-innerRadius * 0.6f, -innerRadius * 0.6f),
                                        juce::Colours::white.withAlpha (0.f), centre.translated (innerRadius * 0.2f, innerRadius * 0.2f), false);
            g.setGradientFill (sheen);
            g.fillPath (crescent);
        }
        
        // ...a small bright window reflection near the top...
        auto spot = centre.translated (-innerRadius * 0.38f, -innerRadius * 0.52f);
        juce::ColourGradient glint (juce::Colours::white.withAlpha (0.4f * f.glass), spot, juce::Colours::white.withAlpha (0.f),
                                    spot.translated (size * 0.05f, 0.f), true);
        g.setGradientFill (glint);
        g.fillEllipse (juce::Rectangle<float> (size * 0.12f, size * 0.07f).withCentre (spot));
        
        // ...light caught along the bottom edge of the dome, and the glass rim itself
        juce::ColourGradient catchLight (juce::Colours::white.withAlpha (0.f), centre.translated (0.f, innerRadius * 0.5f),
                                         juce::Colours::white.withAlpha (0.12f * f.glass), centre.translated (0.f, innerRadius), false);
        g.setGradientFill (catchLight);
        g.drawEllipse (dome.reduced (size * 0.008f), size * 0.008f);
        g.setColour (juce::Colours::white.withAlpha (0.1f * f.glass));
        g.drawEllipse (dome.reduced (0.5f), 1.f);
    }
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScopeStyle)
};
