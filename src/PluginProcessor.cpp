#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Synth.h"

using namespace juce;

static StringArray keyNames() { return { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" }; }

static AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray scaleNames, typeNames;
    for (auto& s : theory::scales())     scaleNames.add (s.name);
    for (auto& t : theory::chordTypes()) typeNames.add (t.name);

    const auto choice = [&l] (const char* id, const char* name, StringArray opts, int def)
        { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, opts, def)); };
    const auto toggle = [&l] (const char* id, const char* name, bool def)
        { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    const auto amount = [&l] (const char* id, const char* name, float max, float def)
        { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, max, 1.0f), def)); };

    choice ("key", "Key", keyNames(), 0);
    choice ("scale", "Scale", scaleNames, 0);
    choice ("type", "Chord type", typeNames, 0);
    choice ("voicing", "Voicing", { "Close", "Open", "Drop 2", "Spread", "Shell" }, 0);
    choice ("inversion", "Inversion", { "Root", "1st", "2nd", "3rd" }, 0);
    choice ("octave", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2);
    choice ("melody", "Melody notes", { "As played", "Snap to scale", "Snap to pentatonic", "Snap to chord" }, 1);
    choice ("sound", "Sound", { "Off (MIDI only)", "Keys", "Pad", "Pluck" }, 1);
    toggle ("smooth", "Smooth voicing", true);
    toggle ("bass", "Add bass note", true);
    toggle ("keys", "Keyboard triggers", true);
    toggle ("slotkeys", "16 slot keys", false);
    toggle ("sync", "Follow Live", true);
    amount ("strum", "Strum", 80.0f, 0.0f);
    amount ("human", "Humanise", 100.0f, 15.0f);
    amount ("volume", "Volume", 100.0f, 70.0f);
    return l;
}

ChordShaperProcessor::ChordShaperProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "ChordShaper", createLayout())
{
    for (auto& b : beats) b = 4;
    for (int i = 0; i < 24; ++i) synth.addVoice (new BasicVoice (&lastSound));
    synth.addSound (new BasicSound());
    previousUpper.reserve (32);
    captured.notes.reserve (4096);
    openNotes.fill (-1);
}

bool ChordShaperProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono();
}

void ChordShaperProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    synth.setCurrentPlaybackSampleRate (sr);
    synth.allNotesOff (0, false);
    reverb.setSampleRate (sr);
    reverb.setParameters ({ 0.55f, 0.5f, 0.16f, 0.9f, 1.0f, 0.0f });
    reverb.reset();
    gain.reset (sr, 0.03);
    out.ensureSize ((size_t) jmax (4096, block));
    for (auto& g : groups) g.count = 0;
    for (auto& p : pending) p.used = false;
    refCount.fill (0);
    for (auto& s : sounding) s = false;
    for (auto& k : pressed) k = false;
    seqActive = false; seqIndex = -1; seqCycle = -1;
}

//==============================================================================
void ChordShaperProcessor::setChoice (const char* id, int value)
{
    if (auto* p = params.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
        p->endChangeGesture();
    }
}

void ChordShaperProcessor::push (Command c)
{
    const auto w = fifo.write (1);
    if (w.blockSize1 > 0) commands[(size_t) w.startIndex1] = c;
    else if (w.blockSize2 > 0) commands[(size_t) w.startIndex2] = c;
}

void ChordShaperProcessor::audition (const theory::Chord& c) { if (c.valid()) push ({ Command::chordOn, c.pack(), 0 }); }
void ChordShaperProcessor::stopAudition()                    { push ({ Command::chordOff, 0, 0 }); }
void ChordShaperProcessor::pressKey (int note, bool down)    { push ({ down ? Command::keyOn : Command::keyOff, 0, note }); }

int ChordShaperProcessor::steppedBeats (int slot, int direction) const
{
    // A length that isn't a whole number of bars goes to the nearest whole bar in that direction.
    const int now = getBeats (slot), perBar = getBeatsPerBar();
    const int bars = direction > 0 ? now / perBar + 1 : (now + perBar - 1) / perBar - 1;
    return bars < 1 || bars > maxBars() ? now : bars * perBar;
}

void ChordShaperProcessor::loadProgression (int index)
{
    const auto& p = theory::progressions()[(size_t) index];
    for (int i = 0; i < numSlots; ++i)
    {
        beats[(size_t) i] = 4;
        slots[(size_t) i] = i < (int) p.degrees.size()
            ? theory::diatonicChord (choice ("key"), choice ("scale"), p.degrees[(size_t) i], choice ("type")).pack() : 0;
    }
    slotsChanged();
}

