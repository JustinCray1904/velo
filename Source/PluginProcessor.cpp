#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct FloatDef { const char* id; const char* name; float def; };
const FloatDef kFloatDefs[] = {
    { "attack", "Attack", 0.0f },   { "decay", "Decay", 0.7f },       { "sustain", "Sustain", 0.3f },
    { "release", "Release", 0.5f }, { "kick", "Kick", 0.6f },         { "knock", "Knock", 0.3f },
    { "transient", "Transient", 0.4f }, { "drive", "Drive", 0.35f },  { "mix", "Mix", 0.6f },
    { "noise", "Noise", 0.05f },    { "tone", "Tone", 0.5f },         { "warp", "Warp", 0.4f },
    { "filter", "Filter", 0.85f },  { "schain", "S-Chain", 0.0f },    { "speed", "Speed", 0.5f },
    { "shape", "Shape", 0.5f },     { "glide", "Glide", 0.0f },       { "glidecurve", "Glide Curve", 0.5f },
    { "velo", "Velo", 0.0f },       { "gain", "Gain", 0.8f }
};

struct BoolDef { const char* id; const char* name; bool def; };
const BoolDef kBoolDefs[] = {
    { "ai", "AI Learn", false }, { "mono", "Mono", true },          { "legato", "Legato", false },
    { "always", "Glide Always", false }, { "sync", "Glide Sync", false }, { "scaled", "Glide Scaled", false },
    { "lock_env", "Lock Envelope", false }, { "lock_kick", "Lock Kick", false }, { "lock_drive", "Lock Drive", false },
    { "lock_tone", "Lock Tone", false }, { "lock_schain", "Lock S-Chain", false }, { "lock_glide", "Lock Glide", false }
};
} // namespace

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout VeloAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& d : kFloatDefs)
    {
        auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v * 100.0f, 1) + "%"; });
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name,
                                                                 juce::NormalisableRange<float> (0.0f, 1.0f), d.def, attrs));
    }

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style",
                                                              juce::StringArray { "Aggressive", "Clean", "Dirty", "Lo-Fi", "Unique" }, 0));

    for (const auto& d : kBoolDefs)
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, 1 }, d.name, d.def));

    return layout;
}

const std::vector<juce::String>& VeloAudioProcessor::patchParamIds()
{
    static const std::vector<juce::String> ids = {
        "attack", "decay", "sustain", "release", "kick", "knock", "transient", "drive", "mix", "noise", "tone", "warp",
        "filter", "schain", "speed", "shape", "glide", "glidecurve", "velo", "gain",
        "mono", "legato", "always", "sync", "scaled"
    };
    return ids;
}

//==============================================================================
VeloAudioProcessor::VeloAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VELO", createLayout())
{
    auto rp = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw.attack = rp ("attack");   raw.decay = rp ("decay");       raw.sustain = rp ("sustain");
    raw.release = rp ("release"); raw.kick = rp ("kick");         raw.knock = rp ("knock");
    raw.transient = rp ("transient"); raw.drive = rp ("drive");   raw.mix = rp ("mix");
    raw.noise = rp ("noise");     raw.tone = rp ("tone");         raw.warp = rp ("warp");
    raw.filter = rp ("filter");   raw.schain = rp ("schain");     raw.speed = rp ("speed");
    raw.shape = rp ("shape");     raw.glide = rp ("glide");       raw.glidecurve = rp ("glidecurve");
    raw.velo = rp ("velo");       raw.gain = rp ("gain");
    raw.mono = rp ("mono");       raw.legato = rp ("legato");     raw.always = rp ("always");
    raw.ai = rp ("ai");
    raw.sync = rp ("sync");       raw.scaled = rp ("scaled");     raw.style = rp ("style");
    raw.lockEnv = rp ("lock_env");   raw.lockKick = rp ("lock_kick");   raw.lockDrive = rp ("lock_drive");
    raw.lockTone = rp ("lock_tone"); raw.lockSchain = rp ("lock_schain"); raw.lockGlide = rp ("lock_glide");

    apvts.state.setProperty ("seed", (juce::int64) seed, nullptr);
    apvts.state.setProperty ("tableStyle", tableStyle, nullptr);
    regenerateTable();
    pushHistory();

    const auto tf = tasteFile();
    if (tf.existsAsFile())
        taste.deserialize (tf.loadFileAsString().toStdString());
}

