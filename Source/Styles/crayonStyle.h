/*
  ==============================================================================

    crayonStyle.h
    Created: 18 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "buttonStyle.h"

/* ============================================================================== */
// crayon: a kid's crayon drawing on white paper. a scribbly blue rim, two red speakers
// (scribbled orange inside) with green sound waves for stereo, and the word in wobbly blue
// capitals. mono is one speaker in the middle with waves on both sides.
// everything is drawn in, one stroke at a time, as if by hand: the rim, then each speaker's
// box, orange scribble, tweeter and cone, the waves, then the word letter by letter. switching
// rubs out the speakers, waves and word (the strokes run backwards, quickly) and draws the
// other picture. once drawn it sits still.
//
// everything is in the units of the mockup (a 360 square, the paper's centre at 180,180)
// and scaled to fit. each stroke is drawn once in full, with the waxy crayon grain cut into
// it, and kept as a picture. a stroke that's partly drawn is painted with its own finished
// picture as the brush, along the part of the line drawn so far, so it looks exactly the
// same as it grows and nothing jumps when it's done
class CrayonStyle : public ButtonStyle {
public:
    CrayonStyle() {
        makeGrain();
        buildStrokes();
    }

    juce::Colour backgroundColour() const override { return BIGMONO::Colours::StyleBackgrounds::crayon; }
    float buttonRadius() const override { return 0.4f; }
    float entranceSeconds() const override { return sceneStart + sceneDuration (false); }
    bool isBusy() const override { return shownMono != targetMono || sceneTime < sceneDuration (shownMono); }

    void advance (float seconds) override {
        if (! settled)
            return;

        // rubbing out runs the picture backwards, quickly; drawing runs it forwards
        if (shownMono != targetMono) {
            sceneTime -= seconds * sceneDuration (shownMono) / eraseSeconds;
            if (sceneTime <= 0.f) {
                shownMono = targetMono;
                sceneTime = 0.f;
            }
        } else {
            sceneTime = juce::jmin (sceneDuration (shownMono), sceneTime + seconds);
        }
    }

    void resized (juce::Rectangle<float> bounds) override {
        // the button calls this every time the style comes back in, so keep everything drawn
        // so far unless the size really changed
        if (bounds == area && size > 0.f)
            return;

        area = bounds;
        size = bounds.getWidth();
        centre = bounds.getCentre();
        k = size * 0.4f / 176.f;   // the paper is 176 units across in the mockup, 0.4 of the square here
        toScreen = juce::AffineTransform::translation (-180.f, -180.f).scaled (k).translated (centre.x, centre.y);

        for (auto* list : { &rim, &speaker, &waves, &stereoWord, &monoWord })
            for (auto& s : *list)
                s.place (toScreen, k);
    }

    void paint (juce::Graphics& g, float presence, float mono, bool isOver, bool isDown) override {
        if (presence <= 0.f)
            return;

        targetMono = mono >= 0.5f;

        // coming in or going out, everything follows the entrance; once it's in, the switch
        // between pictures runs on its own clock (advance)
        float t = presence * entranceSeconds();
        bool wasSettled = settled;
        settled = presence >= 1.f;
        float entranceScene = juce::jlimit (0.f, sceneDuration (targetMono), t - sceneStart);
        if (! settled) {
            shownMono = targetMono;
            sceneTime = entranceScene;
        } else if (! wasSettled && shownMono == targetMono) {
            sceneTime = juce::jmax (sceneTime, entranceScene);   // the entrance just finished
        }

        // screen pixels per point, taken before the press zoom so the zoom doesn't redraw anything
        float pixelScale = CachedLayer::pixelScaleOf (g);

        juce::Graphics::ScopedSaveState state (g);
        if (isDown)
            g.addTransform (juce::AffineTransform::scale (0.98f, 0.98f, centre.x, centre.y));

        // paper
        float paper = easeOut (stage (t, 0.f, 0.25f));
        paperNow = (isOver ? paperHover : paperColour).withAlpha (paper);
        if (paper > 0.f) {
            g.setColour (paperNow);
            g.fillEllipse (circle (centre, 176.f * k * (0.9f + 0.1f * paper)));
        }

        for (auto& s : rim)
            s.draw (g, settled ? 1.f : s.progress (t), pixelScale, *this);

        // the picture: speakers with their waves, then the word
        float st = sceneTime;
        auto flip = juce::AffineTransform::scale (-1.f, 1.f, centre.x, centre.y);
        auto drawSpeaker = [&] (float x, bool leftWaves, bool rightWaves) {
            auto move = juce::AffineTransform::translation ((x - 180.f) * k, 0.f);
            {
                juce::Graphics::ScopedSaveState s (g);
                g.addTransform (move);
                for (auto& stroke : speaker)
                    stroke.draw (g, stroke.progress (st), pixelScale, *this);
                if (rightWaves)
                    for (auto& stroke : waves)
                        stroke.draw (g, stroke.progress (st), pixelScale, *this);
            }
            if (leftWaves) {
                juce::Graphics::ScopedSaveState s (g);
                g.addTransform (flip.followedBy (move));
                for (auto& stroke : waves)
                    stroke.draw (g, stroke.progress (st), pixelScale, *this);
            }
        };

        if (shownMono) {
            drawSpeaker (180.f, true, true);
        } else {
            drawSpeaker (128.f, true, false);
            drawSpeaker (232.f, false, true);
        }

        for (auto& s : shownMono ? monoWord : stereoWord)
            s.draw (g, s.progress (st), pixelScale, *this);
    }

private:
    static constexpr float wordY = 257.f;
    static constexpr float eraseSeconds = 0.22f;    // how long rubbing out takes
    static constexpr int grainSize = 128;           // grain tile, in texels (half a mockup unit each)

