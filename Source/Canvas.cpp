#include "Canvas.h"

namespace ui
{

using namespace theme;

namespace
{
    constexpr float chipH = 18.0f, chipRow = 26.0f, handleZone = 6.0f;

    juce::Colour inkOn (juce::Colour fill)
    {
        return fill.getPerceivedBrightness() > 0.62f ? colours::voidBg : colours::text;
    }

    float easeOut (float t) { t = juce::jlimit (0.0f, 1.0f, t); return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }
}

//==============================================================================
PieMenu::PieMenu()
{
    setWantsKeyboardFocus (true);
    setAlwaysOnTop (true);
}

void PieMenu::open (juce::Point<float> c, int targetRegion, int currentEffect, bool holdMode)
{
    const float m = outerRadius + 14.0f;
    centre = { juce::jlimit (m, juce::jmax (m, (float) getWidth() - m), c.x),
               juce::jlimit (m, juce::jmax (m, (float) getHeight() - m), c.y) };
    target = targetRegion;
    current = currentEffect;
    holding = holdMode;
    hover = -1;
    progress = 0.0f;
    opened = true;
    openedAt = juce::Time::getMillisecondCounter();
    toFront (false);
    startTimerHz (60);
    repaint();
}

void PieMenu::close()
{
    opened = false;
    holding = false;
    stopTimer();
    repaint();
}

int PieMenu::sliceAt (juce::Point<float> pos) const
{
    const auto d = pos - centre;
    const float r = d.getDistanceFromOrigin();
    if (r < innerRadius * 0.85f || r > outerRadius + 40.0f)
        return -1;

    const int n = voxdaub::numEffects;
    const float w = juce::MathConstants<float>::twoPi / (float) n;
    float a = std::atan2 (d.x, -d.y);
    if (a < 0.0f)
        a += juce::MathConstants<float>::twoPi;
    return ((int) std::floor ((a + w * 0.5f) / w)) % n;
}

void PieMenu::hoverAt (juce::Point<float> pos)
{
    const int s = sliceAt (pos);
    if (s != hover)
    {
        hover = s;
        repaint();
    }
}

void PieMenu::releaseAt (juce::Point<float> pos)
{
    const int s = sliceAt (pos);
    if (s >= 0)
        pick (s);
    else
        holding = false; // stays open: click a slice, or anywhere else to dismiss
}

void PieMenu::pick (int slice)
{
    const int t = target;
    close();
    if (onPick != nullptr)
        onPick (slice, t);
}

void PieMenu::mouseMove (const juce::MouseEvent& e)  { hoverAt (e.position); }
void PieMenu::mouseDrag (const juce::MouseEvent& e)  { hoverAt (e.position); }

void PieMenu::mouseUp (const juce::MouseEvent& e)
{
    if (juce::Time::getMillisecondCounter() - openedAt < 180)
        return;
    const int s = sliceAt (e.position);
    if (s >= 0) pick (s);
    else        close();
}

bool PieMenu::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }
    return false;
}

void PieMenu::timerCallback()
{
    progress = juce::jmin (1.0f, progress + 1.0f / 8.0f);
    repaint();
    if (progress >= 1.0f)
        stopTimer();
}

