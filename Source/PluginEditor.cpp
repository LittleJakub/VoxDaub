#include "PluginEditor.h"

namespace ui
{

using namespace theme;

namespace
{
    juce::Colour inkOn (juce::Colour fill)
    {
        return fill.getPerceivedBrightness() > 0.62f ? colours::voidBg : colours::text;
    }

    void panelBackground (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour edge, float radius = 6.0f)
    {
        g.setColour (colours::panel.withAlpha (0.92f));
        g.fillRoundedRectangle (r, radius);
        g.setColour (edge);
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }

    juce::String formatTime (double seconds)
    {
        const int m = (int) (seconds / 60.0);
        return juce::String (m) + ":" + juce::String (seconds - m * 60.0, 1).paddedLeft ('0', 4);
    }

    const voxdaub::ParamDef outputDef { "output", "Out", -24.0f, 12.0f, 0.0f, 0.0f, voxdaub::Fmt::decibels, {} };
}

//==============================================================================
Pill::Pill (const juce::String& l, Icon i) : juce::Button (l), label (l), icon (i)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Pill::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float radius = 4.0f;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    const bool on = lit && ! (blink && (juce::Time::getMillisecondCounter() / 420) % 2 == 0);

    auto fill = filled || on ? accent.withAlpha (on ? 0.9f : 0.22f) : colours::panelHi;
    if (highlighted && isEnabled()) fill = fill.brighter (0.22f);
    if (down) fill = fill.darker (0.2f);

    juce::Path shape;
    shape.addRoundedRectangle (r, radius);
    fillWithGrain (g, shape, fill.withMultipliedAlpha (alpha), 0.8f);
    g.setColour ((on ? accent : highlighted ? colours::textDim : colours::border.brighter (0.5f)).withMultipliedAlpha (alpha));
    g.strokePath (shape, juce::PathStrokeType (1.0f));

    const auto ink = (on ? inkOn (accent) : filled ? colours::text : colours::text.withAlpha (highlighted ? 1.0f : 0.92f)).withMultipliedAlpha (alpha);
    const float iconSize = juce::jmin (14.0f, r.getHeight() * 0.42f);
    const auto font = body (13.0f, true);
    const float textW = label.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (font, label);
    const float total = iconSize + (label.isEmpty() ? 0.0f : 8.0f + textW);
    const float x0 = r.getCentreX() - total * 0.5f;

    auto iconColour = icon == Icon::record && ! on ? colours::record.withMultipliedAlpha (alpha) : ink;
    drawIcon (g, on && icon == Icon::play ? Icon::stop : icon, { x0, r.getCentreY() - iconSize * 0.5f, iconSize, iconSize }, iconColour, 1.6f);

    if (label.isNotEmpty())
    {
        g.setColour (ink);
        g.setFont (font);
        g.drawText (label, juce::Rectangle<float> (x0 + iconSize + 8.0f, r.getY(), textW + 4.0f, r.getHeight()), juce::Justification::centredLeft);
    }
}

//==============================================================================
BrushPill::BrushPill (VoxDaubProcessor& p) : vox (p)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void BrushPill::mouseDown (const juce::MouseEvent&)
{
    if (onClick != nullptr)
        onClick();
}

void BrushPill::paint (juce::Graphics& g)
{
    const int e = vox.getActiveEffect();
    const auto& def = voxdaub::effect (e);
    const auto r = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (colours::panelHi);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (def.colour.withAlpha (isMouseOver() ? 0.9f : 0.45f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    auto inner = r.reduced (6.0f, 4.0f);
    auto blobArea = inner.removeFromLeft (inner.getHeight());
    fillWithGrain (g, pigmentBlob (blobArea, 100 + e, 0.16f), def.colour, 1.3f);
    drawGlyph (g, e, blobArea.reduced (7.0f, 8.0f), inkOn (def.colour), 1.5f);

    inner.removeFromLeft (9.0f);
    drawIcon (g, Icon::chevron, inner.removeFromRight (18.0f).withSizeKeepingCentre (11.0f, 11.0f), colours::textDim, 1.5f);
    g.setColour (colours::textDim);
    g.setFont (caps (8.5f));
    g.drawText ("BRUSH", inner.removeFromTop (inner.getHeight() * 0.42f), juce::Justification::bottomLeft);
    g.setColour (def.colour.brighter (0.35f));
    g.setFont (display (15.0f));
    g.drawText (def.name, inner, juce::Justification::topLeft);
}

//==============================================================================
ParamKnob::ParamKnob (const voxdaub::ParamDef& d) : def (d), value (d.def)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void ParamKnob::setValue (float v, bool notify)
{
    v = def.clamp (v);
    if (juce::approximatelyEqual (v, value))
        return;
    value = v;
    repaint();
    if (notify && onChange != nullptr)
        onChange (value);
}

void ParamKnob::mouseDown (const juce::MouseEvent&)
{
    dragging = true;
    dragStartNorm = def.toNorm (value);
    if (onGestureStart != nullptr) onGestureStart();
}

void ParamKnob::mouseDrag (const juce::MouseEvent& e)
{
    const float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    const float delta = (float) (-e.getDistanceFromDragStartY() + e.getDistanceFromDragStartX() * 0.3f) / sens;
    setValue (def.fromNorm (dragStartNorm + delta), true);
}

void ParamKnob::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    if (onGestureEnd != nullptr) onGestureEnd();
}

void ParamKnob::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onGestureStart != nullptr) onGestureStart();
    setValue (def.def, true);
    if (onGestureEnd != nullptr) onGestureEnd();
}

void ParamKnob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (onGestureStart != nullptr) onGestureStart();
    setValue (def.fromNorm (def.toNorm (value) + w.deltaY * 0.08f), true);
    if (onGestureEnd != nullptr) onGestureEnd();
}