theory::VoicingOptions ChordShaperProcessor::voicingOptions() const
{
    theory::VoicingOptions o;
    o.voicing = choice ("voicing"); o.inversion = choice ("inversion"); o.octave = choice ("octave") - 2;
    o.smooth = choice ("smooth") != 0; o.bass = choice ("bass") != 0;
    return o;
}

// Voices the whole progression from the first slot, so it sounds the same every time and matches the exported MIDI.
std::array<theory::Notes, ChordShaperProcessor::numSlots> ChordShaperProcessor::voiceSlots() const
{
    std::array<theory::Notes, numSlots> r;
    const auto o = voicingOptions();
    theory::Notes prev;
    for (int i = 0; i < numSlots; ++i)
        if (const auto c = getSlot (i); c.valid())
            r[(size_t) i] = prev = theory::voiceUpper (c, o, prev);
    return r;
}

MidiFile ChordShaperProcessor::writeMidi (const std::vector<Step>& steps, const String& name) const
{
    constexpr double ppq = 960;
    MidiMessageSequence seq;
    seq.addEvent (MidiMessage::textMetaEvent (3, name), 0);                 // the track name, which Live uses as the clip name
    seq.addEvent (MidiMessage::tempoMetaEvent (roundToInt (60000000.0 / jmax (20.0, lastBpm.load()))), 0);
    double t = 0;
    for (auto& s : steps)
    {
        const double len = s.beats * ppq;
        for (int n : s.notes)
        {
            seq.addEvent (MidiMessage::noteOn (1, n, (uint8) 96), t);
            seq.addEvent (MidiMessage::noteOff (1, n), t + len - 1);
        }
        t += len;
    }
    seq.addEvent (MidiMessage::endOfTrack(), t);
    seq.updateMatchedPairs();
    MidiFile f;
    f.setTicksPerQuarterNote ((int) ppq);
    f.addTrack (seq);
    return f;
}

String ChordShaperProcessor::progressionName() const
{
    StringArray names;
    for (int i = 0; i < numSlots; ++i)
        if (const auto c = getSlot (i); c.valid()) names.add (String (theory::chordName (c)));
    return names.joinIntoString (" ");
}

MidiFile ChordShaperProcessor::createMidiFile() const
{
    std::vector<Step> steps;
    const auto voiced = voiceSlots();
    for (int i = 0; i < numSlots; ++i)
        if (const auto c = getSlot (i); c.valid())
            steps.push_back ({ theory::withBass (voiced[(size_t) i], c, voicingOptions()), getBeats (i) });
    return writeMidi (steps, progressionName());
}

MidiFile ChordShaperProcessor::createMidiFile (const theory::Chord& c, int numBeats) const
{
    const auto o = voicingOptions();
    return writeMidi ({ { theory::withBass (theory::voiceUpper (c, o, {}), c, o), numBeats } }, String (theory::chordName (c)));
}

MidiFile ChordShaperProcessor::createSlotMidiFile (int slot) const
{
    const auto c = getSlot (slot);
    return writeMidi ({ { theory::withBass (voiceSlots()[(size_t) slot], c, voicingOptions()), getBeats (slot) } }, String (theory::chordName (c)));
}

MidiFile ChordShaperProcessor::createBassMidiFile() const
{
    std::vector<Step> steps;
    const auto voiced = voiceSlots();
    for (int i = 0; i < numSlots; ++i)
        if (const auto c = getSlot (i); c.valid())
            steps.push_back ({ { theory::bassNote (voiced[(size_t) i], c, voicingOptions()) }, getBeats (i) });
    return writeMidi (steps, "Bass " + progressionName());
}

MidiFile ChordShaperProcessor::createBassMidiFile (const theory::Chord& c, int numBeats) const
{
    const auto o = voicingOptions();
    return writeMidi ({ { { theory::bassNote (theory::voiceUpper (c, o, {}), c, o) }, numBeats } }, "Bass " + String (theory::chordName (c)));
}

MidiFile ChordShaperProcessor::createSlotBassMidiFile (int slot) const
{
    const auto c = getSlot (slot);
    return writeMidi ({ { { theory::bassNote (voiceSlots()[(size_t) slot], c, voicingOptions()) }, getBeats (slot) } }, "Bass " + String (theory::chordName (c)));
}