void PieMenu::paint (juce::Graphics& g)
{
    if (! opened)
        return;

    const float p = easeOut (progress);
    {
        juce::ColourGradient dim (juce::Colours::black.withAlpha (0.25f * p), centre.x, centre.y,
                                  juce::Colours::black.withAlpha (0.55f * p), centre.x + (float) getWidth() * 0.6f, centre.y, true);
        g.setGradientFill (dim);
        g.fillAll();
    }

    g.addTransform (juce::AffineTransform::scale (0.84f + 0.16f * p, 0.84f + 0.16f * p, centre.x, centre.y));
    g.setOpacity (p);

    const int n = voxdaub::numEffects;
    const float w = juce::MathConstants<float>::twoPi / (float) n, gap = 0.018f;
    const float rMid = (innerRadius + outerRadius) * 0.5f + 4.0f;

    // HUD ring with ticks.
    g.setColour (colours::gold.withAlpha (0.45f));
    g.drawEllipse (juce::Rectangle<float> (outerRadius * 2.0f + 24.0f, outerRadius * 2.0f + 24.0f).withCentre (centre), 0.8f);
    for (int i = 0; i < n * 6; ++i)
    {
        const float a = (float) i * w / 6.0f;
        const float r0 = outerRadius + (i % 6 == 0 ? 6.0f : 10.0f), r1 = outerRadius + 12.0f;
        const juce::Point<float> dir (std::sin (a), -std::cos (a));
        g.drawLine ({ centre + dir * r0, centre + dir * r1 }, i % 6 == 0 ? 1.2f : 0.6f);
    }

    for (int i = 0; i < n; ++i)
    {
        const auto& def = voxdaub::effect (i);
        const float mid = (float) i * w;
        const juce::Point<float> dir (std::sin (mid), -std::cos (mid));
        const bool hot = i == hover;
        const auto offset = dir * (hot ? 8.0f : 0.0f);

        juce::Path seg;
        seg.addPieSegment (juce::Rectangle<float> (outerRadius * 2.0f, outerRadius * 2.0f).withCentre (centre + offset),
                           mid - w * 0.5f + gap, mid + w * 0.5f - gap, innerRadius / outerRadius);

        fillWithGrain (g, seg, def.colour.withAlpha (hot ? 1.0f : 0.80f), 1.2f);
        g.setColour (hot ? colours::canvas : colours::voidBg.withAlpha (0.6f));
        g.strokePath (seg, juce::PathStrokeType (hot ? 1.6f : 1.0f));

        if (i == current)
        {
            juce::Path mark;
            mark.addCentredArc (centre.x + offset.x, centre.y + offset.y, outerRadius - 5.0f, outerRadius - 5.0f, 0.0f,
                                mid - w * 0.3f, mid + w * 0.3f, true);
            g.setColour (inkOn (def.colour).withAlpha (0.8f));
            g.strokePath (mark, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const auto at = centre + offset + dir * rMid;
        const auto ink = inkOn (def.colour);
        drawGlyph (g, i, juce::Rectangle<float> (22.0f, 18.0f).withCentre (at.translated (0.0f, -9.0f)), ink, 1.7f);
        g.setColour (ink);
        g.setFont (caps (10.0f));
        g.drawText (juce::String (def.name).toUpperCase(), juce::Rectangle<float> (84.0f, 14.0f).withCentre (at.translated (0.0f, 12.0f)),
                    juce::Justification::centred);
    }

    // Centre: the void, with the hovered brush named.
    const auto core = juce::Rectangle<float> ((innerRadius - 5.0f) * 2.0f, (innerRadius - 5.0f) * 2.0f).withCentre (centre);
    g.setColour (colours::voidBg);
    g.fillEllipse (core);
    g.setColour (colours::gold.withAlpha (0.7f));
    g.drawEllipse (core, 1.0f);

    const auto& shown = voxdaub::effect (hover >= 0 ? hover : current);
    auto text = core.reduced (10.0f, core.getHeight() * 0.2f);
    g.setColour (hover >= 0 ? shown.colour.brighter (0.25f) : colours::textDim);
    g.setFont (display (15.0f));
    g.drawText (hover >= 0 ? juce::String (shown.name).toUpperCase() : juce::String ("BRUSH"),
                text.removeFromTop (text.getHeight() * 0.45f), juce::Justification::centredBottom);
    text.removeFromTop (3.0f);
    g.setColour (colours::textDim);
    g.setFont (body (9.5f));
    g.drawFittedText (hover >= 0 ? juce::String (shown.tagline) : (target != 0 ? juce::String ("recolour stroke") : juce::String ("pick a pigment")),
                      text.toNearestInt(), juce::Justification::centredTop, 2, 1.0f);
}

//==============================================================================
PaintCanvas::PaintCanvas (VoxDaubProcessor& p, PieMenu& m) : vox (p), pie (m)
{
    setWantsKeyboardFocus (true);
    viewLen = vox.getSampleRate() * 8.0;
    startTimerHz (60);
}

void PaintCanvas::resized()
{
    auto b = getLocalBounds();
    overviewArea = b.removeFromTop (16);
    b.removeFromTop (6);
    rulerArea = b.removeFromTop (22);
    paintArea = b;
    canvasTexture = makeCanvasTexture (paintArea.getWidth(), paintArea.getHeight(), 1958);
}

//==============================================================================
double PaintCanvas::sampleToX (double s) const
{
    return paintArea.getX() + (s - viewStart) / viewLen * paintArea.getWidth();
}

double PaintCanvas::xToSample (float x) const
{
    return viewStart + ((double) x - paintArea.getX()) / juce::jmax (1, paintArea.getWidth()) * viewLen;
}

juce::Range<double> PaintCanvas::fullExtent() const
{
    const int len = vox.getCaptureLength();
    if (len <= 0)
        return { 0.0, vox.getSampleRate() * 8.0 };

    double a = 0.0, b = len;
    for (const auto& r : vox.getRegions())
        if (const auto* render = vox.getRender (r.id))
        {
            a = juce::jmin (a, (double) render->startIn (r));
            b = juce::jmax (b, (double) render->endIn (r));
        }
    return { a, b };
}

void PaintCanvas::clampView()
{
    const auto ext = fullExtent();
    viewLen = juce::jlimit (400.0, juce::jmax (800.0, ext.getLength() * 1.5), viewLen);
    viewStart = juce::jlimit (ext.getStart() - viewLen * 0.25, juce::jmax (ext.getStart(), ext.getEnd() - viewLen * 0.75), viewStart);
}

void PaintCanvas::zoomAround (double factor, double anchor)
{
    const double rel = (anchor - viewStart) / viewLen;
    viewLen /= factor;
    clampView();
    viewStart = anchor - rel * viewLen;
    clampView();
    repaint();
}

void PaintCanvas::zoomBy (double factor)
{
    zoomAround (factor, viewStart + viewLen * 0.5);
}

void PaintCanvas::fitAll()
{
    const auto ext = fullExtent();
    const double pad = ext.getLength() * 0.03;
    viewStart = ext.getStart() - pad;
    viewLen = ext.getLength() + pad * 2.0;
    clampView();
    repaint();
}

//==============================================================================
void PaintCanvas::updatePeaks()
{
    const int len = vox.getCaptureLength();
    const auto& buf = vox.getCaptureBuffer();
    if (buf.getNumSamples() == 0)
        return;

    if (len < peaksBuilt)
    {
        peakBuckets.clear();
        rmsBuckets.clear();
        peaksBuilt = 0;
        maxPeak = 1.0e-3f;
    }

    const int nb = (len + bucket - 1) / bucket;
    peakBuckets.resize ((size_t) nb, 0.0f);
    rmsBuckets.resize ((size_t) nb, 0.0f);

    for (int b = peaksBuilt / bucket; b < nb; ++b)
    {
        const int s0 = b * bucket, s1 = juce::jmin (len, s0 + bucket);
        float pk = 0.0f, acc = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto* d = buf.getReadPointer (ch);
            for (int i = s0; i < s1; ++i)
            {
                pk = juce::jmax (pk, std::abs (d[i]));
                acc += d[i] * d[i];
            }
        }
        peakBuckets[(size_t) b] = pk;
        rmsBuckets[(size_t) b] = std::sqrt (acc / (float) juce::jmax (1, 2 * (s1 - s0)));
        maxPeak = juce::jmax (maxPeak, pk);
    }
    peaksBuilt = len;
}

void PaintCanvas::columnEnvelope (int x, float& peak, float& rms) const
{
    peak = rms = 0.0f;
    const int len = peaksBuilt;
    double s0 = xToSample ((float) x), s1 = xToSample ((float) x + 1.0f);
    if (s1 <= 0.0 || s0 >= len)
        return;
    s0 = juce::jmax (0.0, s0);
    s1 = juce::jmin ((double) len, s1);

    if (s1 - s0 >= bucket)
    {
        const int b0 = (int) (s0 / bucket), b1 = juce::jmin ((int) peakBuckets.size(), (int) std::ceil (s1 / bucket));
        for (int b = b0; b < b1; ++b)
        {
            peak = juce::jmax (peak, peakBuckets[(size_t) b]);
            rms = juce::jmax (rms, rmsBuckets[(size_t) b]);
        }
        return;
    }

    const auto& buf = vox.getCaptureBuffer();
    const int i0 = (int) s0, i1 = juce::jmax (i0 + 1, (int) std::ceil (s1));
    float acc = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = i0; i < juce::jmin (i1, len); ++i)
        {
            const float v = buf.getSample (ch, i);
            peak = juce::jmax (peak, std::abs (v));
            acc += v * v;
        }
    rms = juce::jmin (peak, std::sqrt (acc / (float) juce::jmax (1, 2 * (i1 - i0))) * 1.2f);
}

