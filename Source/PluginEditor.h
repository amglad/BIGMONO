/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ImageManager.h"

#include "monoButton.h"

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
    
//    int windowWidth = 400;
//    int windowHeight = 450;
//    
//    int buttonWidth = 250;
//    int buttonHeight = 250;
//    int buttonX = 75;
//    int buttonY = 150;
//    
//    float labelFontHeight = 80;
//    int labelWidth = 400;
//    int labelHeight = 100;
//    int labelX = 0;
//    int labelY = 40;
//
//    
//    juce::Font defaultSansFont() noexcept
//    {
//        return { juce::Typeface::createSystemTypefaceFor (BinaryData::museoSans_ttf, BinaryData::museoSans_ttfSize) };
//    }
//    
//    juce::Font defaultSansBoldFont() noexcept
//    {
//        return { juce::Typeface::createSystemTypefaceFor (BinaryData::museoSansBold_ttf, BinaryData::museoSansBold_ttfSize) };
//    }
//    
//    juce::Label bigMonoLabel;
//    
//    MonoButton monoButton {imageManager};

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    BIGMONOAudioProcessor& audioProcessor;
    ImageManager* imageManager;
    
    int windowWidth = 400;
    int windowHeight = 450;
    
    int buttonWidth = 250;
    int buttonHeight = 250;
    int buttonX = 75;
    int buttonY = 150;
    
    float labelFontHeight = 80;
    int labelWidth = 400;
    int labelHeight = 100;
    int labelX = 0;
    int labelY = 40;
    
    juce::Font defaultSansFont() noexcept
    {
        return juce::FontOptions (juce::Typeface::createSystemTypefaceFor (BinaryData::museoSans_ttf, BinaryData::museoSans_ttfSize));
    }
    
    juce::Font defaultSansBoldFont() noexcept
    {
        return juce::FontOptions (juce::Typeface::createSystemTypefaceFor (BinaryData::museoSansBold_ttf, BinaryData::museoSansBold_ttfSize));
    }
    
    juce::Label bigMonoLabel;
    
    MonoButton monoButton {imageManager};
    juce::AudioProcessorValueTreeState::ButtonAttachment monoAttachment {audioProcessor.getApvts(), "MONO", monoButton};


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BIGMONOAudioProcessorEditor)
};