    const juce::Colour paperColour { 0xfffffdf4 };
    const juce::Colour paperHover { 0xfffcf8eb };
    const juce::Colour blue { 0xff3f72d6 };
    const juce::Colour red { 0xffe0502f };
    const juce::Colour orange { 0xccf4a259 };
    const juce::Colour green { 0xff3a9a55 };

    float size = 0.f, k = 1.f;
    juce::Point<float> centre;
    juce::Rectangle<float> area;
    juce::AffineTransform toScreen;
    std::vector<float> grain;

    // which picture is showing, how far it's drawn (seconds along its own timeline), and
    // which one it's heading for
    bool shownMono = false, targetMono = false, settled = false;
    juce::Colour paperNow { 0xfffffdf4 };   // the paper as it's drawn this frame (hover changes it)
    float sceneTime = 0.f, sceneStart = 0.f;

    /* -------------------------------------------------------------------------- */
    // one crayon line: its points (mockup units, already wobbled by hand), when it's drawn
    // and how long that takes, and a picture of it finished
    struct Stroke {
        std::vector<juce::Point<float>> units, points;   // points: on screen, before any move
        std::vector<float> along;                        // distance along the line to each point
        float width = 1.f, unitWidth = 1.f, start = 0.f, duration = 0.1f;
        juce::Colour colour;
        // a circle that covers what's under it (paper colour), swept round as the line is drawn,
        // so a cone drawn over the scribble hides the scribble inside it
        juce::Point<float> coverUnits, cover;
        float coverRadiusUnits = 0.f, coverRadius = 0.f, coverStart = 0.f;
        juce::Rectangle<float> bounds, snapped;
        juce::Image image;
        float imageScale = 0.f;

        float length() const {
            float len = 0.f;
            for (size_t i = 1; i < units.size(); ++i)
                len += units[i - 1].getDistanceFrom (units[i]);
            return len;
        }

        float progress (float t) const { return juce::jlimit (0.f, 1.f, (t - start) / duration); }

        void place (const juce::AffineTransform& toScreen, float k) {
            points.clear();
            along.clear();
            float total = 0.f;
            for (auto u : units) {
                auto p = u.transformedBy (toScreen);
                if (! points.empty())
                    total += points.back().getDistanceFrom (p);
                points.push_back (p);
                along.push_back (total);
            }
            width = unitWidth * k;
            cover = coverUnits.transformedBy (toScreen);
            coverRadius = coverRadiusUnits * k;

            auto lo = points.front(), hi = points.front();
            for (auto p : points) {
                lo = { juce::jmin (lo.x, p.x), juce::jmin (lo.y, p.y) };
                hi = { juce::jmax (hi.x, p.x), juce::jmax (hi.y, p.y) };
            }
            bounds = juce::Rectangle<float> (lo, hi).expanded (width + 2.f);
            image = {};
            imageScale = 0.f;
        }