void ParamKnob::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (colours::textDim);
    g.setFont (caps (9.5f));
    g.drawText (juce::String (def.label).toUpperCase(), b.removeFromTop (16.0f), juce::Justification::centred);

    g.setColour (colours::text);
    g.setFont (mono (11.0f));
    g.drawText (def.format (value), b.removeFromBottom (16.0f), juce::Justification::centred);

    const float size = juce::jmin (b.getWidth(), b.getHeight()) - 4.0f;
    const auto area = juce::Rectangle<float> (size, size).withCentre (b.getCentre());
    const auto c = area.getCentre();
    const float radius = size * 0.5f;
    const float start = juce::MathConstants<float>::pi * 1.25f, end = juce::MathConstants<float>::pi * 2.75f;
    const float norm = def.toNorm (value);
    const float angle = start + norm * (end - start);
    const bool bipolar = def.min < 0.0f && def.max > 0.0f;
    const float from = bipolar ? start + def.toNorm (0.0f) * (end - start) : start;

    // Ticks.
    g.setColour (colours::textDim.withAlpha (0.6f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (float) i / 10.0f * (end - start);
        g.fillEllipse (juce::Rectangle<float> (1.6f, 1.6f).withCentre (c.getPointOnCircumference (radius + 1.0f, a)));
    }

    const float arcR = radius - 5.0f;
    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (colours::border.brighter (0.2f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    arc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (arc, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour);
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = arcR - 7.0f;
    juce::Path disc;
    disc.addEllipse (juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (c));
    g.setColour (colours::panelHi);
    g.fillPath (disc);
    g.setColour (colours::border);
    g.strokePath (disc, juce::PathStrokeType (1.0f));

    g.setColour (colours::text);
    g.drawLine ({ c.getPointOnCircumference (bodyR * 0.3f, angle), c.getPointOnCircumference (bodyR * 0.86f, angle) }, 2.2f);
}

//==============================================================================
ParamChoice::ParamChoice (const voxdaub::ParamDef& d) : def (d), value (d.def)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ParamChoice::setValue (float v, bool notify)
{
    v = def.clamp (v);
    if (juce::approximatelyEqual (v, value))
        return;
    value = v;
    repaint();
    if (notify && onChange != nullptr)
        onChange (value);
}

juce::Rectangle<float> ParamChoice::pillBounds() const
{
    auto b = getLocalBounds().toFloat();
    b.removeFromTop (16.0f);
    return b.withSizeKeepingCentre (juce::jmin (b.getWidth() - 4.0f, 104.0f), 34.0f).translated (0.0f, -6.0f);
}

void ParamChoice::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (colours::textDim);
    g.setFont (caps (9.5f));
    g.drawText (juce::String (def.label).toUpperCase(), b.removeFromTop (16.0f), juce::Justification::centred);

    const auto pill = pillBounds();
    g.setColour (colours::panelHi);
    g.fillRoundedRectangle (pill, 5.0f);
    g.setColour (colour.withAlpha (isMouseOver() ? 1.0f : 0.7f));
    g.drawRoundedRectangle (pill.reduced (0.5f), 5.0f, 1.2f);

    g.setColour (colours::text);
    g.setFont (mono (13.0f, true));
    g.drawText (def.format (value), pill.reduced (20.0f, 0.0f), juce::Justification::centred);

    for (int side = 0; side < 2; ++side)
    {
        const float x = side == 0 ? pill.getX() + 11.0f : pill.getRight() - 11.0f;
        juce::Path chev;
        const float d = side == 0 ? 2.5f : -2.5f;
        chev.startNewSubPath (x + d, pill.getCentreY() - 5.0f);
        chev.lineTo (x - d, pill.getCentreY());
        chev.lineTo (x + d, pill.getCentreY() + 5.0f);
        g.setColour (colour);
        g.strokePath (chev, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Position dots under the pill.
    const int n = def.choices.size();
    const float dotsW = juce::jmin (pill.getWidth() - 16.0f, (float) n * 7.0f);
    for (int i = 0; i < n; ++i)
    {
        const float x = pill.getCentreX() - dotsW * 0.5f + dotsW * ((float) i + 0.5f) / (float) n;
        g.setColour (i == juce::roundToInt (value) ? colour : colours::border.brighter (0.9f));
        g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre ({ x, pill.getBottom() + 7.0f }));
    }
}

void ParamChoice::mouseDown (const juce::MouseEvent& e)
{
    const auto pill = pillBounds();
    const int n = def.choices.size();

    auto step = [this, n] (int delta)
    {
        if (onGestureStart != nullptr) onGestureStart();
        setValue ((float) ((juce::roundToInt (value) + delta + n) % n), true);
    };

    if (e.position.x < pill.getX() + 22.0f) { step (-1); return; }
    if (e.position.x > pill.getRight() - 22.0f) { step (1); return; }

    juce::PopupMenu menu;
    for (int i = 0; i < n; ++i)
        menu.addItem (i + 1, def.choices[i], true, i == juce::roundToInt (value));

    juce::Component::SafePointer<ParamChoice> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (110), [safe] (int result)
    {
        if (safe == nullptr || result <= 0)
            return;
        if (safe->onGestureStart != nullptr) safe->onGestureStart();
        safe->setValue ((float) (result - 1), true);
    });
}

//==============================================================================
DragOut::DragOut (const juce::String& l, bool isBig) : label (l), big (isBig)
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void DragOut::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float radius = 4.0f;
    const bool on = isEnabled();
    const bool over = isMouseOver() && on;

    juce::Path shape;
    shape.addRoundedRectangle (r, radius);

    if (on)
    {
        g.setColour (colours::accent.brighter (over ? 0.18f : 0.0f));
        g.fillPath (shape);
    }
    else
    {
        g.setColour (colours::panelHi.withAlpha (0.5f));
        g.fillPath (shape);
    }
    g.setColour (on ? colours::text.withAlpha (over ? 0.9f : 0.5f) : colours::border);
    g.strokePath (shape, juce::PathStrokeType (1.0f));

    const auto ink = on ? colours::text : colours::textDim.withAlpha (0.45f);
    auto inner = r.reduced (big ? 12.0f : 10.0f, 0.0f);
    drawIcon (g, Icon::drag, inner.removeFromLeft (15.0f).withSizeKeepingCentre (15.0f, 15.0f), ink, 1.7f);
    inner.removeFromLeft (8.0f);

    if (! dots.empty() && on)
    {
        auto dotArea = inner.removeFromRight ((float) dots.size() * 8.0f + 4.0f);
        for (size_t i = 0; i < dots.size(); ++i)
        {
            const auto d = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ dotArea.getX() + 4.0f + (float) i * 8.0f, dotArea.getCentreY() });
            g.setColour (dots[i]);
            g.fillEllipse (d);
            g.setColour (colours::voidBg.withAlpha (0.7f));
            g.drawEllipse (d, 1.0f);
        }
    }

    g.setColour (ink);
    g.setFont (body (big ? 15.0f : 13.0f, true));
    g.drawText (label, inner, juce::Justification::centredLeft, true);
}

