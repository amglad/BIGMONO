/*
  ==============================================================================

    monoButton.h
    Created: 21 Jun 2024 6:16:30pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ImageManager.h"

/* ============================================================================== */
class MonoButton : public juce::Button {
public:
    MonoButton (ImageManager* i) : juce::Button ("MonoButton"), imageManager (i) {
        setClickingTogglesState (true);
    }
    
    ~MonoButton () {}
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        
        const bool isToggledOn = getToggleState();
        auto bounds = getLocalBounds().toFloat();
        
        g.drawImage (imageManager->getButton (isOver, isToggledOn),
                     0, 0, bounds.getWidth(), bounds.getHeight(),
                     125, 125, actualWidth - 250, actualHeight - 250,
                     false);
        
//        // draw button fill
//        if (isToggledOn)
//            g.setColour (juce::Colours::red);
//        else g.setColour (juce::Colours::black.withAlpha (0.15f));
//        g.fillEllipse (bounds);
//        
//        // draw button border
//        g.setColour (juce::Colours::black);
//        g.drawEllipse (bounds, 9.f);
//        
//        // draw button text
//        if (isToggledOn)
//            g.setColour (juce::Colours::black);
//        else g.setColour (juce::Colours::whitesmoke);
//        
//        g.setFont (juce::Font("Helvetica Neue", 40.0, juce::Font::bold));
//        if (isToggledOn)
//            g.drawFittedText ("MONO", 0, 0, getWidth(), getHeight(), juce::Justification::centred, 1, 0.f);
//        else g.drawFittedText ("STEREO", 0, 0, getWidth(), getHeight(), juce::Justification::centred, 1, 0.f);
        
    }
    
private:
    ImageManager* imageManager;
    
    int actualWidth = 1080, actualHeight = 1080;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonoButton)
};

//
//
//
//class Switch : public juce::ImageButton
//{
//public:
//    Switch (ImageManager* i) : imageManager (i) {
//        setToggleable (true);
//        setClickingTogglesState (true);
//    }
//    ~Switch () {}
//    
//protected:
//    ImageManager* imageManager;
//    int x = 16, width = 93, height = 21;
//    int actualWidth = 371, actualHeight = 84;
//    
//    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Switch)
//};
//
//class ModeSwitch: public Switch
//{
//public:
//    ModeSwitch (ImageManager* i) : Switch (i) {}
//
//    void paintButton (juce::Graphics& g,
//                      bool shouldDrawButtonAsHighlighted,
//                      bool shouldDrawButtonAsDown) override {
//        
//        g.drawImage (imageManager->getButton(),
//                     0, 0, width, height,
//                     0, 0, actualWidth, actualHeight,
//                     false);
//    }
//    
//    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModeSwitch)
//};