        // the line drawn as far as a fraction of its length
        juce::Path partial (float fraction) const {
            juce::Path path;
            float upTo = along.back() * fraction;
            path.startNewSubPath (points.front());
            for (size_t i = 1; i < points.size(); ++i) {
                if (along[i] >= upTo) {
                    float seg = along[i] - along[i - 1];
                    float f = seg > 0.f ? (upTo - along[i - 1]) / seg : 1.f;
                    path.lineTo (points[i - 1] + (points[i] - points[i - 1]) * f);
                    break;
                }
                path.lineTo (points[i]);
            }
            return path;
        }

        juce::PathStrokeType pen (float w) const { return { w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }

        void draw (juce::Graphics& g, float fraction, float scale, const CrayonStyle& style) {
            if (fraction <= 0.f || points.size() < 2)
                return;

            // the finished picture, made the first time it's needed at this size
            if (! image.isValid() || imageScale != scale) {
                snapped = CachedLayer::snap (bounds, scale);
                int w = juce::roundToInt (snapped.getWidth() * scale), h = juce::roundToInt (snapped.getHeight() * scale);
                if (w <= 0 || h <= 0)
                    return;
                image = juce::Image (juce::Image::ARGB, w, h, true);
                {
                    juce::Graphics lg (image);
                    lg.addTransform (juce::AffineTransform::translation (-snapped.getX(), -snapped.getY()).scaled (scale));
                    lg.setColour (colour);
                    lg.strokePath (partial (1.f), pen (width));
                }
                style.applyGrain (image, snapped, scale);
                imageScale = scale;
            }

            if (coverRadius > 0.f) {
                auto disc = juce::Rectangle<float> (coverRadius * 2.f, coverRadius * 2.f).withCentre (cover);
                g.setColour (style.paperNow);
                if (fraction >= 1.f) {
                    g.fillEllipse (disc);
                } else {
                    juce::Path pie;
                    float from = juce::degreesToRadians (coverStart + 90.f);
                    pie.addPieSegment (disc, from, from + juce::MathConstants<float>::twoPi * juce::jmin (1.f, fraction * 1.08f), 0.f);
                    g.fillPath (pie);
                }
            }
            
            auto imageToScreen = juce::AffineTransform::scale (1.f / scale).translated (snapped.getX(), snapped.getY());
            if (fraction >= 1.f) {
                g.setOpacity (1.f);
                g.drawImageTransformed (image, imageToScreen);
                return;
            }

            // part drawn: paint along the line so far, using the finished picture as the brush.
            // a slightly wider pen than the line, so it picks up the whole crayon edge
            g.setFillType (juce::FillType (image, imageToScreen));
            g.strokePath (partial (fraction), pen (width * 1.25f + 1.f));
        }
    };

    std::vector<Stroke> rim, speaker, waves, stereoWord, monoWord;

    // seconds to draw a line of this length (mockup units): quick, like a confident hand
    static float drawTime (float length) { return 0.04f + length / 3400.f; }

    // gives each stroke in a list its start time, one after another (each starting a little
    // before the last finishes); returns when the last one is done
    static float sequence (std::vector<Stroke>& strokes, float from, float overlap = 0.15f) {
        float t = from, end = from;
        for (auto& s : strokes) {
            s.start = t;
            s.duration = drawTime (s.length());
            end = s.start + s.duration;
            t = end - s.duration * overlap;
        }
        return end;
    }

    float sceneDuration (bool forMono) const {
        float end = 0.f;
        for (auto* list : { &speaker, &waves, forMono ? &monoWord : &stereoWord })
            for (auto& s : *list)
                end = juce::jmax (end, s.start + s.duration);
        return end;
    }

    Stroke makeStroke (const std::vector<juce::Point<float>>& points, float width, juce::Colour colour, float amount, bool closed = false) const {
        Stroke s;
        s.units = rough (points, amount, closed);
        s.unitWidth = width;
        s.colour = colour;
        return s;
    }

