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

/* Arrow buttons */
inline const juce::Colour white { 240, 240, 240 };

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

/*  Load a font from BinaryData by its original file name in Assets/, so the names here don't
    depend on how Projucer turns file names into identifiers  */
inline juce::Font loadNamed (const char* fileName)
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (juce::String (BinaryData::getNamedResourceOriginalFilename (BinaryData::namedResourceList[i])) == fileName)
        {
            int size = 0;
            auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
            return load (data, (size_t) size);
        }
    }

    jassertfalse;   // not in BinaryData: add the file to the Assets group in Projucer and re-save
    return juce::Font (juce::FontOptions());
}

/*  Museo Sans 500, the main UI face  */
inline const juce::Font& museoSans()
{
    static const juce::Font font { loadNamed ("museoSans.ttf") };
    return font;
}

/*  Museo Sans 700  */
inline const juce::Font& museoSansBold()
{
    static const juce::Font font { loadNamed ("museoSansBold.ttf") };
    return font;
}

/*  Agave: rounded terminal mono  */
inline const juce::Font& agave()
{
    static const juce::Font font { loadNamed ("Agave-Regular.ttf") };
    return font;
}

/*  Albert Sans: clean geometric sans  */
inline const juce::Font& albertSans()
{
    static const juce::Font font { loadNamed ("AlbertSans-Regular.ttf") };
    return font;
}

/*  Beef  */
inline const juce::Font& beef()
{
    static const juce::Font font { loadNamed ("Beef.ttf") };
    return font;
}

/*  Commit Mono 350: neutral coding mono  */
inline const juce::Font& commitMono()
{
    static const juce::Font font { loadNamed ("CommitMono-350-Regular.otf") };
    return font;
}

/*  ChicagoFLF: free recreation of the early Mac system font  */
inline const juce::Font& chicago()
{
    static const juce::Font font { loadNamed ("ChicagoFLF.ttf") };
    return font;
}

/*  JetBrains Mono (variable, default weight)  */
inline const juce::Font& jetBrainsMono()
{
    static const juce::Font font { loadNamed ("JetBrainsMono-VariableFont_wght.ttf") };
    return font;
}

/*  Nexa Bold: wide geometric display  */
inline const juce::Font& nexaBold()
{
    static const juce::Font font { loadNamed ("Nexa Bold.otf") };
    return font;
}

/*  Nexa Regular  */
inline const juce::Font& nexaRegular()
{
    static const juce::Font font { loadNamed ("Nexa Regular.otf") };
    return font;
}

/*  Prompt: rounded Thai-Latin sans  */
inline const juce::Font& prompt()
{
    static const juce::Font font { loadNamed ("Prompt-Regular.ttf") };
    return font;
}

/*  Roboto (variable, default width and weight)  */
inline const juce::Font& roboto()
{
    static const juce::Font font { loadNamed ("Roboto-VariableFont_wdth,wght.ttf") };
    return font;
}

} // BIGMONO::Fonts
