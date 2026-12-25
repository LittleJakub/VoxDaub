#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace
{
    juce::String decibels (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; }

    constexpr int maxUndo = 100;

    void scaleRegions (std::vector<bleu::Region>& regions, double ratio)
    {
        for (auto& r : regions)
        {
            r.start = (int) std::round (r.start * ratio);
            r.end = (int) std::round (r.end * ratio);
        }
    }
}

//==============================================================================
BleuProcessor::BleuProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Params", createLayout())
{
    for (int e = 0; e < bleu::numEffects; ++e)
        defaults[(size_t) e] = bleu::defaultValues (e);

    for (auto* id : { ParamIDs::output, ParamIDs::sync, ParamIDs::bpm })
        apvts.addParameterListener (id, this);
}

BleuProcessor::~BleuProcessor()
{
    for (auto* id : { ParamIDs::output, ParamIDs::sync, ParamIDs::bpm })
        apvts.removeParameterListener (id, this);
}

juce::AudioProcessorValueTreeState::ParameterLayout BleuProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamIDs::output, 1 }, "Output",
                    juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (decibels)));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::sync, 1 }, "Host Sync", true));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamIDs::bpm, 1 }, "BPM",
                    juce::NormalisableRange<float> (40.0f, 240.0f, 0.1f), 120.0f,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); })));
    return layout;
}

//==============================================================================
void BleuProcessor::prepareToPlay (double sampleRate, int)
{
    // No lookahead anywhere: the live path is a straight pass-through.
    setLatencySamples (0);

    const int needed = (int) std::ceil (maxCaptureSeconds * sampleRate);
    if (! juce::approximatelyEqual (sampleRate, currentSampleRate) || captureBuffer.getNumSamples() != needed)
    {
        playing = false;
        captureState = (int) CaptureState::idle;

        // Keep the current take across a sample-rate change.
        juce::AudioBuffer<float> old;
        const double oldRate = currentSampleRate;
        if (captureLength.load() > 0 && pendingTake.getNumSamples() == 0)
        {
            old.setSize (2, captureLength.load());
            for (int ch = 0; ch < 2; ++ch)
                old.copyFrom (ch, 0, captureBuffer, ch, 0, captureLength.load());
        }

        currentSampleRate = sampleRate;
        captureBuffer.setSize (2, needed, false, true, false);
        captureBuffer.clear();
        captureLength = 0;

        if (old.getNumSamples() > 0)
        {
            loadTake (old, oldRate, captureStartPpq.load());
            scaleRegions (regions, sampleRate / oldRate);
        }
    }

    if (pendingTake.getNumSamples() > 0)
    {
        auto take = std::move (pendingTake);
        pendingTake = {};
        loadTake (take, pendingTakeRate, pendingTakePpq);
        scaleRegions (regions, sampleRate / pendingTakeRate);
    }

    cache.clear();
    touch();
}

bool BleuProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void BleuProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    bool hasTransport = false, isHostPlaying = true;
    double ppq = -1.0;

    if (auto* playHead = getPlayHead())
    {
        if (const auto pos = playHead->getPosition())
        {
            if (const auto b = pos->getBpm())
            {
                hostBpm = *b;
                hostHasTempo = true;
            }
            if (const auto ts = pos->getTimeSignature())
            {
                timeSigNum = ts->numerator;
                timeSigDen = ts->denominator;
            }
            if (const auto p = pos->getPpqPosition())
                ppq = *p;

            hasTransport = true;
            isHostPlaying = pos->getIsPlaying();
        }
    }

    // ---- Capture -------------------------------------------------------------
    auto state = (CaptureState) captureState.load();

    if (state == CaptureState::armed && isHostPlaying && numIn > 0)
    {
        captureStartPpq = hasTransport ? ppq : -1.0;
        state = CaptureState::recording;
        captureState = (int) state;
    }

    if (state == CaptureState::recording)
    {
        if (hasTransport && ! isHostPlaying)
        {
            captureState = (int) CaptureState::idle;
            captureFinished = true;
        }
        else if (numIn > 0)
        {
            const int written = captureLength.load();
            const int toWrite = juce::jmin (numSamples, captureBuffer.getNumSamples() - written);

            for (int ch = 0; ch < 2; ++ch)
                captureBuffer.copyFrom (ch, written, buffer, juce::jmin (ch, numIn - 1), 0, toWrite);

            captureLength = written + toWrite;

            if (written + toWrite >= captureBuffer.getNumSamples())
            {
                captureState = (int) CaptureState::idle;
                captureFinished = true;
            }
        }
    }

    // ---- Preview -------------------------------------------------------------
    if (! playing.load())
        return;

    const juce::SpinLock::ScopedTryLockType lock (playLock);
    if (! lock.isLocked())
        return;

    const int pos = playPos.load();
    const int available = juce::jmax (0, juce::jmin (numSamples, playBuffer.getNumSamples() - pos));

    for (int ch = 0; ch < numOut; ++ch)
    {
        buffer.clear (ch, 0, numSamples);
        if (available <= 0)
            continue;

        if (numOut == 1)
        {
            buffer.addFrom (0, 0, playBuffer, 0, pos, available, 0.5f);
            buffer.addFrom (0, 0, playBuffer, 1, pos, available, 0.5f);
        }
        else
        {
            buffer.copyFrom (ch, 0, playBuffer, juce::jmin (ch, playBuffer.getNumChannels() - 1), pos, available);
        }
    }

    playPos = pos + available;
    if (pos + available >= playBuffer.getNumSamples())
        playing = false;
}