//==============================================================================
velo::Params VeloAudioProcessor::readParams() const
{
    velo::Params p;
    p.attack = raw.attack->load();     p.decay = raw.decay->load();       p.sustain = raw.sustain->load();
    p.release = raw.release->load();   p.kick = raw.kick->load();         p.knock = raw.knock->load();
    p.transient = raw.transient->load(); p.drive = raw.drive->load();     p.mix = raw.mix->load();
    p.noise = raw.noise->load();       p.tone = raw.tone->load();         p.warp = raw.warp->load();
    p.filter = raw.filter->load();     p.schain = raw.schain->load();     p.speed = raw.speed->load();
    p.shape = raw.shape->load();       p.glide = raw.glide->load();       p.glideCurve = raw.glidecurve->load();
    p.velo = raw.velo->load();         p.gain = raw.gain->load();
    p.mono = raw.mono->load() > 0.5f;  p.legato = raw.legato->load() > 0.5f;
    p.always = raw.always->load() > 0.5f; p.sync = raw.sync->load() > 0.5f; p.scaled = raw.scaled->load() > 0.5f;
    return p;
}

velo::Locks VeloAudioProcessor::readLocks() const
{
    velo::Locks l;
    l.env = raw.lockEnv->load() > 0.5f;
    l.kick = raw.lockKick->load() > 0.5f;
    l.drive = raw.lockDrive->load() > 0.5f;
    l.tone = raw.lockTone->load() > 0.5f;
    l.schain = raw.lockSchain->load() > 0.5f;
    l.glide = raw.lockGlide->load() > 0.5f;
    return l;
}

int VeloAudioProcessor::getStyleIndex() const
{
    return juce::jlimit (0, (int) velo::NumStyles - 1, (int) std::lround (raw.style->load()));
}

void VeloAudioProcessor::stepStyle (int delta)
{
    const int n = (int) velo::NumStyles;
    const int s = ((getStyleIndex() + delta) % n + n) % n;
    if (auto* prm = apvts.getParameter ("style"))
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) s));
}

//==============================================================================
void VeloAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    synth.prepare (sampleRate);
    synth.setParams (readParams(), true);
}

bool VeloAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void VeloAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh == 0 || numSamples == 0)
        return;

    {
        const juce::SpinLock::ScopedTryLockType sl (tableLock);
        if (sl.isLocked() && hasPending)
        {
            std::swap (activeTable, pendingTable);   // the old table ends up in pendingTable and is freed on the message thread
            hasPending = false;
            synth.setTable (activeTable.get());
        }
    }

    synth.setParams (readParams(), false);

    if (auto* ph = getPlayHead())
    {
        const auto pos = ph->getPosition();
        if (pos.hasValue())
        {
            const auto bpm = pos->getBpm();
            if (bpm.hasValue())
                synth.setTempo (*bpm);
        }
    }

    if (auditionRequest.exchange (0) != 0)   // click on the waveform: play the 808 at C1
    {
        if (auditioning)
            synth.noteOff (velo::kRootNote);
        synth.noteOn (velo::kRootNote, 1.0f);
        auditioning = true;
        auditionSamplesLeft = (int) (1.5 * currentSampleRate);
    }

    float* left = buffer.getWritePointer (0);
    int done = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, numSamples, meta.samplePosition);
        if (at > done)
        {
            synth.render (left + done, at - done);
            done = at;
        }
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
            synth.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            synth.noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            synth.allNotesOff();
    }
    if (done < numSamples)
        synth.render (left + done, numSamples - done);

    if (auditioning)
    {
        auditionSamplesLeft -= numSamples;
        if (auditionSamplesLeft <= 0)
        {
            synth.noteOff (velo::kRootNote);
            auditioning = false;
        }
    }

    for (int ch = 1; ch < numCh; ++ch)
        buffer.copyFrom (ch, 0, left, numSamples);
}

