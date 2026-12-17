#include "PluginEditor.h"

//==============================================================================
VeloAudioProcessorEditor::VeloAudioProcessorEditor (VeloAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    logo = juce::Drawable::createFromImageData (BinaryData::logo_svg, (size_t) BinaryData::logo_svgSize);

    // knobs (one per column)
    addKnob ("kick", "KICK", neon::orange);
    addKnob ("drive", "DRIVE", neon::red);
    addKnob ("tone", "TONE", neon::violet);
    addKnob ("schain", "S-CHAIN", neon::cyan);
    addKnob ("glide", "GLIDE", neon::blue);

    // bar sliders
    addBar ("attack", "ATTACK", neon::amber);
    addBar ("decay", "DECAY", neon::amber);
    addBar ("sustain", "SUSTAIN", neon::amber);
    addBar ("release", "RELEASE", neon::amber);
    addBar ("knock", "KNOCK", neon::orange);
    addBar ("transient", "TRANSIENT", neon::orange);
    addBar ("mix", "MIX", neon::red);
    addBar ("noise", "NOISE", neon::red);
    addBar ("warp", "WARP", neon::violet);
    addBar ("filter", "FILTER", neon::violet);
    addBar ("speed", "SPEED", neon::cyan);
    addBar ("shape", "SHAPE", neon::cyan);
    addBar ("velo", "VELO", neon::cyan, true);
    addBar ("glidecurve", "GLIDE CURVE", neon::blue, true);
    addBar ("gain", "GAIN", neon::lime, true);

    // toggles
    addToggle ("mono", "MONO", neon::cyan);
    addToggle ("legato", "LEGATO", neon::cyan);
    addToggle ("always", "ALWAYS", neon::blue);
    addToggle ("sync", "SYNC", neon::blue);
    addToggle ("scaled", "SCALED", neon::blue);
    addToggle ("ai", "AI LEARN", neon::lime);
    addToggle ("lock_env", "", neon::amber, true);
    addToggle ("lock_kick", "", neon::orange, true);
    addToggle ("lock_drive", "", neon::red, true);
    addToggle ("lock_tone", "", neon::violet, true);
    addToggle ("lock_schain", "", neon::cyan, true);
    addToggle ("lock_glide", "", neon::blue, true);

    // presets
    presetBox.setEditableText (true);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 2 && id - 2 < presetFiles.size())
            loadPreset (presetFiles[id - 2]);
    };
    addAndMakeVisible (presetBox);
    saveBtn.onClick = [this] { savePreset(); };
    addAndMakeVisible (saveBtn);
    rebuildPresetList();

    // style selector, history, export
    styleLeft.onClick = [this] { proc.stepStyle (-1); };
    styleRight.onClick = [this] { proc.stepStyle (+1); };
    undoBtn.onClick = [this] { proc.undo(); syncAfterPatchChange(); };
    redoBtn.onClick = [this] { proc.redo(); syncAfterPatchChange(); };
    exportBtn.onClick = [this] { exportWav(); };
    for (auto* b : { &styleLeft, &styleRight, &undoBtn, &redoBtn })
        addAndMakeVisible (*b);
    undoBtn.setEnabled (false);
    redoBtn.setEnabled (false);

    likeBtn.onClick = [this] { proc.rateCurrent (true); };
    dislikeBtn.onClick = [this] { proc.rateCurrent (false); };
    addAndMakeVisible (likeBtn);
    addAndMakeVisible (dislikeBtn);

    waveform.onDragOut = [this] { return makeDragFile(); };
    waveform.onClick = [this]
    {
        proc.triggerAudition();
        waveform.startPlayhead ((double) previewBuf.size() / 44100.0);
    };
    addAndMakeVisible (waveform);
    addAndMakeVisible (exportBtn);

    addAndMakeVisible (reels);
    lever.onPull = [this] { startPull(); };
    addAndMakeVisible (lever);
    addAndMakeVisible (mascot);

    int syms[3];
    ReelPanel::symbolsFromSeed (proc.getSeed(), syms);
    reels.setSymbolsImmediate (syms);

    lastParams = proc.readParams();
    refreshPreview (lastParams);

    hoverState.assign (hoverTargets.size(), false);
    nextBlinkMs = juce::Time::getMillisecondCounterHiRes() + 2500.0;

    setSize (900, 680);
    startTimerHz (60);
}