float PaintCanvas::ghostAt (const voxdaub::Region& r, const voxdaub::Render& render, double s0, double s1)
{
    auto& gp = ghosts[r.id];
    const auto h = vox.getRenderHash (r.id);
    if (gp.hash != h)
    {
        gp.hash = h;
        const int n = render.audio.getNumSamples();
        gp.peak.assign ((size_t) ((n + bucket - 1) / bucket), 0.0f);
        for (int ch = 0; ch < render.audio.getNumChannels(); ++ch)
        {
            const auto* d = render.audio.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
                gp.peak[(size_t) (i / bucket)] = juce::jmax (gp.peak[(size_t) (i / bucket)], std::abs (d[i]));
        }
    }

    const double origin = render.startIn (r);
    const int b0 = juce::jmax (0, (int) ((s0 - origin) / bucket));
    const int b1 = juce::jmin ((int) gp.peak.size(), (int) std::ceil ((s1 - origin) / bucket) + 1);
    float pk = 0.0f;
    for (int b = b0; b < b1; ++b)
        pk = juce::jmax (pk, gp.peak[(size_t) b]);
    return pk;
}

juce::Path PaintCanvas::envelopePath (const std::vector<float>& v, float midY, float halfH) const
{
    juce::Path p;
    const int n = (int) v.size();
    if (n == 0)
        return p;

    auto smooth = [&] (int i)
    {
        const float a = v[(size_t) juce::jmax (0, i - 1)], b = v[(size_t) i], c = v[(size_t) juce::jmin (n - 1, i + 1)];
        return juce::jmax (0.004f, (a + 2.0f * b + c) * 0.25f);
    };

    const float x0 = (float) paintArea.getX();
    p.startNewSubPath (x0, midY - smooth (0) * halfH);
    for (int i = 2; i < n; i += 2)
        p.lineTo (x0 + (float) i, midY - smooth (i) * halfH);
    p.lineTo (x0 + (float) (n - 1), midY - smooth (n - 1) * halfH);
    for (int i = n - 1; i >= 0; i -= 2)
        p.lineTo (x0 + (float) i, midY + smooth (i) * halfH);
    p.lineTo (x0, midY + smooth (0) * halfH);
    p.closeSubPath();
    return p;
}

//==============================================================================
void PaintCanvas::refresh()
{
    if (vox.getTakeId() != lastTake)
    {
        lastTake = vox.getTakeId();
        peakBuckets.clear();
        rmsBuckets.clear();
        peaksBuilt = 0;
        maxPeak = 1.0e-3f;
        ghosts.clear();
        cursorSample = 0;
    }

    updatePeaks();

    const int state = (int) vox.getCaptureState();
    const int len = vox.getCaptureLength();
    if (state == (int) VoxDaubProcessor::CaptureState::recording)
    {
        viewStart = 0.0;
        viewLen = juce::jmax ((double) len, vox.getSampleRate() * 8.0) * 1.04;
    }
    else if (lastCaptureState == (int) VoxDaubProcessor::CaptureState::recording || (lastLength <= 0 && len > 0))
    {
        fitAll();
    }

    lastCaptureState = state;
    lastLength = len;
    repaint();
}

void PaintCanvas::spawn (juce::Point<float> at, juce::Colour c, int count, float speed)
{
    for (int i = 0; i < count; ++i)
    {
        const float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        const float v = speed * (0.25f + rng.nextFloat() * 0.75f);
        particles.push_back ({ at, { std::cos (a) * v, std::sin (a) * v - speed * 0.3f }, 1.0f,
                               1.2f + std::pow (rng.nextFloat(), 2.0f) * 3.5f, c });
    }
    if (particles.size() > 600)
        particles.erase (particles.begin(), particles.begin() + (long) (particles.size() - 600));
}

void PaintCanvas::burst (int regionId)
{
    if (const auto* r = vox.findRegion (regionId))
    {
        const float x0 = (float) sampleToX (r->start), x1 = (float) sampleToX (r->end);
        const auto c = voxdaub::effect (r->effect).colour;
        for (int i = 0; i < 6; ++i)
            spawn ({ x0 + (x1 - x0) * rng.nextFloat(), (float) paintArea.getCentreY() + (rng.nextFloat() - 0.5f) * 60.0f }, c, 8, 4.0f);
    }
}

void PaintCanvas::timerCallback()
{
    // Long press opens the brush wheel.
    if (mouseIsDown && ! moved && ! pie.isOpen() && juce::Time::getMillisecondCounter() - downTime > 420
        && (drag == Drag::pendingPaint || drag == Drag::pendingBody))
    {
        drag = Drag::pie;
        pie.open (pie.getLocalPoint (this, downPos), downHit.id, downHit.id != 0 ? vox.findRegion (downHit.id)->effect : vox.getActiveEffect(), true);
    }

    bool dirty = vox.isPlaying();

    for (auto& p : particles)
    {
        p.pos += p.vel;
        p.vel *= 0.9f;
        p.vel.y += 0.12f;
        p.life -= 0.03f;
    }
    if (! particles.empty())
    {
        particles.erase (std::remove_if (particles.begin(), particles.end(), [] (const auto& p) { return p.life <= 0.0f; }), particles.end());
        dirty = true;
    }

    if (dirty)
        repaint();
}

