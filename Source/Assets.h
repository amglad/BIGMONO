/*
  ==============================================================================

    Assets.h
    Created: 16 Dec 2026 (replaces AssetManager.h)
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

/*
 *  BIGMONO's colours and fonts, laid out the same way as the SchwabeCore projects' Assets.h
 *  (without SchwabeCore itself, so the font loader lives here too).
 *
 *      g.setColour (BIGMONO::Colours::background);
 *      g.setFont (BIGMONO::Fonts::museoSansBold().withHeight (14.f));
 *
 *  Fonts are loaded the first time they're asked for, and kept until the plugin is unloaded.
 *  Images and SVGs get their own BIGMONO::Images / BIGMONO::SVGs namespaces here if they're
 *  ever needed, the same as OmniQ's.
 */

// ===============================================================================
namespace BIGMONO::Colours
{

/*  Window  */
inline const juce::Colour background { 235, 235, 235 };

/*  Style arrows  */
inline const juce::Colour arrow      { 60, 62, 66 };

} // BIGMONO::Colours

// ===============================================================================
namespace BIGMONO::Fonts
{

/*  Load a font from memory (e.g. BinaryData)  */
inline juce::Font load (const void* data, size_t size)
{
    return juce::Font (juce::FontOptions (juce::Typeface::createSystemTypefaceFor (data, size)));
}

inline const juce::Font& museoSans()
{
    static const juce::Font font { load (BinaryData::museoSans_ttf, (size_t) BinaryData::museoSans_ttfSize) };
    return font;
}

inline const juce::Font& museoSansBold()
{
    static const juce::Font font { load (BinaryData::museoSansBold_ttf, (size_t) BinaryData::museoSansBold_ttfSize) };
    return font;
}

} // BIGMONO::Fonts