    void buildStrokes() {
        // rim: the main loop, then a lighter second pass
        rim.push_back (makeStroke (handCircle (180.f, 180.f, 155.f, 155.f, 7, 1.05f, -120.f, 4.f), 7.f, blue, 2.f));
        rim.push_back (makeStroke (handCircle (180.f, 180.f, 151.f, 152.f, 41, 0.6f, 100.f, 5.f), 3.5f, blue.withMultipliedAlpha (0.7f), 2.f));
        float rimEnd = sequence (rim, 0.05f, 0.5f);

        // speaker (drawn in the middle, moved into place): box, the orange scribble
        // inside, then the tweeter, cone and dust cap over it
        const float x = 180.f;
        std::vector<juce::Point<float>> zig { { x - 22.f, 118.f } };
        for (int i = 0; i < 11; ++i)
            zig.push_back ({ (i % 2) ? x - 22.f : x + 22.f, 125.f + 7.f * (float) i });
        speaker.push_back (makeStroke (roundedBox (x - 27.f, 112.f, 54.f, 84.f, 9.f), 5.f, red, 1.4f, true));
        speaker.push_back (makeStroke (zig, 4.f, orange, 1.4f));
        
        // the tweeter and cone are drawn over the scribble and hide it inside them
        auto coned = [&] (float cy, float r, int seed, float start, float jitter, float width, float amount) {
            auto s = makeStroke (handCircle (x, cy, r, r, seed, 1.08f, start, jitter), width, red, amount);
            s.coverUnits = wobble ({ x, cy }, amount);
            s.coverRadiusUnits = r + 0.5f;
            s.coverStart = start;
            speaker.push_back (s);
        };
        coned (130.f, 7.f, 3, -90.f, 1.f, 4.f, 1.f);
        coned (168.f, 17.f, 9, -100.f, 1.5f, 4.5f, 1.2f);
        speaker.push_back (makeStroke (handCircle (x, 168.f, 2.5f, 2.5f, 13, 1.6f, 0.f, 0.f), 5.f, red, 0.3f));

        // waves to the right of a speaker in the middle (flipped for the left side)
        for (int i = 0; i < 3; ++i) {
            float ox = 216.f + 11.f * (float) i, h = 14.f + 9.f * (float) i, bulge = 8.f + 3.f * (float) i;
            std::vector<juce::Point<float>> points;
            for (int s = 0; s <= 12; ++s) {
                float t = (float) s / 12.f;   // the mockup's quadratic curve, top to bottom
                points.push_back ({ (1.f - t) * (1.f - t) * ox + 2.f * (1.f - t) * t * (ox + bulge) + t * t * ox,
                                    (1.f - t) * (1.f - t) * (168.f - h) + 2.f * (1.f - t) * t * 168.f + t * t * (168.f + h) });
            }
            waves.push_back (makeStroke (points, 4.5f, green, 1.2f));
        }

        stereoWord = wordStrokes ("STEREO");
        monoWord = wordStrokes ("MONO");

        // the picture's own timeline starts at 0; in the entrance it starts partway into the rim
        float speakerEnd = sequence (speaker, 0.f, 0.25f);
        sequence (waves, speakerEnd - 0.1f, 0.5f);
        for (auto* word : { &stereoWord, &monoWord })
            sequence (*word, speakerEnd - 0.04f, 0.3f);
        sceneStart = rimEnd - 0.2f;
    }

    /* -------------------------------------------------------------------------- */
    // crayon grain: a tile of waxy, slightly streaky noise, already turned into how much of the
    // colour sticks (1 = all of it). fixed seed, so it's the same every time
    void makeGrain() {
        juce::Random random (0x6c7261);
        auto lattice = [&] (int w, int h) {
            std::vector<float> v ((size_t) (w * h));
            for (auto& x : v) x = random.nextFloat();
            return v;
        };
        // coarse streaks (4 x 2 texels) and fine paper tooth (every texel)
        const int cw = grainSize / 4, ch = grainSize / 2;
        auto coarse = lattice (cw, ch);
        auto fine = lattice (grainSize, grainSize);
        auto smoothStep = [] (float t) { return t * t * (3.f - 2.f * t); };

        grain.resize ((size_t) (grainSize * grainSize));
        for (int y = 0; y < grainSize; ++y) {
            for (int x = 0; x < grainSize; ++x) {
                float fx = (float) x / 4.f, fy = (float) y / 2.f;
                int x0 = (int) fx, y0 = (int) fy;
                float tx = smoothStep (fx - (float) x0), ty = smoothStep (fy - (float) y0);
                auto at = [&] (int cx, int cy) { return coarse[(size_t) ((cy % ch) * cw + (cx % cw))]; };
                float top = at (x0, y0) + (at (x0 + 1, y0) - at (x0, y0)) * tx;
                float bottom = at (x0, y0 + 1) + (at (x0 + 1, y0 + 1) - at (x0, y0 + 1)) * tx;
                float n = 0.62f * (top + (bottom - top) * ty) + 0.38f * fine[(size_t) (y * grainSize + x)];
                grain[(size_t) (y * grainSize + x)] = juce::jlimit (0.f, 1.f, -2.6f * n + 1.9f);
            }
        }
    }