//==============================================================================
PaintCanvas::Area PaintCanvas::areaAt (juce::Point<float> p) const
{
    if (overviewArea.toFloat().expanded (0.0f, 3.0f).contains (p)) return Area::overview;
    if (rulerArea.toFloat().contains (p))                         return Area::ruler;
    if (paintArea.toFloat().contains (p))                         return Area::paint;
    return Area::none;
}

juce::Rectangle<float> PaintCanvas::chipBounds (const voxdaub::Region& r) const
{
    const float x0 = (float) sampleToX (r.start), x1 = (float) sampleToX (r.end);
    const float minW = r.id == vox.getSelectedId() ? 46.0f : 30.0f;
    return { x0, (float) paintArea.getBottom() - chipRow + (chipRow - chipH) * 0.5f, juce::jmax (x1 - x0, minW), chipH };
}

juce::Rectangle<float> PaintCanvas::closeBounds (const voxdaub::Region& r) const
{
    return chipBounds (r).removeFromRight (chipH).reduced (2.0f);
}

PaintCanvas::Hit PaintCanvas::hitAt (juce::Point<float> p) const
{
    if (areaAt (p) != Area::paint)
        return {};

    // Selected stroke wins, then the most recent one on top.
    std::vector<const voxdaub::Region*> order;
    for (auto it = vox.getRegions().rbegin(); it != vox.getRegions().rend(); ++it)
        order.push_back (&*it);
    std::stable_partition (order.begin(), order.end(), [this] (const auto* r) { return r->id == vox.getSelectedId(); });

    for (const auto* r : order)
    {
        const float x0 = (float) sampleToX (r->start), x1 = (float) sampleToX (r->end);
        if (r->id == vox.getSelectedId() && closeBounds (*r).expanded (2.0f).contains (p))
            return { Kind::close, r->id };
        if (std::abs (p.x - x0) <= handleZone) return { Kind::left, r->id };
        if (std::abs (p.x - x1) <= handleZone) return { Kind::right, r->id };
        if ((p.x >= x0 && p.x <= x1) || chipBounds (*r).contains (p)) return { Kind::body, r->id };
    }
    return {};
}

//==============================================================================
void PaintCanvas::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    mouseIsDown = true;
    moved = false;
    editBegun = false;
    paintingId = 0;
    downPos = e.position;
    downTime = juce::Time::getMillisecondCounter();
    drag = Drag::none;

    const auto area = areaAt (e.position);

    if (area == Area::overview)
    {
        const auto ext = fullExtent();
        const double s = ext.getStart() + (e.position.x - overviewArea.getX()) / juce::jmax (1, overviewArea.getWidth()) * ext.getLength();
        if (s >= viewStart && s <= viewStart + viewLen)
            overviewGrab = s - viewStart;
        else
        {
            overviewGrab = viewLen * 0.5;
            viewStart = s - overviewGrab;
            clampView();
        }
        drag = Drag::overview;
        repaint();
        return;
    }

    if (area == Area::ruler)
    {
        cursorSample = (int) std::round (xToSample (e.position.x));
        drag = Drag::ruler;
        if (vox.isPlaying() && ! vox.isPlayingRegion())
            vox.playAll (cursorSample);
        repaint();
        return;
    }

    if (area != Area::paint || vox.getCaptureLength() <= 0 || vox.getCaptureState() != VoxDaubProcessor::CaptureState::idle)
        return;

    downHit = hitAt (e.position);

    if (e.mods.isPopupMenu())
    {
        drag = Drag::pie;
        if (downHit.id != 0)
            vox.setSelectedId (downHit.id);
        const auto* r = vox.findRegion (downHit.id);
        pie.open (pie.getLocalPoint (this, e.position), downHit.id, r != nullptr ? r->effect : vox.getActiveEffect(), false);
        mouseIsDown = false;
        return;
    }

    anchorSample = xToSample (e.position.x);
    if (const auto* r = vox.findRegion (downHit.id))
        dragOrigin = *r;

    switch (downHit.kind)
    {
        case Kind::close:
            vox.beginEdit();
            vox.removeRegion (downHit.id);
            drag = Drag::none;
            mouseIsDown = false;
            break;
        case Kind::left:  drag = Drag::resizeLeft;  vox.setSelectedId (downHit.id); break;
        case Kind::right: drag = Drag::resizeRight; vox.setSelectedId (downHit.id); break;
        case Kind::body:  drag = Drag::pendingBody; break;
        case Kind::none:  drag = Drag::pendingPaint; break;
    }
    repaint();
}

void PaintCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (! moved && e.position.getDistanceFrom (downPos) > 3.0f)
        moved = true;

    if (drag == Drag::pie)
    {
        if (pie.isHolding())
            pie.hoverAt (pie.getLocalPoint (this, e.position));
        return;
    }

    if (drag == Drag::overview)
    {
        const auto ext = fullExtent();
        const double s = ext.getStart() + (e.position.x - overviewArea.getX()) / juce::jmax (1, overviewArea.getWidth()) * ext.getLength();
        viewStart = s - overviewGrab;
        clampView();
        repaint();
        return;
    }

    if (drag == Drag::ruler)
    {
        cursorSample = (int) std::round (xToSample (e.position.x));
        repaint();
        return;
    }

    if (! moved)
        return;

    const int len = vox.getCaptureLength();
    const int minLen = (int) (0.02 * vox.getSampleRate());
    const double s = juce::jlimit (0.0, (double) len, xToSample (e.position.x));

    auto beginOnce = [this] { if (! editBegun) { vox.beginEdit(); editBegun = true; } };

    switch (drag)
    {
        case Drag::pendingPaint:
            drag = Drag::painting;
            [[fallthrough]];
        case Drag::painting:
        {
            const int a = (int) juce::jmin (anchorSample, s), b = (int) juce::jmax (anchorSample, s);
            if (paintingId == 0 && b - a >= minLen)
            {
                beginOnce();
                paintingId = vox.addRegion (vox.getActiveEffect(), { a, b });
            }
            else if (const auto* r = vox.findRegion (paintingId))
            {
                auto updated = *r;
                updated.start = a;
                updated.end = juce::jmax (a + minLen, b);
                vox.updateRegion (updated);
            }
            spawn (e.position, voxdaub::effect (vox.getActiveEffect()).colour, 3, 2.6f);
            break;
        }

        case Drag::pendingBody:
            drag = Drag::moving;
            vox.setSelectedId (downHit.id);
            [[fallthrough]];
        case Drag::moving:
        {
            beginOnce();
            auto r = dragOrigin;
            const int delta = (int) std::round (s - anchorSample);
            r.start = juce::jlimit (0, len - dragOrigin.length(), dragOrigin.start + delta);
            r.end = r.start + dragOrigin.length();
            vox.updateRegion (r);
            break;
        }

        case Drag::resizeLeft:
        case Drag::resizeRight:
        {
            beginOnce();
            auto r = dragOrigin;
            if (drag == Drag::resizeLeft) r.start = juce::jmin ((int) s, r.end - minLen);
            else                          r.end = juce::jmax ((int) s, r.start + minLen);
            vox.updateRegion (r);
            spawn (e.position, voxdaub::effect (r.effect).colour, 1, 1.5f);
            break;
        }

        default:
            break;
    }
    repaint();
}

