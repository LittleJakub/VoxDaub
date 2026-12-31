#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "Theme.h"
#include "Canvas.h"

namespace ui
{

// Flat button: icon, optional label, optional accent fill.
class Pill : public juce::Button
{
public:
    Pill (const juce::String& label, theme::Icon icon);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

    juce::String label;
    theme::Icon icon;
    juce::Colour accent = theme::colours::text;
    bool lit = false, blink = false, filled = false;
};

// Small header readout of the current brush; clicking it opens the brush wheel.
class BrushPill : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BrushPill (VoxDaubProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override  { repaint(); }
    void mouseExit (const juce::MouseEvent&) override   { repaint(); }

    std::function<void()> onClick;

private:
    VoxDaubProcessor& vox;
};

// Knob for one stroke parameter (not host-automatable: each stroke owns its values).
class ParamKnob : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ParamKnob (const voxdaub::ParamDef&);
    void setValue (float v, bool notify);
    float getValue() const noexcept { return value; }
    bool isDragging() const noexcept { return dragging; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    juce::Colour colour = theme::colours::cadmiumBright;
    std::function<void (float)> onChange;
    std::function<void()> onGestureStart, onGestureEnd;

private:
    voxdaub::ParamDef def;
    float value = 0.0f, dragStartNorm = 0.0f;
    bool dragging = false;
};

class ParamChoice : public juce::Component
{
public:
    explicit ParamChoice (const voxdaub::ParamDef&);
    void setValue (float v, bool notify);
    float getValue() const noexcept { return value; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    juce::Colour colour = theme::colours::cadmiumBright;
    std::function<void (float)> onChange;
    std::function<void()> onGestureStart;

private:
    juce::Rectangle<float> pillBounds() const;
    voxdaub::ParamDef def;
    float value = 0.0f;
};

// Drag (or click) to export WAVs.
class DragOut : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragOut (const juce::String& label, bool big);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override  { repaint(); }
    void mouseExit (const juce::MouseEvent&) override   { repaint(); }

    std::function<VoxDaubProcessor::ExportResult()> exportFiles;
    std::function<void (const VoxDaubProcessor::ExportResult&, bool dragged)> onExported;
    std::vector<juce::Colour> dots;
    juce::String label;

private:
    bool big, dragStarted = false;
};

// Bottom panel: the selected stroke's own settings, or the brush defaults when nothing is selected.
class Inspector : public juce::Component
{
public:
    explicit Inspector (VoxDaubProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    std::function<void (const juce::String&)> onStatus;
    std::function<void (const VoxDaubProcessor::ExportResult&, bool)> onExported;

private:
    void rebuild();
    void change (int index, float value);
    void showEffectMenu();
    int shownEffect() const;

    VoxDaubProcessor& vox;
    int targetId = -1, targetEffect = -1;
    bool gestureOpen = false;
    std::vector<std::unique_ptr<juce::Component>> controls;
    Pill hearIt { "Hear it", theme::Icon::speaker }, duplicate { "Duplicate", theme::Icon::duplicate }, remove { "Delete", theme::Icon::trash };
    Pill makeDefault { "Make default", theme::Icon::plus }, reset { "Reset", theme::Icon::undo };
    DragOut dragStroke { "Drag stroke", false };
    juce::Rectangle<int> titleArea, knobArea;
};

class TempoBox : public juce::Component
{
public:
    explicit TempoBox (VoxDaubProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    VoxDaubProcessor& vox;
    float dragStartBpm = 120.0f;
};

// First-run walkthrough: dims the UI and spotlights one area per step.
class TourOverlay : public juce::Component
{
public:
    struct Step
    {
        juce::Rectangle<float> spot;
        juce::String title, text;
        bool showWheel = false;
    };

    void start (std::vector<Step>);
    void showStep (int i) { index = juce::jlimit (0, juce::jmax (0, (int) steps.size() - 1), i); repaint(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override  { repaint(); }

    std::function<void()> onFinished;

private:
    juce::Rectangle<float> bubbleBounds() const;
    juce::Rectangle<float> nextBounds() const;
    juce::Rectangle<float> skipBounds() const;
    void finish();

    std::vector<Step> steps;
    int index = 0;
};

//==============================================================================
// The whole interface at its design size; the editor scales it.
class Main : public juce::Component
{
public:
    static constexpr int designW = 1200, designH = 760;

    explicit Main (VoxDaubProcessor&);
    void refresh();
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;

    PaintCanvas& getCanvas() noexcept { return canvas; }
    PieMenu& getPie() noexcept        { return pie; }
    void startTour();
    TourOverlay& getTour() noexcept   { return tour; }
    // Off in the test harness so it doesn't touch the user's settings file.
    static bool& tourAutoStart() { static bool b = true; return b; }
    static juce::PropertiesFile& settings();

private:
    void showStatus (const juce::String&);
    void togglePlay();
    void handleExport (const VoxDaubProcessor::ExportResult&, bool dragged);

    VoxDaubProcessor& vox;
    theme::LookAndFeel lnf;
    juce::Image voidTexture;

    PieMenu pie;
    PaintCanvas canvas { vox, pie };
    BrushPill brush { vox };
    Inspector inspector { vox };
    TempoBox tempo { vox };
    Pill undo { {}, theme::Icon::undo }, redo { {}, theme::Icon::redo }, help { {}, theme::Icon::help };
    Pill capture { "Capture", theme::Icon::record }, play { "Play", theme::Icon::play }, clearAll { "Clear all", theme::Icon::clear };
    Pill zoomOut { {}, theme::Icon::minus }, zoomIn { {}, theme::Icon::plus }, zoomFit { {}, theme::Icon::fit }, folder { {}, theme::Icon::folder };
    DragOut dragStems { "Drag out stems", true };
    std::unique_ptr<ParamKnob> outKnob;
    TourOverlay tour;
    juce::TooltipWindow tooltips { this, 700 };

    juce::String hint, status;
    juce::uint32 statusTime = 0;
    int lastVersion = -1;
};

} // namespace ui

//==============================================================================
class VoxDaubEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoxDaubEditor (VoxDaubProcessor&);
    ~VoxDaubEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    ui::Main& getMain() noexcept { return main; }

private:
    void timerCallback() override;

    VoxDaubProcessor& vox;
    ui::Main main { vox };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxDaubEditor)
};
