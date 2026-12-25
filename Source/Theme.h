#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Visual language: Klein's void (deep ink-blue chassis), raw canvas (the take is painted on it
// in ultramarine pigment), gold leaf for instrumentation, and thin HUD lines for the future.
namespace theme
{
    namespace colours
    {
        const juce::Colour voidBg     { 0xff05060f };
        const juce::Colour panel      { 0xff0b0d1d };
        const juce::Colour panelHi    { 0xff12152b };
        const juce::Colour border     { 0xff1c2142 };
        const juce::Colour ultramarine{ 0xff0b2fa6 };
        const juce::Colour ultraBright{ 0xff2f5bff };
        const juce::Colour gold       { 0xffcfa94e };
        const juce::Colour rose       { 0xffe0457b };
        const juce::Colour canvas     { 0xffece5d3 };
        const juce::Colour graphite   { 0xff272a3a };
        const juce::Colour text       { 0xffe9e7f3 };
        const juce::Colour textDim    { 0xff8a8fb2 };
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

    // Raw canvas with weave and a few ultramarine splashes, rendered once per size.
    juce::Image makeCanvasTexture (int w, int h, int seed);
    // The chassis: void black-blue with faint pigment haze.
    juce::Image makeVoidTexture (int w, int h);

    // An irregular pigment blob, like a dab of IKB with a dry brush.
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