void PaintCanvas::mouseUp (const juce::MouseEvent& e)
{
    const bool wasDown = mouseIsDown;
    mouseIsDown = false;

    if (drag == Drag::pie)
    {
        if (pie.isOpen() && pie.isHolding())
            pie.releaseAt (pie.getLocalPoint (this, e.position));
        drag = Drag::none;
        return;
    }

    if (wasDown && ! moved)
    {
        if (drag == Drag::pendingPaint)
        {
            // A click on the take paints the word under the cursor.
            const auto word = vox.detectWordAt ((int) anchorSample);
            if (word.getLength() > 0)
            {
                vox.beginEdit();
                if (const int id = vox.addRegion (vox.getActiveEffect(), word))
                    burst (id);
            }
            else
            {
                vox.setSelectedId (0);
            }
        }
        else if (drag == Drag::pendingBody)
        {
            vox.setSelectedId (downHit.id);
        }
    }
    else if (drag == Drag::painting && paintingId != 0)
    {
        burst (paintingId);
    }

    drag = Drag::none;
    repaint();
}

void PaintCanvas::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hitAt (e.position);
    const auto area = areaAt (e.position);
    if (h.kind != hover.kind || h.id != hover.id)
    {
        hover = h;
        repaint();
    }

    setMouseCursor (h.kind == Kind::left || h.kind == Kind::right ? juce::MouseCursor::LeftRightResizeCursor
                  : h.kind == Kind::body ? juce::MouseCursor::DraggingHandCursor
                  : h.kind == Kind::close || area == Area::overview || area == Area::ruler ? juce::MouseCursor::PointingHandCursor
                  : area == Area::paint && vox.getCaptureLength() > 0 ? juce::MouseCursor::CrosshairCursor
                  : juce::MouseCursor::NormalCursor);

    if (onHint == nullptr)
        return;

    if (h.kind == Kind::left || h.kind == Kind::right) onHint ("Drag its ends to change the length");
    else if (h.kind == Kind::close)                    onHint ("Remove this stroke");
    else if (h.kind == Kind::body)                     onHint (theme::u8 ("Drag to move  \xc2\xb7  double-click to hear it  \xc2\xb7  right-click to recolour"));
    else if (area == Area::paint)                      onHint (theme::u8 ("Drag to paint  \xc2\xb7  click a word  \xc2\xb7  right-click or hold for brushes"));
    else if (area == Area::overview)                   onHint ("Drag to scroll");
    else if (area == Area::ruler)                      onHint ("Click to place the play cursor");
}

void PaintCanvas::mouseExit (const juce::MouseEvent&)
{
    hover = {};
    if (onHint != nullptr)
        onHint ({});
    repaint();
}

void PaintCanvas::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hitAt (e.position);
    if (h.kind == Kind::body)
        vox.playRegion (h.id);
}

void PaintCanvas::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        zoomAround (std::pow (1.6, (double) w.deltaY * 2.0), xToSample (e.position.x));
        return;
    }

    const float delta = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY;
    viewStart -= (double) delta * viewLen * 0.35;
    clampView();
    repaint();
}

void PaintCanvas::mouseMagnify (const juce::MouseEvent& e, float scale)
{
    zoomAround (scale, xToSample (e.position.x));
}

bool PaintCanvas::keyPressed (const juce::KeyPress& k)
{
    const auto c = k.getTextCharacter();
    const bool cmd = k.getModifiers().isCommandDown();

    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey)
    {
        if (vox.getSelectedId() != 0)
        {
            vox.beginEdit();
            vox.removeRegion (vox.getSelectedId());
        }
        return true;
    }
    if (cmd && (c == 'z' || c == 'Z' || k.getKeyCode() == 'Z'))
    {
        if (k.getModifiers().isShiftDown()) vox.redo(); else vox.undo();
        return true;
    }
    if (cmd && (k.getKeyCode() == 'D'))
    {
        vox.beginEdit();
        vox.duplicateRegion (vox.getSelectedId());
        return true;
    }
    if (k == juce::KeyPress::spaceKey)
    {
        if (onPlayToggle != nullptr) onPlayToggle();
        return true;
    }
    if (k == juce::KeyPress::escapeKey)
    {
        if (pie.isOpen()) pie.close(); else vox.setSelectedId (0);
        return true;
    }
    if (c >= '1' && c <= '9')
    {
        vox.setActiveEffect (c - '1');
        return true;
    }
    if (c == '0')
    {
        vox.setActiveEffect (9);
        return true;
    }
    if (c == '[' || c == ']')
    {
        const int n = (int) voxdaub::numEffects;
        const int d = c == ']' ? 1 : -1;
        vox.setActiveEffect ((vox.getActiveEffect() + d + n) % n);
        return true;
    }
    if (c == '+' || c == '=') { zoomBy (1.5); return true; }
    if (c == '-')             { zoomBy (1.0 / 1.5); return true; }
    return false;
}

