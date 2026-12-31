// Offline test harness for VoxDaub: drives the processor like a host, paints one stroke per
// brush, checks renders, exports stems, round-trips the session state and snapshots the UI.
// Usage: VoxDaubTests [snapshot-folder]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::cout << (ok ? "  [ OK ] " : "  [FAIL] ") << what << std::endl;
        if (! ok) ++failures;
    }

    struct MockPlayHead : juce::AudioPlayHead
    {
        bool playing = true;
        double ppq = 128.0; // bar 33 in 4/4

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (120.0);
            info.setTimeSignature (TimeSignature { 4, 4 });
            info.setIsPlaying (playing);
            info.setPpqPosition (ppq);
            return info;
        }
    };

    // Sung "words": harmonic tone with vibrato and a simple envelope.
    juce::AudioBuffer<float> makeVocal (double sr, double seconds, std::vector<std::pair<double, double>>& words)
    {
        words = { { 0.6, 1.0 }, { 1.4, 1.9 }, { 2.3, 2.6 }, { 3.0, 3.5 }, { 3.9, 4.3 }, { 4.7, 5.1 }, { 5.5, 5.9 }, { 6.3, 6.8 } };
        juce::AudioBuffer<float> b (2, (int) (sr * seconds));
        b.clear();
        juce::Random rng (1);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double t = i / sr;
            float v = 0.0f;
            for (auto [s, e] : words)
            {
                if (t < s || t > e) continue;
                const double env = juce::jmin (1.0, (t - s) / 0.02) * juce::jmin (1.0, (e - t) / 0.04);
                const double f0 = 196.0 * (1.0 + 0.012 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t)) * (1.0 + 0.2 * (s > 3.0));
                for (int h = 1; h <= 7; ++h)
                    v += (float) (env * 0.45 / h * std::sin (2.0 * juce::MathConstants<double>::pi * f0 * h * t));
            }
            v += (rng.nextFloat() - 0.5f) * 1.0e-4f;
            b.setSample (0, i, v);
            b.setSample (1, i, v * 0.92f);
        }
        return b;
    }

    bool allFinite (const juce::AudioBuffer<float>& b)
    {
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (ch, i))) return false;
        return true;
    }

    void runHost (VoxDaubProcessor& p, const juce::AudioBuffer<float>& src, int block, juce::AudioBuffer<float>* out = nullptr)
    {
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> io (2, block);
        if (out) out->setSize (2, src.getNumSamples());

        for (int pos = 0; pos < src.getNumSamples(); pos += block)
        {
            const int n = juce::jmin (block, src.getNumSamples() - pos);
            juce::AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, n);
            for (int ch = 0; ch < 2; ++ch)
                view.copyFrom (ch, 0, src, ch, pos, n);
            p.processBlock (view, midi);
            if (out)
                for (int ch = 0; ch < 2; ++ch)
                    out->copyFrom (ch, pos, view, ch, 0, n);
        }
    }

    void snapshot (juce::Component& c, const juce::File& file)
    {
        auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, out);
        std::cout << "  snapshot: " << file.getFullPathName() << std::endl;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    ui::Main::tourAutoStart() = false;
    const double sr = 48000.0;
    const int block = 512;

    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("VoxDaubTests");
    tmp.deleteRecursively();
    tmp.createDirectory();
    VoxDaubProcessor::overrideExportRoot (tmp.getChildFile ("Exports"));
    const auto snapDir = argc > 1 ? juce::File (argv[1]) : tmp;
    snapDir.createDirectory();

    std::cout << "Capture" << std::endl;
    VoxDaubProcessor p;
    MockPlayHead ph;
    p.setPlayHead (&ph);
    p.prepareToPlay (sr, block);
    check (p.getLatencySamples() == 0, "latency is zero");

    std::vector<std::pair<double, double>> words;
    const auto vocal = makeVocal (sr, 7.5, words);

    p.toggleCapture();
    juce::AudioBuffer<float> passthrough;
    runHost (p, vocal, block, &passthrough);
    ph.playing = false;
    juce::AudioBuffer<float> silence (2, block);
    silence.clear();
    runHost (p, silence, block);
    p.renderIfNeeded();

    float diff = 0.0f;
    for (int i = 0; i < vocal.getNumSamples(); ++i)
        diff = juce::jmax (diff, std::abs (vocal.getSample (0, i) - passthrough.getSample (0, i)));
    check (diff < 1.0e-6f, "live signal passes through untouched");
    check (p.getCaptureState() == VoxDaubProcessor::CaptureState::idle, "capture stops with the transport");
    check (std::abs (p.getCaptureLength() - vocal.getNumSamples()) <= block, "captured the whole take");

    std::cout << "Painting one stroke per brush" << std::endl;
    for (int e = 0; e < voxdaub::numEffects; ++e)
    {
        const auto [s, en] = words[(size_t) (e % (int) words.size())];
        const auto word = p.detectWordAt ((int) ((s + 0.05) * sr));
        check (std::abs (word.getStart() - (int) (s * sr)) < (int) (0.03 * sr), juce::String ("word detection finds word ") + juce::String (e + 1));
        p.beginEdit();
        check (p.addRegion (e, word) != 0, juce::String ("painted ") + voxdaub::effect (e).name);
    }
    p.renderIfNeeded();

    const double spb = p.getSamplesPerBeat();
    for (const auto& r : p.getRegions())
    {
        const auto* render = p.getRender (r.id);
        const auto name = juce::String (voxdaub::effect (r.effect).name);
        check (render != nullptr, name + " rendered");
        if (render == nullptr) continue;
        check (allFinite (render->audio), name + " output is finite");
        const float peak = vdx::peakOf (render->audio);
        check (peak > 0.01f && peak < 8.0f, name + " has a sane level (peak " + juce::String (peak, 3) + ")");
        if (r.effect == voxdaub::backverb)  check (render->offset == -(int) std::round (2.0 * spb), "backverb swell is 1/2 bar before the word");
        if (r.effect == voxdaub::stutter)   check (render->offset < 0, "stutter leads into the word");
        if (r.effect == voxdaub::reverse)   check (render->offset == -r.length(), "reverse ends where the word starts");
        if (r.effect == voxdaub::throwFx)   check (render->audio.getNumSamples() > r.length() * 2, "throw rings past the word");
        if (r.effect == voxdaub::chop)      check (r.replacesDry(), "chop replaces the dry word");
        if (r.effect == voxdaub::dirt)      check (render->audio.getNumSamples() == r.length(), "dirt stays on the word");
        if (r.effect == voxdaub::doubler)   check (render->audio.getNumSamples() > r.length(), "doubler trails the word slightly");
    }

    std::cout << "Editing" << std::endl;
    const int firstId = p.getRegions().front().id;
    {
        auto r = *p.findRegion (firstId);
        p.beginEdit();
        r.values[0] = 4; // 1 Bar
        p.updateRegion (r);
        p.renderIfNeeded();
        check (p.getRender (firstId)->offset == -(int) std::round (4.0 * spb), "per-stroke parameters change only that stroke");
        p.undo();
        p.renderIfNeeded();
        check (p.getRender (firstId)->offset == -(int) std::round (2.0 * spb), "undo restores the stroke");
        p.redo();
        p.undo();
    }
    const auto before = p.getRegions().size();
    p.beginEdit();
    p.removeRegion (p.getRegions().back().id);
    check (p.getRegions().size() == before - 1, "remove stroke");
    p.undo();
    check (p.getRegions().size() == before, "undo remove");

    std::cout << "Preview" << std::endl;
    p.playAll (0);
    juce::AudioBuffer<float> previewOut;
    runHost (p, silence, block, &previewOut);
    check (p.isPlaying(), "preview runs");
    check (allFinite (previewOut), "preview output is finite");
    p.stopPlayback();

    std::cout << "With the song" << std::endl;
    {
        ph.playing = true;
        ph.ppq = 128.0 + 1.5;                      // one and a half beats into the take
        p.playAll (0);
        juce::AudioBuffer<float> withSong;
        runHost (p, silence, block, &withSong);
        check (p.isPlaying(), "preview follows the host transport");
        check (allFinite (withSong), "transport-followed output is finite");
        const double expected = 1.5 * p.getSamplesPerBeat() + block;
        check (std::abs (p.getPlayheadSample() - expected) < (double) block, "preview sits on the host timeline");
        ph.playing = false;                        // stopping the DAW ends the preview
        runHost (p, silence, block);
        check (! p.isPlaying(), "preview stops when the transport stops");
        ph.ppq = 128.0;
    }

    std::cout << "Export" << std::endl;
    const auto result = p.exportStems();
    check (result.files.size() == voxdaub::numEffects + 1, "one stem per brush plus Vox Edit (" + juce::String (result.files.size()) + ")");
    check (result.dropText.startsWith ("Drop stems at Bar"), "drop position: " + result.dropText);
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    juce::int64 stemLength = -1;
    bool sameLength = true;
    for (const auto& f : result.files)
    {
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
        if (reader == nullptr) { sameLength = false; continue; }
        if (stemLength < 0) stemLength = reader->lengthInSamples;
        sameLength = sameLength && reader->lengthInSamples == stemLength && reader->usesFloatingPointData;
    }
    check (sameLength && stemLength > 0, "stems are float WAVs of identical length (" + juce::String (stemLength) + " samples)");
    const auto single = p.exportRegion (firstId);
    check (single.files.size() == 1 && single.dropText.isNotEmpty(), "single stroke export: " + single.dropText);

    std::cout << "Session state" << std::endl;
    juce::MemoryBlock state;
    p.getStateInformation (state);
    check (state.getSize() > 1000, "state carries the take (" + juce::String ((int) state.getSize() / 1024) + " KB)");
    {
        VoxDaubProcessor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        q.prepareToPlay (sr, block);
        check (q.getRegions().size() == p.getRegions().size(), "strokes restored");
        check (std::abs (q.getCaptureLength() - p.getCaptureLength()) <= 1, "take restored");
        q.renderIfNeeded();
        check (q.getRender (firstId) != nullptr, "restored strokes render");

        VoxDaubProcessor r44;
        r44.prepareToPlay (44100.0, block);
        r44.setStateInformation (state.getData(), (int) state.getSize());
        const double ratio = 44100.0 / sr;
        check (std::abs (r44.getCaptureLength() - p.getCaptureLength() * ratio) < 4, "take resampled to a new session rate");
        check (std::abs (r44.getRegions().front().start - p.getRegions().front().start * ratio) < 2, "strokes follow the resampling");
    }

    std::cout << "UI" << std::endl;
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* editor = dynamic_cast<VoxDaubEditor*> (ed.get());
        p.setSelectedId (p.getRegions()[2].id);
        editor->getMain().tick();
        editor->getMain().getCanvas().fitAll();
        snapshot (*editor, snapDir.getChildFile ("voxdaub_main.png"));

        editor->getMain().getPie().open ({ 600.0f, 320.0f }, 0, voxdaub::throwFx, false);
        editor->getMain().getPie().hoverAt ({ 600.0f + 80.0f, 320.0f - 40.0f });
        for (int i = 0; i < 12; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        snapshot (*editor, snapDir.getChildFile ("voxdaub_pie.png"));
        editor->getMain().getPie().close();

        p.setSelectedId (0);
        editor->getMain().tick();
        snapshot (*editor, snapDir.getChildFile ("voxdaub_brush.png"));

        p.setSelectedId (p.getRegions()[8].id);   // a Chop stroke
        editor->getMain().tick();
        snapshot (*editor, snapDir.getChildFile ("voxdaub_chop.png"));

        p.setSelectedId (p.getRegions()[10].id);  // a Doubler stroke
        editor->getMain().tick();
        snapshot (*editor, snapDir.getChildFile ("voxdaub_doubler.png"));

        editor->getMain().startTour();
        snapshot (*editor, snapDir.getChildFile ("voxdaub_tour1.png"));
        editor->getMain().getTour().showStep (2);
        snapshot (*editor, snapDir.getChildFile ("voxdaub_tour3.png"));
        ed.reset();

        VoxDaubProcessor empty;
        empty.prepareToPlay (sr, block);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (empty.createEditor());
        dynamic_cast<VoxDaubEditor*> (ed2.get())->getMain().tick();
        snapshot (*ed2, snapDir.getChildFile ("voxdaub_empty.png"));
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED" : "\nFAILURES: " + std::to_string (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
