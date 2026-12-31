#include "Theme.h"

namespace theme
{

namespace
{
    const juce::StringArray& installedFamilies()
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        return all;
    }

    juce::String pickFamily (std::initializer_list<const char*> wanted, const juce::String& fallback)
    {
        for (auto* w : wanted)
            if (installedFamilies().contains (w))
                return juce::String (w);
        return fallback;
    }

    juce::Font named (const juce::String& family, const juce::String& style, float h)
    {
        return juce::Font (juce::FontOptions (family, style, h));
    }

    float hashNoise (int x, int y, int seed)
    {
        juce::uint32 h = (juce::uint32) (x * 374761393 + y * 668265263 + seed * 2147483647);
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    }

    // Smooth value noise in 0..1 at a coarse scale.
    float valueNoise (float x, float y, int seed)
    {
        const int xi = (int) std::floor (x), yi = (int) std::floor (y);
        const float fx = x - (float) xi, fy = y - (float) yi;
        const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
        const float a = hashNoise (xi, yi, seed), b = hashNoise (xi + 1, yi, seed);
        const float c = hashNoise (xi, yi + 1, seed), d = hashNoise (xi + 1, yi + 1, seed);
        return juce::jmap (sy, juce::jmap (sx, a, b), juce::jmap (sx, c, d));
    }
}

juce::Font display (float height, bool heavy)
{
    static const auto fam = pickFamily ({ "Segoe UI", "Avenir Next", "Helvetica Neue" }, juce::Font::getDefaultSansSerifFontName());
    return named (fam, heavy ? "Bold" : "Regular", height * 1.10f);
}

juce::Font body (float height, bool bold)
{
    static const auto fam = pickFamily ({ "Segoe UI", "Avenir Next", "Helvetica Neue" }, juce::Font::getDefaultSansSerifFontName());
    return named (fam, bold ? "Bold" : "Regular", height * 1.14f);
}

juce::Font mono (float height, bool bold)
{
    static const auto fam = pickFamily ({ "Consolas", "Menlo", "Courier New" }, juce::Font::getDefaultMonospacedFontName());
    return named (fam, bold ? "Bold" : "Regular", height * 1.12f);
}

juce::Font caps (float height)
{
    static const auto fam = pickFamily ({ "Segoe UI", "Avenir Next", "Helvetica Neue" }, juce::Font::getDefaultSansSerifFontName());
    return named (fam, "Bold", height * 1.20f).withExtraKerningFactor (0.10f);
}

//==============================================================================
const juce::Image& grain()
{
    // Flat vector-style theme: no grain overlay.
    static const juce::Image img (juce::Image::ARGB, 1, 1, true);
    return img;
}

void fillWithGrain (juce::Graphics& g, const juce::Path& path, juce::Colour colour, float)
{
    g.setColour (colour);
    g.fillPath (path);
}

