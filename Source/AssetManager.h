/*
  ==============================================================================

    AssetManager.h
    Created: 25 Aug 2024 5:34:18pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class AssetManager {
public:
    AssetManager() {}
    ~AssetManager() {}
    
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
    
    
    juce::Typeface::Ptr getBoldTypeface() const noexcept { return museoSansBold; }
    
private:
    juce::Typeface::Ptr museoSansBold = juce::Typeface::createSystemTypefaceFor (BinaryData::museoSansBold_ttf,
                                                                                 BinaryData::museoSansBold_ttfSize);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AssetManager)
};