void DragOut::mouseDown (const juce::MouseEvent&)
{
    dragStarted = false;
}

void DragOut::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 6 || ! isEnabled() || exportFiles == nullptr)
        return;

    dragStarted = true;
    const auto result = exportFiles();
    if (result.files.isEmpty())
        return;

    juce::StringArray paths;
    for (const auto& f : result.files)
        paths.add (f.getFullPathName());

    juce::DragAndDropContainer::performExternalDragDropOfFiles (paths, false, this);
    if (onExported != nullptr)
        onExported (result, true);
}

void DragOut::mouseUp (const juce::MouseEvent& e)
{
    if (dragStarted || ! isEnabled() || exportFiles == nullptr || ! getLocalBounds().contains (e.getPosition()))
        return;

    // A plain click saves the files and shows them in the Finder / Explorer.
    const auto result = exportFiles();
    if (! result.files.isEmpty())
        result.files.getFirst().revealToUser();
    if (onExported != nullptr)
        onExported (result, false);
}

//==============================================================================
Inspector::Inspector (VoxDaubProcessor& p) : vox (p)
{
    for (auto* b : { &hearIt, &duplicate, &remove, &makeDefault, &reset })
        addAndMakeVisible (b);
    addAndMakeVisible (dragStroke);

    hearIt.setTooltip ("Preview only this stroke in context");
    dragStroke.setTooltip ("Export only this stroke as a WAV");
    duplicate.setTooltip ("Duplicate this stroke (Ctrl+D)");
    remove.setTooltip ("Delete this stroke (Del)");
    makeDefault.setTooltip ("Make new strokes of this brush start from these settings");
    reset.setTooltip ("Reset these settings to the brush defaults");

    hearIt.onClick = [this]
    {
        if (vox.isPlayingRegion()) vox.stopPlayback();
        else                       vox.playRegion (targetId);
    };
    duplicate.onClick = [this] { vox.beginEdit(); vox.duplicateRegion (targetId); };
    remove.onClick = [this] { vox.beginEdit(); vox.removeRegion (targetId); };
    makeDefault.onClick = [this]
    {
        if (const auto* r = vox.findRegion (targetId))
        {
            vox.setDefaults (r->effect, r->values);
            if (onStatus) onStatus (juce::String ("New ") + voxdaub::effect (r->effect).name + " strokes will use these settings");
        }
    };
    reset.onClick = [this]
    {
        const int e = shownEffect();
        if (auto* r = vox.findRegion (targetId))
        {
            vox.beginEdit();
            auto copy = *r;
            copy.values = vox.getDefaults (e);
            vox.updateRegion (copy);
        }
        else
        {
            vox.setDefaults (e, voxdaub::defaultValues (e));
        }
    };

    dragStroke.exportFiles = [this] { return vox.exportRegion (targetId); };
    dragStroke.onExported = [this] (const auto& r, bool dragged) { if (onExported) onExported (r, dragged); };

    duplicate.setTooltip ("Duplicate stroke");
    remove.setTooltip ("Delete stroke");
}

int Inspector::shownEffect() const
{
    if (const auto* r = vox.findRegion (vox.getSelectedId()))
        return r->effect;
    return vox.getActiveEffect();
}

void Inspector::rebuild()
{
    controls.clear();
    const auto& def = voxdaub::effect (targetEffect);

    for (size_t i = 0; i < def.params.size(); ++i)
    {
        const auto& p = def.params[i];
        const int index = (int) i;
        if (p.isChoice())
        {
            auto c = std::make_unique<ParamChoice> (p);
            c->colour = def.colour;
            c->onGestureStart = [this] { if (targetId != 0) { vox.beginEdit(); gestureOpen = true; } };
            c->onChange = [this, index] (float v) { change (index, v); gestureOpen = false; };
            addAndMakeVisible (*c);
            controls.push_back (std::move (c));
        }
        else
        {
            auto k = std::make_unique<ParamKnob> (p);
            k->colour = def.colour;
            k->onGestureStart = [this] { if (targetId != 0) { vox.beginEdit(); gestureOpen = true; } };
            k->onGestureEnd = [this] { gestureOpen = false; };
            k->onChange = [this, index] (float v) { change (index, v); };
            addAndMakeVisible (*k);
            controls.push_back (std::move (k));
        }
    }
    resized();
}

void Inspector::change (int index, float value)
{
    if (auto* r = vox.findRegion (targetId))
    {
        auto copy = *r;
        copy.values[(size_t) index] = value;
        vox.updateRegion (copy);
    }
    else
    {
        auto v = vox.getDefaults (targetEffect);
        v[(size_t) index] = value;
        vox.setDefaults (targetEffect, v);
    }
}

