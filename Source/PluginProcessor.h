#pragma once

#include <JuceHeader.h>
#include "Core/VeloCore.h"

class VeloAudioProcessor : public juce::AudioProcessor
{
public:
    // A snapshot of everything that defines a sound: wavetable seed/style + all sound parameters (normalised).
    struct Patch
    {
        juce::uint32 seed = 0;
        int tableStyle = 0;
        std::vector<float> values;
    };

    // The result of one lever pull, applied when the reels land.
    struct PullResult
    {
        juce::uint32 seed = 0;
        int style = 0;
        velo::Params params;
    };

    VeloAudioProcessor();
    ~VeloAudioProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Velo"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Message-thread API used by the editor
    velo::Params readParams() const;
    velo::Locks readLocks() const;
    int getStyleIndex() const;
    void stepStyle (int delta);

    // AI taste learning + audition
    void rateCurrent (bool liked, bool automatic = false);
    int getTasteCount() const { return taste.numSamples(); }
    bool aiReady() const { return taste.ready(); }
    void triggerAudition() { auditionRequest.store (1); }

    PullResult makePull();
    void applyPull (const PullResult& r);

    Patch capturePatch() const;
    void applyPatch (const Patch& p);
    void applyPatchAsNew (const Patch& p);
    std::unique_ptr<juce::XmlElement> patchToXml (const Patch& p) const;
    Patch xmlToPatch (const juce::XmlElement& xml) const;

    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

    juce::uint32 getSeed() const { return seed; }
    int getTableStyle() const { return tableStyle; }
    std::shared_ptr<const velo::WavetableSet> getUiTable() const { return uiTable; }
    int getTableVersion() const { return tableVersion.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const std::vector<juce::String>& patchParamIds();

    void setNormalised (const juce::String& id, float v);
    void setSeedAndStyle (juce::uint32 newSeed, int newStyle);
    void regenerateTable();
    void pushHistory();
    static bool samePatch (const Patch& a, const Patch& b);

    struct Raw
    {
        std::atomic<float> *attack, *decay, *sustain, *release, *kick, *knock, *transient, *drive, *mix, *noise,
            *tone, *warp, *filter, *schain, *speed, *shape, *glide, *glidecurve, *velo, *gain,
            *mono, *legato, *always, *sync, *scaled, *style, *ai,
            *lockEnv, *lockKick, *lockDrive, *lockTone, *lockSchain, *lockGlide;
    } raw {};

    velo::Synth808 synth;

    velo::TasteModel taste;
    juce::uint32 lastAutoRatedSeed = 0;
    juce::File tasteFile() const;
    void saveTaste() const;

    std::atomic<int> auditionRequest { 0 };
    int auditionSamplesLeft = 0;
    bool auditioning = false;
    double currentSampleRate = 44100.0;

    // wavetable hand-over: message thread -> audio thread (never frees on the audio thread)
    juce::SpinLock tableLock;
    std::unique_ptr<velo::WavetableSet> pendingTable, activeTable;
    bool hasPending = false;
    std::shared_ptr<const velo::WavetableSet> uiTable;   // message thread only
    std::atomic<int> tableVersion { 0 };

    juce::uint32 seed = 0x5EED;
    int tableStyle = 0;

    std::vector<Patch> history;
    int historyPos = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeloAudioProcessor)
};
