/*
  ==============================================================================

    monoButton.h
    Created: 21 Jun 2024 6:16:30pm
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "AssetManager.h"

/* ============================================================================== */
class MonoButton : public juce::Button {
public:
    MonoButton (AssetManager* a) : juce::Button ("MonoButton"), assetManager (a) {
        setClickingTogglesState (true);
        
        stereoText = createTextPath ("stereo");
        monoText = createTextPath ("mono");
    }
    
    ~MonoButton () {}
    
    void resized() override {
        auto bounds = getLocalBounds().toFloat();
        
        // reference size for shadows and strokes
        size = juce::jmin (bounds.getWidth(), bounds.getHeight());
        
        // leave room around the button for its shadow and glow
        body = bounds.reduced (bounds.getWidth() * 0.09f, bounds.getHeight() * 0.09f);
        lip = body.reduced (body.getWidth() * 0.03f, body.getHeight() * 0.03f);
        cap = body.reduced (body.getWidth() * 0.06f, body.getHeight() * 0.06f);
        
        bodyPath.clear();
        bodyPath.addEllipse (body);
        capPath.clear();
        capPath.addEllipse (cap);
        glossPath.clear();
        glossPath.addEllipse (cap.getX() + cap.getWidth() * 0.18f, cap.getY() + cap.getHeight() * 0.04f,
                              cap.getWidth() * 0.64f, cap.getHeight() * 0.44f);
        
        // both words share one scale so the letters match, and stretch with the button
        float scaleX = cap.getWidth() * 0.62f / stereoText.getBounds().getWidth();
        float scaleY = scaleX * cap.getHeight() / cap.getWidth();
        stereoTextFitted = fitText (stereoText, scaleX, scaleY);
        monoTextFitted = fitText (monoText, scaleX, scaleY);
        
        // shadows scale with the button
        stereoShadow.setRadius (size * 0.02f).setOffset (0.f, size * 0.008f);
        stereoInner.setRadius (size * 0.03f).setOffset (0.f, size * 0.012f);
        stereoTextHighlight.setRadius (size * 0.002f).setOffset (0.f, size * 0.004f);
        
        monoShadow.setRadius (size * 0.045f, 0).setOffset (0.f, size * 0.03f, 0);
        monoShadow.setRadius (size * 0.1f, 1);
        monoCapInner.setRadius (size * 0.06f, 0).setOffset (0.f, size * -0.025f, 0);
        monoCapInner.setRadius (size * 0.015f, 1).setOffset (0.f, size * -0.01f, 1);
        monoTextHighlight.setRadius (size * 0.003f).setOffset (0.f, size * 0.005f);
        monoTextInner.setRadius (size * 0.008f).setOffset (0.f, size * 0.005f);
    }
    
    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override {
        if (getToggleState())
            paintMono (g, isOver, isDown);
        else
            paintStereo (g, isOver, isDown);
    }
    
private:
    AssetManager* assetManager;
    
    float size = 0.f;
    juce::Rectangle<float> body, lip, cap;
    juce::Path bodyPath, capPath, glossPath;
    juce::Path stereoText, monoText, stereoTextFitted, monoTextFitted;
    
    /* stereo shadows */
    melatonin::DropShadow stereoShadow { juce::Colours::black.withAlpha (0.18f), 8, { 0, 3 } };
    melatonin::InnerShadow stereoInner { juce::Colours::black.withAlpha (0.1f), 10, { 0, 4 } };
    melatonin::DropShadow stereoTextHighlight { juce::Colours::white.withAlpha (0.6f), 1, { 0, 1 } };
    
    /* mono shadows */
    melatonin::DropShadow monoShadow { { juce::Colours::black.withAlpha (0.5f), 14, { 0, 10 } },
                                       { juce::Colour (0xffff2a10).withAlpha (0.65f), 30, { 0, 0 } } };
    melatonin::InnerShadow monoCapInner { { juce::Colours::black.withAlpha (0.55f), 20, { 0, -8 } },
                                          { juce::Colour (0xffffb38a).withAlpha (0.9f), 4, { 0, -2 } } };
    melatonin::DropShadow monoTextHighlight { juce::Colour (0xffff9a7a).withAlpha (0.6f), 1, { 0, 2 } };
    melatonin::InnerShadow monoTextInner { juce::Colours::black.withAlpha (0.8f), 3, { 0, 2 } };
    