void Inspector::refresh()
{
    const int id = vox.getSelectedId();
    const int effect = shownEffect();
    if (id != targetId || effect != targetEffect)
    {
        targetId = id;
        targetEffect = effect;
        rebuild();
    }

    const auto* r = vox.findRegion (targetId);
    const auto& values = r != nullptr ? r->values : vox.getDefaults (targetEffect);
    for (size_t i = 0; i < controls.size(); ++i)
    {
        if (auto* k = dynamic_cast<ParamKnob*> (controls[i].get()))
        {
            if (! k->isDragging())
                k->setValue (values[i], false);
        }
        else if (auto* c = dynamic_cast<ParamChoice*> (controls[i].get()))
        {
            c->setValue (values[i], false);
        }
    }

    const bool hasRegion = r != nullptr;
    for (auto* b : { &hearIt, &duplicate, &remove, &makeDefault })
        b->setEnabled (hasRegion);
    dragStroke.setEnabled (hasRegion && vox.getRender (targetId) != nullptr);
    dragStroke.dots = { voxdaub::effect (targetEffect).colour };

    hearIt.lit = vox.isPlayingRegion();
    hearIt.accent = voxdaub::effect (targetEffect).colour;
    reset.label = hasRegion ? "Use defaults" : "Reset";
    repaint();
}

void Inspector::resized()
{
    auto b = getLocalBounds().reduced (18, 16);
    titleArea = b.removeFromLeft (200);
    auto right = b.removeFromRight (300);
    b.removeFromRight (14);
    knobArea = b;

    // Right-hand actions in a strict 2 x 3 grid: equal columns, equal rows, even gaps.
    constexpr int colGap = 10, rowGap = 8;
    const int colW = (right.getWidth() - colGap) / 2;
    auto grid = right;
    auto row1 = grid.removeFromTop (40);
    hearIt.setBounds (row1.removeFromLeft (colW));
    row1.removeFromLeft (colGap);
    dragStroke.setBounds (row1.withWidth (colW));
    grid.removeFromTop (rowGap);
    auto row2 = grid.removeFromTop (34);
    makeDefault.setBounds (row2.removeFromLeft (colW));
    row2.removeFromLeft (colGap);
    reset.setBounds (row2.withWidth (colW));
    grid.removeFromTop (rowGap);
    auto row3 = grid.removeFromTop (34);
    duplicate.setBounds (row3.removeFromLeft (colW));
    row3.removeFromLeft (colGap);
    remove.setBounds (row3.withWidth (colW));

    if (controls.empty())
        return;
    const int w = juce::jmin (112, knobArea.getWidth() / (int) controls.size());
    auto k = knobArea.withSizeKeepingCentre (w * (int) controls.size(), knobArea.getHeight());
    for (auto& c : controls)
        c->setBounds (k.removeFromLeft (w).reduced (4, 4));
}

void Inspector::paint (juce::Graphics& g)
{
    const int e = shownEffect();
    const auto& def = voxdaub::effect (e);
    const bool hasRegion = vox.findRegion (targetId) != nullptr;
    const auto r = getLocalBounds().toFloat();

    panelBackground (g, r, def.colour.withAlpha (0.55f), 6.0f);

    auto t = titleArea.toFloat();
    auto blobArea = t.removeFromTop (56.0f).removeFromLeft (56.0f);
    fillWithGrain (g, pigmentBlob (blobArea, 300 + e, 0.18f), def.colour, 1.3f);
    drawGlyph (g, e, blobArea.reduced (16.0f, 17.0f), inkOn (def.colour), 2.0f);

    auto nameArea = titleArea.toFloat().withTrimmedLeft (66.0f).removeFromTop (56.0f);
    g.setColour (colours::text);
    g.setFont (display (24.0f));
    g.drawText (def.name, nameArea.removeFromTop (32.0f), juce::Justification::bottomLeft);
    g.setColour (def.colour.brighter (0.4f));
    g.setFont (caps (9.5f));
    g.drawText (hasRegion ? "THIS STROKE ONLY" : theme::u8 ("BRUSH \xc2\xb7 NEW STROKES"), nameArea, juce::Justification::topLeft);

    // Change pigment.
    auto change = titleArea.toFloat().withTrimmedTop (70.0f).removeFromTop (30.0f).removeFromLeft (150.0f);
    g.setColour (colours::panelHi);
    g.fillRoundedRectangle (change, 4.0f);
    g.setColour (colours::border.brighter (0.5f));
    g.drawRoundedRectangle (change.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (colours::text);
    g.setFont (body (12.0f, true));
    g.drawText (hasRegion ? "Recolour" : "Brush", change.withTrimmedLeft (14.0f), juce::Justification::centredLeft);
    drawIcon (g, Icon::chevron, change.removeFromRight (30.0f).withSizeKeepingCentre (12.0f, 12.0f), colours::text, 1.5f);

    g.setColour (colours::textDim);
    g.setFont (body (11.0f));
    g.drawFittedText (def.replacesDry ? "Replaces the take here: use the Vox Edit stem." : def.tagline,
                      titleArea.withTrimmedTop (108).withTrimmedRight (10), juce::Justification::topLeft, 2);
}

void Inspector::mouseDown (const juce::MouseEvent& e)
{
    if (titleArea.withTrimmedTop (70).withHeight (30).withWidth (150).contains (e.getPosition()))
        showEffectMenu();
}

void Inspector::showEffectMenu()
{
    juce::PopupMenu menu;
    for (const auto& def : voxdaub::effects())
        menu.addColouredItem (def.id + 1, def.name, def.colour, true, def.id == shownEffect());

    juce::Component::SafePointer<Inspector> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (titleArea.withTrimmedTop (70).withHeight (30).withWidth (150))),
                        [safe] (int result)
    {
        if (safe == nullptr || result <= 0)
            return;
        auto& v = safe->vox;
        const int effect = result - 1;
        if (const auto* r = v.findRegion (safe->targetId))
        {
            v.beginEdit();
            auto copy = *r;
            copy.effect = effect;
            copy.values = v.getDefaults (effect);
            v.updateRegion (copy);
        }
        v.setActiveEffect (effect);
    });
}

