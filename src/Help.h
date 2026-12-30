#pragma once
#include <juce_core/juce_core.h>

// Every description shown by the Help button. The first line is the heading, the rest is the description.
// {slots}, {chords} and {melody} become the keys that play them now, such as "C1 to G1". See ui::keyHelp.
namespace help
{
inline const char* const button    = "Help\nTurns these descriptions on or off. While it's on, point at anything to see what it does.";

// Top row
inline const char* const key       = "Key\nThe home note. All the chords and the melody notes follow it.";
inline const char* const scale     = "Scale\nThe set of notes your chords are built from. Major sounds bright, Minor sounds darker, and the others each have their own mood.";
inline const char* const detect    = "Detect key\nClick it, play some notes or a clip through this track, then click it again to see the likeliest keys.";
inline const char* const sound     = "Sound\nThe built-in sound. Choose \"Off (MIDI only)\" when you're playing another synth from this track.";
inline const char* const volume    = "Volume\nHow loud the built-in sound is. It doesn't change the MIDI sent to other synths.";

// Chord pads, by row
inline const char* const padRows[] {
    "In key\nThe seven chords that belong to your key and scale. These always sound right together.",
    "Leads to\nEach chord here pulls towards the \"In key\" chord directly above it. Play it just before that chord.",
    "Borrowed\nChords taken from the minor version of your key, or the major version if you're in a minor scale. Good for a surprise." };
inline const char* const padUse    = " Click to hear one, or drag it into a slot below or onto a MIDI track.";
inline const char* const padAdd    = "Add to progression\nPuts this chord in the next empty slot.";

// Chord shape
inline const char* const type      = "Chord\nWhich notes each chord has, from a plain triad to a rich 11.";
inline const char* const voicing   = "Voicing\nHow the notes of each chord are spaced out.";
inline const char* const inversion = "Inversion\nWhich note of the chord is at the bottom.";
inline const char* const types[] {
    "Triad\nThe basic three-note chord.",
    "6\nAdds the sixth note. Warm and a little old-fashioned.",
    "7\nAdds the seventh note. Richer, common in soul, jazz and house.",
    "9\nAdds the seventh and ninth notes. Lush and smooth.",
    "11\nAdds the seventh, ninth and eleventh notes. The fullest sound here.",
    "add9\nA basic chord plus the ninth note, without the seventh. Open and bright.",
    "sus2\nSwaps the middle note for the second. Open, neither happy nor sad.",
    "sus4\nSwaps the middle note for the fourth. Sounds like it wants to move on." };
inline const char* const voicings[] {
    "Close voicing\nKeeps the notes as near to each other as possible.",
    "Open voicing\nLifts the second note up an octave for more space.",
    "Drop 2 voicing\nMoves the second note from the top down an octave. A classic guitar and jazz piano sound.",
    "Spread voicing\nLifts every other note up an octave. The widest sound.",
    "Shell voicing\nLeaves out the fifth in chords of four or more notes, for a leaner sound. Triads stay the same." };
inline const char* const inversions[] {
    "Root position\nThe chord's own root note is the lowest, before any added bass note.",
    "1st inversion\nMoves the lowest note up an octave, so the second note is at the bottom.",
    "2nd inversion\nMoves the two lowest notes up an octave, so the third note is at the bottom.",
    "3rd inversion\nMoves the three lowest notes up an octave. Needs a chord of four or more notes." };
inline const char* const inversionOff = " Smooth is choosing the inversion now. Turn Smooth off to pick it yourself.";
inline const char* const octave    = "Octave\nMoves all the chords up or down by whole octaves. 0 is the normal position.";
inline const char* const smooth    = "Smooth\nPicks the inversion closest to the previous chord, so the notes move as little as possible. Turn it off to choose the inversion yourself.";
inline const char* const bass      = "Bass note\nAdds the chord's root note underneath.";
inline const char* const keys      = "Trigger keys\nLets your keyboard play slots from {slots}, chords from {chords} and melody from {melody} up. Turn it off to pass notes straight through.";
inline const char* const slotKeys  = "16 slot keys\nPlays all 16 slots from C1 to D#2, starting at the leftmost key of a 49-key keyboard. Chord and melody keys move up an octave to make room. Needs Trigger keys on.";
inline const char* const strum     = "Strum\nPlays the notes of each chord one after another, like a guitar. Further right is slower, up to 80 ms between notes.";
inline const char* const human     = "Humanise\nAdds small random changes to timing and loudness, so chords sound less like a machine.";
inline const char* const melody    = "Melody\nWhat happens to notes you play from {melody} up. Leave them as played, or move each one to the nearest note in the scale, pentatonic scale or current chord.";

// Progression
inline const char* const play      = "Play\nLoops the progression without starting Live. Click again to stop.";
inline const char* const sync      = "Follow Live\nPlays the progression in time whenever Live is playing.";
inline const char* const presets   = "Progressions\nFills the slots with a ready-made progression in your key. This replaces the chords already there.";
inline const char* const clear     = "Clear\nEmpties all 16 slots.";
inline const char* const fromMelody = "Chords from melody\nMakes eight chord versions that fit a melody. You can also drop a .mid file anywhere on this window.";
inline const char* const handle    = "Drag chords\nDrag this onto a MIDI track to make a clip of the whole progression, or click it to save a .mid file.";
inline const char* const bassHandle = "Drag bass\nDrag this onto a bass track to make a clip of only the root note of each chord, or click it to save a .mid file. Turn off Bass note if you don't want those notes in the chords as well.";
inline const char* const bassGrip  = "Bass\nDrag from here onto a bass track to make a clip of only this chord's root note.";
inline const char* const slotEmpty = "Empty slot\nDrag a chord here, or press + on a chord. The slots play from left to right, the top row first.";
inline const char* const slot      = "Progression slot\nClick the top half to hear it. Drag it to another slot to swap them, or onto a MIDI track to make a clip.";
inline const char* const slotShorter = "Shorter\nMakes this chord one bar shorter. Right-click to pick any length, including single beats.";
inline const char* const slotLonger = "Longer\nMakes this chord one bar longer. Right-click to pick any length, including single beats.";
inline const char* const slotRemove = "Remove\nEmpties this slot.";

// Sketchpad
inline const char* const sketchpad = "Sketchpad\nBuild a progression one chord at a time. Pick a chord, and the ones that could follow it fan out for you to try.";
inline const char* const mainScreen = "Main screen\nGoes back to the chord pads. Both screens share the same slots.";
inline const char* const genre     = "Genre\nPuts that style's usual chords near the middle and marks its likeliest next ones. Many also add their own extra notes. Techno, Trance, Synthwave and other plainer styles use the Chord setting on the main screen.";
inline const char* const sketchStage = "Chord map\nHigher chords are brighter and lower ones are darker. The further from the middle, the more experimental.";
inline const char* const sketchRing = "Starting chords\nThe seven chords in your key. Click one to begin on it.";
inline const char* const sketchOption = "\nRest here to hear it. Click to make it the next chord. Any chords after that stay where they are.";
inline const char* const sketchChosen = "\nThis is the chord that already comes next. Click to move on to it.";
inline const char* const sketchPast = "\nClick to go back to this chord and see its options again. The chords after it stay.";
inline const char* const sketchActive = "\nThe chords to the right are ideas for what could follow this one.";
inline const char* const sketchMore = "More ideas\nSwaps the less common and experimental chords for different ones.";
inline const char* const sketchCut  = "Cut after this\nRemoves every chord after the open one.";
inline const char* const sketchSlot = "Progression slot\nClick it to open this chord and choose what follows it, using the genre picked above. - and + change its length. Drag it to another slot to swap them.";
inline const char* const sketchEmpty = "Empty slot\nThe next chord you pick goes in the first of these. The top row plays first.";

// Keyboard
inline const char* const keyboard  = "Keyboard\nLights up the keys you press and the notes being played. Click a key to play it.";
inline const char* const keySlots  = "Slot keys, {slots}\nEach key plays one progression slot in the top row, from 1 to 8. Turn on 16 slot keys to reach the bottom row too.";
inline const char* const keySlots16 = "Slot keys, {slots}\nEach key plays one progression slot, from 1 to 16. C1 to G1 are the top row and G#1 to D#2 are the bottom row.";
inline const char* const keyChords = "Chord keys, {chords}\nWhite keys play the seven \"In key\" chords. Black keys play a chord that leads to the white key above, except A#, which leads to chord IV.";
inline const char* const keyMelody = "Melody keys, {melody} and up\nPlay single notes over your chords. The Melody setting decides whether they're moved to fit.";

// Chords from melody
inline const char* const melodyPanel = "Chords from a melody\nGive it a tune and it suggests eight sets of chords that fit. Your melody is drawn on the left.";
inline const char* const record    = "Listen to track\nClick it, then press play in Live. It stops by itself when Live stops or loops.";
inline const char* const open      = "Load MIDI file\nOpens a melody from a .mid file.";
inline const char* const hear      = "Hear melody\nPlays your melody along with the chords when Live is stopped.";
inline const char* const more      = "More ideas\nMakes a fresh set of eight versions for the same melody.";
inline const char* const close     = "Close\nGoes back to the chord pads. The chords you picked stay in the slots.";
inline const char* const variation = "Chord version\nClick to put these chords in the slots and hear them. \"% fit\" is how much of the melody lands on chord notes. A lower number can still sound good.";
} // namespace help
