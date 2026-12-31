#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <vector>

// The brushes. Each painted region ("stroke") owns one effect and its own copy of
// the effect's parameters, so two strokes of the same colour can sound different.
namespace voxdaub
{

enum class Fmt { percent, decibels, seconds, milliseconds, hertz, semitones, cents, pan, choice, plain };

struct ParamDef
{
    const char* key;
    const char* label;
    float min, max, def;
    float centre;              // skew centre, 0 = linear
    Fmt fmt;
    juce::StringArray choices; // only for Fmt::choice (min = 0, max = n - 1)

    bool isChoice() const noexcept { return fmt == Fmt::choice; }
    float toNorm (float v) const;
    float fromNorm (float n) const;
    float clamp (float v) const;
    juce::String format (float v) const;
};

enum EffectId
{
    backverb = 0,
    stutter,
    throwFx,
    abyss,
    halo,
    reverse,
    radio,
    tapestop,
    chop,
    dirt,
    doubler,
    numEffects
};

struct EffectDef
{
    EffectId id;
    const char* name;
    const char* tagline;
    juce::Colour colour;
    bool replacesDry;          // the stroke stands in for the take instead of layering on it
    std::vector<ParamDef> params;
};

constexpr int maxParams = 8;
using Values = std::array<float, maxParams>;

const std::vector<EffectDef>& effects();
const EffectDef& effect (int id);
Values defaultValues (int effectId);

struct Region
{
    int id = 0;
    int effect = 0;
    int start = 0, end = 0;    // samples inside the captured take
    Values values {};

    int length() const noexcept                  { return end - start; }
    bool replacesDry() const;
    juce::ValueTree toTree() const;
    static Region fromTree (const juce::ValueTree&);
};

struct RenderContext
{
    double sampleRate = 44100.0;
    double samplesPerBeat = 22050.0;
    double quartersPerBar = 4.0;
};

// The rendered effect for one stroke. `offset` is where the audio starts relative to
// region.start: negative for effects that lead into the word (backverb, stutter).
struct Render
{
    juce::AudioBuffer<float> audio;
    int offset = 0;

    int startIn (const Region& r) const noexcept { return r.start + offset; }
    int endIn (const Region& r) const noexcept   { return r.start + offset + audio.getNumSamples(); }
};

Render renderRegion (const Region&, const juce::AudioBuffer<float>& take, int takeLength, const RenderContext&);
juce::uint64 renderHash (const Region&, const RenderContext&);

} // namespace voxdaub