//==============================================================================
TempoBox::TempoBox (VoxDaubProcessor& p) : vox (p)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void TempoBox::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (colours::panelHi);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (colours::border.brighter (0.3f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    const bool synced = vox.apvts.getRawParameterValue (ParamIDs::sync)->load() > 0.5f && vox.hostProvidesTempo();
    auto inner = r.reduced (14.0f, 0.0f);
    g.setColour (colours::text);
    g.setFont (mono (15.0f, true));
    g.drawText (juce::String (vox.getEffectiveBpm(), 1), inner.removeFromLeft (inner.getWidth() * 0.6f), juce::Justification::centredLeft);
    g.setColour (synced ? colours::gold : colours::textDim);
    g.setFont (caps (9.0f));
    g.drawText (synced ? "HOST" : "BPM", inner, juce::Justification::centredRight);
}

void TempoBox::mouseDown (const juce::MouseEvent&)
{
    dragStartBpm = (float) vox.getEffectiveBpm();
}

void TempoBox::mouseDrag (const juce::MouseEvent& e)
{
    if (auto* sync = vox.apvts.getParameter (ParamIDs::sync))
        sync->setValueNotifyingHost (0.0f);
    if (auto* bpm = vox.apvts.getParameter (ParamIDs::bpm))
        bpm->setValueNotifyingHost (bpm->convertTo0to1 (std::round ((dragStartBpm - (float) e.getDistanceFromDragStartY() * 0.25f) * 10.0f) / 10.0f));
    repaint();
}

void TempoBox::mouseDoubleClick (const juce::MouseEvent&)
{
    if (auto* sync = vox.apvts.getParameter (ParamIDs::sync))
        sync->setValueNotifyingHost (1.0f);
    repaint();
}

//==============================================================================
void TourOverlay::start (std::vector<Step> s)
{
    steps = std::move (s);
    index = 0;
    setVisible (true);
    toFront (false);
    repaint();
}

void TourOverlay::finish()
{
    setVisible (false);
    if (onFinished != nullptr)
        onFinished();
}

juce::Rectangle<float> TourOverlay::bubbleBounds() const
{
    if (steps.empty())
        return {};
    const auto& st = steps[(size_t) index];
    const float w = st.showWheel ? 460.0f : 400.0f, h = st.showWheel ? 200.0f : 176.0f;
    const auto spot = st.spot.expanded (8.0f);
    const float H = (float) getHeight(), W = (float) getWidth();

    float y;
    if (spot.getBottom() + 14.0f + h < H - 8.0f)  y = spot.getBottom() + 14.0f;
    else if (spot.getY() - 14.0f - h > 8.0f)      y = spot.getY() - 14.0f - h;
    else                                          y = spot.getCentreY() - h * 0.5f;
    const float x = juce::jlimit (16.0f, W - w - 16.0f, spot.getCentreX() - w * 0.5f);
    return { x, y, w, h };
}

juce::Rectangle<float> TourOverlay::nextBounds() const
{
    const auto b = bubbleBounds().reduced (22.0f, 18.0f);
    return { b.getRight() - 150.0f, b.getBottom() - 36.0f, 150.0f, 36.0f };
}

juce::Rectangle<float> TourOverlay::skipBounds() const
{
    const auto b = bubbleBounds().reduced (22.0f, 18.0f);
    return { b.getX(), b.getBottom() - 36.0f, 90.0f, 36.0f };
}

void TourOverlay::paint (juce::Graphics& g)
{
    if (steps.empty())
        return;

    const auto& st = steps[(size_t) index];
    const auto spot = st.spot.expanded (6.0f);

    juce::Path dim;
    dim.addRectangle (getLocalBounds().toFloat());
    dim.addRoundedRectangle (spot, 6.0f);
    dim.setUsingNonZeroWinding (false);
    g.setColour (colours::voidBg.withAlpha (0.80f));
    g.fillPath (dim);

    g.setColour (colours::gold.withAlpha (0.25f));
    g.drawRoundedRectangle (spot.expanded (3.0f), 8.0f, 5.0f);
    g.setColour (colours::gold);
    g.drawRoundedRectangle (spot, 6.0f, 1.4f);

    const auto b = bubbleBounds();
    panelBackground (g, b, colours::gold.withAlpha (0.7f), 16.0f);
    auto r = b.reduced (22.0f, 18.0f);

    if (st.showWheel)
    {
        // A little brush wheel, so the gesture has a face.
        const auto c = juce::Point<float> (r.getRight() - 46.0f, r.getY() + 46.0f);
        const int n = voxdaub::numEffects;
        const float w = juce::MathConstants<float>::twoPi / (float) n;
        for (int i = 0; i < n; ++i)
        {
            juce::Path seg;
            seg.addPieSegment (juce::Rectangle<float> (92.0f, 92.0f).withCentre (c), (float) i * w - w * 0.5f + 0.03f,
                               (float) i * w + w * 0.5f - 0.03f, 0.38f);
            fillWithGrain (g, seg, voxdaub::effect (i).colour, 1.2f);
        }
        g.setColour (colours::voidBg);
        g.fillEllipse (juce::Rectangle<float> (30.0f, 30.0f).withCentre (c));
    }

    auto textArea = r.withTrimmedRight (st.showWheel ? 108.0f : 0.0f);
    g.setColour (colours::gold);
    g.setFont (caps (9.5f));
    g.drawText ("STEP " + juce::String (index + 1) + " / " + juce::String ((int) steps.size()), textArea.removeFromTop (16.0f),
                juce::Justification::centredLeft);
    g.setColour (colours::text);
    g.setFont (display (24.0f));
    g.drawText (st.title, textArea.removeFromTop (32.0f), juce::Justification::centredLeft);
    textArea.removeFromTop (4.0f);

    juce::AttributedString text;
    text.append (st.text, body (13.5f), colours::text.withAlpha (0.82f));
    text.setLineSpacing (2.5f);
    text.draw (g, r.withTop (textArea.getY()).withTrimmedBottom (46.0f).withTrimmedRight (st.showWheel ? 112.0f : 0.0f));

    const auto mouse = getMouseXYRelative().toFloat();
    const auto next = nextBounds(), skip = skipBounds();
    const bool last = index == (int) steps.size() - 1;
    g.setColour (colours::accent.brighter (next.contains (mouse) ? 0.25f : 0.0f));
    g.fillRoundedRectangle (next, 6.0f);
    g.setColour (colours::text);
    g.setFont (body (13.5f, true));
    g.drawText (last ? "Start painting" : "Next", next, juce::Justification::centred);

    if (! last)
    {
        g.setColour (skip.contains (mouse) ? colours::text : colours::textDim);
        g.setFont (body (12.5f));
        g.drawText ("Skip tour", skip, juce::Justification::centredLeft);
    }

    // Progress dots.
    for (int i = 0; i < (int) steps.size(); ++i)
    {
        g.setColour (i == index ? colours::gold : colours::border.brighter (0.6f));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ b.getCentreX() - 30.0f + (float) i * 15.0f, next.getCentreY() }));
    }
}

