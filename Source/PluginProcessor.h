#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "DSP.h"
#include "Effects.h"

namespace ParamIDs
{
    inline constexpr auto output = "output";
    inline constexpr auto sync   = "sync";
    inline constexpr auto bpm    = "bpm";
}

// VoxDaub: capture a vocal take, paint effect strokes over it, export one stem per effect.
// The live signal passes straight through (0 samples latency); every effect is rendered
// offline on the message thread from the captured take.
class VoxDaubProcessor : public juce::AudioProcessor,
                      private juce::AudioProcessorValueTreeState::Listener
{
public:
    enum class CaptureState { idle = 0, armed = 1, recording = 2 };

    static constexpr double maxCaptureSeconds = 180.0;

    VoxDaubProcessor();
    ~VoxDaubProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }

    const juce::String getName() const override          { return JucePlugin_Name; }
    bool acceptsMidi() const override                    { return false; }
    bool producesMidi() const override                   { return false; }
    bool isMidiEffect() const override                   { return false; }
    double getTailLengthSeconds() const override         { return 0.0; }

    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Capture
    void toggleCapture();
    CaptureState getCaptureState() const noexcept        { return (CaptureState) captureState.load(); }
    int getCaptureLength() const noexcept                { return captureLength.load(); }
    const juce::AudioBuffer<float>& getCaptureBuffer() const noexcept { return captureBuffer; }
    double getSampleRate() const noexcept                { return currentSampleRate; }
    double getCaptureStartPpq() const noexcept           { return captureStartPpq.load(); }
    int getTakeId() const noexcept                       { return takeId.load(); }
    // Loads audio as if it had been captured (used by the test harness and by state restore).
    void loadTake (const juce::AudioBuffer<float>& audio, double sampleRate, double startPpq);

    //==============================================================================
    // Strokes (message thread only)
    const std::vector<voxdaub::Region>& getRegions() const noexcept { return regions; }
    const voxdaub::Region* findRegion (int id) const;
    int addRegion (int effect, juce::Range<int> range);
    void updateRegion (const voxdaub::Region&);
    void removeRegion (int id);
    int duplicateRegion (int id);
    void clearRegions();
    juce::Range<int> detectWordAt (int sample) const;
    int countRegions (int effect) const;

    int getSelectedId() const noexcept                   { return selectedId; }
    void setSelectedId (int id);
    int getActiveEffect() const noexcept                 { return activeEffect; }
    void setActiveEffect (int effect);
    const voxdaub::Values& getDefaults (int effect) const   { return defaults[(size_t) juce::jlimit (0, (int) voxdaub::numEffects - 1, effect)]; }
    void setDefaults (int effect, const voxdaub::Values&);

    // Call before a user gesture changes strokes; the state before it becomes one undo step.
    void beginEdit();
    bool undo();
    bool redo();
    bool canUndo() const noexcept                        { return ! undoStack.empty(); }
    bool canRedo() const noexcept                        { return ! redoStack.empty(); }

    // Bumped on every change the editor should redraw for.
    int getVersion() const noexcept                      { return version.load(); }

    //==============================================================================
    // Rendering
    void renderIfNeeded();
    const voxdaub::Render* getRender (int regionId) const;
    juce::uint64 getRenderHash (int regionId) const      { const auto it = cache.find (regionId); return it != cache.end() ? it->second.hash : 0; }
    voxdaub::RenderContext getRenderContext() const;

    //==============================================================================
    // Playback
    void playAll (int fromSample);
    void playRegion (int id);
    void stopPlayback()                                  { playing.store (false); transportFollowing.store (false); }
    bool isPlaying() const noexcept                      { return playing.load(); }
    bool isPlayingRegion() const noexcept                { return playing.load() && playingRegion.load(); }
    // Position of the playhead in take samples (can be negative during a lead-in).
    double getPlayheadSample() const noexcept            { return (double) (playOrigin.load() + playPos.load()); }

    //==============================================================================
    // Export
    struct ExportResult
    {
        juce::Array<juce::File> files;
        juce::File folder;
        juce::String dropText;
    };
    // One WAV per effect used (plus "Vox Edit" when a stroke replaces the take), all the same length
    // and starting on a bar line, so they line up when dropped together.
    ExportResult exportStems();
    ExportResult exportRegion (int id);
    static juce::File getExportRoot();
    static void overrideExportRoot (const juce::File&);   // used by the test harness
    juce::String describeDrop() const;

    //==============================================================================
    double getEffectiveBpm() const;
    bool hostProvidesTempo() const noexcept              { return hostHasTempo.load(); }
    int getTimeSigNumerator() const noexcept             { return timeSigNum.load(); }
    int getTimeSigDenominator() const noexcept           { return timeSigDen.load(); }
    double getQuartersPerBar() const;
    double getSamplesPerBeat() const;

    juce::AudioProcessorValueTreeState apvts;

private:
    struct Snapshot
    {
        std::vector<voxdaub::Region> regions;
        int selectedId = 0;
    };

    struct CacheEntry
    {
        juce::uint64 hash = 0;
        voxdaub::Render render;
    };

    struct Layout
    {
        int origin = 0, length = 0;   // in take samples
        std::optional<double> startPpq;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override  { touch(); }
    float param (const char* id) const                           { return apvts.getRawParameterValue (id)->load(); }
    void touch()                                                 { mixDirty = true; ++version; }
    void ensureRendered();
    Layout computeLayout (bool snapToBar) const;
    using RegionFilter = std::function<bool (const voxdaub::Region&)>;
    // Gain of the take over a span: 0 where a stroke that replaces it (and passes the filter) sits.
    std::vector<float> dryGain (int from, int length, RegionFilter replaceFilter) const;
    juce::AudioBuffer<float> buildMix (int from, int length, bool includeDry, RegionFilter replaceFilter, RegionFilter fxFilter) const;
    void startPlayback (juce::AudioBuffer<float>&& mix, int origin, int fromSample, bool region);
    bool writeWav (const juce::File&, const juce::AudioBuffer<float>&) const;
    juce::String dropTextFor (std::optional<double> ppq) const;

    double currentSampleRate = 44100.0;

    // Capture (audio thread writes, message thread reads up to captureLength).
    juce::AudioBuffer<float> captureBuffer;
    std::atomic<int> captureState { (int) CaptureState::idle };
    std::atomic<int> captureLength { 0 };
    std::atomic<double> captureStartPpq { -1.0 };
    std::atomic<bool> captureFinished { false };
    std::atomic<int> takeId { 0 };
    juce::AudioBuffer<float> pendingTake;   // restored from state before prepareToPlay
    double pendingTakeRate = 0.0, pendingTakePpq = -1.0;

    // Host transport.
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostHasTempo { false };
    std::atomic<int> timeSigNum { 4 }, timeSigDen { 4 };

    // Strokes.
    std::vector<voxdaub::Region> regions;
    std::array<voxdaub::Values, voxdaub::numEffects> defaults;
    int nextId = 1, selectedId = 0, activeEffect = voxdaub::backverb;
    std::vector<Snapshot> undoStack, redoStack;
    std::map<int, CacheEntry> cache;
    std::atomic<int> version { 0 };
    bool mixDirty = true;

    // Playback, swapped under a spin lock that the audio thread only ever try-locks.
    juce::SpinLock playLock;
    juce::AudioBuffer<float> playBuffer;
    std::atomic<bool> playing { false }, playingRegion { false }, transportFollowing { false };
    std::atomic<int> playPos { 0 }, playOrigin { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxDaubProcessor)
};