juce::AudioProcessorEditor* BleuProcessor::createEditor()
{
    return new BleuEditor (*this);
}

//==============================================================================
void BleuProcessor::toggleCapture()
{
    switch (getCaptureState())
    {
        case CaptureState::idle:
            stopPlayback();
            captureLength = 0;
            captureStartPpq = -1.0;
            ++takeId;
            captureState = (int) CaptureState::armed;
            break;

        case CaptureState::armed:
            captureState = (int) CaptureState::idle;
            break;

        case CaptureState::recording:
            captureState = (int) CaptureState::idle;
            captureFinished = true;
            break;
    }

    touch();
}

void BleuProcessor::loadTake (const juce::AudioBuffer<float>& audio, double rate, double startPpq)
{
    if (captureBuffer.getNumSamples() == 0)
    {
        // Not prepared yet: keep it until prepareToPlay knows the session rate.
        pendingTake.makeCopyOf (audio);
        pendingTakeRate = rate;
        pendingTakePpq = startPpq;
        return;
    }

    playing = false;
    captureState = (int) CaptureState::idle;
    const double ratio = rate / currentSampleRate;
    const int outLen = juce::jmin (captureBuffer.getNumSamples(), (int) std::floor (audio.getNumSamples() / ratio));

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto* src = audio.getReadPointer (juce::jmin (ch, audio.getNumChannels() - 1));
        if (juce::approximatelyEqual (ratio, 1.0))
        {
            captureBuffer.copyFrom (ch, 0, src, outLen);
        }
        else
        {
            juce::LagrangeInterpolator interp;
            interp.process (ratio, src, captureBuffer.getWritePointer (ch), outLen);
        }
    }

    captureLength = outLen;
    captureStartPpq = startPpq;
    ++takeId;
    cache.clear();
    touch();
}

//==============================================================================
const bleu::Region* BleuProcessor::findRegion (int id) const
{
    for (auto& r : regions)
        if (r.id == id)
            return &r;
    return nullptr;
}

int BleuProcessor::addRegion (int effect, juce::Range<int> range)
{
    const int len = captureLength.load();
    range = { juce::jlimit (0, len, range.getStart()), juce::jlimit (0, len, range.getEnd()) };
    if (range.getLength() < (int) (0.01 * currentSampleRate))
        return 0;

    bleu::Region r;
    r.id = nextId++;
    r.effect = juce::jlimit (0, (int) bleu::numEffects - 1, effect);
    r.start = range.getStart();
    r.end = range.getEnd();
    r.values = getDefaults (r.effect);
    regions.push_back (r);
    selectedId = r.id;
    touch();
    return r.id;
}

void BleuProcessor::updateRegion (const bleu::Region& updated)
{
    for (auto& r : regions)
    {
        if (r.id != updated.id)
            continue;

        const int len = captureLength.load();
        r = updated;
        r.start = juce::jlimit (0, len, r.start);
        r.end = juce::jlimit (r.start, len, r.end);
        touch();
        return;
    }
}

void BleuProcessor::removeRegion (int id)
{
    regions.erase (std::remove_if (regions.begin(), regions.end(), [id] (const auto& r) { return r.id == id; }), regions.end());
    cache.erase (id);
    if (selectedId == id)
        selectedId = 0;
    touch();
}

