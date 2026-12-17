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
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    BIGMONOAudioProcessor& audioProcessor;
    MonoButton monoButton { &audioProcessor.getScopeBuffer() };
    juce::AudioProcessorValueTreeState::ButtonAttachment monoAttachment {audioProcessor.getApvts(), "MONO", monoButton};
    
    // arrows step through the button styles, which are saved in the STYLE parameter
    ArrowButton leftArrow {false};
    ArrowButton rightArrow {true};
    void stepStyle (int direction);
    
    juce::ParameterAttachment styleAttachment {*audioProcessor.getApvts().getParameter ("STYLE"), [this] (float value) { monoButton.setStyle (juce::roundToInt (value)); }};


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BIGMONOAudioProcessorEditor)
};
