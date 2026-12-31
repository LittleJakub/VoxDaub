#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Visual language: a dark, blocky dashboard. Slate panels on ink, hairline borders, bright
// green for actions, a cool blue for the take on the canvas, and clearly separated brush pigments.
namespace theme
{
    namespace colours
    {
        const juce::Colour voidBg       { 0xff0f151c };
        const juce::Colour panel        { 0xff18222d };
        const juce::Colour panelHi      { 0xff202c3a };
        const juce::Colour border       { 0xff2d3a49 };
        const juce::Colour cadmium      { 0xff3d8bff };   // the take on the canvas (cool blue)
        const juce::Colour cadmiumBright{ 0xff5ea0ff };
        const juce::Colour gold         { 0xff93a1b3 };   // secondary chrome (hairlines, labels)
        const juce::Colour green        { 0xff45c459 };   // action accent
        const juce::Colour rose         { 0xffe8b84a };
        const juce::Colour canvas       { 0xff16202a };   // dark slate canvas well
        const juce::Colour graphite     { 0xff9aa8b8 };   // ink on the canvas
        const juce::Colour text         { 0xfff2f5f8 };
        const juce::Colour textDim      { 0xff8d9bae };
        const juce::Colour record       { 0xffff5252 };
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
    // The VoxDaub mark: a cadmium chip, a white V of voice, and a green daub of paint on its point.
    void drawLogo (juce::Graphics&, juce::Rectangle<float> area);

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