//==============================================================================
void VeloAudioProcessor::regenerateTable()
{
    auto ui = std::make_shared<velo::WavetableSet>();
    velo::generateWavetable (*ui, tableStyle, seed);
    auto audio = std::make_unique<velo::WavetableSet> (*ui);
    {
        const juce::SpinLock::ScopedLockType sl (tableLock);
        pendingTable = std::move (audio);
        hasPending = true;
    }
    uiTable = ui;
    ++tableVersion;
}

void VeloAudioProcessor::setSeedAndStyle (juce::uint32 newSeed, int newStyle)
{
    seed = newSeed;
    tableStyle = juce::jlimit (0, (int) velo::NumStyles - 1, newStyle);
    apvts.state.setProperty ("seed", (juce::int64) seed, nullptr);
    apvts.state.setProperty ("tableStyle", tableStyle, nullptr);
    regenerateTable();
}

void VeloAudioProcessor::setNormalised (const juce::String& id, float v)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
}

//==============================================================================
VeloAudioProcessor::PullResult VeloAudioProcessor::makePull()
{
    const int style = getStyleIndex();
    const auto base = readParams();
    const auto locks = readLocks();
    auto& rnd = juce::Random::getSystemRandom();

    auto candidate = [&]
    {
        PullResult r;
        r.seed = (juce::uint32) rnd.nextInt64();
        if (r.seed == 0)
            r.seed = 1;
        r.style = style;
        r.params = base;
        velo::Rng rng (r.seed ^ 0xA5A5F00Du);
        velo::randomize (r.params, style, rng, locks);
        return r;
    };

    // AI on: draw 48 candidates and keep the one the taste model likes best (15% of pulls explore at random)
    if (raw.ai->load() > 0.5f && taste.ready() && rnd.nextFloat() > 0.15f)
    {
        auto best = candidate();
        float bestScore = taste.score (velo::TasteModel::features (best.params, style));
        for (int i = 1; i < 48; ++i)
        {
            auto c = candidate();
            const float sc = taste.score (velo::TasteModel::features (c.params, style)) + 0.02f * rnd.nextFloat();
            if (sc > bestScore)
            {
                bestScore = sc;
                best = c;
            }
        }
        return best;
    }
    return candidate();
}

juce::File VeloAudioProcessor::tasteFile() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Velo").getChildFile ("taste.dat");
}

void VeloAudioProcessor::saveTaste() const
{
    const auto f = tasteFile();
    f.getParentDirectory().createDirectory();
    const bool ok = f.replaceWithText (juce::String (taste.serialize()));
    juce::ignoreUnused (ok);
}

void VeloAudioProcessor::rateCurrent (bool liked, bool automatic)
{
    if (automatic)
    {
        if (seed == lastAutoRatedSeed)
            return;
        lastAutoRatedSeed = seed;
    }
    taste.add (velo::TasteModel::features (readParams(), tableStyle), liked);
    taste.train();
    saveTaste();
}

void VeloAudioProcessor::applyPull (const PullResult& r)
{
    const auto& p = r.params;
    setNormalised ("attack", p.attack);     setNormalised ("decay", p.decay);
    setNormalised ("sustain", p.sustain);   setNormalised ("release", p.release);
    setNormalised ("kick", p.kick);         setNormalised ("knock", p.knock);
    setNormalised ("transient", p.transient);
    setNormalised ("drive", p.drive);       setNormalised ("mix", p.mix);       setNormalised ("noise", p.noise);
    setNormalised ("tone", p.tone);         setNormalised ("warp", p.warp);     setNormalised ("filter", p.filter);
    setNormalised ("schain", p.schain);     setNormalised ("speed", p.speed);   setNormalised ("shape", p.shape);
    setNormalised ("glide", p.glide);
    setSeedAndStyle (r.seed, r.style);
    pushHistory();
}

