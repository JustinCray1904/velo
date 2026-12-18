#pragma once

#include <JuceHeader.h>
#include <map>
#include <string>
#include "PluginProcessor.h"
#include "UI/NeonLookAndFeel.h"
#include "UI/Widgets.h"

class VeloAudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit VeloAudioProcessorEditor (VeloAudioProcessor&);
    ~VeloAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct SliderCtl
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct ToggleCtl
    {
        std::unique_ptr<juce::ToggleButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };

    juce::Slider& S (const char* id) { return *sliders.at (id).slider; }
    juce::ToggleButton& T (const char* id) { return *toggles.at (id).button; }

    void addKnob (const char* id, const char* label, juce::Colour accent);
    void addBar (const char* id, const char* label, juce::Colour accent, bool inlineKind = false);
    void addToggle (const char* id, const char* label, juce::Colour accent, bool lock = false);

    void timerCallback() override;
    void startPull();
    void tickAnimation (double t);
    static float leverCurve (double t);

    void refreshPreview (const velo::Params& p);
    void syncAfterPatchChange();
    juce::String makeSampleName() const;
    juce::File makeDragFile();
    void exportWav();

    juce::File presetDir() const;
    void rebuildPresetList();
    void savePreset();
    void loadPreset (const juce::File& f);

    void drawEnvelope (juce::Graphics& g, juce::Rectangle<float> area) const;

    VeloAudioProcessor& proc;
    neon::NeonLookAndFeel laf;

    std::unique_ptr<juce::Drawable> logo;
    std::map<std::string, SliderCtl> sliders;
    std::map<std::string, ToggleCtl> toggles;

    juce::ComboBox presetBox;
    IconButton saveBtn { "save", IconButton::Kind::Text, neon::text, "SAVE" };
    IconButton styleLeft { "styleLeft", IconButton::Kind::Left, neon::text };
    IconButton styleRight { "styleRight", IconButton::Kind::Right, neon::text };
    IconButton undoBtn { "undo", IconButton::Kind::Undo, neon::text };
    IconButton redoBtn { "redo", IconButton::Kind::Redo, neon::text };
    IconButton likeBtn { "like", IconButton::Kind::Like, neon::lime };
    IconButton dislikeBtn { "dislike", IconButton::Kind::Dislike, neon::red };
    IconButton exportBtn { "export", IconButton::Kind::Download, neon::text };
    WaveformView waveform;
    ReelPanel reels;
    LeverComponent lever;
    MascotView mascot;

    juce::Rectangle<int> lcdStyle, envArea, deckArea, stripArea;
    std::vector<juce::Rectangle<int>> columnRects;

    // animation state
    bool animating = false, landed = false, jackpot = false;
    double animStartMs = 0.0;
    VeloAudioProcessor::PullResult pendingPull;
    double nextBlinkMs = 0.0, blinkEndMs = 0.0;

    // preview / polling state
    std::vector<float> previewBuf;
    velo::Params lastParams;
    int lastTableVersion = -1;
    int lastStyleIdx = -1, lastTasteCount = -1;
    bool lastCanUndo = false, lastCanRedo = false;
    std::vector<juce::Component*> hoverTargets;
    std::vector<bool> hoverState;

    juce::Array<juce::File> presetFiles;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VeloAudioProcessorEditor)
};