juce::Image makeCanvasTexture (int w, int h, int)
{
    juce::Image im (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Graphics g (im);
    g.fillAll (colours::canvas);
    return im;
}

juce::Image makeVoidTexture (int w, int h)
{
    juce::Image im (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Graphics g (im);
    g.fillAll (colours::voidBg);
    return im;
}

//==============================================================================
juce::Path pigmentBlob (juce::Rectangle<float> area, int, float)
{
    // A clean vector chip rather than a painted dab.
    juce::Path p;
    p.addRoundedRectangle (area, juce::jmin (area.getWidth(), area.getHeight()) * 0.20f);
    return p;
}

void drawGlyph (juce::Graphics& g, int id, juce::Rectangle<float> r, juce::Colour c, float t)
{
    g.setColour (c);
    const juce::PathStrokeType stroke (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();

    switch (id)
    {
        case 0: // backverb: bars swelling into the word
            for (int i = 0; i < 5; ++i)
            {
                const float bh = h * (0.18f + 0.82f * std::pow ((float) (i + 1) / 5.0f, 1.6f));
                p.startNewSubPath (x + w * (0.1f + 0.2f * (float) i), y + h - bh);
                p.lineTo (x + w * (0.1f + 0.2f * (float) i), y + h);
            }
            break;

        case 1: // stutter: repeats, then the word
            for (int i = 0; i < 4; ++i)
            {
                p.startNewSubPath (x + w * (0.08f + 0.16f * (float) i), y + h * 0.35f);
                p.lineTo (x + w * (0.08f + 0.16f * (float) i), y + h * 0.65f);
            }
            p.startNewSubPath (x + w * 0.86f, y);
            p.lineTo (x + w * 0.86f, y + h);
            break;

        case 2: // throw: a dot and its echoes
            g.fillEllipse (x, y + h * 0.5f - t * 1.6f, t * 3.2f, t * 3.2f);
            for (int i = 1; i <= 3; ++i)
            {
                const float rr = w * 0.27f * (float) i;
                p.addCentredArc (x + t * 1.6f, y + h * 0.5f, rr, rr * 1.1f, 0.0f,
                                 juce::MathConstants<float>::pi * 0.28f, juce::MathConstants<float>::pi * 0.72f, true);
            }
            break;

        case 3: // abyss: falling chevrons
            for (int i = 0; i < 2; ++i)
            {
                const float yy = y + h * (0.12f + 0.38f * (float) i);
                p.startNewSubPath (x + w * 0.12f, yy);
                p.lineTo (x + w * 0.5f, yy + h * 0.36f);
                p.lineTo (x + w * 0.88f, yy);
            }
            break;

        case 4: // halo: ring over a rising chevron
            p.addEllipse (x + w * 0.22f, y, w * 0.56f, h * 0.26f);
            p.startNewSubPath (x + w * 0.14f, y + h * 0.95f);
            p.lineTo (x + w * 0.5f, y + h * 0.5f);
            p.lineTo (x + w * 0.86f, y + h * 0.95f);
            break;

        case 5: // reverse: arrow running backwards
            p.addCentredArc (x + w * 0.55f, y + h * 0.55f, w * 0.36f, h * 0.36f, 0.0f,
                             -juce::MathConstants<float>::pi * 0.1f, juce::MathConstants<float>::pi * 1.45f, true);
            p.startNewSubPath (x + w * 0.08f, y + h * 0.22f);
            p.lineTo (x + w * 0.22f, y + h * 0.5f);
            p.lineTo (x + w * 0.44f, y + h * 0.3f);
            break;

        case 6: // radio: band-limited square wave
            p.startNewSubPath (x, y + h * 0.5f);
            for (int i = 0; i < 4; ++i)
            {
                const float x0 = x + w * 0.25f * (float) i;
                const float yy = i % 2 == 0 ? y + h * 0.15f : y + h * 0.85f;
                p.lineTo (x0, yy);
                p.lineTo (x0 + w * 0.25f, yy);
            }
            p.lineTo (x + w, y + h * 0.5f);
            break;

        case 7: // tape stop: a wave running out of speed
        {
            p.startNewSubPath (x, y + h * 0.5f);
            for (int i = 1; i <= 40; ++i)
            {
                const float tt = (float) i / 40.0f;
                const float phase = 14.0f * (tt - 0.5f * tt * tt);
                p.lineTo (x + w * tt, y + h * 0.5f - std::sin (phase) * h * 0.42f * (1.0f - tt * 0.6f));
            }
            break;
        }

        case 8: // chop: a word sliced on a grid
            for (int i = 0; i < 5; ++i)
            {
                const float cx = x + w * (0.1f + 0.2f * (float) i);
                const float half = i % 2 == 0 ? h * 0.44f : h * 0.2f;
                p.startNewSubPath (cx, y + h * 0.5f - half);
                p.lineTo (cx, y + h * 0.5f + half);
            }
            break;

        case 9: // dirt: a waveform gone furry
            p.startNewSubPath (x, y + h * 0.5f);
            for (int i = 1; i <= 14; ++i)
            {
                const float tt = (float) i / 14.0f;
                const float sp = i % 2 == 0 ? 1.0f : -1.0f;
                p.lineTo (x + w * tt, y + h * (0.5f - sp * (0.12f + 0.3f * tt)));
            }
            break;

        case 10: // doubler: two voices side by side
            for (int v = 0; v < 2; ++v)
            {
                const float yy = y + h * (v == 0 ? 0.33f : 0.67f);
                p.startNewSubPath (x, yy + std::sin ((v == 0 ? 0.0f : 0.9f)) * h * 0.12f);
                for (int i = 1; i <= 24; ++i)
                {
                    const float tt = (float) i / 24.0f;
                    p.lineTo (x + w * tt, yy + std::sin (juce::MathConstants<float>::twoPi * (tt * 2.0f + (v == 0 ? 0.0f : 0.22f))) * h * 0.13f);
                }
            }
            break;

        default:
            break;
    }

    g.strokePath (p, stroke);
}

void drawLogo (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float w = r.getWidth(), h = r.getHeight();
    const float x = r.getX(), y = r.getY();
    const float m = juce::jmin (w, h);

    g.setColour (colours::cadmium);
    g.fillRoundedRectangle (r, m * 0.20f);

    // The V: a voice, drawn as one calligraphic stroke.
    juce::Path v;
    v.startNewSubPath (x + w * 0.25f, y + h * 0.26f);
    v.lineTo (x + w * 0.50f, y + h * 0.70f);
    v.lineTo (x + w * 0.75f, y + h * 0.26f);
    g.setColour (juce::Colours::white);
    g.strokePath (v, juce::PathStrokeType (m * 0.125f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // The daub: a drop of green paint sitting on its point.
    const float d = m * 0.20f;
    g.setColour (colours::accent);
    g.fillRoundedRectangle (juce::Rectangle<float> (d, d).withCentre ({ x + w * 0.50f, y + h * 0.70f }), d * 0.32f);
}

void drawIcon (juce::Graphics& g, Icon icon, juce::Rectangle<float> r, juce::Colour c, float t)
{
    g.setColour (c);
    const juce::PathStrokeType stroke (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    const auto ctr = r.getCentre();

    switch (icon)
    {
        case Icon::record: g.fillEllipse (r.reduced (w * 0.18f)); return;
        case Icon::play:
            p.addTriangle (x + w * 0.22f, y + h * 0.12f, x + w * 0.22f, y + h * 0.88f, x + w * 0.9f, ctr.y);
            g.fillPath (p);
            return;
        case Icon::stop: g.fillRoundedRectangle (r.reduced (w * 0.2f), 2.0f); return;
        case Icon::clear:
            p.startNewSubPath (x + w * 0.2f, y + h * 0.28f); p.lineTo (x + w * 0.8f, y + h * 0.28f);
            p.startNewSubPath (x + w * 0.4f, y + h * 0.28f); p.lineTo (x + w * 0.42f, y + h * 0.14f);
            p.lineTo (x + w * 0.58f, y + h * 0.14f); p.lineTo (x + w * 0.6f, y + h * 0.28f);
            p.startNewSubPath (x + w * 0.28f, y + h * 0.28f); p.lineTo (x + w * 0.33f, y + h * 0.88f);
            p.lineTo (x + w * 0.67f, y + h * 0.88f); p.lineTo (x + w * 0.72f, y + h * 0.28f);
            break;
        case Icon::trash:
            drawIcon (g, Icon::clear, r, c, t);
            return;
        case Icon::minus: p.startNewSubPath (x + w * 0.2f, ctr.y); p.lineTo (x + w * 0.8f, ctr.y); break;
        case Icon::plus:
            p.startNewSubPath (x + w * 0.2f, ctr.y); p.lineTo (x + w * 0.8f, ctr.y);
            p.startNewSubPath (ctr.x, y + h * 0.2f); p.lineTo (ctr.x, y + h * 0.8f);
            break;
        case Icon::fit:
            for (int i = 0; i < 4; ++i)
            {
                const float sx = i % 2 == 0 ? 1.0f : -1.0f, sy = i < 2 ? 1.0f : -1.0f;
                const float cx = ctr.x - sx * w * 0.32f, cy = ctr.y - sy * h * 0.32f;
                p.startNewSubPath (cx + sx * w * 0.2f, cy); p.lineTo (cx, cy); p.lineTo (cx, cy + sy * h * 0.2f);
            }
            break;
        case Icon::undo:
        case Icon::redo:
        {
            const float s = icon == Icon::undo ? 1.0f : -1.0f;
            p.addCentredArc (ctr.x, ctr.y + h * 0.08f, w * 0.32f, h * 0.3f, 0.0f,
                             s * -juce::MathConstants<float>::pi * 0.55f, s * juce::MathConstants<float>::pi * 0.7f, true);
            const float ax = ctr.x - s * w * 0.32f, ay = ctr.y - h * 0.05f;
            p.startNewSubPath (ax - s * w * 0.02f, ay - h * 0.26f); p.lineTo (ax, ay); p.lineTo (ax + s * w * 0.26f, ay - h * 0.06f);
            break;
        }
        case Icon::help:
            g.setFont (body (h * 0.95f, true));
            g.drawText ("?", r, juce::Justification::centred);
            return;
        case Icon::folder:
            p.startNewSubPath (x + w * 0.1f, y + h * 0.25f); p.lineTo (x + w * 0.4f, y + h * 0.25f);
            p.lineTo (x + w * 0.5f, y + h * 0.36f); p.lineTo (x + w * 0.9f, y + h * 0.36f);
            p.lineTo (x + w * 0.9f, y + h * 0.82f); p.lineTo (x + w * 0.1f, y + h * 0.82f); p.closeSubPath();
            break;
        case Icon::drag:
            p.startNewSubPath (ctr.x, y + h * 0.66f); p.lineTo (ctr.x, y + h * 0.1f);
            p.startNewSubPath (ctr.x - w * 0.22f, y + h * 0.32f); p.lineTo (ctr.x, y + h * 0.1f); p.lineTo (ctr.x + w * 0.22f, y + h * 0.32f);
            p.startNewSubPath (x + w * 0.12f, y + h * 0.6f); p.lineTo (x + w * 0.12f, y + h * 0.9f);
            p.lineTo (x + w * 0.88f, y + h * 0.9f); p.lineTo (x + w * 0.88f, y + h * 0.6f);
            break;
        case Icon::duplicate:
            p.addRoundedRectangle (x + w * 0.12f, y + h * 0.3f, w * 0.56f, h * 0.56f, 2.0f);
            p.startNewSubPath (x + w * 0.32f, y + h * 0.3f); p.lineTo (x + w * 0.32f, y + h * 0.12f);
            p.lineTo (x + w * 0.88f, y + h * 0.12f); p.lineTo (x + w * 0.88f, y + h * 0.68f); p.lineTo (x + w * 0.68f, y + h * 0.68f);
            break;
        case Icon::speaker:
            p.startNewSubPath (x + w * 0.1f, y + h * 0.38f); p.lineTo (x + w * 0.3f, y + h * 0.38f);
            p.lineTo (x + w * 0.55f, y + h * 0.15f); p.lineTo (x + w * 0.55f, y + h * 0.85f);
            p.lineTo (x + w * 0.3f, y + h * 0.62f); p.lineTo (x + w * 0.1f, y + h * 0.62f); p.closeSubPath();
            p.addCentredArc (x + w * 0.55f, ctr.y, w * 0.22f, h * 0.22f, 0.0f, 0.6f, 2.5f, true);
            p.addCentredArc (x + w * 0.55f, ctr.y, w * 0.38f, h * 0.38f, 0.0f, 0.6f, 2.5f, true);
            break;
        case Icon::chevron:
            p.startNewSubPath (x + w * 0.2f, y + h * 0.38f); p.lineTo (ctr.x, y + h * 0.64f); p.lineTo (x + w * 0.8f, y + h * 0.38f);
            break;
        case Icon::close:
            p.startNewSubPath (x + w * 0.25f, y + h * 0.25f); p.lineTo (x + w * 0.75f, y + h * 0.75f);
            p.startNewSubPath (x + w * 0.75f, y + h * 0.25f); p.lineTo (x + w * 0.25f, y + h * 0.75f);
            break;
    }

    g.strokePath (p, stroke);
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, colours::panel);
    setColour (juce::PopupMenu::textColourId, colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::cadmium);
    setColour (juce::PopupMenu::highlightedTextColourId, colours::text);
    setColour (juce::TextEditor::backgroundColourId, colours::panel);
    setColour (juce::TextEditor::textColourId, colours::text);
    setColour (juce::TooltipWindow::backgroundColourId, colours::panelHi);
    setColour (juce::TooltipWindow::textColourId, colours::text);
}

void LookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
{
    g.setColour ((isMouseOver || isMouseDragging) ? colours::accent : colours::gold.withAlpha (0.55f));
    for (int i = 0; i < 3; ++i)
    {
        const float d = 4.0f * (float) (i + 1) + 3.0f;
        g.drawLine ((float) w - d, (float) h - 2.5f, (float) w - 2.5f, (float) h - d, 1.6f);
    }
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (colours::panel);
    g.setTiledImageFill (grain(), 0, 0, 0.5f);
    g.fillAll();
    g.setColour (colours::border.brighter (0.3f));
    g.drawRect (0, 0, w, h, 1);
}

void LookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                     bool isHighlighted, bool isTicked, bool, const juce::String& text,
                                     const juce::String&, const juce::Drawable*, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (colours::border);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    auto r = area.reduced (4, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (colours::cadmium);
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
    }

    if (isTicked)
    {
        g.setColour (colours::gold);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ (float) r.getX() + 10.0f, (float) r.getCentreY() }));
    }

    g.setColour (textColour != nullptr ? *textColour : (isActive ? colours::text : colours::textDim));
    g.setFont (getPopupMenuFont());
    g.drawText (text, r.withTrimmedLeft (22), juce::Justification::centredLeft);
}

} // namespace theme