//============================================================================== melody
void ChordShaperProcessor::startCapture()
{
    {
        const SpinLock::ScopedLockType l (melodyLock);
        captured.notes.clear(); captured.beatsPerBar = 4;
        openNotes.fill (-1);
        captureStarted = false; captureHost = false; captureClock = 0;
    }
    capturedCount = 0; captureEnded = false; preview = false; listening = true; capturing = true;
}

bool ChordShaperProcessor::finishCapture()
{
    capturing = false; listening = false; captureEnded = false;
    theory::Melody m;
    {
        const SpinLock::ScopedLockType l (melodyLock);
        m = captured;
        for (int n = 0; n < 128; ++n)                              // notes still held down
            if (openNotes[(size_t) n] >= 0 && captureClock > openNotes[(size_t) n] + 0.05)
                m.notes.push_back ({ openNotes[(size_t) n], captureClock - openNotes[(size_t) n], n });
    }
    if (m.notes.empty()) return false;
    setMelody (std::move (m));
    return true;
}

void ChordShaperProcessor::setMelody (theory::Melody m)
{
    std::sort (m.notes.begin(), m.notes.end(), [] (auto& a, auto& b) { return a.start < b.start; });
    if (m.notes.size() > 4096) m.notes.resize (4096);
    {
        const SpinLock::ScopedLockType l (melodyLock);
        std::swap (melody, m);
    }
    slotsChanged();
}

bool ChordShaperProcessor::loadMelody (const File& file)
{
    FileInputStream in (file);
    MidiFile f;
    if (! in.openedOk() || ! f.readFrom (in) || f.getTimeFormat() <= 0) return false;
    const double ppq = f.getTimeFormat();
    theory::Melody m;
    MidiMessageSequence sigs;
    f.findAllTimeSigEvents (sigs);
    if (sigs.getNumEvents() > 0)
    {
        int n = 4, d = 4;
        sigs.getEventPointer (0)->message.getTimeSignatureInfo (n, d);
        m.beatsPerBar = jlimit (1, 16, roundToInt (n * 4.0 / jmax (1, d)));
    }
    for (int t = 0; t < f.getNumTracks(); ++t)
    {
        MidiMessageSequence track (*f.getTrack (t));
        track.updateMatchedPairs();
        for (auto* e : track)
            if (e->message.isNoteOn() && e->message.getChannel() != 10 && e->noteOffObject != nullptr)
                m.notes.push_back ({ e->message.getTimeStamp() / ppq,
                                     jmax (0.05, (e->noteOffObject->message.getTimeStamp() - e->message.getTimeStamp()) / ppq), e->message.getNoteNumber() });
    }
    if (m.notes.empty()) return false;
    double first = 1e9;
    for (auto& n : m.notes) first = jmin (first, n.start);
    const double skip = std::floor (first / m.beatsPerBar + 0.001) * m.beatsPerBar;     // drop empty bars at the front
    for (auto& n : m.notes) n.start -= skip;
    setMelody (std::move (m));
    return true;
}

void ChordShaperProcessor::applyVariation (const theory::Variation& v)
{
    for (int i = 0; i < numSlots; ++i)
    {
        const bool used = i < (int) v.chords.size();
        beats[(size_t) i] = used ? jlimit (1, 32, v.beatsEach) : 4;
        slots[(size_t) i] = used ? v.chords[(size_t) i].pack() : 0;
    }
    slotsChanged();
}

//============================================================================== audio thread
void ChordShaperProcessor::capture (int note, bool on, double beat)
{
    const SpinLock::ScopedLockType l (melodyLock);
    if (! capturing || captureEnded) return;
    if (! captureStarted)
    {
        if (! on) return;
        captureStarted = true;
        if (! captureHost) captureBase = beat;                     // free playing starts on the first note
    }
    auto& open = openNotes[(size_t) note];
    const double at = jmax (0.0, beat - captureBase);
    if (open >= 0)
    {
        if (captured.notes.size() < 4096) captured.notes.push_back ({ open, jmax (0.05, at - open), note });
        open = -1;
    }
    if (on) { open = at; ++capturedCount; }
}

void ChordShaperProcessor::emitOn (int note, float velocity, int t)
{
    auto& r = refCount[(size_t) note];
    if (r > 0) out.addEvent (MidiMessage::noteOff (1, note), t);
    ++r;
    out.addEvent (MidiMessage::noteOn (1, note, velocity), t);
    sounding[(size_t) note] = true;
}