int BleuProcessor::duplicateRegion (int id)
{
    const auto* src = findRegion (id);
    if (src == nullptr)
        return 0;

    auto copy = *src;
    const int len = copy.length();
    copy.id = nextId++;
    copy.start = juce::jmin (src->end, captureLength.load() - len);
    copy.end = copy.start + len;
    if (copy.start < 0 || len <= 0)
        return 0;

    regions.push_back (copy);
    selectedId = copy.id;
    touch();
    return copy.id;
}

void BleuProcessor::clearRegions()
{
    regions.clear();
    cache.clear();
    selectedId = 0;
    touch();
}

juce::Range<int> BleuProcessor::detectWordAt (int sample) const
{
    return bvx::detectWord (captureBuffer, captureLength.load(), sample, currentSampleRate);
}

int BleuProcessor::countRegions (int effect) const
{
    return (int) std::count_if (regions.begin(), regions.end(), [effect] (const auto& r) { return r.effect == effect; });
}

void BleuProcessor::setSelectedId (int id)
{
    if (id != 0 && findRegion (id) == nullptr)
        id = 0;
    if (selectedId != id)
    {
        selectedId = id;
        ++version;
    }
}

void BleuProcessor::setActiveEffect (int effect)
{
    activeEffect = juce::jlimit (0, (int) bleu::numEffects - 1, effect);
    ++version;
}

void BleuProcessor::setDefaults (int effect, const bleu::Values& v)
{
    defaults[(size_t) juce::jlimit (0, (int) bleu::numEffects - 1, effect)] = v;
    ++version;
}

//==============================================================================
void BleuProcessor::beginEdit()
{
    undoStack.push_back ({ regions, selectedId });
    if ((int) undoStack.size() > maxUndo)
        undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool BleuProcessor::undo()
{
    if (undoStack.empty())
        return false;
    redoStack.push_back ({ regions, selectedId });
    regions = undoStack.back().regions;
    selectedId = undoStack.back().selectedId;
    undoStack.pop_back();
    touch();
    return true;
}

bool BleuProcessor::redo()
{
    if (redoStack.empty())
        return false;
    undoStack.push_back ({ regions, selectedId });
    regions = redoStack.back().regions;
    selectedId = redoStack.back().selectedId;
    redoStack.pop_back();
    touch();
    return true;
}

//==============================================================================
bleu::RenderContext BleuProcessor::getRenderContext() const
{
    return { currentSampleRate, getSamplesPerBeat(), getQuartersPerBar() };
}

void BleuProcessor::ensureRendered()
{
    const auto ctx = getRenderContext();

    for (auto it = cache.begin(); it != cache.end();)
        it = findRegion (it->first) == nullptr ? cache.erase (it) : std::next (it);

    for (const auto& r : regions)
    {
        const auto h = bleu::renderHash (r, ctx);
        auto& entry = cache[r.id];
        if (entry.hash != h)
        {
            entry.render = bleu::renderRegion (r, captureBuffer, captureLength.load(), ctx);
            entry.hash = h;
            mixDirty = true;
            ++version;
        }
    }
}

void BleuProcessor::renderIfNeeded()
{
    if (captureFinished.exchange (false))
    {
        // A new take invalidates every stroke.
        regions.clear();
        cache.clear();
        undoStack.clear();
        redoStack.clear();
        selectedId = 0;
        touch();
    }

    if (getCaptureState() != CaptureState::idle)
        return;

    ensureRendered();

    // Keep the full preview in sync with edits while it plays.
    if (mixDirty && playing.load() && ! playingRegion.load())
        playAll ((int) getPlayheadSample());
    mixDirty = false;
}

const bleu::Render* BleuProcessor::getRender (int regionId) const
{
    const auto it = cache.find (regionId);
    return it != cache.end() && it->second.render.audio.getNumSamples() > 0 ? &it->second.render : nullptr;
}

BleuProcessor::Layout BleuProcessor::computeLayout (bool snapToBar) const
{
    int minStart = 0, maxEnd = captureLength.load();
    for (const auto& r : regions)
    {
        if (const auto* render = getRender (r.id))
        {
            minStart = juce::jmin (minStart, render->startIn (r));
            maxEnd = juce::jmax (maxEnd, render->endIn (r));
        }
    }

    Layout l;
    l.origin = minStart;
    const double csp = captureStartPpq.load();
    const double spb = getSamplesPerBeat();

    if (csp >= 0.0)
    {
        double startPpq = csp + minStart / spb;
        if (snapToBar)
        {
            const double qpb = getQuartersPerBar();
            startPpq = std::floor (startPpq / qpb + 1.0e-6) * qpb;
            l.origin = juce::jmin (minStart, (int) std::round ((startPpq - csp) * spb));
        }
        l.startPpq = startPpq;
    }

    l.length = juce::jmax (1, maxEnd - l.origin);
    return l;
}

std::vector<float> BleuProcessor::dryGain (int from, int length, std::function<bool (const bleu::Region&)> replaceFilter) const
{
    const int len = captureLength.load();
    std::vector<float> g ((size_t) length, 0.0f);
    for (int i = 0; i < length; ++i)
        if (from + i >= 0 && from + i < len)
            g[(size_t) i] = 1.0f;

    const int ramp = juce::jmax (1, (int) (0.006 * currentSampleRate));
    for (const auto& r : regions)
    {
        if (! r.replacesDry() || (replaceFilter && ! replaceFilter (r)))
            continue;

        for (int t = r.start - ramp; t < r.end + ramp; ++t)
        {
            const int i = t - from;
            if (i < 0 || i >= length)
                continue;
            float v = 0.0f;
            if (t < r.start)     v = (float) (r.start - t) / (float) ramp;
            else if (t >= r.end) v = (float) (t - r.end + 1) / (float) ramp;
            g[(size_t) i] = juce::jmin (g[(size_t) i], v);
        }
    }
    return g;
}

juce::AudioBuffer<float> BleuProcessor::buildMix (int from, int length, bool includeDry,
                                                  std::function<bool (const bleu::Region&)> replaceFilter,
                                                  std::function<bool (const bleu::Region&)> fxFilter) const
{
    juce::AudioBuffer<float> mix (2, juce::jmax (1, length));
    mix.clear();

    if (includeDry)
    {
        const auto g = dryGain (from, length, replaceFilter);
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto* src = captureBuffer.getReadPointer (ch);
            auto* dst = mix.getWritePointer (ch);
            for (int i = 0; i < length; ++i)
                if (g[(size_t) i] > 0.0f)
                    dst[i] = src[from + i] * g[(size_t) i];
        }
    }

    const float outGain = juce::Decibels::decibelsToGain (param (ParamIDs::output));
    for (const auto& r : regions)
    {
        if (fxFilter && ! fxFilter (r))
            continue;
        const auto* render = getRender (r.id);
        if (render == nullptr)
            continue;

        const int dstStart = render->startIn (r) - from;
        const int n = render->audio.getNumSamples();
        const int s0 = juce::jmax (0, -dstStart), s1 = juce::jmin (n, length - dstStart);
        if (s1 <= s0)
            continue;
        for (int ch = 0; ch < 2; ++ch)
            mix.addFrom (ch, dstStart + s0, render->audio, ch, s0, s1 - s0, outGain);
    }

    return mix;
}