    float grainAt (float u, float v) const {
        u -= std::floor (u / (float) grainSize) * (float) grainSize;
        v -= std::floor (v / (float) grainSize) * (float) grainSize;
        int x0 = (int) u, y0 = (int) v;
        float tx = u - (float) x0, ty = v - (float) y0;
        auto at = [&] (int x, int y) { return grain[(size_t) ((y % grainSize) * grainSize + (x % grainSize))]; };
        float top = at (x0, y0) + (at (x0 + 1, y0) - at (x0, y0)) * tx;
        float bottom = at (x0, y0 + 1) + (at (x0 + 1, y0 + 1) - at (x0, y0 + 1)) * tx;
        return top + (bottom - top) * ty;
    }

    // cuts the grain into a freshly drawn picture, only where there's colour
    void applyGrain (juce::Image& image, juce::Rectangle<float> snapped, float scale) const {
        juce::Image::BitmapData data (image, juce::Image::BitmapData::readWrite);
        float texelsPerPixel = 2.f / (k * scale);
        float u0 = (snapped.getX() - area.getX()) / k * 2.f, v0 = (snapped.getY() - area.getY()) / k * 2.f;
        for (int y = 0; y < data.height; ++y) {
            float v = v0 + ((float) y + 0.5f) * texelsPerPixel;
            for (int x = 0; x < data.width; ++x) {
                auto* pixel = (juce::PixelARGB*) data.getPixelPointer (x, y);
                if (pixel->getAlpha() == 0)
                    continue;
                pixel->multiplyAlpha (grainAt (u0 + ((float) x + 0.5f) * texelsPerPixel, v));
            }
        }
    }

    /* -------------------------------------------------------------------------- */
    // a slight, smooth waver, so straight lines look drawn by hand
    static juce::Point<float> wobble (juce::Point<float> p, float amount) {
        float dx = 0.55f * std::sin (0.13f * p.x + 0.09f * p.y) + 0.45f * std::sin (-0.07f * p.x + 0.16f * p.y + 2.f);
        float dy = 0.55f * std::sin (0.11f * p.x - 0.12f * p.y + 1.f) + 0.45f * std::sin (0.17f * p.x + 0.06f * p.y + 4.f);
        return { p.x + dx * amount, p.y + dy * amount };
    }

    // a hand-drawn line through points (mockup units): cut into short steps, each wavered
    static std::vector<juce::Point<float>> rough (const std::vector<juce::Point<float>>& points, float amount, bool closed) {
        std::vector<juce::Point<float>> out;
        if (points.empty())
            return out;
        out.push_back (wobble (points.front(), amount));
        size_t count = closed ? points.size() : points.size() - 1;
        for (size_t i = 0; i < count; ++i) {
            auto a = points[i], b = points[(i + 1) % points.size()];
            int steps = juce::jmax (1, (int) std::ceil (a.getDistanceFrom (b) / 3.f));
            for (int s = 1; s <= steps; ++s)
                out.push_back (wobble (a + (b - a) * ((float) s / (float) steps), amount));
        }
        return out;
    }

    // the mockup's loose circle: goes round a bit more than once, wandering in and out
    static std::vector<juce::Point<float>> handCircle (float cx, float cy, float rx, float ry, int seed, float turns, float start, float jitter) {
        juce::int64 t = seed;
        auto next = [&] { t = (t * 9301 + 49297) % 233280; return (float) t / 233280.f; };
        int n = juce::roundToInt (72.f * turns);
        std::vector<juce::Point<float>> points;
        for (int i = 0; i <= n; ++i) {
            float a = juce::degreesToRadians (start + 360.f * turns * (float) i / (float) n);
            float f = 1.f + (next() - 0.5f) * jitter / rx + 0.03f * (float) i / (float) n;
            points.push_back ({ cx + rx * f * std::cos (a), cy + ry * f * std::sin (a) });
        }
        return points;
    }

    static std::vector<juce::Point<float>> roundedBox (float x, float y, float w, float h, float r) {
        std::vector<juce::Point<float>> points;
        auto corner = [&] (float cx, float cy, float from) {
            for (int i = 0; i <= 4; ++i) {
                float a = juce::degreesToRadians (from + 90.f * (float) i / 4.f);
                points.push_back ({ cx + r * std::cos (a), cy + r * std::sin (a) });
            }
        };
        // starts at the top left, so it's drawn round clockwise from there
        corner (x + r, y + r, 180.f);
        corner (x + w - r, y + r, -90.f);
        corner (x + w - r, y + h - r, 0.f);
        corner (x + r, y + h - r, 90.f);
        return points;
    }