void ChordShaperProcessor::emitOff (int note, int t)
{
    auto& r = refCount[(size_t) note];
    if (r <= 0) return;
    if (--r == 0) { out.addEvent (MidiMessage::noteOff (1, note), t); sounding[(size_t) note] = false; }
}

void ChordShaperProcessor::releaseGroup (int group, int t)
{
    auto& g = groups[(size_t) group];
    for (auto& p : pending) if (p.used && p.group == group) p.used = false;
    for (int i = 0; i < g.count; ++i)
        if (g.started[(size_t) i]) emitOff (g.notes[(size_t) i], t);
    g.count = 0;
}

void ChordShaperProcessor::startGroup (int group, const theory::Notes& notes, float velocity, int t, bool isChord)
{
    releaseGroup (group, t);
    auto& g = groups[(size_t) group];
    g.isChord = isChord;
    g.count = jmin ((int) notes.size(), (int) g.notes.size());
    const float strum = isChord ? params.getRawParameterValue ("strum")->load() * 0.001f : 0.0f;
    const float human = isChord ? params.getRawParameterValue ("human")->load() * 0.01f : 0.0f;

    for (int i = 0; i < g.count; ++i)
    {
        g.notes[(size_t) i] = notes[(size_t) i];
        g.started[(size_t) i] = false;
        const float v = jlimit (0.05f, 1.0f, velocity + human * 0.25f * (random.nextFloat() * 2 - 1));
        const int delay = roundToInt ((strum * (float) i + human * 0.012f * random.nextFloat()) * sampleRate);
        bool queued = false;
        if (delay > 0)
            for (auto& p : pending)
                if (! p.used) { p = { true, t + delay, group, i, v }; queued = true; break; }
        if (! queued) { g.started[(size_t) i] = true; emitOn (g.notes[(size_t) i], v, t); }
    }
}

void ChordShaperProcessor::playChord (int group, const theory::Chord& c, float velocity, int t)
{
    const auto o = voicingOptions();
    previousUpper = theory::voiceUpper (c, o, previousUpper);
    currentChord = c.pack();
    startGroup (group, theory::withBass (previousUpper, c, o), velocity, t, true);
}

void ChordShaperProcessor::playSlot (int group, int slot, float velocity, int t)
{
    const auto c = getSlot (slot);
    if (! c.valid()) return;
    previousUpper = voiceSlots()[(size_t) slot];
    currentChord = c.pack();
    startGroup (group, theory::withBass (previousUpper, c, voicingOptions()), velocity, t, true);
}

void ChordShaperProcessor::handleNoteOn (int note, float velocity, int t, bool partOfChord)
{
    pressed[(size_t) note] = true;
    if (listening)
    {
        auto& h = heard[(size_t) (note % 12)];
        h = h.load() + 0.5f + velocity;
        startGroup (note, { note }, velocity, t, false);
        return;
    }
    if (partOfChord || choice ("keys") == 0) { startGroup (note, { note }, velocity, t, false); return; }

    const int key = choice ("key"), scale = choice ("scale"), type = choice ("type");

    const auto& zone = keyLayout();

    if (note >= zone.slotLow && note <= zone.slotHigh) { playSlot (note, note - zone.slotLow, velocity, t); return; }
    if (note > zone.slotHigh && note < zone.padLow) return;
    if (note >= zone.padLow && note <= zone.padHigh)
    {
        // white keys: degrees 1-7.  black keys: the chord that leads to the white key above it.
        static const int degree[] { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 3, 6 };
        static const bool black[] { false, true, false, true, false, false, true, false, true, false, true, false };
        const int k = note - zone.padLow;
        playChord (note, theory::gridChord (black[k] ? theory::leadRow : theory::scaleRow, key, scale, degree[k], type), velocity, t);
        return;
    }

    int n = note;
    if (note >= zone.melodyLow)
    {
        const int mode = choice ("melody");
        uint32_t pcs = 0;
        if (mode == 1 || mode == 3) pcs = theory::scalePcs (key, scale, false);
        if (mode == 2) pcs = theory::scalePcs (key, scale, true);
        if (mode == 3)
        {
            bool chordHeld = false;
            for (auto& g : groups) chordHeld |= g.count > 0 && g.isChord;
            const auto c = theory::Chord::unpack (currentChord.load());
            if (chordHeld && c.valid())
            {
                pcs = 0;
                for (int i = 0; i < 24; ++i) if (c.mask & (1u << i)) pcs |= 1u << theory::mod12 (c.root + i);
            }
        }
        n = theory::snapTo (note, pcs);
    }
    startGroup (note, { n }, velocity, t, false);
}

