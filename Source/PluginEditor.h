/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Assets.h"

#include "monoButton.h"
#include "arrowButton.h"
#include "stylePicker.h"

//==============================================================================
/**
*/
class BIGMONOAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    BIGMONOAudioProcessorEditor (BIGMONOAudioProcessor&);
    ~BIGMONOAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    // left and right arrow keys step through the button styles, the same as the arrows
    bool keyPressed (const juce::KeyPress&) override;
    void parentHierarchyChanged() override;

private:
    // draws the window's corner resize grip in the arrows' colour, so it suits each style
    struct LookAndFeel : juce::LookAndFeel_V4 {
        juce::Colour cornerInk { BIGMONO::Colours::arrowDark };
        
        void drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging) override {
            float size = (float) juce::jmin (w, h);
            float line = juce::jmax (1.f, size * 0.09f);
            g.setColour (cornerInk.withAlpha (isMouseDragging ? 0.9f : (isMouseOver ? 0.55f : 0.3f)));
            
            // three short diagonal strokes in the corner, the same rounded line as the arrows
            for (float i = 1.f; i <= 3.f; i += 1.f) {
                float inset = size * 0.24f * i;
                g.drawLine ({ (float) w - inset, (float) h - size * 0.12f, (float) w - size * 0.12f, (float) h - inset }, line);
            }
        }
    };
    LookAndFeel lookAndFeel;
    
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    BIGMONOAudioProcessor& audioProcessor;
    MonoButton monoButton { &audioProcessor.getScopeBuffer() };
    juce::AudioProcessorValueTreeState::ButtonAttachment monoAttachment {audioProcessor.getApvts(), "MONO", monoButton};
    
    // arrows step through the button styles, which are saved in the STYLE parameter
    ArrowButton leftArrow {false};
    ArrowButton rightArrow {true};
    void stepStyle (int direction);
    void selectStyle (int style);
    
    // the 9-dot button in the top-right corner opens a whole-window grid of every style
    DotsButton dotsButton;
    StylePicker stylePicker;
    void showPicker (bool show);
    
    juce::ParameterAttachment styleAttachment {*audioProcessor.getApvts().getParameter ("STYLE"), [this] (float value) { monoButton.setStyle (juce::roundToInt (value)); }};


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BIGMONOAudioProcessorEditor)
};
