/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BIGMONOAudioProcessorEditor::BIGMONOAudioProcessorEditor (BIGMONOAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    
    // mono button (state lives in the MONO parameter via monoAttachment)
    // the arrows go underneath the mono button: their wide hit areas reach in under its square,
    // and anything outside the button's circle falls through to them
    addAndMakeVisible (leftArrow);
    addAndMakeVisible (rightArrow);
    addAndMakeVisible (monoButton);
    
    // the style grid covers everything while it's open, until a style is picked from it
    addChildComponent (stylePicker);
    addAndMakeVisible (dotsButton);
    
    // its previews use their own copies of the styles (the scope shows its idle figure)
    stylePicker.setStyles (MonoButton::makeStyles (nullptr));
    
    dotsButton.onClick = [this] { showPicker (true); };
    stylePicker.onPick = [this] (int style) {
        showPicker (false);
        // straight into the picked style's entrance, without the old one showing first
        monoButton.enterStyle (style);
        styleAttachment.setValueAsCompleteGesture ((float) style);
    };
    
    // wraps around at either end
    leftArrow.onClick = [this] { stepStyle (-1); };
    rightArrow.onClick = [this] { stepStyle (1); };
    
    // each style has its own window colour; the arrows follow it
    monoButton.onBackgroundChanged = [this] {
        leftArrow.setBackground (monoButton.getBackground());
        rightArrow.setBackground (monoButton.getBackground());
        dotsButton.setBackground (monoButton.getBackground());
        stylePicker.setBackground (monoButton.getBackground());
        lookAndFeel.cornerInk = ArrowButton::inkFor (monoButton.getBackground());
        repaint();
    };
    
    // so the arrow keys work: key presses the buttons don't use come up to here
    setWantsKeyboardFocus (true);
    styleAttachment.sendInitialUpdate();
    
    setLookAndFeel (&lookAndFeel);
    
    // resizable at a fixed aspect ratio. hosts that don't resize plugin windows themselves (Logic,
    // for AUs) need JUCE's own corner grip, so that's turned on too
    setResizable (true, true);
    setResizeLimits (235, 200, 1175, 1000);
    getConstrainer()->setFixedAspectRatio (470.0 / 400.0);
    setSize (470, 400);
}

BIGMONOAudioProcessorEditor::~BIGMONOAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BIGMONOAudioProcessorEditor::stepStyle (int direction)
{
    int count = monoButton.getNumStyles();
    selectStyle ((monoButton.getStyle() + direction + count) % count);
}

void BIGMONOAudioProcessorEditor::selectStyle (int style)
{
    if (style == monoButton.getStyle())
        return;
    monoButton.setStyle (style);
    styleAttachment.setValueAsCompleteGesture ((float) style);
}

// while the grid is up, the button, arrows and dots underneath are hidden so they don't draw or
// take clicks. the only way out is picking a style
void BIGMONOAudioProcessorEditor::showPicker (bool show)
{
    dotsButton.setVisible (! show);
    
    // the tiles come in over a picture of the view as it is now, at the screen's resolution
    if (show) {
        stylePicker.setMono (monoButton.getToggleState());
        float pixelScale = getApproximateScaleFactorForComponent (this);
        if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
            pixelScale *= (float) display->scale;
        stylePicker.open (createComponentSnapshot (getLocalBounds(), true, pixelScale));
    }
    
    stylePicker.setVisible (show);
    monoButton.setVisible (! show);
    leftArrow.setVisible (! show);
    rightArrow.setVisible (! show);
    grabKeyboardFocus();
}

bool BIGMONOAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (stylePicker.isVisible())
        return false;
    
    if (key == juce::KeyPress::leftKey)  { stepStyle (-1); return true; }
    if (key == juce::KeyPress::rightKey) { stepStyle (1);  return true; }
    return false;
}

// take keyboard focus once the window's up, so the arrow keys work without clicking first
void BIGMONOAudioProcessorEditor::parentHierarchyChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

//==============================================================================
void BIGMONOAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (monoButton.getBackground());
}

void BIGMONOAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    
    // laid out at 470 x 400 (a 37 wide arrow strip either side of a 396 wide button area),
    // scaled to the current window size
    float scale = getWidth() / 470.f;
    
    // the arrows' hit areas reach 75 in from each side, under the button area
    leftArrow.setBounds ((juce::Rectangle<float> (0.f, 0.f, 75.f, 400.f) * scale).toNearestInt());
    monoButton.setBounds ((juce::Rectangle<float> (37.f, 0.f, 396.f, 400.f) * scale).toNearestInt());
    rightArrow.setBounds ((juce::Rectangle<float> (395.f, 0.f, 75.f, 400.f) * scale).toNearestInt());
    
    // the grid fills the window edge to edge. the dots are drawn in the top-right 37 x 37 corner,
    // over the arrow strip, but answer the mouse across a 55 x 55 corner (still clear of every
    // style's circle)
    stylePicker.setBounds (getLocalBounds());
    dotsButton.setBounds ((juce::Rectangle<float> (415.f, 0.f, 55.f, 55.f) * scale).toNearestInt());
}