VeloAudioProcessorEditor::~VeloAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void VeloAudioProcessorEditor::addKnob (const char* id, const char* label, juce::Colour accent)
{
    SliderCtl c;
    c.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
    auto& s = *c.slider;
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    s.setMouseDragSensitivity (180);
    s.getProperties().set ("label", label);
    neon::setAccent (s, accent);
    s.textFromValueFunction = [] (double v) { return juce::String (v * 100.0, 1) + "%"; };
    addAndMakeVisible (s);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s);
    s.setDoubleClickReturnValue (true, (double) proc.apvts.getParameter (id)->getDefaultValue());
    hoverTargets.push_back (&s);
    sliders.emplace (id, std::move (c));
}

void VeloAudioProcessorEditor::addBar (const char* id, const char* label, juce::Colour accent, bool inlineKind)
{
    SliderCtl c;
    c.slider = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
    auto& s = *c.slider;
    s.setSliderSnapsToMousePos (false);
    s.getProperties().set ("label", label);
    if (inlineKind)
        s.getProperties().set ("kind", "inline");
    neon::setAccent (s, accent);
    if (std::string (id) == "gain")
        s.textFromValueFunction = [] (double v) { return v < 0.003 ? juce::String ("-inf dB") : juce::String (-30.0 + 36.0 * v, 1) + " dB"; };
    else
        s.textFromValueFunction = [] (double v) { return juce::String (v * 100.0, 1) + "%"; };
    addAndMakeVisible (s);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s);
    s.setDoubleClickReturnValue (true, (double) proc.apvts.getParameter (id)->getDefaultValue());
    hoverTargets.push_back (&s);
    sliders.emplace (id, std::move (c));
}

void VeloAudioProcessorEditor::addToggle (const char* id, const char* label, juce::Colour accent, bool lock)
{
    ToggleCtl c;
    c.button = std::make_unique<juce::ToggleButton> (label);
    neon::setAccent (*c.button, accent);
    if (lock)
        c.button->getProperties().set ("kind", "lock");
    c.button->setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (*c.button);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, *c.button);
    toggles.emplace (id, std::move (c));
}