//==============================================================================
void PaintCanvas::paintOverview (juce::Graphics& g)
{
    const auto ov = overviewArea.toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (ov, 4.0f);

    const auto ext = fullExtent();
    const int len = peaksBuilt;
    if (len > 0 && ! peakBuckets.empty())
    {
        const int w = overviewArea.getWidth();
        juce::Path p;
        const float mid = ov.getCentreY(), half = ov.getHeight() * 0.42f;
        std::vector<float> v ((size_t) w, 0.0f);
        for (int x = 0; x < w; ++x)
        {
            const double s0 = ext.getStart() + ext.getLength() * x / w, s1 = ext.getStart() + ext.getLength() * (x + 1) / w;
            const int b0 = juce::jmax (0, (int) (s0 / bucket)), b1 = juce::jmin ((int) peakBuckets.size(), (int) std::ceil (s1 / bucket));
            for (int b = b0; b < b1; ++b)
                v[(size_t) x] = juce::jmax (v[(size_t) x], peakBuckets[(size_t) b]);
            v[(size_t) x] = std::pow (juce::jmin (1.0f, v[(size_t) x] / maxPeak), 0.75f);
        }
        p.startNewSubPath (ov.getX(), mid);
        for (int x = 0; x < w; ++x) p.lineTo (ov.getX() + (float) x, mid - v[(size_t) x] * half);
        for (int x = w - 1; x >= 0; --x) p.lineTo (ov.getX() + (float) x, mid + v[(size_t) x] * half);
        p.closeSubPath();
        g.setColour (colours::cadmiumBright.withAlpha (0.75f));
        g.fillPath (p);

        for (const auto& r : vox.getRegions())
        {
            const float x0 = ov.getX() + (float) ((r.start - ext.getStart()) / ext.getLength()) * ov.getWidth();
            const float x1 = ov.getX() + (float) ((r.end - ext.getStart()) / ext.getLength()) * ov.getWidth();
            g.setColour (voxdaub::effect (r.effect).colour);
            g.fillRoundedRectangle (x0, ov.getBottom() - 3.0f, juce::jmax (2.0f, x1 - x0), 3.0f, 1.0f);
        }
    }

    const float vx0 = ov.getX() + (float) ((viewStart - ext.getStart()) / ext.getLength()) * ov.getWidth();
    const float vx1 = ov.getX() + (float) ((viewStart + viewLen - ext.getStart()) / ext.getLength()) * ov.getWidth();
    auto win = juce::Rectangle<float> (vx0, ov.getY(), vx1 - vx0, ov.getHeight()).getIntersection (ov);
    g.setColour (colours::canvas.withAlpha (0.08f));
    g.fillRoundedRectangle (win, 4.0f);
    g.setColour (colours::canvas.withAlpha (0.55f));
    g.drawRoundedRectangle (win.reduced (0.5f), 4.0f, 1.0f);
}

void PaintCanvas::paintRuler (juce::Graphics& g)
{
    const auto ru = rulerArea.toFloat();
    const double spb = vox.getSamplesPerBeat(), qpb = vox.getQuartersPerBar();
    const double csp = juce::jmax (0.0, vox.getCaptureStartPpq());
    const double p0 = csp + viewStart / spb, p1 = csp + (viewStart + viewLen) / spb;
    const double barPx = qpb * spb / viewLen * paintArea.getWidth();
    const int every = barPx > 46 ? 1 : barPx > 22 ? 2 : barPx > 11 ? 4 : barPx > 5 ? 8 : 16;

    g.setFont (mono (10.0f));
    const double beatPx = spb / viewLen * paintArea.getWidth();
    for (double q = std::ceil (p0); q <= p1 && beatPx > 7.0; q += 1.0)
    {
        const float x = (float) sampleToX ((q - csp) * spb);
        g.setColour (colours::textDim.withAlpha (0.35f));
        g.fillRect (x, ru.getBottom() - 4.0f, 1.0f, 4.0f);
    }

    for (double bar = std::floor (p0 / qpb); bar * qpb <= p1; bar += 1.0)
    {
        if (((int) bar) % every != 0)
            continue;
        const float x = (float) sampleToX ((bar * qpb - csp) * spb);
        if (x < ru.getX() - 30.0f)
            continue;
        g.setColour (colours::gold.withAlpha (0.8f));
        g.fillRect (x, ru.getY() + 4.0f, 1.0f, ru.getHeight() - 4.0f);
        g.drawText (juce::String ((int) bar + 1), juce::Rectangle<float> (x + 4.0f, ru.getY(), 40.0f, ru.getHeight() - 4.0f),
                    juce::Justification::centredLeft);
    }

    // Play cursor marker.
    const float cx = (float) sampleToX (cursorSample);
    juce::Path tri;
    tri.addTriangle (cx - 5.0f, ru.getY() + 2.0f, cx + 5.0f, ru.getY() + 2.0f, cx, ru.getY() + 10.0f);
    g.setColour (colours::canvas);
    g.fillPath (tri);
}

void PaintCanvas::paintGrid (juce::Graphics& g)
{
    const double spb = vox.getSamplesPerBeat(), qpb = vox.getQuartersPerBar();
    const double csp = juce::jmax (0.0, vox.getCaptureStartPpq());
    const double p0 = csp + viewStart / spb, p1 = csp + (viewStart + viewLen) / spb;
    const double beatPx = spb / viewLen * paintArea.getWidth();
    const auto pa = paintArea.toFloat();

    for (double q = std::ceil (p0); q <= p1 && beatPx > 6.0; q += 1.0)
    {
        const bool isBar = std::abs (std::fmod (q, qpb)) < 1.0e-6;
        const float x = (float) sampleToX ((q - csp) * spb);
        g.setColour (colours::graphite.withAlpha (isBar ? 0.16f : 0.06f));
        g.fillRect (x, pa.getY(), 1.0f, pa.getHeight() - chipRow);
    }
}