//==============================================================================
VeloAudioProcessor::Patch VeloAudioProcessor::capturePatch() const
{
    Patch p;
    p.seed = seed;
    p.tableStyle = tableStyle;
    for (const auto& id : patchParamIds())
        p.values.push_back (apvts.getParameter (id)->getValue());
    return p;
}

void VeloAudioProcessor::applyPatch (const Patch& p)
{
    const auto& ids = patchParamIds();
    for (size_t i = 0; i < ids.size() && i < p.values.size(); ++i)
        setNormalised (ids[i], p.values[i]);

    if (auto* prm = apvts.getParameter ("style"))
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) p.tableStyle));

    setSeedAndStyle (p.seed, p.tableStyle);
}

void VeloAudioProcessor::applyPatchAsNew (const Patch& p)
{
    applyPatch (p);
    pushHistory();
}

bool VeloAudioProcessor::samePatch (const Patch& a, const Patch& b)
{
    if (a.seed != b.seed || a.tableStyle != b.tableStyle || a.values.size() != b.values.size())
        return false;
    for (size_t i = 0; i < a.values.size(); ++i)
        if (std::abs (a.values[i] - b.values[i]) > 1.0e-5f)
            return false;
    return true;
}

void VeloAudioProcessor::pushHistory()
{
    if (historyPos + 1 < (int) history.size())
        history.resize ((size_t) historyPos + 1);
    history.push_back (capturePatch());
    if (history.size() > 200)
        history.erase (history.begin());
    historyPos = (int) history.size() - 1;
}

bool VeloAudioProcessor::canUndo() const
{
    if (historyPos < 0)
        return false;
    return historyPos > 0 || ! samePatch (capturePatch(), history[(size_t) historyPos]);
}

bool VeloAudioProcessor::canRedo() const { return historyPos + 1 < (int) history.size(); }

void VeloAudioProcessor::undo()
{
    if (! canUndo())
        return;
    // first undo discards manual tweaks made since the last pull, the next one steps back through pulls
    if (! samePatch (capturePatch(), history[(size_t) historyPos]))
        applyPatch (history[(size_t) historyPos]);
    else if (historyPos > 0)
        applyPatch (history[(size_t) --historyPos]);
}

void VeloAudioProcessor::redo()
{
    if (canRedo())
        applyPatch (history[(size_t) ++historyPos]);
}

//==============================================================================
std::unique_ptr<juce::XmlElement> VeloAudioProcessor::patchToXml (const Patch& p) const
{
    auto xml = std::make_unique<juce::XmlElement> ("VELOPRESET");
    xml->setAttribute ("seed", juce::String ((juce::int64) p.seed));
    xml->setAttribute ("tableStyle", p.tableStyle);
    const auto& ids = patchParamIds();
    for (size_t i = 0; i < ids.size() && i < p.values.size(); ++i)
        xml->setAttribute (ids[i], (double) p.values[i]);
    return xml;
}

VeloAudioProcessor::Patch VeloAudioProcessor::xmlToPatch (const juce::XmlElement& xml) const
{
    Patch p = capturePatch();   // missing attributes keep their current values
    p.seed = (juce::uint32) xml.getStringAttribute ("seed", juce::String ((juce::int64) p.seed)).getLargeIntValue();
    p.tableStyle = juce::jlimit (0, (int) velo::NumStyles - 1, xml.getIntAttribute ("tableStyle", p.tableStyle));
    const auto& ids = patchParamIds();
    for (size_t i = 0; i < ids.size() && i < p.values.size(); ++i)
        p.values[i] = (float) xml.getDoubleAttribute (ids[i], (double) p.values[i]);
    return p;
}

//==============================================================================
void VeloAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("seed", (juce::int64) seed, nullptr);
    apvts.state.setProperty ("tableStyle", tableStyle, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VeloAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            const auto s = (juce::int64) apvts.state.getProperty ("seed", (juce::int64) 0x5EED);
            const int st = (int) apvts.state.getProperty ("tableStyle", 0);
            setSeedAndStyle ((juce::uint32) s, st);
            history.clear();
            historyPos = -1;
            pushHistory();
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* VeloAudioProcessor::createEditor()
{
    return new VeloAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VeloAudioProcessor();
}
