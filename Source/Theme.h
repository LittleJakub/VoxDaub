#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Visual language: FL Studio's default dark grey with its signature orange for actions,
// a cool blue take on the canvas and clearly separated brush pigments.
namespace theme
{
    namespace colours
    {
        const juce::Colour voidBg       { 0xff1b1b1b };
        const juce::Colour panel        { 0xff252525 };
        const juce::Colour panelHi      { 0xff333333 };
        const juce::Colour border       { 0xff474747 };
        const juce::Colour cadmium      { 0xff3d8bff };   // the take on the canvas (cool blue)
        const juce::Colour cadmiumBright{ 0xff5ea0ff };
        const juce::Colour gold         { 0xffb8b8b8 };   // secondary chrome (hairlines, labels)
        const juce::Colour accent       { 0xffff9d2e };   // FL-style action accent (orange)
        const juce::Colour rose         { 0xffb8b8b8 };
        const juce::Colour canvas       { 0xff191919 };   // dark canvas well
        const juce::Colour graphite     { 0xffb2b2b2 };   // ink on the canvas
        const juce::Colour text         { 0xfff0f0f0 };
        const juce::Colour textDim      { 0xffbcbcbc };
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
        // Crisp three-tick resize grip, green on hover, so the resizable window is discoverable.
        void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;
    };
}