void PaintCanvas::paintEmpty (juce::Graphics& g)
{
    const auto pa = paintArea.toFloat();
    const bool armed = vox.getCaptureState() == VoxDaubProcessor::CaptureState::armed;

    const float left = pa.getCentreX() - 330.0f;
    const auto mark = juce::Rectangle<float> (150.0f, 112.0f).withCentre ({ left + 75.0f, pa.getCentreY() - 6.0f });
    g.setColour (colours::cadmium);
    g.fillRoundedRectangle (mark, 30.0f);
    drawGlyph (g, 0, mark.reduced (36.0f, 32.0f), colours::voidBg, 2.2f);

    const float tx = left + 190.0f, tw = 470.0f;
    g.setColour (colours::graphite);
    g.setFont (display (34.0f));
    g.drawText (armed ? "WAITING FOR YOUR DAW" : "PAINT YOUR VOICE", juce::Rectangle<float> (tx, pa.getCentreY() - 58.0f, tw, 44.0f),
                juce::Justification::bottomLeft);
    g.setColour (colours::graphite.withAlpha (0.75f));
    g.setFont (body (14.5f));
    juce::AttributedString text;
    text.append (armed ? "Press play in your DAW. Stopping the transport ends the take."
                       : "Press Capture and play your DAW. Once the take is here, right-click on it (or click and hold) to choose an effect from the wheel, then drag to paint.",
                 body (14.5f), colours::graphite.withAlpha (0.75f));
    text.setLineSpacing (3.0f);
    text.draw (g, { tx, pa.getCentreY() - 8.0f, tw, 80.0f });
}

