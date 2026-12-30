#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Harmonise.h"
#include "Sketch.h"

// Keyboard zones, using Ableton's note names (C3 = 60).
namespace zones
{
struct Layout
{
    int slotLow, slotHigh;      // progression slots, from slot 1
    int padLow, padHigh;        // white = in key, black = leading chords
    int melodyLow;              // melody, from here up
};
constexpr Layout eightSlots   { 36, 43, 48, 59, 60 };   // C1..G1, C2..B2, C3 up
constexpr Layout sixteenSlots { 36, 51, 60, 71, 72 };   // C1..D#2, C3..B3, C4 up. C1 is the leftmost key of a 49-key keyboard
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
    const zones::Layout& keyLayout() const { return choice ("slotkeys") != 0 ? zones::sixteenSlots : zones::eightSlots; }

    void audition (const theory::Chord&);
    void stopAudition();
    void pressKey (int note, bool down);

    theory::Chord getSlot (int i) const { return theory::Chord::unpack (slots[(size_t) i].load()); }
    void setSlot (int i, const theory::Chord& c) { slots[(size_t) i] = c.pack() * (c.valid() ? 1u : 0u); slotsChanged(); }
    int  getBeats (int i) const { return beats[(size_t) i].load(); }
    void setBeats (int i, int b) { beats[(size_t) i] = juce::jlimit (1, 32, b); slotsChanged(); }
    int  getBeatsPerBar() const { return beatsPerBar.load(); }               // from the host's time signature
    int  maxBars() const { return 32 / getBeatsPerBar() < 8 ? 32 / getBeatsPerBar() : 8; }
    int  steppedBeats (int slot, int direction) const;                      // one bar longer (1) or shorter (-1), or unchanged at the limit
    void loadProgression (int index);

    std::atomic<bool> preview { false }, listening { false };
    std::atomic<int> playingSlot { -1 };
    std::atomic<uint64_t> currentChord { 0 };
    std::array<std::atomic<bool>, 128> sounding {};                         // notes coming out
    std::array<std::atomic<bool>, 128> pressed {};                          // keys held down, which may play other notes
    std::array<std::atomic<float>, 12> heard {};

    juce::MidiFile createMidiFile() const;                                  // the whole progression
    juce::MidiFile createMidiFile (const theory::Chord&, int beats) const;  // one chord
    juce::MidiFile createSlotMidiFile (int slot) const;                     // one slot, voiced as in the progression
    // Only each chord's root, for a separate bass track. The same whether or not the Bass note button is on.
    juce::MidiFile createBassMidiFile() const;
    juce::MidiFile createBassMidiFile (const theory::Chord&, int beats) const;
    juce::MidiFile createSlotBassMidiFile (int slot) const;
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
    void restartPreview() { restart = true; preview = true; }
    std::atomic<bool> capturing { false }, captureEnded { false }, hearMelody { false }, hostRunning { false };
    std::atomic<int> capturedCount { 0 };

    int editorWidth = 980;
    bool showHelp = false, showSketchpad = false;
    int genre = 0;                                 // Sketchpad's genre, an index into theory::genres()
    theory::SketchSettings sketchSettings() const { return { choice ("key"), choice ("scale"), choice ("type"), genre }; }

private:
    struct Command { enum Type { chordOn, chordOff, keyOn, keyOff } type; uint64_t chord; int note; };
    void push (Command);
    void slotsChanged() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }

    // Everything below belongs to the audio thread.
    struct Group { int count = 0; std::array<int, 12> notes {}; std::array<bool, 12> started {}; bool isChord = false; };
    struct Pending { bool used = false; int samples = 0, group = 0, index = 0; float velocity = 0; };
    static constexpr int seqGroup = 128, auditionGroup = 129, melodyGroup = 130, numGroups = melodyGroup + 128;
    void capture (int note, bool on, double beat);

    void emitOn (int note, float velocity, int t);
    void emitOff (int note, int t);
    void startGroup (int group, const theory::Notes&, float velocity, int t, bool isChord);
    void releaseGroup (int group, int t);
    void playChord (int group, const theory::Chord&, float velocity, int t);
    void playSlot (int group, int slot, float velocity, int t);
    void handleNoteOn (int note, float velocity, int t, bool partOfChord = false);
    void handleNoteOff (int note, int t);
    struct Step { theory::Notes notes; int beats; };
    juce::MidiFile writeMidi (const std::vector<Step>&, const juce::String& name) const;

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