    /* -------------------------------------------------------------------------- */
    // a kid's capital letters, drawn as crayon strokes rather than from a font, in the order
    // you'd write them
    std::vector<Stroke> wordStrokes (const juce::String& text) const {
        const float cap = 30.f, gap = 0.28f;
        float total = 0.f;
        for (auto c : text)
            total += letterWidth (c) + gap;
        total -= gap;

        std::vector<Stroke> strokes;
        float x = 180.f - total * cap * 0.5f;
        int index = 0;
        for (auto c : text) {
            // each letter sits a little crooked, the same way every time
            float tilt = juce::degreesToRadians (std::sin ((float) index * 2.7f + 1.f) * 4.f);
            float lift = std::sin ((float) index * 1.9f + 0.4f) * 0.04f * cap;
            float w = letterWidth (c);
            auto place = juce::AffineTransform::translation (-w * 0.5f, -0.5f).scaled (cap)
                             .rotated (tilt).translated (x + w * cap * 0.5f, wordY + lift);
            for (auto line : letterStrokes (c)) {
                for (auto& q : line)
                    q = q.transformedBy (place);
                strokes.push_back (makeStroke (line, 4.2f, blue, 1.f));
            }
            x += (w + gap) * cap;
            ++index;
        }
        return strokes;
    }

    static float letterWidth (juce::juce_wchar c) {
        switch (c) {
            case 'S': return 0.6f;
            case 'T': return 0.62f;
            case 'E': return 0.56f;
            case 'R': return 0.6f;
            case 'O': return 0.66f;
            case 'M': return 0.74f;
            case 'N': return 0.58f;
            default:  return 0.6f;
        }
    }

    // strokes for each letter, in a box one cap high
    static std::vector<std::vector<juce::Point<float>>> letterStrokes (juce::juce_wchar c) {
        using P = juce::Point<float>;
        switch (c) {
            case 'S': return { smoothed ({ P (0.56f, 0.14f), P (0.42f, 0.02f), P (0.18f, 0.03f), P (0.05f, 0.2f), P (0.12f, 0.4f), P (0.32f, 0.5f),
                                           P (0.52f, 0.62f), P (0.58f, 0.82f), P (0.44f, 0.97f), P (0.18f, 0.98f), P (0.02f, 0.86f) }) };
            case 'T': return { { P (0.f, 0.02f), P (0.62f, 0.f) }, { P (0.31f, 0.01f), P (0.32f, 1.f) } };
            case 'E': return { { P (0.54f, 0.01f), P (0.02f, 0.f), P (0.f, 1.f), P (0.56f, 0.99f) }, { P (0.01f, 0.5f), P (0.44f, 0.49f) } };
            case 'R': return { { P (0.f, 0.f), P (0.02f, 1.f) }, smoothed ({ P (0.f, 0.f), P (0.36f, 0.01f), P (0.54f, 0.1f), P (0.56f, 0.3f), P (0.4f, 0.46f), P (0.02f, 0.48f) }),
                               { P (0.24f, 0.48f), P (0.6f, 1.f) } };
            case 'O': return { handCircle (0.33f, 0.5f, 0.33f, 0.5f, 5, 1.1f, -100.f, 0.03f) };
            case 'M': return { { P (0.f, 1.f), P (0.06f, 0.f), P (0.37f, 0.62f), P (0.68f, 0.f), P (0.74f, 1.f) } };
            case 'N': return { { P (0.f, 1.f), P (0.02f, 0.f), P (0.56f, 1.f), P (0.58f, 0.f) } };
            default:  return {};
        }
    }

    // rounds the corners off a line (twice), for the curvy letters
    static std::vector<juce::Point<float>> smoothed (std::vector<juce::Point<float>> points) {
        for (int pass = 0; pass < 2; ++pass) {
            std::vector<juce::Point<float>> out { points.front() };
            for (size_t i = 0; i + 1 < points.size(); ++i) {
                auto a = points[i], b = points[i + 1];
                out.push_back (a + (b - a) * 0.25f);
                out.push_back (a + (b - a) * 0.75f);
            }
            out.push_back (points.back());
            points = out;
        }
        return points;
    }

    static juce::Rectangle<float> circle (juce::Point<float> c, float r) { return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre (c); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrayonStyle)
};