void PaintCanvas::paintRegion (juce::Graphics& g, const voxdaub::Region& r, const juce::Path& voice, const juce::Path& ribbons,
                               bool selected, bool hovered)
{
    const auto pa = paintArea.toFloat();
    const float x0 = (float) sampleToX (r.start), x1 = (float) sampleToX (r.end);
    if (x1 < pa.getX() - 40.0f || x0 > pa.getRight() + 40.0f)
        return;

    const auto& def = voxdaub::effect (r.effect);
    const auto c = def.colour;
    const auto body = juce::Rectangle<float> (x0, pa.getY(), x1 - x0, pa.getHeight() - chipRow);
    const float midY = pa.getY() + (pa.getHeight() - chipRow) * 0.5f;

    g.setColour (c.withAlpha (selected ? 0.14f : 0.07f));
    g.fillRect (body);

    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (body.toNearestInt().withWidth (juce::jmax (1, (int) std::ceil (x1 - x0))));
        fillWithGrain (g, voice, c, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.strokePath (ribbons, juce::PathStrokeType (0.8f));
    }

    // Where the effect's audio actually lives (a backverb starts before the word, a throw rings after it).
    const auto chip = chipBounds (r);
    if (const auto* render = vox.getRender (r.id))
    {
        const float a = (float) sampleToX (render->startIn (r)), b = (float) sampleToX (render->endIn (r));
        const float y = chip.getCentreY();
        g.setColour (c.withAlpha (0.75f));
        const float dashes[] = { 3.0f, 3.0f };
        g.drawDashedLine ({ a, y, b, y }, dashes, 2, 1.2f);
        g.fillRect (a, y - 4.0f, 1.2f, 8.0f);
        g.fillRect (b - 1.2f, y - 4.0f, 1.2f, 8.0f);
    }

    const float edgeAlpha = selected ? 1.0f : hovered ? 0.85f : 0.55f;
    g.setColour (c.withAlpha (edgeAlpha));
    g.fillRect (x0 - 0.75f, body.getY(), 1.5f, body.getHeight());
    g.fillRect (x1 - 0.75f, body.getY(), 1.5f, body.getHeight());

    if (selected || hovered)
    {
        for (int side = 0; side < 2; ++side)
        {
            const float x = side == 0 ? x0 : x1;
            const auto h = juce::Rectangle<float> (10.0f, 34.0f).withCentre ({ x, midY });
            g.setColour (c);
            g.fillRoundedRectangle (h, 5.0f);
            juce::Path chev;
            const float d = side == 0 ? 1.5f : -1.5f;
            chev.startNewSubPath (h.getCentreX() + d, h.getCentreY() - 4.0f);
            chev.lineTo (h.getCentreX() - d, h.getCentreY());
            chev.lineTo (h.getCentreX() + d, h.getCentreY() + 4.0f);
            g.setColour (inkOn (c));
            g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // Name chip.
    g.setColour (c.withAlpha (selected ? 1.0f : 0.88f));
    g.fillRoundedRectangle (chip, 5.0f);
    if (selected)
    {
        g.setColour (colours::voidBg.withAlpha (0.8f));
        g.drawRoundedRectangle (chip.expanded (1.5f), 6.0f, 1.2f);
    }

    const auto ink = inkOn (c);
    auto inner = chip.reduced (6.0f, 3.0f);
    drawGlyph (g, r.effect, inner.removeFromLeft (14.0f).withSizeKeepingCentre (14.0f, 11.0f), ink, 1.3f);
    if (selected)
        drawIcon (g, Icon::close, closeBounds (r).reduced (2.0f), ink, 1.4f);
    if (inner.getWidth() > 46.0f)
    {
        g.setColour (ink);
        g.setFont (caps (9.5f));
        g.drawText (juce::String (def.name).toUpperCase(), inner.withTrimmedLeft (5.0f).withTrimmedRight (selected ? 14.0f : 0.0f),
                    juce::Justification::centredLeft, true);
    }
}

void PaintCanvas::paint (juce::Graphics& g)
{
    paintOverview (g);

    g.setColour (colours::panel);
    g.fillRoundedRectangle (rulerArea.toFloat().withTrimmedBottom (-6.0f), 6.0f);
    paintRuler (g);

    const auto pa = paintArea.toFloat();
    juce::Path frame;
    frame.addRoundedRectangle (pa, 8.0f);

    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (frame);
        g.drawImageAt (canvasTexture, paintArea.getX(), paintArea.getY());

        // Chip lane.
        g.setColour (colours::graphite.withAlpha (0.06f));
        g.fillRect (pa.withTop (pa.getBottom() - chipRow));

        paintGrid (g);

        const int len = peaksBuilt;
        if (len <= 0)
        {
            paintEmpty (g);
        }
        else
        {
            const float midY = pa.getY() + (pa.getHeight() - chipRow) * 0.5f;
            const float halfH = (pa.getHeight() - chipRow) * 0.5f - 12.0f;
            const int W = paintArea.getWidth();

            std::vector<float> pk ((size_t) W), rm ((size_t) W);
            for (int i = 0; i < W; ++i)
            {
                float a, b;
                columnEnvelope (paintArea.getX() + i, a, b);
                pk[(size_t) i] = std::pow (juce::jmin (1.0f, a / maxPeak), 0.72f);
                rm[(size_t) i] = std::pow (juce::jmin (1.0f, b / maxPeak), 0.72f);
            }

            // Ghosts of the rendered effects, under the take.
            for (const auto& r : vox.getRegions())
            {
                const auto* render = vox.getRender (r.id);
                if (render == nullptr)
                    continue;
                const int a = juce::jmax (0, (int) sampleToX (render->startIn (r)) - paintArea.getX());
                const int b = juce::jmin (W, (int) sampleToX (render->endIn (r)) - paintArea.getX() + 1);
                if (b <= a)
                    continue;
                std::vector<float> gv ((size_t) W, 0.0f);
                for (int i = a; i < b; ++i)
                {
                    const float v = ghostAt (r, *render, xToSample ((float) (paintArea.getX() + i)), xToSample ((float) (paintArea.getX() + i + 1)));
                    gv[(size_t) i] = std::pow (juce::jmin (1.0f, v / maxPeak), 0.72f);
                }
                const auto ghost = envelopePath (gv, midY, halfH);
                const auto c = voxdaub::effect (r.effect).colour;
                g.setColour (c.withAlpha (0.20f));
                g.fillPath (ghost);
                g.setColour (c.withAlpha (0.65f));
                g.strokePath (ghost, juce::PathStrokeType (0.9f));
            }

            const auto voice = envelopePath (pk, midY, halfH);
            juce::Path ribbons;
            for (float k : { 1.0f, 0.62f, 0.3f })
            {
                std::vector<float> v ((size_t) W);
                for (int i = 0; i < W; ++i)
                    v[(size_t) i] = rm[(size_t) i] * k;
                const auto e = envelopePath (v, midY, halfH);
                ribbons.addPath (e);
            }

            g.setColour (colours::cadmium.withAlpha (0.10f));
            g.strokePath (voice, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            fillWithGrain (g, voice, colours::cadmium, 1.3f);
            g.setColour (colours::canvas.withAlpha (0.30f));
            g.strokePath (ribbons, juce::PathStrokeType (0.7f));
            g.setColour (colours::graphite.withAlpha (0.22f));
            g.fillRect (pa.getX(), midY - 0.5f, pa.getWidth(), 1.0f);

            const int sel = vox.getSelectedId();
            for (const auto& r : vox.getRegions())
                if (r.id != sel)
                    paintRegion (g, r, voice, ribbons, false, hover.id == r.id);
            if (const auto* r = vox.findRegion (sel))
                paintRegion (g, *r, voice, ribbons, true, true);

            // First-stroke hint.
            if (vox.getRegions().empty() && vox.getCaptureState() == VoxDaubProcessor::CaptureState::idle)
            {
                const auto msg = theme::u8 ("Right-click (or hold) on the take to choose an effect  \xc2\xb7  drag to paint");
                const auto f = body (12.5f, true);
                const float w = juce::GlyphArrangement::getStringWidth (f, msg) + 36.0f;
                const auto pill = juce::Rectangle<float> (w, 28.0f).withCentre ({ pa.getCentreX(), pa.getY() + 24.0f });
                g.setColour (colours::voidBg.withAlpha (0.82f));
                g.fillRoundedRectangle (pill, 14.0f);
                g.setColour (colours::gold.withAlpha (0.7f));
                g.drawRoundedRectangle (pill.reduced (0.5f), 14.0f, 1.0f);
                g.setColour (colours::text);
                g.setFont (f);
                g.drawText (msg, pill, juce::Justification::centred);
            }

            // Recording head.
            if (vox.getCaptureState() == VoxDaubProcessor::CaptureState::recording)
            {
                const float x = (float) sampleToX (len);
                g.setColour (colours::record);
                g.fillRect (x - 1.0f, pa.getY(), 2.0f, pa.getHeight() - chipRow);
            }
        }

        // Play cursor and playhead.
        const float cx = (float) sampleToX (cursorSample);
        g.setColour (colours::graphite.withAlpha (0.35f));
        const float dashes[] = { 2.0f, 4.0f };
        g.drawDashedLine ({ cx, pa.getY(), cx, pa.getBottom() - chipRow }, dashes, 2, 1.0f);

        if (vox.isPlaying())
        {
            const float px = (float) sampleToX (vox.getPlayheadSample());
            g.setColour (colours::voidBg.withAlpha (0.85f));
            g.fillRect (px - 0.75f, pa.getY(), 1.5f, pa.getHeight());
        }

        for (const auto& p : particles)
        {
            g.setColour (p.colour.withAlpha (juce::jlimit (0.0f, 1.0f, p.life) * 0.9f));
            g.fillEllipse (p.pos.x - p.size * 0.5f, p.pos.y - p.size * 0.5f, p.size, p.size);
        }
    }

    g.setColour (colours::border.brighter (0.4f));
    g.drawRoundedRectangle (pa.reduced (0.5f), 8.0f, 1.0f);

    if (vox.isPlaying())
    {
        const float px = (float) sampleToX (vox.getPlayheadSample());
        if (px >= rulerArea.getX() && px <= rulerArea.getRight())
        {
            juce::Path head;
            const float y = (float) rulerArea.getBottom();
            head.addTriangle (px - 5.0f, y - 8.0f, px + 5.0f, y - 8.0f, px, y);
            g.setColour (colours::gold);
            g.fillPath (head);
        }
    }
}

} // namespace ui
