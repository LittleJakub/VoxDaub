#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Visual language: minimal vector. Ink-black chrome with hairline borders and neutral grey
// instrumentation, a flat paper canvas painted in cadmium, and cadmium as the single accent.
namespace theme
{
    namespace colours
    {
        const juce::Colour voidBg     { 0xff0c0d10 };
        const juce::Colour panel      { 0xff14161a };
        const juce::Colour panelHi    { 0xff1b1e24 };
        const juce::Colour border     { 0xff2a2e36 };
        const juce::Colour cadmium    { 0xffd8451f };
        const juce::Colour cadmiumBright{ 0xffff6a3a };
        const juce::Colour gold       { 0xff7f8794 };   // neutral chrome (HUD lines, labels)
        const juce::Colour rose       { 0xffb9c0cc };
        const juce::Colour canvas     { 0xfff0ece2 };   // flat paper
        const juce::Colour graphite   { 0xff2a2d34 };
        const juce::Colour text       { 0xfff4f4f5 };
        const juce::Colour textDim    { 0xff8c919b };
        const juce::Colour record     { 0xffff3d55 };
    }

    inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

    juce::Font display (float height, bool heavy = true);   // headings, names
    juce::Font body (float height, bool bold = false);
    juce::Font mono (float height, bool bold = false);
    juce::Font caps (float height);                          // tracked small caps-style labels

    // 256 x 256 tileable speckle (light and dark grains) to lay over any flat pigment.
    const juce::Image& grain();
    void fillWithGrain (juce::Graphics&, const juce::Path&, juce::Colour, float grainOpacity = 1.0f);

    // Raw canvas with weave and a few cadmium splashes, rendered once per size.
    juce::Image makeCanvasTexture (int w, int h, int seed);
    // The chassis: ink black with faint pigment haze.
    juce::Image makeVoidTexture (int w, int h);

    // An irregular pigment blob, like a dab of thick paint from a dry brush.
    juce::Path pigmentBlob (juce::Rectangle<float> area, int seed, float roughness = 0.18f);
    void drawGlyph (juce::Graphics&, int effectId, juce::Rectangle<float> area, juce::Colour, float thickness = 1.6f);

    enum class Icon { record, play, stop, clear, minus, plus, fit, undo, redo, help, folder, drag, duplicate, trash, speaker, chevron, close };
    void drawIcon (juce::Graphics&, Icon, juce::Rectangle<float> area, juce::Colour, float thickness = 1.6f);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
        void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                                const juce::String& shortcutKeyText, const juce::Drawable* icon, const juce::Colour* textColour) override;
        juce::Font getPopupMenuFont() override { return body (14.0f); }
        int getPopupMenuBorderSize() override  { return 6; }
    };
}