//==============================================================================
void VeloAudioProcessorEditor::resized()
{
    presetBox.setBounds (330, 14, 230, 28);
    saveBtn.setBounds (568, 14, 64, 28);

    lcdStyle = { 24, 66, 396, 92 };
    styleLeft.setBounds (lcdStyle.getX() + 8, lcdStyle.getCentreY() - 16, 26, 32);
    styleRight.setBounds (lcdStyle.getRight() - 34, lcdStyle.getCentreY() - 16, 26, 32);
    waveform.setBounds (432, 66, 268, 92);
    {
        const int ry = lcdStyle.getBottom() - 27;
        T ("ai").setBounds (lcdStyle.getX() + 44, ry, 92, 22);
        likeBtn.setBounds (lcdStyle.getX() + 142, ry, 30, 22);
        dislikeBtn.setBounds (lcdStyle.getX() + 176, ry, 30, 22);
    }
    exportBtn.setBounds (waveform.getRight() - 32, waveform.getBottom() - 32, 26, 26);
    reels.setBounds (24, 172, 676, 204);
    mascot.setBounds (716, 52, 160, 176);
    lever.setBounds (716, 228, 160, 150);

    deckArea = { 12, 386, 876, 282 };
    stripArea = { 20, 394, 860, 34 };

    S ("velo").setBounds (28, 398, 130, 26);
    T ("mono").setBounds (172, 398, 70, 26);
    T ("legato").setBounds (246, 398, 84, 26);
    undoBtn.setBounds (346, 397, 28, 28);
    redoBtn.setBounds (378, 397, 28, 28);
    S ("glidecurve").setBounds (424, 398, 200, 26);
    S ("gain").setBounds (640, 398, 232, 26);

    columnRects.clear();

    // ADSR column
    columnRects.push_back ({ 24, 430, 148, 222 });
    T ("lock_env").setBounds (28, 434, 20, 20);
    const char* adsr[] = { "attack", "decay", "sustain", "release" };
    for (int i = 0; i < 4; ++i)
        S (adsr[i]).setBounds (32, 458 + i * 37, 132, 32);
    envArea = { 32, 608, 132, 38 };

    struct Col { int x; const char* lock; const char* knob; const char* a; const char* b; };
    const Col cols[] = {
        { 176, "lock_kick", "kick", "knock", "transient" },
        { 328, "lock_drive", "drive", "mix", "noise" },
        { 480, "lock_tone", "tone", "warp", "filter" },
        { 632, "lock_schain", "schain", "speed", "shape" },
    };
    for (const auto& c : cols)
    {
        columnRects.push_back ({ c.x, 430, 148, 222 });
        T (c.lock).setBounds (c.x + 4, 434, 20, 20);
        S (c.knob).setBounds (c.x + 16, 452, 116, 116);
        S (c.a).setBounds (c.x + 8, 574, 132, 32);
        S (c.b).setBounds (c.x + 8, 610, 132, 32);
    }

    // glide column
    columnRects.push_back ({ 784, 430, 92, 222 });
    T ("lock_glide").setBounds (788, 434, 20, 20);
    S ("glide").setBounds (788, 454, 84, 84);
    T ("always").setBounds (790, 550, 84, 24);
    T ("sync").setBounds (790, 578, 84, 24);
    T ("scaled").setBounds (790, 606, 84, 24);
}

//==============================================================================
void VeloAudioProcessorEditor::drawEnvelope (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto p = proc.readParams();
    g.setColour (neon::lcd);
    g.fillRoundedRectangle (area, 5.0f);
    g.setColour (neon::edge);
    g.drawRoundedRectangle (area, 5.0f, 1.0f);

    const float aw = 8.0f + 28.0f * p.attack, dw = 14.0f + 44.0f * p.decay, hold = 22.0f, rw = 10.0f + 36.0f * p.release;
    const float total = aw + dw + hold + rw;
    const float k = (area.getWidth() - 12.0f) / total;
    const float x0 = area.getX() + 6.0f;
    const float yTop = area.getY() + 6.0f, yBot = area.getBottom() - 6.0f;
    const float ySus = yBot - (yBot - yTop) * p.sustain;

    juce::Path path;
    path.startNewSubPath (x0, yBot);
    path.lineTo (x0 + aw * k, yTop);
    path.quadraticTo (x0 + (aw + dw * 0.35f) * k, ySus, x0 + (aw + dw) * k, ySus);
    path.lineTo (x0 + (aw + dw + hold) * k, ySus);
    path.quadraticTo (x0 + (aw + dw + hold + rw * 0.3f) * k, yBot, x0 + total * k, yBot);
    neon::glowStroke (g, path, neon::amber, 1.6f);
}