//==============================================================================
void BleuProcessor::startPlayback (juce::AudioBuffer<float>&& mix, int origin, int fromSample, bool region)
{
    playing = false;
    {
        const juce::SpinLock::ScopedLockType lock (playLock);
        std::swap (playBuffer, mix);
        playOrigin = origin;
        playPos = juce::jlimit (0, juce::jmax (0, playBuffer.getNumSamples() - 1), fromSample - origin);
        playingRegion = region;
    }
    playing = true;
    // The previous buffer is released here, on the message thread.
}

void BleuProcessor::playAll (int fromSample)
{
    if (captureLength.load() <= 0)
        return;
    ensureRendered();
    const auto l = computeLayout (false);
    startPlayback (buildMix (l.origin, l.length, true, {}, {}), l.origin, juce::jmax (fromSample, l.origin), false);
}

void BleuProcessor::playRegion (int id)
{
    ensureRendered();
    const auto* r = findRegion (id);
    if (r == nullptr)
        return;

    int from = r->start, to = r->end;
    if (const auto* render = getRender (id))
    {
        from = juce::jmin (from, render->startIn (*r));
        to = juce::jmax (to, render->endIn (*r));
    }
    from -= (int) (0.15 * currentSampleRate);
    to += (int) (0.15 * currentSampleRate);

    auto only = [id] (const bleu::Region& x) { return x.id == id; };
    startPlayback (buildMix (from, to - from, true, only, only), from, from, true);
}

//==============================================================================
namespace
{
    juce::File& exportRootOverride()
    {
        static juce::File f;
        return f;
    }
}

void BleuProcessor::overrideExportRoot (const juce::File& f)
{
    exportRootOverride() = f;
}

