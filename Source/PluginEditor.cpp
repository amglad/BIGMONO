/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BIGMONOAudioProcessorEditor::BIGMONOAudioProcessorEditor (BIGMONOAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), assetManager (p.getAssetManagerPtr())
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    
    // mono button (state lives in the MONO parameter via monoAttachment)
    addAndMakeVisible (monoButton);
    
    setResizable (true, true);
    setResizeLimits (200, 200, 1000, 1000);
    setSize (400, 400);
}

BIGMONOAudioProcessorEditor::~BIGMONOAudioProcessorEditor()
{
}

//==============================================================================
void BIGMONOAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::whitesmoke);
    
//    g.setColour (juce::Colours::black);
//    g.setFont (juce::Font("Helvetica Neue", 15.f, juce::Font::plain));
//    g.drawText ("GLADAUDIO", 5, getHeight()-16, getWidth()-5, 15, juce::Justification::topLeft, false);
    
//    g.setFont (juce::Font("Helvetica Neue", 8.f, juce::Font::plain));
//    g.drawText ("TM", 82, getHeight()-15, getWidth()-82, 15, juce::Justification::topLeft, false);
}

void BIGMONOAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    
    // button fills the window and stretches with it
    monoButton.setBounds (getLocalBounds());
}