void TourOverlay::mouseDown (const juce::MouseEvent& e)
{
    const bool last = index == (int) steps.size() - 1;
    if (! last && skipBounds().contains (e.position))
    {
        finish();
        return;
    }
    if (last)
    {
        finish();
        return;
    }
    ++index;
    repaint();
}

//==============================================================================
Main::Main (VoxDaubProcessor& p) : vox (p)
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (false);

    brush.onClick = [this]
    {
        const auto at = canvas.getBounds().toFloat().getCentre();
        pie.open (at, 0, vox.getActiveEffect(), false);
        pie.grabKeyboardFocus();
    };
    addAndMakeVisible (brush);
    brush.setTooltip ("Current brush: click (or right-click on the take) for the brush wheel");

    addAndMakeVisible (canvas);
    addAndMakeVisible (inspector);
    addAndMakeVisible (tempo);
    for (auto* b : { &undo, &redo, &help, &capture, &play, &clearAll, &zoomOut, &zoomIn, &zoomFit, &folder })
        addAndMakeVisible (b);
    addAndMakeVisible (dragStems);

    outKnob = std::make_unique<ParamKnob> (outputDef);
    outKnob->colour = colours::gold;
    if (auto* prm = vox.apvts.getParameter (ParamIDs::output))
    {
        outKnob->onGestureStart = [prm] { prm->beginChangeGesture(); };
        outKnob->onGestureEnd = [prm] { prm->endChangeGesture(); };
        outKnob->onChange = [prm] (float v) { prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    }
    addAndMakeVisible (*outKnob);

    addChildComponent (tour);
    tour.onFinished = [this]
    {
        settings().setValue ("tourDone", true);
        settings().saveIfNeeded();
        canvas.grabKeyboardFocus();
    };
    addAndMakeVisible (pie);
    pie.setVisible (true);

    capture.accent = colours::record;
    play.accent = colours::accent;
    play.filled = true;
    zoomOut.setTooltip ("Zoom out");
    zoomIn.setTooltip ("Zoom in");
    zoomFit.setTooltip ("Fit the take");
    folder.setTooltip ("Open the export folder");
    capture.setTooltip ("Capture a take from your DAW transport (up to 3 minutes)");
    play.setTooltip ("Preview the painted take — follows the DAW transport while it plays");
    clearAll.setTooltip ("Remove every stroke from the canvas");
    undo.setTooltip ("Undo (Ctrl+Z)");
    redo.setTooltip ("Redo (Shift+Ctrl+Z)");
    brush.setTooltip ("Current brush — click to open the brush wheel");
    dragStems.setTooltip ("Drag into your DAW, or click to save: one WAV per effect, aligned to the bar line");
    outKnob->setTooltip ("Output level of the exported stems");

    undo.onClick = [this] { vox.undo(); };
    redo.onClick = [this] { vox.redo(); };
    help.onClick = [this] { startTour(); };
    help.setTooltip ("Show the tour again");
    capture.onClick = [this] { vox.toggleCapture(); };
    play.onClick = [this] { togglePlay(); };
    clearAll.onClick = [this] { if (! vox.getRegions().empty()) { vox.beginEdit(); vox.clearRegions(); showStatus (theme::u8 ("Canvas cleared  \xc2\xb7  Cmd Z brings it back")); } };
    zoomOut.onClick = [this] { canvas.zoomBy (1.0 / 1.6); };
    zoomIn.onClick = [this] { canvas.zoomBy (1.6); };
    zoomFit.onClick = [this] { canvas.fitAll(); };
    folder.onClick = []
    {
        auto root = VoxDaubProcessor::getExportRoot();
        root.createDirectory();
        root.startAsProcess();
    };

    dragStems.exportFiles = [this] { return vox.exportStems(); };
    dragStems.onExported = [this] (const auto& r, bool dragged) { handleExport (r, dragged); };
    inspector.onExported = [this] (const auto& r, bool dragged) { handleExport (r, dragged); };
    inspector.onStatus = [this] (const juce::String& s) { showStatus (s); };

    canvas.onHint = [this] (const juce::String& h) { hint = h; repaint (0, 500, designW, 50); };
    canvas.onPlayToggle = [this] { togglePlay(); };

    pie.onPick = [this] (int effect, int target)
    {
        if (const auto* r = vox.findRegion (target))
        {
            if (r->effect != effect)
            {
                vox.beginEdit();
                auto copy = *r;
                copy.effect = effect;
                copy.values = vox.getDefaults (effect);
                vox.updateRegion (copy);
                canvas.burst (target);
            }
            vox.setSelectedId (target);
        }
        else
        {
            vox.setSelectedId (0);
        }
        vox.setActiveEffect (effect);
        canvas.grabKeyboardFocus();
    };

    voidTexture = makeVoidTexture (designW, designH);
    setSize (designW, designH);
    refresh();

    if (tourAutoStart() && ! settings().getBoolValue ("tourDone", false))
        startTour();
}

