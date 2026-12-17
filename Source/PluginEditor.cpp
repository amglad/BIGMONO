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
    addAndMakeVisible (monoButton);
    addAndMakeVisible (leftArrow);
    addAndMakeVisible (rightArrow);
    
    // wraps around at either end
    leftArrow.onClick = [this] {
        int style = (monoButton.getStyle() + monoButton.getNumStyles() - 1) % monoButton.getNumStyles();
        monoButton.setStyle (style);
        styleAttachment.setValueAsCompleteGesture ((float) style);
    };
    rightArrow.onClick = [this] {
        int style = (monoButton.getStyle() + 1) % monoButton.getNumStyles();
        monoButton.setStyle (style);
        styleAttachment.setValueAsCompleteGesture ((float) style);
    };
    styleAttachment.sendInitialUpdate();
    
    // host can resize, but always at the same aspect ratio
    setResizable (true, false);
    setResizeLimits (240, 200, 1200, 1000);
    getConstrainer()->setFixedAspectRatio (480.0 / 400.0);
    setSize (480, 400);
}

BIGMONOAudioProcessorEditor::~BIGMONOAudioProcessorEditor()
{
}

//==============================================================================
void BIGMONOAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (BIGMONO::Colours::background);
}

void BIGMONOAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    
    // laid out at 480 x 400, scaled to the current window size
    float scale = getWidth() / 480.f;
    
    leftArrow.setBounds ((juce::Rectangle<float> (0.f, 0.f, 40.f, 400.f) * scale).toNearestInt());
    monoButton.setBounds ((juce::Rectangle<float> (40.f, 0.f, 400.f, 400.f) * scale).toNearestInt());
    rightArrow.setBounds ((juce::Rectangle<float> (440.f, 0.f, 40.f, 400.f) * scale).toNearestInt());
}