void ChordShaperProcessor::handleNoteOff (int note, int t)
{
    pressed[(size_t) note] = false;
    releaseGroup (note, t);
}

void ChordShaperProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int num = buffer.getNumSamples();
    buffer.clear();
    out.clear();

    // Clicks from the interface
    {
        const auto r = fifo.read (fifo.getNumReady());
        const auto run = [this] (const Command& c)
        {
            switch (c.type)
            {
                case Command::chordOn:  playChord (auditionGroup, theory::Chord::unpack (c.chord), 0.75f, 0); break;
                case Command::chordOff: releaseGroup (auditionGroup, 0); break;
                case Command::keyOn:    handleNoteOn (c.note, 0.75f, 0); break;
                case Command::keyOff:   handleNoteOff (c.note, 0); break;
            }
        };
        for (int i = 0; i < r.blockSize1; ++i) run (commands[(size_t) (r.startIndex1 + i)]);
        for (int i = 0; i < r.blockSize2; ++i) run (commands[(size_t) (r.startIndex2 + i)]);
    }

    // Where are we in the progression?
    double bpm = 120.0, ppq = 0, barStart = 0; int barBeats = 4; bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            bpm = pos->getBpm().orFallback (120.0);
            const auto p = pos->getPpqPosition();
            ppq = p.orFallback (0.0);
            hostPlaying = pos->getIsPlaying() && p.hasValue();
            const auto sig = pos->getTimeSignature().orFallback (AudioPlayHead::TimeSignature { 4, 4 });
            barBeats = jlimit (1, 16, roundToInt (sig.numerator * 4.0 / jmax (1, sig.denominator)));
            barStart = pos->getPpqPositionOfLastBarStart().orFallback (std::floor (ppq / barBeats) * barBeats);
        }
    if (! (bpm > 1.0 && bpm < 2000.0)) bpm = 120.0;
    lastBpm = bpm;
    beatsPerBar = barBeats;
    if (hostWasPlaying && ! hostPlaying) preview = false;
    const bool hostStopped = hostWasPlaying && ! hostPlaying;
    hostWasPlaying = hostPlaying;
    hostRunning = hostPlaying;

    const double beatsPerSample = bpm / 60.0 / sampleRate;
    double captureNow = 0;
    if (capturing && ! captureEnded)
    {
        const SpinLock::ScopedLockType l (melodyLock);
        if (hostPlaying && ! captureHost)                           // Live just started: line up with its bars
        {
            captureHost = true; captureStarted = false;
            captured.notes.clear(); openNotes.fill (-1); capturedCount = 0;
            captured.beatsPerBar = barBeats;
            captureBase = barStart;
        }
        else if (captureHost && ! captureStarted) captureBase = barStart;
        captureNow = captureHost ? ppq : captureClock + (captureStarted ? captureBase : 0.0);
        if (captureHost && captureStarted && (hostStopped || ppq < captureBase + captureClock - 0.05))
            captureEnded = true;                                    // stopped, or looped back to the start
        else
            captureClock = captureHost ? ppq + num * beatsPerSample - captureBase
                                       : captureClock + num * beatsPerSample;
    }

    std::array<double, numSlots + 1> starts {};
    std::array<int, numSlots> order {};
    int filled = 0;
    for (int i = 0; i < numSlots; ++i)
        if (slots[(size_t) i].load() != 0)
        {
            order[(size_t) filled] = i;
            starts[(size_t) filled + 1] = starts[(size_t) filled] + getBeats (i);
            ++filled;
        }
    const double total = starts[(size_t) filled];
    const bool useHost = hostPlaying && choice ("sync") != 0;
    const bool useInternal = ! useHost && preview.load();
    const bool run = (useHost || useInternal) && filled > 0 && num > 0;
    const double perSample = beatsPerSample;
    bool forced = false;
    if (useInternal && (restart.exchange (false) || ! wasInternal)) { internalPos = 0; forced = true; }
    wasInternal = useInternal;
    const double pos = useHost ? ppq : internalPos;

    int nextSeq = std::numeric_limits<int>::max(), nextIndex = 0;
    juce::int64 nextCycle = 0;

    const auto findNext = [&]                            // the boundary after the slot that is playing now
    {
        nextIndex = seqIndex + 1; nextCycle = seqCycle;
        if (nextIndex >= filled) { nextIndex = 0; ++nextCycle; }
        const double at = (double) nextCycle * total + starts[(size_t) nextIndex];
        nextSeq = (int) jlimit (0.0, 1.0e9, std::round ((at - pos) / perSample));
    };

    if (run)
    {
        const double p = pos + 0.51 * perSample;
        const auto cycle = (juce::int64) std::floor (p / total);
        const double within = p - (double) cycle * total;
        int index = 0;
        while (index + 1 < filled && within >= starts[(size_t) index + 1]) ++index;

        if (forced || ! seqActive || cycle != seqCycle || index != seqIndex || std::abs (pos - expectedPos) > 0.05)
        { nextSeq = 0; nextIndex = index; nextCycle = cycle; }
        else
            findNext();
        expectedPos = pos + num * perSample;
        if (useInternal) internalPos += num * perSample;
    }
    else if (seqActive)
    {
        releaseGroup (seqGroup, 0);
        seqActive = false; seqIndex = -1; playingSlot = -1;
    }

    // The melody, when previewing chord variations against it
    int numMelody = 0, melodyAt = 0;
    const bool playMelody = run && useInternal && hearMelody;
    if (forced || ! playMelody)
        for (int g = melodyGroup; g < numGroups; ++g) if (groups[(size_t) g].count > 0) releaseGroup (g, 0);
    if (playMelody)
    {
        const SpinLock::ScopedLockType l (melodyLock);
        const auto add = [&] (double beat, bool on, int pitch)
        {
            double d = std::fmod (beat - pos + 0.51 * perSample, total);
            if (d < 0) d += total;
            const double t = std::floor (d / perSample);
            if (t < num && numMelody < (int) melodyEvents.size()) melodyEvents[(size_t) numMelody++] = { (int) t, on, pitch };
        };
        for (auto& n : melody.notes)
            if (n.start < total)
            {
                add (jmin (n.start + n.length, total) - 0.02, false, n.pitch);
                add (n.start, true, n.pitch);
            }
        std::sort (melodyEvents.begin(), melodyEvents.begin() + numMelody, [] (auto& a, auto& b) { return a.t != b.t ? a.t < b.t : a.on < b.on; });
    }

    // Walk through everything that happens in this block, in time order.
    auto it = midi.cbegin();
    for (;;)
    {
        const int tIn = it != midi.cend() ? jlimit (0, jmax (0, num - 1), (*it).samplePosition) : std::numeric_limits<int>::max();
        Pending* due = nullptr;
        for (auto& p : pending) if (p.used && (due == nullptr || p.samples < due->samples)) due = &p;
        const int tDue = due != nullptr ? due->samples : std::numeric_limits<int>::max();

        const int tMel = melodyAt < numMelody ? melodyEvents[(size_t) melodyAt].t : std::numeric_limits<int>::max();
        const int t = jmin (tIn, tDue, nextSeq, tMel);
        if (t == std::numeric_limits<int>::max() || (t >= num && tIn != t)) break;

        if (nextSeq == t)
        {
            seqActive = true; seqIndex = nextIndex; seqCycle = nextCycle;
            playingSlot = order[(size_t) seqIndex];
            playSlot (seqGroup, order[(size_t) seqIndex], 0.75f, t);
            findNext();
            if (nextSeq <= t) nextSeq = t + 1;
        }
        else if (tMel == t)
        {
            const auto& e = melodyEvents[(size_t) melodyAt++];
            if (e.on) startGroup (melodyGroup + e.pitch, { e.pitch }, 0.95f, t, false);
            else      releaseGroup (melodyGroup + e.pitch, t);
        }
        else if (tIn == t)
        {
            const auto m = (*it).getMessage();
            // Three or more notes at exactly the same moment are a chord from a clip (such as one dragged out of
            // here), not trigger keys, so they are passed on untouched.
            bool partOfChord = false;
            if (m.isNoteOn())
            {
                const int at = (*it).samplePosition;
                int together = 0;
                for (auto j = midi.findNextSamplePosition (at); j != midi.cend() && (*j).samplePosition == at; ++j)
                    together += (*j).getMessage().isNoteOn() ? 1 : 0;
                partOfChord = together >= 3;
            }
            ++it;
            if (capturing && m.isNoteOnOrOff()) capture (m.getNoteNumber(), m.isNoteOn(), captureNow + t * beatsPerSample);
            if (m.isNoteOn())       handleNoteOn (m.getNoteNumber(), m.getFloatVelocity(), t, partOfChord);
            else if (m.isNoteOff()) handleNoteOff (m.getNoteNumber(), t);
            else if (m.isAllNotesOff() || m.isAllSoundOff())
            {
                for (int n = 0; n < 128; ++n) handleNoteOff (n, t);
                out.addEvent (m, t);
            }
            else out.addEvent (m, t);
        }
        else
        {
            due->used = false;
            auto& g = groups[(size_t) due->group];
            if (due->index < g.count)
            {
                g.started[(size_t) due->index] = true;
                emitOn (g.notes[(size_t) due->index], due->velocity, t);
            }
        }
    }
    for (auto& p : pending) if (p.used) p.samples -= num;

    // Built-in sound
    const int sound = choice ("sound");
    if (sound != lastSound)
    {
        if (sound == soundOff) synth.allNotesOff (0, false);
        lastSound = sound;
    }
    if (sound != soundOff && num > 0)
    {
        synth.renderNextBlock (buffer, out, 0, num);
        if (buffer.getNumChannels() > 1) reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), num);
        else if (buffer.getNumChannels() == 1) reverb.processMono (buffer.getWritePointer (0), num);
    }
    const float v = params.getRawParameterValue ("volume")->load() * 0.01f;
    gain.setTargetValue (v * v * 1.6f);
    gain.applyGain (buffer, num);

    midi.swapWith (out);
}