void VeloAudioProcessorEditor::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto b = getLocalBounds().toFloat();

    g.setGradientFill (ColourGradient (neon::bgTop, 0.0f, 0.0f, neon::bgBottom, 0.0f, b.getHeight(), false));
    g.fillAll();

    // faint cyber grid
    g.setColour (neon::cyan.withAlpha (0.035f));
    for (int gx = 0; gx < getWidth(); gx += 30)
        g.drawVerticalLine (gx, 0.0f, (float) getHeight());
    for (int gy = 0; gy < getHeight(); gy += 30)
        g.drawHorizontalLine (gy, 0.0f, (float) getWidth());

    // top bar
    if (logo != nullptr)
        logo->drawWithin (g, Rectangle<float> (18.0f, 6.0f, 150.0f, 44.0f), RectanglePlacement::xLeft | RectanglePlacement::yMid, 1.0f);
    g.setGradientFill (ColourGradient (neon::pink, 0.0f, 0.0f, neon::cyan, b.getWidth(), 0.0f, false));
    g.fillRect (0.0f, 55.0f, b.getWidth(), 1.5f);
    g.setColour (neon::textDim);
    g.setFont (neon::makeFont (11.0f));
    g.drawText ("NEON 808 GENERATOR", Rectangle<float> (650.0f, 14.0f, 236.0f, 28.0f), Justification::centredRight, false);

    // style LCD
    const int styleIdx = proc.getStyleIndex();
    const auto accent = neon::styleAccent (styleIdx);
    const auto lcd = lcdStyle.toFloat();
    g.setColour (neon::lcd);
    g.fillRoundedRectangle (lcd, 8.0f);
    g.setColour (Colours::black.withAlpha (0.2f));
    for (float yy = lcd.getY() + 2.0f; yy < lcd.getBottom() - 2.0f; yy += 4.0f)
        g.drawHorizontalLine ((int) yy, lcd.getX() + 2.0f, lcd.getRight() - 2.0f);
    const String name = velo::styleName (styleIdx);
    const auto textArea = lcd.reduced (44.0f, 6.0f).withTrimmedBottom (26.0f);
    for (int k = 3; k >= 1; --k)
    {
        g.setColour (accent.withAlpha (0.05f * (float) (4 - k)));
        g.setFont (neon::makeFont (38.0f + (float) k * 3.0f));
        g.drawText (name, textArea, Justification::centred, false);
    }
    g.setColour (accent.brighter (0.5f));
    g.setFont (neon::makeFont (38.0f));
    g.drawText (name, textArea, Justification::centred, false);
    g.setColour (neon::textDim);
    g.setFont (neon::makeFont (10.0f));
    g.drawText ("STYLE", lcd.reduced (44.0f, 6.0f).removeFromTop (12.0f), Justification::topLeft, false);
    {
        const int n = proc.getTasteCount();
        const String info = n == 0 ? String ("RATE 808S TO TRAIN THE AI")
                                   : "AI: " + String (n) + " RATED" + (proc.aiReady() ? "" : " (NEEDS 4)");
        g.setColour (neon::textDim);
        g.setFont (neon::makeFont (10.5f));
        g.drawText (info, Rectangle<float> (lcd.getX() + 214.0f, lcd.getBottom() - 27.0f, lcd.getWidth() - 258.0f, 22.0f),
                    Justification::centredLeft, false);
    }
    g.setColour (accent.withAlpha (0.55f));
    g.drawRoundedRectangle (lcd.reduced (0.5f), 8.0f, 1.5f);

    // control deck
    g.setColour (neon::panel);
    g.fillRoundedRectangle (deckArea.toFloat(), 14.0f);
    g.setColour (neon::edge);
    g.drawRoundedRectangle (deckArea.toFloat().reduced (0.5f), 14.0f, 1.6f);
    g.setColour (neon::lcd);
    g.fillRoundedRectangle (stripArea.toFloat(), 8.0f);
    g.setColour (neon::edge);
    g.drawRoundedRectangle (stripArea.toFloat(), 8.0f, 1.0f);

    for (const auto& r : columnRects)
    {
        g.setColour (neon::panelHi.withAlpha (0.55f));
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (neon::edge.withAlpha (0.7f));
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.0f, 1.0f);
    }

    drawEnvelope (g, envArea.toFloat());
}

