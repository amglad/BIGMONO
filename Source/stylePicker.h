/*
  ==============================================================================

    stylePicker.h
    Created: 18 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Assets.h"
#include "arrowButton.h"
#include "Styles/buttonStyle.h"
#include "CappedVBlank.h"

/* ============================================================================== */
// the small square of 9 dots in the top-right corner that opens the style grid. like the
// arrows, it only shows while the mouse is over it
class DotsButton : public juce::Button {
public:
    DotsButton() : juce::Button ("StylePicker") {}
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        if (! isOver && ! isDown)
            return;
        
        // the button reaches further in than it looks (55 x 55, so it's easy to find), but the
        // dots sit in its top-right 37 x 37: 3 x 3 dots, 2.6 across, 5.2 apart, nudged 3 in from
        // the window's edges like the arrows
        float unit = (float) getWidth() / 55.f;
        auto bounds = getLocalBounds().toFloat().removeFromTop (37.f * unit).removeFromRight (37.f * unit);
        float dot = 2.6f * unit, gap = 5.2f * unit;
        auto centre = bounds.getCentre() + juce::Point<float> (-3.f, 3.f) * unit;
        
        g.setColour (ink.withAlpha (isDown ? 0.9f : 0.55f));
        for (int row = -1; row <= 1; ++row)
            for (int col = -1; col <= 1; ++col)
                g.fillEllipse (juce::Rectangle<float> (dot, dot).withCentre (centre + juce::Point<float> ((float) col, (float) row) * gap));
    }
    
    void setBackground (juce::Colour background) {
        auto newInk = ArrowButton::inkFor (background);
        if (newInk != ink) {
            ink = newInk;
            repaint();
        }
    }
    
private:
    juce::Colour ink { BIGMONO::Colours::arrowDark };
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DotsButton)
};

/* ============================================================================== */
// the whole-window grid of every style, 4 across, in the styles' order. picking a cell calls
// onPick with that style's index. each cell is the style's own window colour with a still
// picture of its button, settled and in the current stereo/mono state. the grid has its own
// copies of the styles, drawn once each into a picture and only drawn again when the size,
// the screen's resolution or stereo/mono changes, so an open grid costs nothing per frame.
// opening, the tiles come in one diagonal at a time from the top left to the bottom right, over
// a still picture of the view they're covering
class StylePicker : public juce::Component {
public:
    StylePicker() {
        setOpaque (true);
    }
    
    void setStyles (std::vector<std::unique_ptr<ButtonStyle>> newStyles) {
        styles = std::move (newStyles);
        previews.clear();
        previews.resize (styles.size());
        resized();
        repaint();
    }
    
    // which state the previews show
    void setMono (bool shouldBeMono) {
        if (shouldBeMono != mono) {
            mono = shouldBeMono;
            repaint();
        }
    }
    
    // the window colour behind the grid (the current style's)
    void setBackground (juce::Colour c) {
        if (c != background) {
            background = c;
            repaint();
        }
    }
    
    std::function<void (int)> onPick;
    
    // starts the tiles coming in, over `behind` (a picture of the window as it was)
    void open (juce::Image behind) {
        backdrop = std::move (behind);
        tileTime = 0.f;
        clockStarted = false;
        animating = true;
        repaint();
    }
    
    void resized() override {
        // the cells tile the whole window edge to edge, no gaps. edges are rounded to whole
        // pixels so neighbouring colours meet cleanly with no seam
        int rows = juce::jmax (1, ((int) styles.size() + columns - 1) / columns);
        auto edge = [] (int i, int count, int length) { return juce::roundToInt ((float) length * (float) i / (float) count); };
        
        cells.clear();
        for (int i = 0; i < (int) styles.size(); ++i) {
            int row = i / columns, col = i % columns;
            int x0 = edge (col, columns, getWidth()), x1 = edge (col + 1, columns, getWidth());
            int y0 = edge (row, rows, getHeight()), y1 = edge (row + 1, rows, getHeight());
            cells.push_back (juce::Rectangle<int> (x0, y0, x1 - x0, y1 - y0).toFloat());
        }
    }
    
