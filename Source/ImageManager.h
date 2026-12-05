/*
  ==============================================================================

    ImageManager.h
    Created: 25 Aug 2024 5:34:18pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class ImageManager {
public:
    ImageManager() {}
    ~ImageManager() {}
    
    /* Custom colors */
    const juce::Colour hifal_blue = juce::Colour (122, 185, 208);
    const juce::Colour hifal_lightgrey = juce::Colour (173, 173, 173);
    const juce::Colour hifal_grey = juce::Colour (51, 51, 51);
    const juce::Colour hifal_darkgrey = juce::Colour (34, 35, 35);
    const juce::Colour hifal_black = juce::Colour (11, 11, 11);
    
    /* Custom font */
//    juce::Font getRegularFont() {
//        static const Font regularFont {Typeface::createSystemTypefaceFor (BinaryData::PromptRegular_ttf,
//                                                                            BinaryData::PromptRegular_ttfSize)};
//        return regularFont;
//    }
    
    /* Settings Page */
//    juce::Image& getSettingsBackground () { return settings_background; }
//
//    juce::Image& getCloseStrip () { return close_strip; }
//    
//    juce::Image& getDropdownArrow () { return dropdown_arrow; }
    
    
    juce::Image& getButton (bool isOver, bool isOn) {
        if (isOn) {
            if (isOver)
                return mono_highlighted;
            return mono_on;
        }
        
        if (isOver)
            return stereo_highlighted;
        return stereo_off;
    }
    
private:
    using cache = juce::ImageCache;
    
    juce::Image mono_on = cache::getFromMemory (BinaryData::mono_on_png,
                                                BinaryData::mono_on_pngSize);
    juce::Image mono_highlighted = cache::getFromMemory (BinaryData::mono_highlight_png,
                                                       BinaryData::mono_highlight_pngSize);
    
    juce::Image stereo_off = cache::getFromMemory (BinaryData::stereo_off_png,
                                                   BinaryData::stereo_off_pngSize);
    juce::Image stereo_highlighted = cache::getFromMemory (BinaryData::stereo_highlight_png,
                                                           BinaryData::stereo_highlight_pngSize);

    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ImageManager)
};
