#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Harmonise.h"
#include "Sketch.h"
#include "RhythmPresets.h"
#include "Drums.h"

// Keyboard zones, using Ableton's note names (C3 = 60).
namespace zones
{
struct Layout
{
    int slotLow, slotHigh;      // progression slots, from slot 1
    int padLow, padHigh;        // white = in key, black = leading chords
    int melodyLow;              // melody, from here up
};
constexpr Layout fromC0 { 24, 39, 48, 59, 60 };         // C0..D#1, C2..B2, C3 up
constexpr Layout fromC1 { 36, 51, 60, 71, 72 };         // C1..D#2, C3..B3, C4 up. C1 is the leftmost key of a 49-key keyboard
}

class ChordShaperProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numSlots = 16;             // two rows of eight

    ChordShaperProcessor();
    ~ChordShaperProcessor() override = default;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ChordShaper"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== Used by the interface (message thread) ================================
    juce::AudioProcessorValueTreeState params;

    int choice (const char* id) const { return juce::roundToInt (params.getRawParameterValue (id)->load()); }
    void setChoice (const char* id, int value);
    // The chord type for the pads: an exotic one if that is on, otherwise the Chord setting. Exotic has its own parameter,
    // because adding options to "type" would shift automation that Live has recorded for it.
    int chordType() const { const int x = choice ("exotic"); return x > 0 ? (int) theory::chordTypes().size() + x - 1 : choice ("type"); }
    const zones::Layout& keyLayout() const { return choice ("slotkeys") != 0 ? zones::fromC1 : zones::fromC0; }

    void audition (const theory::Chord&);
    void stopAudition();
    void pressKey (int note, bool down);

    theory::Chord getSlot (int i) const { return theory::Chord::unpack (slots[(size_t) i].load()); }
    void setSlot (int i, const theory::Chord&);                             // emptying a slot also drops its own rhythm
    void setSlotBass (int i, int semitones) { if (auto c = getSlot (i); c.valid()) { c.bass = theory::mod12 (semitones); setSlot (i, c); } }   // above the chord's root
    int  firstEmptySlot() const { for (int i = 0; i < numSlots; ++i) if (! getSlot (i).valid()) return i; return -1; }
    void swapSlots (int a, int b);
    int  getBeats (int i) const { return beats[(size_t) i].load(); }
    void setBeats (int i, int b) { beats[(size_t) i] = juce::jlimit (1, 32, b); slotsChanged(); }
    int  getBeatsPerBar() const { return beatsPerBar.load(); }               // from the host's time signature
    double getBpm() const { return juce::jmax (20.0, lastBpm.load()); }
    int  maxBars() const { return 32 / getBeatsPerBar() < 8 ? 32 / getBeatsPerBar() : 8; }
    int  steppedBeats (int slot, int direction) const;                      // one bar longer (1) or shorter (-1), or unchanged at the limit
    void loadProgression (int index);

    std::atomic<bool> preview { false }, listening { false };
    std::atomic<int> playingSlot { -1 };
    std::atomic<uint64_t> currentChord { 0 };
    std::array<std::atomic<bool>, 128> sounding {};                         // notes coming out
    std::array<std::atomic<bool>, 128> pressed {};                          // keys held down, which may play other notes
    std::array<std::atomic<float>, 12> heard {};

    juce::MidiFile createMidiFile() const { return progressionMidi (false); }                                      // the whole progression
    juce::MidiFile createMidiFile (const theory::Chord& c, int numBeats) const { return chordMidi (c, numBeats, false); }  // one chord, held
    juce::MidiFile createSlotMidiFile (int slot) const { return slotMidi (slot, false); }                          // one slot, voiced as in the progression
    // Only each chord's bass note, for a separate bass track. The same whether or not the Bass note button is on.
    juce::MidiFile createBassMidiFile() const { return progressionMidi (true); }
    juce::MidiFile createBassMidiFile (const theory::Chord& c, int numBeats) const { return chordMidi (c, numBeats, true); }
    juce::MidiFile createSlotBassMidiFile (int slot) const { return slotMidi (slot, true); }
    juce::String progressionName() const;
    theory::VoicingOptions voicingOptions() const;
    std::array<theory::Notes, numSlots> voiceSlots() const;

    // Melody: captured from the track or loaded from a file
    void startCapture();
    bool finishCapture();                          // false if nothing was heard
    bool loadMelody (const juce::File&);
    theory::Melody getMelody() const { const juce::SpinLock::ScopedLockType l (melodyLock); return melody; }
    void setMelody (theory::Melody);
    void applyVariation (const theory::Variation&);

    // Rhythm: one for every chord, and any slot can have its own. The "rhythm" parameter turns them all off without losing them.
    static constexpr int allSlots = -1;
    bool rhythmOn() const { return choice ("rhythm") != 0; }
    bool hasOwnRhythm (int slot) const { return ownRhythm[(size_t) slot].load(); }
    theory::Rhythm getRhythm (int slot) const;                              // what a slot is set to, or the shared one for allSlots
    theory::Rhythm rhythmPlaying (int slot) const { return rhythmOn() ? getRhythm (slot) : theory::heldRhythm(); }
    void setRhythm (int slot, const theory::Rhythm&);                       // for allSlots, the shared one
    void useSharedRhythm (int slot);
    // The rhythms Random has made, newest first, apart for chords and arps. They are numbered on and on, and the oldest one
    // that isn't locked makes room for a new one. A chord keeps its own copy, so it never loses a rhythm that way.
    static constexpr int maxRandoms = 8;
    struct RandomRhythm { theory::Rhythm rhythm; bool locked = false; };
    std::vector<RandomRhythm> getRandoms (bool arp) const { const juce::ScopedLock l (randomLock); return randoms[arp ? 1 : 0]; }
    bool canAddRandom (bool arp) const;                                     // not while all of them are locked
    void addRandom (theory::Rhythm&);                                       // also gives it its name
    void lockRandom (bool arp, int index, bool locked);
    std::atomic<int> randomVersion { 0 };
    double rhythmPhase (int slot) const;                                    // how many beats into its rhythm a slot's chord starts
    theory::SlotNotes slotNotes (int slot) const;
    void auditionSlot (int slot, bool withRhythm);                          // until stopAudition
    std::atomic<bool> practiceDrums { true };                               // heard with Play on the Rhythmpad screen, and never sent as MIDI
    std::atomic<int> rhythmSlot { -1 };                                     // the slot whose rhythm is playing, and how many beats into it
    std::atomic<double> rhythmBeat { 0 };
    void restartPreview() { restart = true; preview = true; }
    std::atomic<bool> capturing { false }, captureEnded { false }, hearMelody { false }, hostRunning { false };
    std::atomic<int> capturedCount { 0 };

    int editorWidth = 980;
    bool showHelp = false, showSketchpad = false;
    std::atomic<bool> showRhythmpad { false };
    std::atomic<int> genre { 0 };                  // for all three screens, an index into theory::genres()
    // Sketchpad picks chords by what they do, so it keeps to the Chord setting when Exotic is on.
    theory::SketchSettings sketchSettings() const { return { choice ("key"), choice ("scale"), choice ("type"), genre }; }