    void paintStereo (juce::Graphics& g, bool isOver, bool isDown) {
        stereoShadow.render (g, bodyPath);
        
        // flat grey disc
        auto fill = juce::Colour (0xffcfcfcf);
        if (isOver) fill = fill.brighter (0.06f);
        if (isDown) fill = fill.darker (0.06f);
        g.setColour (fill);
        g.fillPath (bodyPath);
        stereoInner.render (g, bodyPath);
        
        g.setColour (juce::Colour (0xffa3a3a3));
        g.strokePath (bodyPath, juce::PathStrokeType (size * 0.005f));
        
        // flat grey text, faintly pressed in
        stereoTextHighlight.render (g, stereoTextFitted);
        g.setColour (juce::Colour (0xff9b9b9b));
        g.fillPath (stereoTextFitted);
    }
    
    void paintMono (juce::Graphics& g, bool isOver, bool isDown) {
        // shadow plus a red glow around the whole button
        monoShadow.render (g, bodyPath);
        
        // chrome bezel
        juce::ColourGradient bezel (juce::Colour (0xffffffff), 0.f, body.getY(),
                                    juce::Colour (0xff5a5a5a), 0.f, body.getBottom(), false);
        bezel.addColour (0.5, juce::Colour (0xffc4c4c4));
        g.setGradientFill (bezel);
        g.fillPath (bodyPath);
        g.setColour (juce::Colour (0xff111111));
        g.strokePath (bodyPath, juce::PathStrokeType (size * 0.006f));
        
        // inner lip of the bezel, lit the opposite way so the cap looks seated
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3e3e3e), 0.f, lip.getY(),
                                                 juce::Colour (0xffeeeeee), 0.f, lip.getBottom(), false));
        g.fillEllipse (lip);
        
        // dark gap where the cap sits in the bezel
        g.setColour (juce::Colour (0xff1a0202));
        g.fillEllipse (cap.expanded (size * 0.008f));
        
        // candy red cap lit from above, gradient stretched to the cap's shape
        float cx = cap.getCentreX(), cy = cap.getCentreY();
        juce::ColourGradient capFill (juce::Colour (0xffff7b55), cx, cy - cap.getWidth() * 0.2f,
                                      juce::Colour (0xff7a0802), cx, cy + cap.getWidth() * 0.55f, true);
        capFill.addColour (0.35, juce::Colour (0xfff22a10));
        capFill.addColour (0.75, juce::Colour (0xffc01404));
        juce::FillType capFillType (capFill);
        capFillType.transform = juce::AffineTransform::scale (1.f, cap.getHeight() / cap.getWidth(), cx, cy);
        g.setFillType (capFillType);
        g.fillPath (capPath);
        monoCapInner.render (g, capPath);
        
        // light passing through the bottom of the candy
        float glowY = cap.getBottom() - cap.getHeight() * 0.2f;
        juce::ColourGradient caustic (juce::Colour (0xffff9a50).withAlpha (0.5f), cx, glowY,
                                      juce::Colour (0xffff9a50).withAlpha (0.f), cx + cap.getWidth() * 0.36f, glowY, true);
        juce::FillType causticFillType (caustic);
        causticFillType.transform = juce::AffineTransform::scale (1.f, cap.getHeight() / cap.getWidth() * 0.5f, cx, glowY);
        g.setFillType (causticFillType);
        g.fillPath (capPath);
        
        if (isOver) {
            g.setColour (juce::Colours::white.withAlpha (0.07f));
            g.fillPath (capPath);
        }
        if (isDown) {
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            g.fillPath (capPath);
        }
        
        // text engraved into the cap
        monoTextHighlight.render (g, monoTextFitted);
        g.setColour (juce::Colour (0xff4a0502));
        g.fillPath (monoTextFitted);
        monoTextInner.render (g, monoTextFitted);
        
        // gloss
        auto glossBounds = glossPath.getBounds();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (isDown ? 0.5f : 0.75f), 0.f, glossBounds.getY(),
                                                 juce::Colours::white.withAlpha (0.f), 0.f, glossBounds.getBottom(), false));
        g.fillPath (glossPath);
    }
    
    juce::Path createTextPath (const juce::String& text) {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (juce::FontOptions (assetManager->getBoldTypeface()).withHeight (100.f), text, 0.f, 0.f);
        juce::Path path;
        glyphs.createPath (path);
        return path;
    }
    
    juce::Path fitText (const juce::Path& text, float scaleX, float scaleY) {
        auto fitted = text;
        fitted.applyTransform (juce::AffineTransform::scale (scaleX, scaleY));
        auto b = fitted.getBounds();
        fitted.applyTransform (juce::AffineTransform::translation (cap.getCentreX() - b.getCentreX(), cap.getCentreY() - b.getCentreY()));
        return fitted;
    }
    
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