//==============================================================================
float VeloAudioProcessorEditor::leverCurve (double t)
{
    if (t < 0.0)
        return 0.0f;
    if (t < 0.22)
    {
        const float u = (float) (t / 0.22);
        return u * u * (3.0f - 2.0f * u);                   // pull down
    }
    if (t < 0.34)
        return 1.0f;                                         // hold at the bottom
    if (t < 0.95)
    {
        const float u = (float) ((t - 0.34) / 0.61);         // spring back with a bounce
        const float c1 = 1.2f, c3 = c1 + 1.0f;
        const float e = 1.0f + c3 * std::pow (u - 1.0f, 3.0f) + c1 * std::pow (u - 1.0f, 2.0f);
        return 1.0f - e;
    }
    return 0.0f;
}

void VeloAudioProcessorEditor::startPull()
{
    if (animating)
        return;

    pendingPull = proc.makePull();
    int s[3];
    ReelPanel::symbolsFromSeed (pendingPull.seed, s);
    reels.startSpin (s);
    reels.setMode (1);
    mascot.setState (MascotView::State::Wow);
    lever.setBusy (true);

    landed = false;
    jackpot = false;
    animating = true;
    animStartMs = juce::Time::getMillisecondCounterHiRes();
}

void VeloAudioProcessorEditor::tickAnimation (double t)
{
    lever.setPull (leverCurve (t));
    reels.setTime (t);
    mascot.setBob (t < reels.getDuration() ? (float) std::sin (t * 20.0) * 3.0f : 0.0f);

    if (! landed && t >= reels.getDuration())
    {
        landed = true;
        proc.applyPull (pendingPull);

        int s[3];
        ReelPanel::symbolsFromSeed (pendingPull.seed, s);
        jackpot = (s[0] == s[1] && s[1] == s[2]);
        reels.setMode (jackpot ? 2 : 0);
        refreshPreview (proc.readParams());
        repaint();
    }

    const double endT = reels.getDuration() + 0.6 + (jackpot ? 1.4 : 0.0);
    if (t >= endT)
    {
        animating = false;
        lever.setBusy (false);
        lever.setPull (0.0f);
        reels.setMode (0);
        reels.setTime (-1.0);
        reels.repaint();
        mascot.setBob (0.0f);
        mascot.setState (MascotView::State::Idle);
    }
}

void VeloAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    waveform.tick();

    if (animating)
    {
        tickAnimation ((now - animStartMs) * 0.001);
    }
    else
    {
        if (mascot.getState() == MascotView::State::Idle && now >= nextBlinkMs)
        {
            mascot.setState (MascotView::State::Blink);
            blinkEndMs = now + 130.0;
            nextBlinkMs = now + 2500.0 + 3500.0 * (double) juce::Random::getSystemRandom().nextFloat();
        }
        else if (mascot.getState() == MascotView::State::Blink && now >= blinkEndMs)
        {
            mascot.setState (MascotView::State::Idle);
        }
    }

    // value read-outs on hover
    for (size_t i = 0; i < hoverTargets.size(); ++i)
    {
        const bool h = hoverTargets[i]->isMouseOverOrDragging();
        if (h != hoverState[i])
        {
            hoverState[i] = h;
            hoverTargets[i]->repaint();
        }
    }

    // parameter / wavetable changes -> refresh the 808 preview
    const auto cur = proc.readParams();
    if (proc.getTableVersion() != lastTableVersion || ! velo::sameParams (cur, lastParams))
    {
        refreshPreview (cur);
        repaint (envArea);
    }

    const int styleIdx = proc.getStyleIndex();
    if (styleIdx != lastStyleIdx)
    {
        lastStyleIdx = styleIdx;
        waveform.setAccent (neon::styleAccent (styleIdx));
        styleLeft.setAccent (neon::styleAccent (styleIdx));
        styleRight.setAccent (neon::styleAccent (styleIdx));
        repaint (lcdStyle);
    }

    if (proc.getTasteCount() != lastTasteCount)
    {
        lastTasteCount = proc.getTasteCount();
        repaint (lcdStyle);
    }

    const bool cu = proc.canUndo(), cr = proc.canRedo();
    if (cu != lastCanUndo || cr != lastCanRedo)
    {
        lastCanUndo = cu;
        lastCanRedo = cr;
        undoBtn.setEnabled (cu);
        redoBtn.setEnabled (cr);
    }
}