private:
    struct Command { enum Type { chordOn, chordOff, keyOn, keyOff, slotOn, slotHit } type; uint64_t chord; int note; };
    void push (Command);
    void slotsChanged() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }

    // Everything below belongs to the audio thread.
    struct Group { int count = 0; std::array<int, 12> notes {}; std::array<bool, 12> started {}; bool isChord = false; };
    struct Pending { bool used = false; int samples = 0, group = 0, index = 0; float velocity = 0; };
    static constexpr int seqGroup = 128, auditionGroup = 129, melodyGroup = 130, bassGroup = melodyGroup + 128,
                         seqPlayer = numSlots, auditionPlayer = numSlots + 1, numPlayers = numSlots + 2, numGroups = bassGroup + numPlayers;
    void capture (int note, bool on, double beat);

    void emitOn (int note, float velocity, int t);
    void emitOff (int note, int t);
    void startGroup (int group, const theory::Notes&, float velocity, int t, bool isChord, double seconds = 1.0e6);
    void releaseGroup (int group, int t);
    void playChord (int group, const theory::Chord&, float velocity, int t);
    void handleNoteOn (int note, float velocity, int t, bool partOfChord = false);
    void handleNoteOff (int note, int t);

    // Plays one slot through its rhythm: a slot key held down (one player per slot), the progression, or a click.
    // Times are in beats from the start of the current run of events, which is the whole chord for the progression
    // and one time round the rhythm for a key, because nobody knows when it will be let go.
    struct Player
    {
        bool active = false, held = true;
        int slot = 0, group = 0, bass = 0;
        float velocity = 0;
        theory::SlotNotes notes;
        std::vector<theory::RhythmEvent> events;
        size_t next = 0;
        double clock = 0, phase = 0, length = 0;               // clock is where this block starts
        int arpFrom = 0, arpNext = 0;
        std::array<double, theory::numLanes> offAt {};
    };
    static constexpr double never = 1.0e12;
    void startPlayer (int index, int group, int slot, float velocity, int t, double phase, double length, double into);
    void stopPlayer (int index, int t);
    void planPlayer (Player&, bool keepNotes, int t);
    double nextInPlayer (const Player&) const;
    void stepPlayer (Player&, int t);
    void strike (Player&, const theory::RhythmEvent&, int t);
    double keyPhase() const { return hostRunning ? hostPhase : 0.0; }

    struct Timed { double on, off; int note; float velocity; };
    void addSlotNotes (int slot, double start, double phase, bool bassOnly, std::vector<Timed>&) const;
    juce::MidiFile progressionMidi (bool bassOnly) const;
    juce::MidiFile chordMidi (const theory::Chord&, int numBeats, bool bassOnly) const;
    juce::MidiFile slotMidi (int slot, bool bassOnly) const;
    juce::MidiFile writeMidi (const std::vector<Timed>&, double beats, const juce::String& name) const;

    mutable juce::SpinLock rhythmLock;
    theory::Rhythm sharedRhythm = theory::heldRhythm();
    std::array<theory::Rhythm, numSlots> ownRhythms;           // both guarded by rhythmLock
    std::array<std::atomic<bool>, numSlots> ownRhythm {};
    std::atomic<int> rhythmVersion { 0 };
    juce::CriticalSection randomLock;                          // never taken by the audio thread
    std::array<std::vector<RandomRhythm>, 2> randoms;          // chords, arps
    std::array<int, 2> randomCount {};
    int rhythmSeen = 0; bool rhythmWasOn = true;
    std::array<Player, numPlayers> players;
    double beatsPerSample = 0, hostPhase = 0, expectedHost = 0;
    Drums drums;

    std::array<std::atomic<uint64_t>, numSlots> slots {};
    std::array<std::atomic<int>, numSlots> beats {};

    juce::AbstractFifo fifo { 128 };
    std::array<Command, 128> commands {};

    std::array<Group, numGroups> groups;
    std::array<Pending, 128> pending;
    std::array<int, 128> refCount {};
    theory::Notes previousUpper;
    juce::MidiBuffer out;
    juce::Random random;

    double sampleRate = 44100.0, internalPos = 0, expectedPos = 0;
    juce::int64 seqCycle = -1; int seqIndex = -1;
    bool seqActive = false, wasInternal = false, hostWasPlaying = false;
    juce::SpinLock melodyLock;
    theory::Melody melody, captured;               // both guarded by melodyLock
    std::array<double, 128> openNotes {};
    bool captureHost = false, captureStarted = false;
    double captureBase = 0, captureClock = 0;
    std::atomic<bool> restart { false };
    struct MelodyEvent { int t; bool on; int pitch; };
    std::array<MelodyEvent, 128> melodyEvents {};
    std::atomic<double> lastBpm { 120.0 };
    std::atomic<int> beatsPerBar { 4 };

    juce::Synthesiser synth;
    juce::Reverb reverb;
    int lastSound = -1;
    juce::SmoothedValue<float> gain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordShaperProcessor)
};
