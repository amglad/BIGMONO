/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BIGMONOAudioProcessorEditor::BIGMONOAudioProcessorEditor (BIGMONOAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), imageManager (p.getImageManagerPtr())
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    
    // big mono label
    bigMonoLabel.setText ("BIG MONO", juce::dontSendNotification);
    bigMonoLabel.setJustificationType (juce::Justification::centred);
    bigMonoLabel.setMinimumHorizontalScale (0.f);
    bigMonoLabel.setFont (juce::FontOptions ("Helvetica Neue", labelFontHeight, juce::Font::bold));
    bigMonoLabel.setColour (juce::Label::ColourIds::textColourId, juce::Colours::black);
    addAndMakeVisible (bigMonoLabel);
    
    // mono button (state lives in the MONO parameter via monoAttachment)
//    monoButton.setButtonText ("MONO");
    monoButton.setToggleable (true);
    monoButton.setColour (juce::TextButton::ColourIds::buttonColourId, juce::Colours::red);
    monoButton.setColour (juce::TextButton::ColourIds::textColourOnId, juce::Colours::black);
    addAndMakeVisible (monoButton);
    
    setResizable (true, true);
    setResizeLimits (windowWidth * 0.8, windowHeight * 0.8, windowWidth * 1.25, windowHeight * 1.25);
    setSize (windowWidth, windowHeight);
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
    
    int newButtonWidth = getWidth() * buttonWidth/windowWidth;
    int newButtonHeight = getHeight() * buttonHeight/windowHeight;
    int newButtonX = getWidth() * buttonX/windowWidth;
    int newButtonY = getHeight() * buttonY/windowHeight;
    
    monoButton.setBounds (newButtonX, newButtonY, newButtonWidth, newButtonHeight);
    
    int newLabelWidth = getWidth() * labelWidth/windowWidth;
    int newLabelHeight = getHeight() * labelHeight/windowHeight;
    int newLabelX = getWidth() * labelX/windowWidth;
    int newLabelY = getHeight() * labelY/windowHeight;
    
    bigMonoLabel.setBounds (newLabelX, newLabelY, newLabelWidth, newLabelHeight);
}