//==============================================================================
void VeloAudioProcessorEditor::refreshPreview (const velo::Params& p)
{
    if (auto tbl = proc.getUiTable())
    {
        previewBuf = velo::renderSample (p, *tbl, 44100.0);
        waveform.setData (previewBuf);
    }
    lastParams = p;
    lastTableVersion = proc.getTableVersion();
}

void VeloAudioProcessorEditor::syncAfterPatchChange()
{
    int s[3];
    ReelPanel::symbolsFromSeed (proc.getSeed(), s);
    reels.setSymbolsImmediate (s);
    refreshPreview (proc.readParams());
    repaint();
}

juce::String VeloAudioProcessorEditor::makeSampleName() const
{
    juce::String n = juce::String ("Velo_808_") + juce::String (velo::styleName (proc.getTableStyle())).replaceCharacter ('-', '_')
                     + "_" + juce::String::toHexString ((juce::int64) proc.getSeed()) + ".wav";
    return juce::File::createLegalFileName (n);
}

juce::File VeloAudioProcessorEditor::makeDragFile()
{
    if (previewBuf.empty())
        return {};
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Velo");
    dir.createDirectory();
    auto f = dir.getChildFile (makeSampleName());
    const auto wav = velo::makeWav (previewBuf, 44100, 24);
    if (! f.replaceWithData (wav.data(), wav.size()))
        return {};
    proc.rateCurrent (true, true);   // dragging an 808 out counts as a like
    return f;
}

void VeloAudioProcessorEditor::exportWav()
{
    if (previewBuf.empty())
        return;

    chooser = std::make_unique<juce::FileChooser> ("Export 808",
              juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (makeSampleName()), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == juce::File())
                                  return;
                              f = f.withFileExtension ("wav");
                              const auto wav = velo::makeWav (previewBuf, 44100, 24);
                              const bool ok = f.replaceWithData (wav.data(), wav.size());
                              juce::ignoreUnused (ok);
                              if (ok)
                                  proc.rateCurrent (true, true);   // exporting counts as a like
                          });
}

//==============================================================================
juce::File VeloAudioProcessorEditor::presetDir() const
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Velo").getChildFile ("Presets");
    d.createDirectory();
    return d;
}

void VeloAudioProcessorEditor::rebuildPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addItem ("NEW 808", 1);
    presetFiles.clear();

    auto files = presetDir().findChildFiles (juce::File::findFiles, false, "*.velopreset");
    files.sort();
    int id = 2;
    for (const auto& f : files)
    {
        presetBox.addItem (f.getFileNameWithoutExtension(), id++);
        presetFiles.add (f);
    }
    presetBox.setText ("NEW 808", juce::dontSendNotification);
}

void VeloAudioProcessorEditor::savePreset()
{
    auto name = presetBox.getText().trim();
    if (name.isEmpty() || name == "NEW 808")
        name = "Velo " + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S");

    const auto file = presetDir().getChildFile (juce::File::createLegalFileName (name) + ".velopreset");
    if (auto xml = proc.patchToXml (proc.capturePatch()))
    {
        const bool ok = xml->writeTo (file);
        juce::ignoreUnused (ok);
    }
    proc.rateCurrent (true, true);   // saving a preset counts as a like
    rebuildPresetList();
    presetBox.setText (name, juce::dontSendNotification);
}

void VeloAudioProcessorEditor::loadPreset (const juce::File& f)
{
    if (auto xml = juce::parseXML (f))
        if (xml->hasTagName ("VELOPRESET"))
        {
            proc.applyPatchAsNew (proc.xmlToPatch (*xml));
            syncAfterPatchChange();
        }
}