juce::File BleuProcessor::getExportRoot()
{
    if (exportRootOverride() != juce::File())
        return exportRootOverride();
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Bleu Vox");
}

bool BleuProcessor::writeWav (const juce::File& file, const juce::AudioBuffer<float>& audio) const
{
    std::unique_ptr<juce::OutputStream> stream (file.createOutputStream());
    if (stream == nullptr)
        return false;

    // 32-bit float: stems never clip, whatever the Level knobs say.
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), currentSampleRate, 2, 32, {}, 0));
    if (writer == nullptr)
        return false;

    stream.release(); // owned by the writer now
    return writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
}

juce::String BleuProcessor::dropTextFor (std::optional<double> ppq) const
{
    if (! ppq.has_value())
        return {};

    const int den = juce::jmax (1, timeSigDen.load());
    const double qpb = getQuartersPerBar();
    const double bar = std::floor (*ppq / qpb + 1.0e-6);
    const double beat = juce::jmax (0.0, *ppq - bar * qpb) * den / 4.0 + 1.0;
    const bool onBar = std::abs (beat - 1.0) < 0.005;

    return "Bar " + juce::String ((int) bar + 1) + (onBar ? juce::String() : "  Beat " + juce::String (beat, 2));
}

juce::String BleuProcessor::describeDrop() const
{
    if (regions.empty())
        return {};

    const auto l = computeLayout (true);
    if (l.startPpq.has_value())
        return "Drop stems at " + dropTextFor (l.startPpq);

    const double lead = -l.origin / currentSampleRate;
    return lead > 0.0005 ? "Place stems " + juce::String (lead, 2) + " s before the take" : "Place stems at the take start";
}

BleuProcessor::ExportResult BleuProcessor::exportStems()
{
    ExportResult result;
    ensureRendered();
    if (regions.empty())
        return result;

    const auto l = computeLayout (true);
    const auto bpmText = juce::String (juce::roundToInt (getEffectiveBpm())) + "bpm";
    const auto barText = l.startPpq.has_value() ? " Bar" + juce::String ((int) std::floor (*l.startPpq / getQuartersPerBar() + 1.0e-6) + 1) : juce::String();

    result.folder = getExportRoot().getChildFile ("Take " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S"));
    result.folder = result.folder.getNonexistentSibling (false);
    result.folder.createDirectory();
    result.dropText = describeDrop();

    int index = 1;
    for (const auto& def : bleu::effects())
    {
        if (countRegions (def.id) == 0)
            continue;

        const int id = def.id;
        auto stem = buildMix (l.origin, l.length, false, {}, [id] (const bleu::Region& r) { return r.effect == id; });
        auto file = result.folder.getChildFile (juce::String (index++).paddedLeft ('0', 2) + " Bleu " + def.name + " " + bpmText + barText + ".wav");
        if (writeWav (file, stem))
            result.files.add (file);
    }

    // Strokes that replace the take (Radio, Tape Stop...) need the take itself with those words cut out.
    if (std::any_of (regions.begin(), regions.end(), [] (const auto& r) { return r.replacesDry(); }))
    {
        auto vox = buildMix (l.origin, l.length, true, {}, [] (const bleu::Region&) { return false; });
        auto file = result.folder.getChildFile (juce::String (index).paddedLeft ('0', 2) + " Bleu Vox Edit " + bpmText + barText + ".wav");
        if (writeWav (file, vox))
            result.files.add (file);
    }

    return result;
}

BleuProcessor::ExportResult BleuProcessor::exportRegion (int id)
{
    ExportResult result;
    ensureRendered();
    const auto* r = findRegion (id);
    const auto* render = getRender (id);
    if (r == nullptr || render == nullptr)
        return result;

    result.folder = getExportRoot().getChildFile ("Strokes");
    result.folder.createDirectory();

    auto audio = buildMix (render->startIn (*r), render->audio.getNumSamples(), false, {}, [id] (const bleu::Region& x) { return x.id == id; });
    const auto name = juce::String ("Bleu ") + bleu::effect (r->effect).name + " " + juce::String (juce::roundToInt (getEffectiveBpm())) + "bpm "
                    + juce::Time::getCurrentTime().formatted ("%H%M%S");
    auto file = result.folder.getNonexistentChildFile (name, ".wav", false);
    if (writeWav (file, audio))
        result.files.add (file);

    const double csp = captureStartPpq.load();
    if (csp >= 0.0)
        result.dropText = "Drop at " + dropTextFor (csp + render->startIn (*r) / getSamplesPerBeat());
    return result;
}

//==============================================================================
double BleuProcessor::getEffectiveBpm() const
{
    const bool useHost = param (ParamIDs::sync) > 0.5f && hostHasTempo.load();
    return juce::jlimit (20.0, 400.0, useHost ? hostBpm.load() : (double) param (ParamIDs::bpm));
}

double BleuProcessor::getQuartersPerBar() const
{
    return timeSigNum.load() * 4.0 / juce::jmax (1, timeSigDen.load());
}

double BleuProcessor::getSamplesPerBeat() const
{
    return 60.0 / getEffectiveBpm() * currentSampleRate;
}

//==============================================================================
void BleuProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("BleuVox");
    state.setProperty ("version", 1, nullptr);
    state.appendChild (apvts.copyState(), nullptr);
    state.setProperty ("activeEffect", activeEffect, nullptr);
    state.setProperty ("selected", selectedId, nullptr);
    state.setProperty ("nextId", nextId, nullptr);

    juce::ValueTree strokes ("Strokes");
    for (const auto& r : regions)
        strokes.appendChild (r.toTree(), nullptr);
    state.appendChild (strokes, nullptr);

    juce::ValueTree defs ("Defaults");
    for (int e = 0; e < bleu::numEffects; ++e)
    {
        bleu::Region d;
        d.effect = e;
        d.values = defaults[(size_t) e];
        defs.appendChild (d.toTree(), nullptr);
    }
    state.appendChild (defs, nullptr);

    // The take travels with the session as 24-bit FLAC, so strokes still mean something after a reload.
    const int len = captureLength.load();
    if (len > 0 && getCaptureState() == CaptureState::idle)
    {
        juce::MemoryBlock flacData;
        {
            juce::FlacAudioFormat flac;
            auto* out = new juce::MemoryOutputStream (flacData, false);
            std::unique_ptr<juce::AudioFormatWriter> writer (flac.createWriterFor (out, currentSampleRate, 2, 24, {}, 0));
            if (writer != nullptr)
                writer->writeFromAudioSampleBuffer (captureBuffer, 0, len);
            else
                delete out;
        }
        if (flacData.getSize() > 0)
        {
            juce::ValueTree take ("Take");
            take.setProperty ("rate", currentSampleRate, nullptr);
            take.setProperty ("ppq", captureStartPpq.load(), nullptr);
            take.setProperty ("flac", flacData, nullptr);
            state.appendChild (take, nullptr);
        }
    }

    juce::MemoryOutputStream stream (destData, false);
    state.writeToStream (stream);
}

void BleuProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! state.hasType ("BleuVox"))
        return;

    if (auto params = state.getChildWithName (apvts.state.getType()); params.isValid())
        apvts.replaceState (params);

    activeEffect = juce::jlimit (0, (int) bleu::numEffects - 1, (int) state.getProperty ("activeEffect", 0));
    nextId = juce::jmax (1, (int) state.getProperty ("nextId", 1));

    regions.clear();
    for (const auto& t : state.getChildWithName ("Strokes"))
    {
        regions.push_back (bleu::Region::fromTree (t));
        nextId = juce::jmax (nextId, regions.back().id + 1);
    }

    for (const auto& t : state.getChildWithName ("Defaults"))
    {
        const auto d = bleu::Region::fromTree (t);
        defaults[(size_t) d.effect] = d.values;
    }

    undoStack.clear();
    redoStack.clear();
    cache.clear();
    selectedId = state.getProperty ("selected", 0);

    if (const auto take = state.getChildWithName ("Take"); take.isValid())
    {
        if (const auto* block = take["flac"].getBinaryData())
        {
            juce::FlacAudioFormat flac;
            std::unique_ptr<juce::AudioFormatReader> reader (flac.createReaderFor (new juce::MemoryInputStream (*block, true), true));
            if (reader != nullptr)
            {
                juce::AudioBuffer<float> audio (2, (int) reader->lengthInSamples);
                reader->read (&audio, 0, audio.getNumSamples(), 0, true, true);
                const double rate = take.getProperty ("rate", reader->sampleRate);
                const bool prepared = captureBuffer.getNumSamples() > 0;
                loadTake (audio, rate, take.getProperty ("ppq", -1.0));
                if (prepared)
                    scaleRegions (regions, currentSampleRate / rate);
            }
        }
    }

    setSelectedId (selectedId);
    touch();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BleuProcessor();
}
