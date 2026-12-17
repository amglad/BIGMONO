/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   ChicagoFLF_ttf;
    const int            ChicagoFLF_ttfSize = 50472;

    extern const char*   AgaveRegular_ttf;
    const int            AgaveRegular_ttfSize = 277252;

    extern const char*   AlbertSansRegular_ttf;
    const int            AlbertSansRegular_ttfSize = 47504;

    extern const char*   Beef_ttf;
    const int            Beef_ttfSize = 45384;

    extern const char*   CommitMono350Regular_otf;
    const int            CommitMono350Regular_otfSize = 265792;

    extern const char*   JetBrainsMonoVariableFont_wght_ttf;
    const int            JetBrainsMonoVariableFont_wght_ttfSize = 189028;

    extern const char*   museoSans_ttf;
    const int            museoSans_ttfSize = 62504;

    extern const char*   museoSansBold_ttf;
    const int            museoSansBold_ttfSize = 63568;

    extern const char*   Nexa_Bold_otf;
    const int            Nexa_Bold_otfSize = 71996;

    extern const char*   Nexa_Regular_otf;
    const int            Nexa_Regular_otfSize = 74320;

    extern const char*   PromptRegular_ttf;
    const int            PromptRegular_ttfSize = 162624;

    extern const char*   RobotoVariableFont_wdthwght_ttf;
    const int            RobotoVariableFont_wdthwght_ttfSize = 487768;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 12;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
