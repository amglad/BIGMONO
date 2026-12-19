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

/* ============================================================================== */
// the small square of 9 dots in the top-right corner that opens the style grid. like the
// arrows, it only shows while the mouse is over it
class DotsButton : public juce::Button {
public:
    DotsButton() : juce::Button ("StylePicker") {}
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        if (! isOver && ! isDown)
            return;
        
        // laid out for a 37 x 37 corner square: 3 x 3 dots, 2.6 across, 5.2 apart, nudged 3 in
        // from the window's edges like the arrows
        auto bounds = getLocalBounds().toFloat();
        float unit = bounds.getWidth() / 37.f;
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
// onPick with that style's index. for now each cell is the style's own window colour with an
// empty circle where a preview can go later
class StylePicker : public juce::Component {
public:
    StylePicker() {
        setOpaque (true);
    }
    
    struct Entry {
        juce::Colour background;
    };
    
    void setStyles (std::vector<Entry> newEntries) {
        entries = std::move (newEntries);
        resized();
        repaint();
    }
    
    void setCurrent (int index) {
        if (index != current) {
            current = index;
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
    
    void resized() override {
        // the cells tile the whole window edge to edge, no gaps. edges are rounded to whole
        // pixels so neighbouring colours meet cleanly with no seam
        int rows = juce::jmax (1, ((int) entries.size() + columns - 1) / columns);
        auto edge = [] (int i, int count, int length) { return juce::roundToInt ((float) length * (float) i / (float) count); };
        
        cells.clear();
        for (int i = 0; i < (int) entries.size(); ++i) {
            int row = i / columns, col = i % columns;
            int x0 = edge (col, columns, getWidth()), x1 = edge (col + 1, columns, getWidth());
            int y0 = edge (row, rows, getHeight()), y1 = edge (row + 1, rows, getHeight());
            cells.push_back (juce::Rectangle<int> (x0, y0, x1 - x0, y1 - y0).toFloat());
        }
    }
    
    void paint (juce::Graphics& g) override {
        g.fillAll (background);
        
        float scale = getWidth() / 470.f;
        
        for (int i = 0; i < (int) cells.size(); ++i) {
            auto cell = cells[(size_t) i];
            auto& entry = entries[(size_t) i];
            auto ink = ArrowButton::inkFor (entry.background);
            
            g.setColour (entry.background);
            g.fillRect (cell);
            
            // hover: a faint wash of the cell's own ink
            if (i == hovered) {
                g.setColour (ink.withAlpha (0.06f));
                g.fillRect (cell);
            }
            
            // where a preview will go: the button's own size relative to the window (0.38 of
            // the 400 tall square, so 0.76 across)
            float size = juce::jmin (cell.getWidth(), cell.getHeight()) * 0.76f;
            g.setColour (ink.withAlpha (0.18f));
            g.drawEllipse (cell.withSizeKeepingCentre (size, size), 1.2f * scale);
        }
    }
    
    void mouseMove (const juce::MouseEvent& e) override  { setHovered (cellAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override    { setHovered (-1); }
    
    void mouseUp (const juce::MouseEvent& e) override {
        int index = cellAt (e.position);
        if (index >= 0 && index == cellAt (e.mouseDownPosition) && onPick)
            onPick (index);
    }
    
    void visibilityChanged() override { setHovered (-1); }
    
private:
    static constexpr int columns = 4;
    std::vector<Entry> entries;
    std::vector<juce::Rectangle<float>> cells;
    juce::Colour background { BIGMONO::Colours::background };
    int current = -1, hovered = -1;
    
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
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StylePicker)
};
