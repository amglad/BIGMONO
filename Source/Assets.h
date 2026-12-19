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

/*  Window: the default, for any style that doesn't pick its own  */
inline const juce::Colour background { 0xffeceae6 };

/*  Style arrows: dark on light windows, light on dark ones (arrowButton.h fades between them)  */
inline const juce::Colour arrowDark  { 60, 62, 66 };
inline const juce::Colour arrowLight { 240, 240, 240 };

/*  Window colour behind each button style, in style order. The window eases from one to the
    next as the styles swap  */
namespace StyleBackgrounds
{
    inline const juce::Colour clean        { 0xffeceae6 };   // warm off-white
    inline const juce::Colour split        { 0xffdde3df };   // pale cool grey-green, picks up the mint ring
    inline const juce::Colour neon         { 0xff140a1c };   // near-black night purple, the street behind the sign
    inline const juce::Colour blueprint    { 0xffd4dce5 };   // pale drafting-table blue-grey
    inline const juce::Colour radar        { 0xffdfe5df };   // pale green-grey, a hint of the phosphor
    inline const juce::Colour rams         { 0xffdddad3 };   // light warm grey, a step under the off-white face
    inline const juce::Colour eames        { 0xffc8cbb3 };   // dusty sage, a mid-century wall
    inline const juce::Colour cluster      { 0xffe2ddd3 };   // light parchment, like the aged dial face
    inline const juce::Colour retroMac     { 0xffbec8cf };   // soft dusty blue, an old desktop colour
    inline const juce::Colour scope        { 0xffdce1e5 };   // pale cool grey, a lab bench panel
    inline const juce::Colour railwayClock { 0xffdedad2 };   // light warm stone, a station wall
    inline const juce::Colour crayon       { 0xfff6edcf };   // pale butter yellow, construction paper
}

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
