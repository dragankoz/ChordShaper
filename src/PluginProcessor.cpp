#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Synth.h"

using namespace juce;

static StringArray keyNames() { return { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" }; }

static AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray scaleNames, typeNames, exoticNames { "Off" };
    for (auto& t : theory::exoticTypes()) exoticNames.add (t.name);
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
    toggle ("slotkeys", "Slots from C1", false);
    toggle ("sync", "Follow Live", true);
    toggle ("rhythm", "Rhythm on", true);
    amount ("strum", "Strum", 80.0f, 0.0f);
    amount ("human", "Humanise", 100.0f, 15.0f);
    amount ("volume", "Volume", 100.0f, 70.0f);
    choice ("exotic", "Exotic chord type", exoticNames, 0);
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
    for (int i = 0; i < numPlayers; ++i) { players[(size_t) i].bass = bassGroup + i; players[(size_t) i].events.reserve (1024); }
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
    for (auto& p : players) p.active = false;
    drums.prepare (sr);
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

void ChordShaperProcessor::auditionSlot (int slot, bool withRhythm)
{
    if (getSlot (slot).valid()) push ({ withRhythm ? Command::slotOn : Command::slotHit, 0, slot });
}

void ChordShaperProcessor::setSlot (int i, const theory::Chord& c)
{
    slots[(size_t) i] = c.valid() ? c.pack() : 0;
    if (! c.valid() && hasOwnRhythm (i)) useSharedRhythm (i);
    slotsChanged();
}

void ChordShaperProcessor::swapSlots (int a, int b)
{
    slots[(size_t) b] = slots[(size_t) a].exchange (slots[(size_t) b].load());
    beats[(size_t) b] = beats[(size_t) a].exchange (beats[(size_t) b].load());
    {
        const SpinLock::ScopedLockType l (rhythmLock);
        std::swap (ownRhythms[(size_t) a], ownRhythms[(size_t) b]);
        ownRhythm[(size_t) b] = ownRhythm[(size_t) a].exchange (ownRhythm[(size_t) b].load());
    }
    ++rhythmVersion;
    slotsChanged();
}

//============================================================================== rhythm
theory::Rhythm ChordShaperProcessor::getRhythm (int slot) const
{
    const SpinLock::ScopedLockType l (rhythmLock);
    return slot >= 0 && ownRhythm[(size_t) slot] ? ownRhythms[(size_t) slot] : sharedRhythm;
}

void ChordShaperProcessor::setRhythm (int slot, const theory::Rhythm& r)
{
    auto safe = r;
    safe.tidy();
    {
        const SpinLock::ScopedLockType l (rhythmLock);
        (slot >= 0 ? ownRhythms[(size_t) slot] : sharedRhythm) = safe;
        if (slot >= 0) ownRhythm[(size_t) slot] = true;
    }
    ++rhythmVersion;
    slotsChanged();
}

void ChordShaperProcessor::useSharedRhythm (int slot)
{
    {
        const SpinLock::ScopedLockType l (rhythmLock);
        ownRhythm[(size_t) slot] = false;
    }
    ++rhythmVersion;
    slotsChanged();
}

bool ChordShaperProcessor::canAddRandom (bool arp) const
{
    const ScopedLock l (randomLock);
    const auto& list = randoms[arp ? 1 : 0];
    return (int) list.size() < maxRandoms || std::any_of (list.begin(), list.end(), [] (auto& r) { return ! r.locked; });
}

void ChordShaperProcessor::addRandom (theory::Rhythm& r)
{
    if (! canAddRandom (r.arp)) return;
    {
        const ScopedLock l (randomLock);
        auto& list = randoms[r.arp ? 1 : 0];
        r.setName ("Random " + std::to_string (++randomCount[r.arp ? 1 : 0]));
        for (int i = (int) list.size(); --i >= 0 && (int) list.size() >= maxRandoms;)
            if (! list[(size_t) i].locked) list.erase (list.begin() + i);
        list.insert (list.begin(), { r, false });
    }
    ++randomVersion;
    slotsChanged();
}

void ChordShaperProcessor::lockRandom (bool arp, int index, bool locked)
{
    {
        const ScopedLock l (randomLock);
        auto& list = randoms[arp ? 1 : 0];
        if (! isPositiveAndBelow (index, (int) list.size())) return;
        list[(size_t) index].locked = locked;
    }
    ++randomVersion;
    slotsChanged();
}

// The shared rhythm runs on from chord to chord. A slot's own one starts with its chord.
double ChordShaperProcessor::rhythmPhase (int slot) const
{
    if (hasOwnRhythm (slot)) return 0;
    double at = 0;
    for (int i = 0; i < slot; ++i) if (getSlot (i).valid()) at += getBeats (i);
    return at;
}

theory::SlotNotes ChordShaperProcessor::slotNotes (int slot) const
{
    const auto c = getSlot (slot);
    if (! c.valid()) return {};
    const auto upper = voiceSlots()[(size_t) slot];
    auto o = voicingOptions();
    const auto all = theory::withBass (upper, c, o);
    o.bass = false;
    theory::SlotNotes n { theory::withBass (upper, c, o), {} };
    if (all.size() > n.chord.size()) n.bass = { all.front() };
    return n;
}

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
            ? theory::diatonicChord (choice ("key"), choice ("scale"), p.degrees[(size_t) i], chordType()).pack() : 0;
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

MidiFile ChordShaperProcessor::writeMidi (const std::vector<Timed>& notes, double length, const String& name) const
{
    constexpr double ppq = 960;
    MidiMessageSequence seq;
    seq.addEvent (MidiMessage::textMetaEvent (3, name), 0);                 // the track name, which Live uses as the clip name
    seq.addEvent (MidiMessage::tempoMetaEvent (roundToInt (60000000.0 / jmax (20.0, lastBpm.load()))), 0);
    for (auto& n : notes)
    {
        const double on = std::round (n.on * ppq);
        seq.addEvent (MidiMessage::noteOn (1, n.note, (uint8) jlimit (1, 127, roundToInt (n.velocity * 127))), on);
        seq.addEvent (MidiMessage::noteOff (1, n.note), jmax (on + 1, std::round (n.off * ppq) - 1));
    }
    seq.addEvent (MidiMessage::endOfTrack(), length * ppq);
    seq.updateMatchedPairs();
    MidiFile f;
    f.setTicksPerQuarterNote ((int) ppq);
    f.addTrack (seq);
    return f;
}

// What a slot plays, as the audio thread would play it. The bass alone is there even when the Bass note button is off.
void ChordShaperProcessor::addSlotNotes (int slot, double start, double phase, bool bassOnly, std::vector<Timed>& out) const
{
    auto n = slotNotes (slot);
    auto r = rhythmPlaying (slot);
    if (bassOnly)
    {
        n.bass = { theory::bassNote (n.chord, getSlot (slot), voicingOptions()) };
        const auto& row = r.hits[theory::bassLane];
        if (std::all_of (row.begin(), row.begin() + r.total(), [] (auto h) { return h == 0; })) r = theory::heldRhythm();   // a rhythm with no bass in it: one long note
    }
    const double length = getBeats (slot);
    if (r.held)
    {
        if (bassOnly) n.chord.clear();
        for (auto* notes : { &n.bass, &n.chord }) for (int note : *notes) out.push_back ({ start, start + length, note, 96 / 127.0f });
        return;
    }
    std::vector<theory::RhythmEvent> events;
    theory::rhythmEvents (r, phase, length, getBeatsPerBar(), n.chord, 0, events);
    for (auto& e : events)
    {
        if (bassOnly && e.lane != theory::bassLane) continue;
        if (e.note >= 0) { out.push_back ({ start + e.start, start + e.end, e.note, e.loud }); continue; }
        for (int note : e.lane == theory::bassLane ? n.bass : n.chord) out.push_back ({ start + e.start, start + e.end, note, e.loud });
    }
}

String ChordShaperProcessor::progressionName() const
{
    StringArray names;
    for (int i = 0; i < numSlots; ++i)
        if (const auto c = getSlot (i); c.valid()) names.add (String (theory::chordName (c)));
    return names.joinIntoString (" ");
}

MidiFile ChordShaperProcessor::progressionMidi (bool bassOnly) const
{
    std::vector<Timed> notes;
    double at = 0;
    for (int i = 0; i < numSlots; ++i)
        if (getSlot (i).valid())
        {
            addSlotNotes (i, at, rhythmPhase (i), bassOnly, notes);
            at += getBeats (i);
        }
    return writeMidi (notes, at, (bassOnly ? "Bass " : "") + progressionName());
}

MidiFile ChordShaperProcessor::chordMidi (const theory::Chord& c, int numBeats, bool bassOnly) const
{
    const auto o = voicingOptions();
    const auto upper = theory::voiceUpper (c, o, {});
    std::vector<Timed> notes;
    for (int n : bassOnly ? theory::Notes { theory::bassNote (upper, c, o) } : theory::withBass (upper, c, o)) notes.push_back ({ 0, (double) numBeats, n, 96 / 127.0f });
    return writeMidi (notes, numBeats, (bassOnly ? "Bass " : "") + String (theory::chordName (c)));
}

MidiFile ChordShaperProcessor::slotMidi (int slot, bool bassOnly) const
{
    std::vector<Timed> notes;
    addSlotNotes (slot, 0, 0, bassOnly, notes);
    return writeMidi (notes, getBeats (slot), (bassOnly ? "Bass " : "") + String (theory::chordName (getSlot (slot))));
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

void ChordShaperProcessor::startGroup (int group, const theory::Notes& notes, float velocity, int t, bool isChord, double seconds)
{
    releaseGroup (group, t);
    auto& g = groups[(size_t) group];
    g.isChord = isChord;
    g.count = jmin ((int) notes.size(), (int) g.notes.size());
    // In a rhythm, every note has to start well before the chord stops.
    const float strum = isChord ? jmin (params.getRawParameterValue ("strum")->load() * 0.001f, (float) (seconds * 0.5 / jmax (1, g.count))) : 0.0f;
    const float human = isChord ? params.getRawParameterValue ("human")->load() * 0.01f : 0.0f;
    const float late = jmin (0.012f, (float) seconds * 0.2f);

    for (int i = 0; i < g.count; ++i)
    {
        g.notes[(size_t) i] = notes[(size_t) i];
        g.started[(size_t) i] = false;
        const float v = jlimit (0.05f, 1.0f, velocity + human * 0.25f * (random.nextFloat() * 2 - 1));
        const int delay = roundToInt ((strum * (float) i + human * late * random.nextFloat()) * sampleRate);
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

//============================================================================== playing a rhythm
void ChordShaperProcessor::startPlayer (int index, int group, int slot, float velocity, int t, double phase, double length, double into)
{
    const auto c = getSlot (slot);
    if (! c.valid()) return;
    stopPlayer (index, t);
    releaseGroup (group, t);
    auto& p = players[(size_t) index];
    p.notes = slotNotes (slot);
    previousUpper = p.notes.chord;
    currentChord = c.pack();
    p.active = true; p.group = group; p.slot = slot; p.velocity = velocity;
    p.phase = phase; p.length = length; p.arpFrom = 0;
    p.clock = into - t * beatsPerSample;
    planPlayer (p, false, t);
}

void ChordShaperProcessor::stopPlayer (int index, int t)
{
    auto& p = players[(size_t) index];
    if (! p.active) return;
    p.active = false;
    releaseGroup (p.group, t); releaseGroup (p.bass, t);
}

// Works out what comes next, from this moment on. With keepNotes, the rhythm was changed while playing: what is sounding
// carries on if the new one has a note there too.
void ChordShaperProcessor::planPlayer (Player& p, bool keepNotes, int t)
{
    const auto r = rhythmPlaying (p.slot);
    const bool wasHeld = p.held;
    p.held = r.held;
    p.next = 0;
    if (r.held)
    {
        if (keepNotes && wasHeld) return;
        releaseGroup (p.bass, t);
        p.events.clear(); p.offAt.fill (never);
        auto all = p.notes.bass;
        all.insert (all.end(), p.notes.chord.begin(), p.notes.chord.end());
        startGroup (p.group, all, p.velocity, t, true);
        return;
    }
    if (wasHeld) { keepNotes = false; releaseGroup (p.group, t); }
    if (! keepNotes) p.offAt.fill (never);

    const bool loops = &p != &players[(size_t) seqPlayer];
    const double loop = r.bars * getBeatsPerBar();
    if (loops) p.length = loop - std::fmod (p.phase, loop);
    p.arpNext = theory::rhythmEvents (r, p.phase, p.length, getBeatsPerBar(), p.notes.chord, p.arpFrom, p.events);

    const double now = p.clock + t * beatsPerSample;
    std::array<int, theory::numLanes> during; during.fill (-1);
    for (; p.next < p.events.size() && p.events[p.next].start < now - 0.75 * beatsPerSample; ++p.next)
        if (p.events[p.next].end > now + 0.05) during[(size_t) p.events[p.next].lane] = (int) p.next;
    for (size_t lane = 0; lane < theory::numLanes; ++lane)
    {
        const auto* e = during[lane] >= 0 ? &p.events[(size_t) during[lane]] : nullptr;
        if (! keepNotes) { if (e != nullptr) strike (p, *e, t); }
        else if (p.offAt[lane] < never) p.offAt[lane] = e != nullptr ? e->end : now;
    }
}

double ChordShaperProcessor::nextInPlayer (const Player& p) const
{
    if (! p.active || p.held) return never;
    double at = jmin (p.offAt[0], p.offAt[1]);
    if (p.next < p.events.size()) at = jmin (at, p.events[p.next].start);
    else if (&p != &players[(size_t) seqPlayer]) at = jmin (at, p.length);
    return at;
}

void ChordShaperProcessor::strike (Player& p, const theory::RhythmEvent& e, int t)
{
    const bool bass = e.lane == theory::bassLane;
    const int group = bass ? p.bass : p.group;
    const double from = jmax (e.start, p.clock + t * beatsPerSample);
    const double seconds = (e.end - from) / jmax (1.0e-9, beatsPerSample * sampleRate);
    const float velocity = jlimit (0.05f, 1.0f, e.loud * p.velocity / 0.75f);
    if (e.note >= 0) startGroup (group, { e.note }, velocity, t, true, seconds);
    else             startGroup (group, bass ? p.notes.bass : p.notes.chord, velocity, t, true, seconds);
    p.offAt[(size_t) e.lane] = e.end;
}

// Does the one thing nextInPlayer said was next. Notes stop before others start.
void ChordShaperProcessor::stepPlayer (Player& p, int t)
{
    const double at = nextInPlayer (p);
    for (int lane = 0; lane < theory::numLanes; ++lane)
        if (p.offAt[(size_t) lane] <= at)
        {
            releaseGroup (lane == theory::bassLane ? p.bass : p.group, t);
            p.offAt[(size_t) lane] = never;
            return;
        }
    if (p.next < p.events.size()) { strike (p, p.events[p.next], t); ++p.next; return; }
    p.clock -= p.length; p.phase += p.length; p.arpFrom = p.arpNext;          // a held key goes round again
    p.phase = std::fmod (p.phase, 2.0 * getBeatsPerBar());
    planPlayer (p, true, t);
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

    const int key = choice ("key"), scale = choice ("scale"), type = chordType();

    const auto& zone = keyLayout();

    if (note >= zone.slotLow && note <= zone.slotHigh) { startPlayer (note - zone.slotLow, note, note - zone.slotLow, velocity, t, keyPhase() + t * beatsPerSample * (hostRunning ? 1 : 0), 0, 0); return; }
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
            for (auto& p : players) chordHeld |= p.active;                  // between the notes of a rhythm too
            const auto c = theory::Chord::unpack (currentChord.load());
            if (chordHeld && c.valid())
            {
                pcs = 0;
                for (int i = 0; i < 24; ++i) if (c.mask & (1u << i)) pcs |= 1u << theory::mod12 (c.root + i);
                pcs |= 1u << c.bassPc();
            }
        }
        n = theory::snapTo (note, pcs);
    }
    startGroup (note, { n }, velocity, t, false);
}

void ChordShaperProcessor::handleNoteOff (int note, int t)
{
    pressed[(size_t) note] = false;
    for (int i = 0; i < numSlots; ++i) if (players[(size_t) i].group == note) stopPlayer (i, t);
    releaseGroup (note, t);
}

void ChordShaperProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int num = buffer.getNumSamples();
    buffer.clear();
    out.clear();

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
    const bool timeChanged = beatsPerBar.exchange (barBeats) != barBeats;
    const bool hostStarted = hostPlaying && ! hostWasPlaying;
    if (hostWasPlaying && ! hostPlaying) preview = false;
    const bool hostStopped = hostWasPlaying && ! hostPlaying;
    hostWasPlaying = hostPlaying;
    hostRunning = hostPlaying;

    beatsPerSample = bpm / 60.0 / sampleRate;
    hostPhase = jmax (0.0, ppq - barStart) + barBeats * (std::abs (roundToInt (barStart / barBeats)) % 2);

    // The rhythm was changed, or Live jumped: bring what is playing into line.
    const bool jumped = hostPlaying && (hostStarted || std::abs (ppq - expectedHost) > 0.05);
    expectedHost = ppq + num * beatsPerSample;
    const bool on = rhythmOn();
    const int version = rhythmVersion.load();
    const bool changed = version != rhythmSeen || on != rhythmWasOn || timeChanged;
    rhythmSeen = version; rhythmWasOn = on;
    for (int i = 0; i < numPlayers; ++i)
    {
        auto& p = players[(size_t) i];
        if (! p.active || i == seqPlayer) continue;
        if (jumped && i < numSlots && ! p.held) startPlayer (i, p.group, p.slot, p.velocity, 0, hostPhase, 0, 0);
        else if (changed) planPlayer (p, true, 0);
    }

    // Clicks from the interface
    {
        const auto r = fifo.read (fifo.getNumReady());
        const auto run = [this] (const Command& c)
        {
            switch (c.type)
            {
                case Command::chordOn:  stopPlayer (auditionPlayer, 0); playChord (auditionGroup, theory::Chord::unpack (c.chord), 0.75f, 0); break;
                case Command::chordOff: stopPlayer (auditionPlayer, 0); releaseGroup (auditionGroup, 0); break;
                case Command::keyOn:    handleNoteOn (c.note, 0.75f, 0); break;
                case Command::slotOn:   startPlayer (auditionPlayer, auditionGroup, c.note, 0.75f, 0, 0, 0, 0); break;
                case Command::slotHit:
                {
                    stopPlayer (auditionPlayer, 0);
                    const auto n = slotNotes (c.note);
                    startGroup (auditionGroup, n.chord, 0.75f, 0, true);
                    break;
                }
                case Command::keyOff:   handleNoteOff (c.note, 0); break;
            }
        };
        for (int i = 0; i < r.blockSize1; ++i) run (commands[(size_t) (r.startIndex1 + i)]);
        for (int i = 0; i < r.blockSize2; ++i) run (commands[(size_t) (r.startIndex2 + i)]);
    }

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
    const bool playDrums = run && useInternal && practiceDrums && showRhythmpad;
    if (playDrums)
        for (auto k = (juce::int64) std::ceil (pos * 2 - 1.02 * perSample); k * 0.5 < pos + (num - 0.51) * perSample; ++k)   // every half beat
            drums.beat ((int) (k % 8), theory::rhythmGenres()[(size_t) theory::rhythmGenreFor (theory::genres()[(size_t) genre.load()].name)].beat,
                        jlimit (0, num - 1, roundToInt ((k * 0.5 - pos) / perSample)));

    int nextSeq = std::numeric_limits<int>::max(), nextIndex = 0;
    juce::int64 nextCycle = 0;

    const auto findNext = [&]                            // the boundary after the slot that is playing now
    {
        nextIndex = seqIndex + 1; nextCycle = seqCycle;
        if (nextIndex >= filled) { nextIndex = 0; ++nextCycle; }
        const double at = (double) nextCycle * total + starts[(size_t) nextIndex];
        nextSeq = (int) jlimit (0.0, 1.0e9, std::round ((at - pos) / perSample));
    };
    auto& seq = players[(size_t) seqPlayer];
    const auto seqPhase = [&] (int index) { return hasOwnRhythm (order[(size_t) index]) ? 0.0 : starts[(size_t) index]; };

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
        {
            seq.clock = pos - (double) seqCycle * total - starts[(size_t) seqIndex];
            const double length = starts[(size_t) seqIndex + 1] - starts[(size_t) seqIndex], phase = seqPhase (seqIndex);
            if (changed || length != seq.length || phase != seq.phase) { seq.length = length; seq.phase = phase; if (seq.active) planPlayer (seq, true, 0); }
            findNext();
        }
        expectedPos = pos + num * perSample;
        if (useInternal) internalPos += num * perSample;
    }
    else if (seqActive)
    {
        stopPlayer (seqPlayer, 0);
        seqActive = false; seqIndex = -1; playingSlot = -1;
    }

    // The melody, when previewing chord variations against it
    int numMelody = 0, melodyAt = 0;
    const bool playMelody = run && useInternal && hearMelody;
    if (forced || ! playMelody)
        for (int g = melodyGroup; g < bassGroup; ++g) if (groups[(size_t) g].count > 0) releaseGroup (g, 0);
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
    int last = 0;
    for (;;)
    {
        const int tIn = it != midi.cend() ? jlimit (0, jmax (0, num - 1), (*it).samplePosition) : std::numeric_limits<int>::max();
        Pending* due = nullptr;
        for (auto& p : pending) if (p.used && (due == nullptr || p.samples < due->samples)) due = &p;
        const int tDue = due != nullptr ? due->samples : std::numeric_limits<int>::max();

        const int tMel = melodyAt < numMelody ? melodyEvents[(size_t) melodyAt].t : std::numeric_limits<int>::max();
        Player* player = nullptr;
        int tRhythm = std::numeric_limits<int>::max();
        for (auto& p : players)
            if (const double at = nextInPlayer (p); at < never)
                if (const int s = (int) jlimit ((double) last, 1.0e9, std::round ((at - p.clock) / perSample)); s < tRhythm) { tRhythm = s; player = &p; }

        const int t = jmin (tIn, tDue, jmin (nextSeq, tMel, tRhythm));
        if (t == std::numeric_limits<int>::max() || (t >= num && tIn != t)) break;
        last = jmax (last, t);

        if (nextSeq == t)
        {
            seqActive = true; seqIndex = nextIndex; seqCycle = nextCycle;
            playingSlot = order[(size_t) seqIndex];
            const auto at = (size_t) seqIndex;
            startPlayer (seqPlayer, seqGroup, order[at], 0.75f, t, seqPhase (seqIndex), starts[at + 1] - starts[at],
                         pos + t * perSample - (double) seqCycle * total - starts[at]);
            findNext();
            if (nextSeq <= t) nextSeq = t + 1;
        }
        else if (tRhythm == t) stepPlayer (*player, t);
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

    const Player* shown = seq.active ? &seq : players[(size_t) auditionPlayer].active ? &players[(size_t) auditionPlayer] : nullptr;
    if (shown != nullptr) rhythmBeat = shown->phase + shown->clock;
    rhythmSlot = shown != nullptr ? shown->slot : -1;
    for (auto& p : players) p.clock += num * perSample;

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
    drums.render (buffer);
    const float v = params.getRawParameterValue ("volume")->load() * 0.01f;
    gain.setTargetValue (v * v * 1.6f);
    gain.applyGain (buffer, num);

    midi.swapWith (out);
}

//==============================================================================
// A rhythm as text: its settings, then the two rows as "x--.x.", then how loud each step is.
static String writeRhythm (const theory::Rhythm& r)
{
    const auto row = [&r] (int lane)
    {
        String s;
        for (int i = 0; i < r.total(); ++i) { const int n = r.noteAt (lane, i); s << (n < 0 ? "." : n == i ? "x" : "-"); }
        return s;
    };
    StringArray loud;
    for (int i = 0; i < r.total(); ++i) loud.add (String ((int) r.loud[(size_t) i]));
    const StringArray parts { String (r.name), String (r.steps), String (r.bars), String (r.swing), String (r.gate), String (r.arp ? 1 : 0), String (r.direction),
                              String (r.octaves), String (r.seed), String (r.held ? 1 : 0), String (r.edited ? 1 : 0), row (theory::chordLane), row (theory::bassLane), loud.joinIntoString (",") };
    return parts.joinIntoString ("|");
}
static bool readRhythm (const String& text, theory::Rhythm& r)
{
    const auto parts = StringArray::fromTokens (text, "|", "");
    if (parts.size() != 14) return false;
    r = {};
    r.setName (parts[0].retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789- ").toStdString());
    r.steps = parts[1].getIntValue(); r.bars = parts[2].getIntValue(); r.swing = parts[3].getIntValue(); r.gate = parts[4].getIntValue();
    r.arp = parts[5].getIntValue() != 0; r.direction = parts[6].getIntValue(); r.octaves = parts[7].getIntValue(); r.seed = parts[8].getIntValue();
    r.held = parts[9].getIntValue() != 0; r.edited = parts[10].getIntValue() != 0;
    for (int lane = 0; lane < theory::numLanes; ++lane)
        for (int i = 0, start = -1; i < jmin (theory::Rhythm::maxSteps, parts[11 + lane].length()); ++i)
        {
            const auto c = parts[11 + lane][i];
            if (c == 'x') start = i; else if (c != '-') start = -1;
            if (start >= 0) ++r.hits[(size_t) lane][(size_t) start];
        }
    const auto loud = StringArray::fromTokens (parts[13], ",", "");
    r.loud.fill (78);
    for (int i = 0; i < jmin (theory::Rhythm::maxSteps, loud.size()); ++i) r.loud[(size_t) i] = (uint8) jlimit (10, 100, loud[i].getIntValue());
    r.tidy();
    return true;
}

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
    state.setProperty ("rhythmpad", showRhythmpad.load(), nullptr);
    state.setProperty ("drums", practiceDrums.load(), nullptr);
    StringArray rhythms { "all=" + writeRhythm (getRhythm (allSlots)) };
    for (int i = 0; i < numSlots; ++i) if (hasOwnRhythm (i)) rhythms.add (String (i) + "=" + writeRhythm (getRhythm (i)));
    state.setProperty ("rhythms", rhythms.joinIntoString (";"), nullptr);
    StringArray made;
    {
        const ScopedLock l (randomLock);
        for (int arp = 0; arp < 2; ++arp)
            for (auto& r : randoms[(size_t) arp]) made.add (String (arp ? "arp" : "chords") + (r.locked ? " locked=" : "=") + writeRhythm (r.rhythm));
        state.setProperty ("randomCounts", String (randomCount[0]) + "," + String (randomCount[1]), nullptr);
    }
    state.setProperty ("randoms", made.joinIntoString (";"), nullptr);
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
    showRhythmpad = (bool) state.getProperty ("rhythmpad", false);
    practiceDrums = (bool) state.getProperty ("drums", true);
    {
        theory::Rhythm shared = theory::heldRhythm(), r;             // what sets from before Rhythmpad had
        std::array<theory::Rhythm, numSlots> own;
        std::array<bool, numSlots> has {};
        for (auto& entry : StringArray::fromTokens (state["rhythms"].toString(), ";", ""))
        {
            const auto where = entry.upToFirstOccurrenceOf ("=", false, false);
            if (! readRhythm (entry.fromFirstOccurrenceOf ("=", false, false), r)) continue;
            if (where == "all") shared = r;
            else if (where.isNotEmpty() && isPositiveAndBelow (where.getIntValue(), numSlots)) { own[(size_t) where.getIntValue()] = r; has[(size_t) where.getIntValue()] = true; }
        }
        const SpinLock::ScopedLockType l (rhythmLock);
        sharedRhythm = shared; ownRhythms = own;
        for (size_t i = 0; i < numSlots; ++i) ownRhythm[i] = has[i];
    }
    ++rhythmVersion;
    {
        const ScopedLock l (randomLock);
        const auto counts = StringArray::fromTokens (state["randomCounts"].toString(), ",", "");
        for (int arp = 0; arp < 2; ++arp) { randoms[(size_t) arp].clear(); randomCount[(size_t) arp] = jmax (0, counts[arp].getIntValue()); }
        for (auto& entry : StringArray::fromTokens (state["randoms"].toString(), ";", ""))
        {
            theory::Rhythm r;
            if (! readRhythm (entry.fromFirstOccurrenceOf ("=", false, false), r)) continue;
            auto& list = randoms[r.arp ? 1 : 0];
            if ((int) list.size() < maxRandoms) list.push_back ({ r, entry.upToFirstOccurrenceOf ("=", false, false).endsWith ("locked") });
        }
    }
    ++randomVersion;
    theory::Melody m;
    m.beatsPerBar = jlimit (1, 16, (int) state.getProperty ("melodyBar", 4));
    for (auto& n : StringArray::fromTokens (state["melody"].toString(), ",", ""))
    {
        const auto f = StringArray::fromTokens (n, ":", "");
        if (f.size() == 3) m.notes.push_back ({ jlimit (0.0, 100000.0, f[0].getDoubleValue()), jlimit (0.05, 1000.0, f[1].getDoubleValue()), jlimit (0, 127, f[2].getIntValue()) });
    }
    setMelody (std::move (m));
    params.replaceState (state);
    if (! state.getChildWithProperty ("id", "exotic").isValid()) setChoice ("exotic", 0);      // a set from before there were any
}

AudioProcessorEditor* ChordShaperProcessor::createEditor() { return new ChordShaperEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordShaperProcessor(); }