//==============================================================================
void ChordShaperProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = params.copyState();
    StringArray s;
    for (int i = 0; i < numSlots; ++i)
        s.add (String ((int64) slots[(size_t) i].load()) + ":" + String (getBeats (i)));
    state.setProperty ("slots", s.joinIntoString (","), nullptr);
    StringArray notes;
    const auto m = getMelody();
    for (auto& n : m.notes) notes.add (String (n.start, 4) + ":" + String (n.length, 4) + ":" + String (n.pitch));
    state.setProperty ("melody", notes.joinIntoString (","), nullptr);
    state.setProperty ("melodyBar", m.beatsPerBar, nullptr);
    state.setProperty ("width", editorWidth, nullptr);
    state.setProperty ("help", showHelp, nullptr);
    state.setProperty ("sketchpad", showSketchpad, nullptr);
    state.setProperty ("genre", String (theory::genres()[(size_t) genre].name), nullptr);   // by name, so the list can change
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ChordShaperProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return;
    const auto state = ValueTree::fromXml (*xml);
    const auto s = StringArray::fromTokens (state["slots"].toString(), ",", "");
    for (int i = 0; i < numSlots; ++i)
    {
        const auto c = theory::Chord::unpack ((uint64_t) s[i].upToFirstOccurrenceOf (":", false, false).getLargeIntValue());
        slots[(size_t) i] = c.valid() ? c.pack() : 0;
        const int b = s[i].fromFirstOccurrenceOf (":", false, false).getIntValue();
        beats[(size_t) i] = b > 0 ? jlimit (1, 32, b) : 4;
    }
    editorWidth = jlimit (735, 1960, (int) state.getProperty ("width", 980));
    showHelp = (bool) state.getProperty ("help", false);
    showSketchpad = (bool) state.getProperty ("sketchpad", false);
    const auto genreName = state["genre"].toString();
    genre = theory::genreNamed (genreName == "Trance, techno" ? "Trance" : genreName.toStdString());   // one entry before it was split
    theory::Melody m;
    m.beatsPerBar = jlimit (1, 16, (int) state.getProperty ("melodyBar", 4));
    for (auto& n : StringArray::fromTokens (state["melody"].toString(), ",", ""))
    {
        const auto f = StringArray::fromTokens (n, ":", "");
        if (f.size() == 3) m.notes.push_back ({ jlimit (0.0, 100000.0, f[0].getDoubleValue()), jlimit (0.05, 1000.0, f[1].getDoubleValue()), jlimit (0, 127, f[2].getIntValue()) });
    }
    setMelody (std::move (m));
    params.replaceState (state);
}

AudioProcessorEditor* ChordShaperProcessor::createEditor() { return new ChordShaperEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordShaperProcessor(); }