juce::PropertiesFile& Main::settings()
{
    static std::unique_ptr<juce::PropertiesFile> file = []
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "VoxDaub";
        o.folderName = "VoxDaub";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        return std::make_unique<juce::PropertiesFile> (o);
    }();
    return *file;
}

void Main::startTour()
{
    pie.close();
    tour.setBounds (getLocalBounds());
    tour.start ({
        { capture.getBounds().toFloat(), "Capture a take",
          "Arm Capture, then press play in your DAW. Stopping the transport ends the take. Your live signal always passes through untouched." },
        { canvas.getBounds().toFloat(), "Paint on the voice",
          "Drag across the take to paint the current brush, or click a word to paint exactly that word. Drag a stroke's ends to change its length, its body to move it." },
        { canvas.getBounds().toFloat(), "Effects live in the wheel",
          "Once there's a take, right-click on it (or click and hold) to open the brush wheel. Pick a colour to change brush; open it over a stroke to recolour that stroke. Keys 1-9 and 0 switch brush too, and [ ] step through them all.", true },
        { inspector.getBounds().toFloat(), "Shape each stroke",
          "Every stroke keeps its own settings. With no stroke selected, these knobs set the defaults for the current brush. Double-click a stroke to hear it." },
        { dragStems.getBounds().toFloat(), "Stems out",
          "Drag into your DAW: one WAV per effect, all the same length, starting on a bar (the footer says which). Space plays, Del removes a stroke, Cmd Z undoes." },
    });
}

void Main::resized()
{
    constexpr int m = 20;
    auto header = juce::Rectangle<int> (m, 16, designW - 2 * m, 44);
    help.setBounds (header.removeFromRight (36).withSizeKeepingCentre (36, 36));
    header.removeFromRight (8);
    outKnob->setBounds (header.removeFromRight (64).withY (6).withHeight (64));
    header.removeFromRight (10);
    redo.setBounds (header.removeFromRight (36).withSizeKeepingCentre (36, 36));
    header.removeFromRight (6);
    undo.setBounds (header.removeFromRight (36).withSizeKeepingCentre (36, 36));
    header.removeFromRight (12);
    tempo.setBounds (header.removeFromRight (118).withSizeKeepingCentre (118, 36));
    header.removeFromRight (12);
    brush.setBounds (header.removeFromRight (190).withSizeKeepingCentre (190, 40));

    canvas.setBounds (m, 80, designW - 2 * m, 412);

    auto t = juce::Rectangle<int> (m, 504, designW - 2 * m, 40);
    capture.setBounds (t.removeFromLeft (124));
    t.removeFromLeft (8);
    play.setBounds (t.removeFromLeft (104));
    t.removeFromLeft (8);
    clearAll.setBounds (t.removeFromLeft (118));
    t.removeFromLeft (14);
    zoomOut.setBounds (t.removeFromLeft (40));
    t.removeFromLeft (6);
    zoomIn.setBounds (t.removeFromLeft (40));
    t.removeFromLeft (6);
    zoomFit.setBounds (t.removeFromLeft (40));
    dragStems.setBounds (t.removeFromRight (278));
    t.removeFromRight (8);
    folder.setBounds (t.removeFromRight (40));

    inspector.setBounds (m, 556, designW - 2 * m, 160);
    tour.setBounds (getLocalBounds());
    pie.setBounds (getLocalBounds());
}

void Main::paint (juce::Graphics& g)
{
    g.drawImageAt (voidTexture, 0, 0);

    // Header band.
    g.setColour (colours::panel);
    g.fillRect (0.0f, 0.0f, (float) designW, 68.0f);
    g.setColour (colours::border);
    g.fillRect (0.0f, 67.0f, (float) designW, 1.0f);

    // Logo: the VoxDaub mark (a V of voice with a daub of paint) and the wordmark.
    drawLogo (g, { 24.0f, 15.0f, 40.0f, 40.0f });
    g.setColour (colours::text);
    g.setFont (display (32.0f));
    g.drawText ("VOX", juce::Rectangle<float> (74.0f, 12.0f, 120.0f, 36.0f), juce::Justification::centredLeft);
    const float voxW = juce::GlyphArrangement::getStringWidth (display (32.0f), "VOX");
    g.setColour (colours::cadmiumBright.brighter (0.2f));
    g.setFont (display (32.0f, false));
    g.drawText ("DAUB", juce::Rectangle<float> (78.0f + voxW, 12.0f, 140.0f, 36.0f), juce::Justification::centredLeft);
    g.setColour (colours::gold.withAlpha (0.85f));
    g.setFont (caps (8.5f));
    g.drawText (theme::u8 ("VOCAL PIGMENT FX  \xc2\xb7  PAINT  \xc2\xb7  RENDER  \xc2\xb7  STEMS"), juce::Rectangle<float> (75.0f, 45.0f, 320.0f, 14.0f),
                juce::Justification::centredLeft);

    // Transport hint.
    auto hintArea = juce::Rectangle<float> (482.0f, 504.0f, 290.0f, 40.0f);
    g.setColour (colours::textDim);
    g.setFont (body (12.0f));
    g.drawFittedText (hint.isNotEmpty() ? hint : juce::String ("Right-click or hold on the take to choose an effect"),
                      hintArea.toNearestInt(), juce::Justification::centredRight, 2);

    // Footer band — 12 px clear of the inspector card, matching the other gaps.
    g.setColour (colours::panel);
    g.fillRect (0.0f, 728.0f, (float) designW, 32.0f);
    g.setColour (colours::border);
    g.fillRect (0.0f, 728.0f, (float) designW, 1.0f);

    // Footer.
    auto footer = juce::Rectangle<float> (22.0f, 732.0f, (float) designW - 44.0f, 22.0f);
    const int len = vox.getCaptureLength();
    juce::String left;
    if (len > 0)
    {
        int stems = 0;
        for (int e = 0; e < voxdaub::numEffects; ++e)
            stems += vox.countRegions (e) > 0 ? 1 : 0;
        left << "TAKE " << formatTime (len / vox.getSampleRate()) << theme::u8 ("   \xc2\xb7   ") << (int) vox.getRegions().size()
             << (vox.getRegions().size() == 1 ? " STROKE" : " STROKES") << theme::u8 ("   \xc2\xb7   ") << stems << (stems == 1 ? " STEM" : " STEMS");
    }
    else
    {
        left = "NO TAKE YET";
    }
    left << theme::u8 ("   \xc2\xb7   ") << vox.getTimeSigNumerator() << "/" << vox.getTimeSigDenominator();

    g.setColour (colours::textDim);
    g.setFont (mono (10.5f));
    g.drawText (left, footer, juce::Justification::centredLeft);

    const bool showStatus = status.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime < 5000;
    g.setColour (showStatus ? colours::text : colours::gold);
    g.setFont (mono (11.0f, true));
    g.drawText (showStatus ? status : vox.describeDrop(), footer, juce::Justification::centredRight);

    g.setColour (colours::textDim.withAlpha (0.5f));
    g.setFont (caps (8.5f));
    g.drawText (juce::String ("VOXDAUB ") + JucePlugin_VersionString, footer, juce::Justification::centred);
}

