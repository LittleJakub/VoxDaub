#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "PluginProcessor.h"
#include "Theme.h"

namespace ui
{

// Radial brush picker. Opens on right-click (click a slice) or on a long press
// (keep holding, slide onto a slice, release).
class PieMenu : public juce::Component, private juce::Timer
{
public:
    PieMenu();

    std::function<void (int effect, int targetRegion)> onPick;

    void open (juce::Point<float> centre, int targetRegion, int currentEffect, bool holdMode);
    void close();
    bool isOpen() const noexcept        { return opened; }
    bool isHolding() const noexcept     { return holding; }
    void hoverAt (juce::Point<float> pos);
    void releaseAt (juce::Point<float> pos);

    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override    { return opened; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr float outerRadius = 146.0f, innerRadius = 60.0f;

private:
    void timerCallback() override;
    int sliceAt (juce::Point<float> pos) const;
    void pick (int slice);

    juce::Point<float> centre;
    int target = 0, current = 0, hover = -1;
    bool opened = false, holding = false;
    float progress = 0.0f;
    juce::uint32 openedAt = 0;
};

//==============================================================================
// The painting surface: overview strip, bar ruler and the take on raw canvas.
class PaintCanvas : public juce::Component, private juce::Timer
{
public:
    PaintCanvas (VoxDaubProcessor&, PieMenu&);

    std::function<void (const juce::String&)> onHint;
    std::function<void()> onPlayToggle;

    void refresh();                     // called by the editor when the processor changed
    void zoomBy (double factor);
    void fitAll();
    int getCursorSample() const noexcept { return cursorSample; }
    void burst (int regionId);          // paint splash on a freshly made stroke

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scale) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    enum class Area { none, overview, ruler, paint };
    enum class Kind { none, body, left, right, close };
    enum class Drag { none, pendingPaint, painting, pendingBody, moving, resizeLeft, resizeRight, overview, ruler, pie };

    struct Hit { Kind kind = Kind::none; int id = 0; };

    struct Particle
    {
        juce::Point<float> pos, vel;
        float life, size;
        juce::Colour colour;
    };

    struct GhostPeaks
    {
        juce::uint64 hash = 0;
        std::vector<float> peak;
    };

    void timerCallback() override;
    Area areaAt (juce::Point<float>) const;
    Hit hitAt (juce::Point<float>) const;
    double sampleToX (double s) const;
    double xToSample (float x) const;
    juce::Range<double> fullExtent() const;
    void clampView();
    void zoomAround (double factor, double anchorSample);
    void updatePeaks();
    void columnEnvelope (int x, float& peak, float& rms) const;
    float ghostAt (const voxdaub::Region&, const voxdaub::Render&, double s0, double s1);
    juce::Path envelopePath (const std::vector<float>& v, float midY, float halfH) const;
    juce::Rectangle<float> chipBounds (const voxdaub::Region&) const;
    juce::Rectangle<float> closeBounds (const voxdaub::Region&) const;
    void spawn (juce::Point<float> at, juce::Colour, int count, float speed);

    void paintOverview (juce::Graphics&);
    void paintRuler (juce::Graphics&);
    void paintGrid (juce::Graphics&);
    void paintEmpty (juce::Graphics&);
    void paintRegion (juce::Graphics&, const voxdaub::Region&, const juce::Path& voice, const juce::Path& ribbons, bool selected, bool hovered);

    VoxDaubProcessor& vox;
    PieMenu& pie;

    juce::Rectangle<int> overviewArea, rulerArea, paintArea;
    juce::Image canvasTexture;

    double viewStart = 0.0, viewLen = 44100.0 * 8.0;
    int cursorSample = 0;

    static constexpr int bucket = 256;
    std::vector<float> peakBuckets, rmsBuckets;
    int peaksBuilt = 0;
    float maxPeak = 1.0e-3f;
    std::map<int, GhostPeaks> ghosts;

    Drag drag = Drag::none;
    Hit downHit, hover;
    juce::Point<float> downPos;
    juce::uint32 downTime = 0;
    bool mouseIsDown = false, moved = false, editBegun = false;
    double anchorSample = 0.0;
    voxdaub::Region dragOrigin;
    int paintingId = 0;
    double overviewGrab = 0.0;

    std::vector<Particle> particles;
    int lastLength = -1, lastCaptureState = 0, lastTake = -1;
    juce::Random rng;
};

} // namespace ui