    void paint (juce::Graphics& g) override {
        // taken before any tile's zoom, so the zoom doesn't make the previews redraw
        float pixelScale = CachedLayer::pixelScaleOf (g);
        
        // while tiles are still coming in, the old view shows between them
        if (animating && backdrop.isValid()) {
            g.setOpacity (1.f);
            g.drawImage (backdrop, getLocalBounds().toFloat());
        }
        else {
            g.fillAll (background);
        }
        
        for (int i = 0; i < (int) cells.size(); ++i) {
            auto cell = cells[(size_t) i];
            auto& style = *styles[(size_t) i];
            auto colour = style.backgroundColour();
            
            // each tile grows in from a little smaller as it fades up, a diagonal at a time
            float in = animating ? tileProgress (i) : 1.f;
            if (in <= 0.f)
                continue;
            float grow = 1.f - std::pow (1.f - in, 3.f);                  // ease out
            float alpha = juce::jmin (1.f, in * 2.5f);
            
            juce::Graphics::ScopedSaveState state (g);
            if (in < 1.f) {
                float zoom = 0.6f + 0.4f * grow;
                g.addTransform (juce::AffineTransform::scale (zoom, zoom, cell.getCentreX(), cell.getCentreY()));
            }
            
            g.setColour (colour.withMultipliedAlpha (alpha));
            g.fillRect (cell);
            
            // hover: a faint wash of the cell's own ink, under the preview
            if (i == hovered) {
                g.setColour (ArrowButton::inkFor (colour).withAlpha (0.06f * alpha));
                g.fillRect (cell);
            }
            
            // the button fills its cell the way it fills the window's height: drawn into the
            // largest square that fits, centred
            float side = juce::jmin (cell.getWidth(), cell.getHeight());
            auto square = juce::Rectangle<float> (cell.getX() + std::round ((cell.getWidth() - side) * 0.5f), cell.getY() + std::round ((cell.getHeight() - side) * 0.5f), side, side);   // whole pixels, so the picture isn't resampled
            auto& preview = previews[(size_t) i];
            if (preview.image.isNull() || preview.side != side || preview.pixelScale != pixelScale || preview.mono != mono)
                drawPreview (i, side, pixelScale);
            
            g.setOpacity (alpha);
            g.drawImage (preview.image, square);
        }
        
        painted = true;
    }
    
    void mouseMove (const juce::MouseEvent& e) override  { setHovered (cellAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override    { setHovered (-1); }
    
    void mouseUp (const juce::MouseEvent& e) override {
        int index = cellAt (e.position);
        if (index >= 0 && index == cellAt (e.mouseDownPosition) && onPick)
            onPick (index);
    }
    
    void visibilityChanged() override {
        setHovered (-1);
        if (! isVisible()) {
            animating = false;
            backdrop = {};
        }
    }
    
private:
    static constexpr int columns = 4;
    std::vector<std::unique_ptr<ButtonStyle>> styles;
    std::vector<juce::Rectangle<float>> cells;
    juce::Colour background { BIGMONO::Colours::background };
    int hovered = -1;
    bool mono = false;
    
    // the tiles coming in: each one starts tileStagger after the diagonal before it, and takes
    // tileSeconds. the clock starts once the first frame (which draws any new previews) is up
    static constexpr float tileStagger = 0.05f, tileSeconds = 0.3f;
    juce::Image backdrop;
    float tileTime = 0.f;
    bool animating = false, clockStarted = false, painted = false;
    
    float tileProgress (int index) const {
        int diagonal = index / columns + index % columns;
        return juce::jlimit (0.f, 1.f, (tileTime - (float) diagonal * tileStagger) / tileSeconds);
    }
    
    void onFrame() {
        if (! animating)
            return;
        if (! clockStarted) {
            // wait for the first frame to be drawn, so drawing the previews doesn't eat the start
            if (painted) clockStarted = true;
            painted = false;
            repaint();
            return;
        }
        
        tileTime += (float) juce::jmin (vBlank.getFrameSeconds(), 0.05);
        int rows = ((int) cells.size() + columns - 1) / columns;
        float total = (float) (rows - 1 + columns - 1) * tileStagger + tileSeconds;
        if (tileTime >= total) {
            animating = false;
            backdrop = {};
        }
        repaint();
    }
    
    struct Preview {
        juce::Image image;
        float side = 0.f, pixelScale = 0.f;
        bool mono = false;
    };
    std::vector<Preview> previews;
    
    void drawPreview (int index, float side, float pixelScale) {
        auto& style = *styles[(size_t) index];
        auto& preview = previews[(size_t) index];
        preview.side = side;
        preview.pixelScale = pixelScale;
        preview.mono = mono;
        
        int pixels = juce::jmax (1, juce::roundToInt (side * pixelScale));
        preview.image = juce::Image (juce::Image::ARGB, pixels, pixels, true);
        style.resized ({ 0.f, 0.f, side, side });
        
        // drawn more than once: a style that keeps its own state (where the needle is, which
        // picture's drawn, which way it spun) sees the very end of its entrance first and settles
        // there, then the finished look is drawn clean. a style whose look builds up over time
        // (the scope's trace) is run for a few frames first
        float stateNow = mono ? 1.f : 0.f;
        int warmUp = juce::jmax (0, style.previewWarmUpFrames());
        for (int pass = 0; pass < 2 + warmUp; ++pass) {
            if (pass > 1)
                style.advance (1.f / 60.f);
            preview.image.clear (preview.image.getBounds());
            juce::Graphics pg (preview.image);
            pg.addTransform (juce::AffineTransform::scale ((float) pixels / side));
            style.paint (pg, pass == 0 ? 0.999f : 1.f, stateNow, false, false);
        }
    }
    
    int cellAt (juce::Point<float> p) const {
        for (int i = 0; i < (int) cells.size(); ++i)
            if (cells[(size_t) i].contains (p))
                return i;
        return -1;
    }
    
    void setHovered (int index) {
        if (index != hovered) {
            hovered = index;
            setMouseCursor (index >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }
    
    BIGMONO::UI::CappedVBlank vBlank { this, [this] (double) { onFrame(); } };   // last, so it's destroyed first
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StylePicker)
};
