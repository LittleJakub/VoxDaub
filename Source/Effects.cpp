#include "Effects.h"
#include "DSP.h"

namespace voxdaub
{

namespace
{
    const juce::StringArray noteLengths  { "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" };
    const juce::StringArray stutterRates { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64" };
    const juce::StringArray throwTimes   { "1/16", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1 Bar" };
    const juce::StringArray chopRates    { "1/8", "1/16", "1/16T", "1/32" };
    const juce::StringArray intervals    { "+3", "+4", "+5", "+7", "+12", "+19", "+24" };

    juce::StringArray counts (int from, int to)
    {
        juce::StringArray s;
        for (int i = from; i <= to; ++i)
            s.add (juce::String (i));
        return s;
    }

    ParamDef unit (const char* key, const char* label, float def)
    {
        return { key, label, 0.0f, 1.0f, def, 0.0f, Fmt::percent, {} };
    }

    ParamDef level (float def)
    {
        return { "level", "Level", -24.0f, 6.0f, def, 0.0f, Fmt::decibels, {} };
    }

    ParamDef choice (const char* key, const char* label, const juce::StringArray& items, int def)
    {
        return { key, label, 0.0f, (float) (items.size() - 1), (float) def, 0.0f, Fmt::choice, items };
    }

    float val (const Region& r, int index)
    {
        return effect (r.effect).params[(size_t) index].clamp (r.values[(size_t) index]);
    }

    int idx (const Region& r, int index)
    {
        return juce::roundToInt (val (r, index));
    }

    juce::AudioBuffer<float> copyWord (const juce::AudioBuffer<float>& take, int takeLength, const Region& r, double sr)
    {
        const int start = juce::jlimit (0, takeLength, r.start);
        const int len = juce::jlimit (0, takeLength, r.end) - start;
        juce::AudioBuffer<float> word (2, juce::jmax (0, len));
        if (len <= 0)
            return word;

        for (int ch = 0; ch < 2; ++ch)
            word.copyFrom (ch, 0, take, juce::jmin (ch, take.getNumChannels() - 1), start, len);

        // Tiny edge fades so a stroke cut mid-waveform never clicks.
        const int edge = juce::jmin (len / 4, (int) (0.003 * sr));
        if (edge > 0)
        {
            vdx::fade (word, 0, edge, true);
            vdx::fade (word, len - edge, edge, false);
        }
        return word;
    }

    juce::AudioBuffer<float> mono (const juce::AudioBuffer<float>& b)
    {
        juce::AudioBuffer<float> m (1, b.getNumSamples());
        m.clear();
        m.addFrom (0, 0, b, 0, 0, b.getNumSamples(), 0.5f);
        m.addFrom (0, 0, b, juce::jmin (1, b.getNumChannels() - 1), 0, b.getNumSamples(), 0.5f);
        return m;
    }

    // Two pitched voices spread across the stereo field.
    juce::AudioBuffer<float> pitchedPair (const juce::AudioBuffer<float>& word, double sr, float semis, float detuneCents,
                                          float width, float grainMs)
    {
        const auto m = mono (word);
        const int n = m.getNumSamples();
        juce::AudioBuffer<float> v (2, n), out (2, n);
        vdx::pitchShift (m.getReadPointer (0), v.getWritePointer (0), n, sr, semis + detuneCents * 0.01f, grainMs);
        vdx::pitchShift (m.getReadPointer (0), v.getWritePointer (1), n, sr, semis - detuneCents * 0.01f, grainMs * 1.13f);

        const float a = 0.5f + 0.5f * width, b = 0.5f - 0.5f * width;
        for (int i = 0; i < n; ++i)
        {
            const float v1 = v.getSample (0, i), v2 = v.getSample (1, i);
            out.setSample (0, i, v1 * a + v2 * b);
            out.setSample (1, i, v2 * a + v1 * b);
        }
        return out;
    }

    void filter (juce::AudioBuffer<float>& b, const juce::IIRCoefficients& c)
    {
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            juce::IIRFilter f;
            f.setCoefficients (c);
            f.processSamples (b.getWritePointer (ch), b.getNumSamples());
        }
    }

    juce::AudioBuffer<float> reversed (const juce::AudioBuffer<float>& b)
    {
        juce::AudioBuffer<float> r (b.getNumChannels(), b.getNumSamples());
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                r.setSample (ch, i, b.getSample (ch, b.getNumSamples() - 1 - i));
        return r;
    }
}

//==============================================================================
float ParamDef::clamp (float v) const
{
    v = juce::jlimit (min, max, v);
    return isChoice() ? std::round (v) : v;
}

float ParamDef::toNorm (float v) const
{
    if (centre > min && centre < max)
    {
        juce::NormalisableRange<float> r (min, max);
        r.setSkewForCentre (centre);
        return r.convertTo0to1 (clamp (v));
    }
    return (clamp (v) - min) / (max - min);
}

float ParamDef::fromNorm (float n) const
{
    n = juce::jlimit (0.0f, 1.0f, n);
    if (centre > min && centre < max)
    {
        juce::NormalisableRange<float> r (min, max);
        r.setSkewForCentre (centre);
        return clamp (r.convertFrom0to1 (n));
    }
    return clamp (min + n * (max - min));
}

juce::String ParamDef::format (float v) const
{
    v = clamp (v);
    switch (fmt)
    {
        case Fmt::percent:   return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        case Fmt::decibels:  return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
        case Fmt::seconds:   return juce::String (v, v < 10.0f ? 2 : 1) + " s";
        case Fmt::milliseconds: return juce::String (juce::roundToInt (v)) + " ms";
        case Fmt::hertz:     return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        case Fmt::semitones: return (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
        case Fmt::cents:     return juce::String (juce::roundToInt (v)) + " ct";
        case Fmt::pan:
        {
            const int p = juce::roundToInt (v * 100.0f);
            return p == 0 ? juce::String ("C") : (p < 0 ? "L" : "R") + juce::String (std::abs (p));
        }
        case Fmt::choice:    return choices[juce::roundToInt (v)];
        case Fmt::plain:     return juce::String (v, 2);
    }
    return {};
}

//==============================================================================
const std::vector<EffectDef>& effects()
{
    // Colours: the take itself is painted in cadmium; strokes take rose, gold
    // and a few signal colours that read on raw canvas.
    static const std::vector<EffectDef> list
    {
        { backverb, "Backverb", "swells into the word", juce::Colour (0xffff5d8f), false,
          { choice ("length", "Length", noteLengths, 3),
            { "decay", "Decay", 0.3f, 20.0f, 4.0f, 3.0f, Fmt::seconds, {} },
            unit ("size", "Size", 0.7f),
            { "tone", "Tone", 1000.0f, 20000.0f, 9000.0f, 6000.0f, Fmt::hertz, {} },
            { "sweep", "Sweep", -1.0f, 1.0f, 0.0f, 0.0f, Fmt::pan, {} },
            unit ("tail", "Tail", 0.0f),
            level (0.0f) } },

        { stutter, "Stutter", "repeats before the word", juce::Colour (0xffffdf4d), false,
          { choice ("repeats", "Repeats", counts (1, 16), 3),
            choice ("rate", "Rate", stutterRates, 5),
            { "gate", "Gate", 0.1f, 1.0f, 0.85f, 0.0f, Fmt::percent, {} },
            unit ("fadein", "Fade In", 0.5f),
            unit ("pan", "Pan", 0.3f),
            { "pitch", "Pitch", -12.0f, 12.0f, 0.0f, 0.0f, Fmt::semitones, {} },
            level (0.0f) } },

        { throwFx, "Throw", "echoes after the word", juce::Colour (0xff2ec4de), false,
          { choice ("time", "Time", throwTimes, 3),
            { "feedback", "Feedback", 0.0f, 0.95f, 0.45f, 0.0f, Fmt::percent, {} },
            unit ("tone", "Tone", 0.55f),
            unit ("pingpong", "Ping-pong", 0.7f),
            unit ("reverb", "Reverb", 0.25f),
            level (-3.0f) } },

        { abyss, "Abyss", "deep, dark double", juce::Colour (0xffe5484d), false,
          { { "pitch", "Pitch", -24.0f, 0.0f, -12.0f, 0.0f, Fmt::semitones, {} },
            { "detune", "Detune", 0.0f, 50.0f, 12.0f, 0.0f, Fmt::cents, {} },
            unit ("drive", "Drive", 0.35f),
            unit ("tone", "Tone", 0.45f),
            unit ("width", "Width", 0.5f),
            level (-3.0f) } },

        { halo, "Halo", "a high harmony on top", juce::Colour (0xffa78bfa), false,
          { choice ("interval", "Interval", intervals, 4),
            { "detune", "Detune", 0.0f, 50.0f, 10.0f, 0.0f, Fmt::cents, {} },
            unit ("shimmer", "Shimmer", 0.35f),
            unit ("width", "Width", 0.8f),
            unit ("air", "Air", 0.5f),
            level (-8.0f) } },

        { reverse, "Reverse", "the word, backwards", juce::Colour (0xff3ddc97), false,
          { choice ("position", "Position", { "Before", "On", "After" }, 0),
            unit ("reverb", "Reverb", 0.4f),
            unit ("fade", "Fade", 0.6f),
            { "pan", "Pan", -1.0f, 1.0f, 0.0f, 0.0f, Fmt::pan, {} },
            level (-3.0f) } },

        { radio, "Radio", "lo-fi phone band", juce::Colour (0xffcf6dff), true,
          { unit ("tone", "Tone", 0.45f),
            unit ("drive", "Drive", 0.5f),
            unit ("crush", "Crush", 0.25f),
            unit ("noise", "Noise", 0.2f),
            unit ("width", "Width", 0.0f),
            level (0.0f) } },

        { tapestop, "Tape Stop", "slows to a halt", juce::Colour (0xff8fa1b3), true,
          { choice ("mode", "Mode", { "Stop", "Start" }, 0),
            { "curve", "Curve", 0.3f, 4.0f, 1.2f, 1.0f, Fmt::plain, {} },
            unit ("reverb", "Reverb", 0.15f),
            level (0.0f) } },

        { chop, "Chop", "cuts the word in time", juce::Colour (0xffc3e94a), true,
          { choice ("rate", "Rate", chopRates, 1),
            choice ("mode", "Mode", { "Half", "Triplet", "Flip" }, 0),
            unit ("fade", "Fade", 0.25f),
            level (0.0f) } },

        { dirt, "Dirt", "warm to filthy", juce::Colour (0xffc98a5a), false,
          { unit ("drive", "Drive", 0.45f),
            unit ("tone", "Tone", 0.55f),
            unit ("crush", "Crush", 0.2f),
            level (-3.0f) } },

        { doubler, "Doubler", "two more takes, left and right", juce::Colour (0xffe8ecf3), false,
          { { "detune", "Detune", 0.0f, 30.0f, 10.0f, 0.0f, Fmt::cents, {} },
            { "delay", "Delay", 0.0f, 40.0f, 15.0f, 0.0f, Fmt::milliseconds, {} },
            unit ("width", "Width", 0.8f),
            level (-6.0f) } },
    };
    return list;
}

const EffectDef& effect (int id)
{
    return effects()[(size_t) juce::jlimit (0, (int) numEffects - 1, id)];
}

Values defaultValues (int effectId)
{
    Values v {};
    const auto& def = effect (effectId);
    for (size_t i = 0; i < def.params.size() && i < (size_t) maxParams; ++i)
        v[i] = def.params[i].def;
    return v;
}

//==============================================================================
bool Region::replacesDry() const
{
    if (effect == reverse)
        return idx (*this, 0) == 1; // "On": the reversed word takes the place of the original
    return voxdaub::effect (effect).replacesDry;
}

juce::ValueTree Region::toTree() const
{
    juce::ValueTree t ("Stroke");
    t.setProperty ("id", id, nullptr);
    t.setProperty ("fx", juce::String (voxdaub::effect (effect).name), nullptr);
    t.setProperty ("start", start, nullptr);
    t.setProperty ("end", end, nullptr);
    for (int i = 0; i < maxParams; ++i)
        t.setProperty ("v" + juce::String (i), values[(size_t) i], nullptr);
    return t;
}

Region Region::fromTree (const juce::ValueTree& t)
{
    Region r;
    r.id = t.getProperty ("id", 0);
    const auto name = t.getProperty ("fx").toString();
    for (const auto& e : effects())
        if (name == e.name)
            r.effect = e.id;
    r.start = t.getProperty ("start", 0);
    r.end = t.getProperty ("end", 0);
    r.values = defaultValues (r.effect);
    for (int i = 0; i < maxParams; ++i)
        if (t.hasProperty ("v" + juce::String (i)))
            r.values[(size_t) i] = t.getProperty ("v" + juce::String (i));
    return r;
}

//==============================================================================
juce::uint64 renderHash (const Region& r, const RenderContext& c)
{
    juce::uint64 h = 1469598103934665603ull;
    auto mix = [&h] (const void* data, size_t size)
    {
        const auto* p = static_cast<const juce::uint8*> (data);
        for (size_t i = 0; i < size; ++i)
            h = (h ^ p[i]) * 1099511628211ull;
    };
    mix (&r.effect, sizeof (r.effect));
    mix (&r.start, sizeof (r.start));
    mix (&r.end, sizeof (r.end));
    mix (r.values.data(), sizeof (float) * r.values.size());
    mix (&c.sampleRate, sizeof (double));
    mix (&c.samplesPerBeat, sizeof (double));
    mix (&c.quartersPerBar, sizeof (double));
    return h;
}

Render renderRegion (const Region& r, const juce::AudioBuffer<float>& take, int takeLength, const RenderContext& c)
{
    Render out;
    auto word = copyWord (take, takeLength, r, c.sampleRate);
    const int len = word.getNumSamples();
    if (len < 32)
        return out;

    const double sr = c.sampleRate, beat = c.samplesPerBeat;

    switch (r.effect)
    {
        case backverb:
        {
            const double lengths[] = { 0.25, 0.5, 1.0, 2.0, c.quartersPerBar, c.quartersPerBar * 2.0, c.quartersPerBar * 4.0 };
            const int swell = juce::jmax (64, (int) std::round (lengths[idx (r, 0)] * beat));

            vdx::ReverbSettings rs;
            rs.decaySecs = val (r, 1);
            rs.size      = val (r, 2);
            rs.highCutHz = val (r, 3);
            rs.lowCutHz  = 120.0f;

            vdx::BackverbOptions opt;
            opt.wet = 0.85f;
            opt.dry = 0.0f;           // the word already plays on the user's own track
            opt.chokeAtWord = true;
            opt.panFrom = -val (r, 4);
            opt.panTo   =  val (r, 4);
            opt.tail    =  val (r, 5);
            out.audio = vdx::makeBackverb (word, sr, rs, swell, opt);
            out.offset = -swell;
            break;
        }

        case stutter:
        {
            static constexpr double rates[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0, 0.0625 };
            vdx::StutterSettings st;
            st.repeats     = idx (r, 0) + 1;
            st.stepSamples = rates[idx (r, 1)] * beat;
            st.beatSamples = beat;
            st.gate        = val (r, 2);
            st.fadeIn      = val (r, 3);
            st.pan         = val (r, 4);
            st.pitch       = val (r, 5);

            int leadIn = 0;
            auto full = vdx::makeStutter (word, sr, st, leadIn);
            out.audio.setSize (2, leadIn);
            for (int ch = 0; ch < 2; ++ch)
                out.audio.copyFrom (ch, 0, full, ch, 0, leadIn);
            vdx::fade (out.audio, leadIn - juce::jmin (leadIn / 4, (int) (0.005 * sr)), juce::jmin (leadIn / 4, (int) (0.005 * sr)), false);
            out.offset = -leadIn;
            break;
        }

        case throwFx:
        {
            const double times[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, c.quartersPerBar };
            vdx::ThrowSettings ts;
            ts.delaySamples = times[idx (r, 0)] * beat;
            ts.feedback = val (r, 1);
            ts.tone     = val (r, 2);
            ts.pingPong = val (r, 3);
            ts.reverb   = val (r, 4);
            out.audio = vdx::makeThrow (word, sr, ts);
            break;
        }

        case abyss:
        {
            out.audio = pitchedPair (word, sr, val (r, 0), val (r, 1), val (r, 4), 62.0f);
            const float drive = 1.0f + val (r, 2) * 8.0f, makeup = 1.0f / std::tanh (drive);
            const float peak = juce::jmax (1.0e-4f, vdx::peakOf (out.audio));
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = out.audio.getWritePointer (ch);
                for (int i = 0; i < len; ++i)
                    d[i] = std::tanh (d[i] / peak * drive) * makeup * peak;
            }
            filter (out.audio, juce::IIRCoefficients::makeLowPass (sr, juce::jmin (sr * 0.45, 300.0 * std::pow (40.0, (double) val (r, 3))), 0.7));
            filter (out.audio, juce::IIRCoefficients::makeHighPass (sr, 45.0, 0.7));
            break;
        }

        case halo:
        {
            static constexpr float semis[] = { 3.0f, 4.0f, 5.0f, 7.0f, 12.0f, 19.0f, 24.0f };
            out.audio = pitchedPair (word, sr, semis[idx (r, 0)], val (r, 1), val (r, 3), 32.0f);
            const float air = val (r, 4);
            filter (out.audio, juce::IIRCoefficients::makeHighPass (sr, 180.0 + air * 500.0, 0.7));
            filter (out.audio, juce::IIRCoefficients::makeHighShelf (sr, juce::jmin (sr * 0.4, 6500.0), 0.7, juce::Decibels::decibelsToGain (air * 8.0f)));
            if (val (r, 2) > 0.001f)
                out.audio = vdx::addReverb (out.audio, sr, val (r, 2), 0.9f, 3.5f);
            break;
        }

        case reverse:
        {
            out.audio = reversed (word);
            vdx::fade (out.audio, 0, (int) (len * (0.05f + 0.9f * val (r, 2))), true);
            if (val (r, 1) > 0.001f)
                out.audio = vdx::addReverb (out.audio, sr, val (r, 1), 0.75f, 2.5f);
            vdx::panBuffer (out.audio, val (r, 3));
            const int pos = idx (r, 0);
            out.offset = pos == 0 ? -len : pos == 1 ? 0 : len;
            break;
        }

        case radio:
        {
            out.audio = std::move (word);
            vdx::applyRadio (out.audio, sr, val (r, 0), val (r, 1), val (r, 2), val (r, 3));
            vdx::setWidth (out.audio, val (r, 4));
            break;
        }

        case tapestop:
        {
            out.audio = vdx::makeTapeStop (word, idx (r, 0) == 1, val (r, 1));
            if (val (r, 2) > 0.001f)
                out.audio = vdx::addReverb (out.audio, sr, val (r, 2), 0.6f, 1.5f);
            break;
        }

        case chop:
        {
            static constexpr double chopSlots[] = { 0.5, 0.25, 1.0 / 6.0, 0.125 };
            const int slice = juce::jmax (64, (int) std::round (chopSlots[idx (r, 0)] * beat));
            const int mode = idx (r, 1);
            const int fadeN = juce::jlimit (1, 512, (int) std::round ((0.5f + 12.0f * val (r, 2)) * 0.001 * sr));
            out.audio.setSize (2, len);
            out.audio.clear();
            for (int start = 0; start < len; start += slice)
            {
                const int n = juce::jmin (slice, len - start);
                const int k = start / slice;
                bool keep = true, flip = false;
                if (mode == 0)      keep = (k % 2) == 0;   // Half: keep every other slice
                else if (mode == 1) keep = (k % 3) != 2;   // Triplet: two of three
                else                flip = (k % 2) == 1;   // Flip: alternate slices reversed
                if (! keep)
                    continue;
                for (int ch = 0; ch < 2; ++ch)
                {
                    auto* d = out.audio.getWritePointer (ch) + start;
                    const auto* s = word.getReadPointer (ch) + start;
                    if (flip) for (int i = 0; i < n; ++i) d[i] = s[n - 1 - i];
                    else      for (int i = 0; i < n; ++i) d[i] = s[i];
                }
                const int f = juce::jmin (fadeN, n / 2);
                if (f > 0)
                {
                    vdx::fade (out.audio, start, f, true);
                    vdx::fade (out.audio, start + n - f, f, false);
                }
            }
            break;
        }

        case dirt:
        {
            out.audio = word;
            const float drive = 1.0f + val (r, 0) * 24.0f;
            const float peak = juce::jmax (1.0e-4f, vdx::peakOf (out.audio));
            const float makeup = 1.0f / std::tanh (juce::jmax (0.001f, drive * 0.8f));
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = out.audio.getWritePointer (ch);
                for (int i = 0; i < len; ++i)
                    d[i] = std::tanh (d[i] / peak * drive) * makeup * peak;
            }
            filter (out.audio, juce::IIRCoefficients::makeHighPass (sr, 90.0, 0.7));
            filter (out.audio, juce::IIRCoefficients::makeLowPass (sr, juce::jmin (sr * 0.45, 500.0 * std::pow (28.0, (double) val (r, 1))), 0.7));
            if (val (r, 2) > 0.001f)
            {
                const float steps = std::pow (2.0f, 15.0f - 12.0f * val (r, 2)); // ~16 -> 4 bits
                for (int ch = 0; ch < 2; ++ch)
                {
                    auto* d = out.audio.getWritePointer (ch);
                    for (int i = 0; i < len; ++i)
                        d[i] = std::round (d[i] * steps) / steps;
                }
            }
            break;
        }

        case doubler:
        {
            const float delayMs = val (r, 1);
            auto pair = pitchedPair (word, sr, 0.0f, val (r, 0), val (r, 2), 90.0f);
            const int dL = (int) std::round (delayMs * 0.001 * sr);
            const int dR = (int) std::round (delayMs * 1.7 * 0.001 * sr);
            out.audio.setSize (2, len + juce::jmax (dL, dR));
            out.audio.clear();
            out.audio.copyFrom (0, dL, pair, 0, 0, len);
            out.audio.copyFrom (1, dR, pair, 1, 0, len);
            break;
        }

        default:
            break;
    }

    const auto& def = effect (r.effect);
    out.audio.applyGain (juce::Decibels::decibelsToGain (val (r, (int) def.params.size() - 1)));
    return out;
}

} // namespace voxdaub