void Main::showStatus (const juce::String& s)
{
    status = s;
    statusTime = juce::Time::getMillisecondCounter();
    repaint();
}

void Main::togglePlay()
{
    if (vox.isPlaying() && ! vox.isPlayingRegion())
        vox.stopPlayback();
    else
        vox.playAll (canvas.getCursorSample());
}

void Main::handleExport (const VoxDaubProcessor::ExportResult& r, bool dragged)
{
    if (r.files.isEmpty())
    {
        showStatus ("Nothing to export yet: paint a stroke first");
        return;
    }

    juce::String s;
    s << r.files.size() << (r.files.size() == 1 ? " file" : " files") << (dragged ? " dragged" : " saved");
    if (r.dropText.isNotEmpty())
        s << theme::u8 ("  \xc2\xb7  ") << r.dropText;
    showStatus (s);
}

void Main::refresh()
{
    canvas.refresh();
    inspector.refresh();
    brush.repaint();

    undo.setEnabled (vox.canUndo());
    redo.setEnabled (vox.canRedo());
    clearAll.setEnabled (! vox.getRegions().empty());
    dragStems.setEnabled (! vox.getRegions().empty());

    dragStems.dots.clear();
    for (const auto& def : voxdaub::effects())
        if (vox.countRegions (def.id) > 0)
            dragStems.dots.push_back (def.colour);
    dragStems.repaint();

    if (auto* prm = vox.apvts.getParameter (ParamIDs::output))
        if (! outKnob->isDragging())
            outKnob->setValue (prm->convertFrom0to1 (prm->getValue()), false);

    tempo.repaint();
    repaint();
}

void Main::tick()
{
    vox.renderIfNeeded();

    const auto state = vox.getCaptureState();
    capture.accent = state == VoxDaubProcessor::CaptureState::recording ? colours::record
                   : state == VoxDaubProcessor::CaptureState::armed     ? colours::accent
                                                                        : colours::record;
    capture.lit = state != VoxDaubProcessor::CaptureState::idle;
    capture.blink = state == VoxDaubProcessor::CaptureState::armed;
    capture.label = state == VoxDaubProcessor::CaptureState::recording ? "Stop" : state == VoxDaubProcessor::CaptureState::armed ? "Armed" : "Capture";
    capture.repaint();

    const bool playingAll = vox.isPlaying() && ! vox.isPlayingRegion();
    if (play.lit != playingAll)
    {
        play.lit = playingAll;
        play.label = playingAll ? "Stop" : "Play";
        play.repaint();
    }

    const bool live = state != VoxDaubProcessor::CaptureState::idle || vox.isPlaying();
    if (vox.getVersion() != lastVersion || live)
    {
        lastVersion = vox.getVersion();
        refresh();
    }
    else if (status.isNotEmpty() && juce::Time::getMillisecondCounter() - statusTime > 5000)
    {
        status.clear();
        repaint();
    }
}

} // namespace ui

//==============================================================================
VoxDaubEditor::VoxDaubEditor (VoxDaubProcessor& p) : AudioProcessorEditor (p), vox (p)
{
    addAndMakeVisible (main);
    setResizable (true, true);
    setResizeLimits (840, 532, 1920, 1216);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) ui::Main::designW / ui::Main::designH);

    // Vector UI: every widget is drawn in design coordinates and scaled by an affine transform,
    // so any size in the limits stays crisp. Remember the last size across sessions.
    const auto& s = ui::Main::settings();
    const int w = juce::jlimit (840, 1920, s.getIntValue ("editorWidth", ui::Main::designW));
    const int h = juce::jlimit (532, 1216, s.getIntValue ("editorHeight", ui::Main::designH));
    setSize (w, h);
    setWantsKeyboardFocus (false);
    startTimerHz (30);
}

VoxDaubEditor::~VoxDaubEditor()
{
    main.setLookAndFeel (nullptr);
}

void VoxDaubEditor::resized()
{
    const float scale = (float) getWidth() / (float) ui::Main::designW;
    main.setTransform (juce::AffineTransform::scale (scale));
    main.setBounds (0, 0, ui::Main::designW, ui::Main::designH);

    if (isVisible() && getWidth() > 0)
    {
        auto& s = ui::Main::settings();
        if (s.getIntValue ("editorWidth", 0) != getWidth() || s.getIntValue ("editorHeight", 0) != getHeight())
        {
            s.setValue ("editorWidth", getWidth());
            s.setValue ("editorHeight", getHeight());
            s.saveIfNeeded();
        }
    }
}

void VoxDaubEditor::timerCallback()
{
    main.tick();
}
