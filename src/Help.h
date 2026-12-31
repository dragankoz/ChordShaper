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
inline const char* const mainGenre = "Genre\nMarks the chords that style uses. An outline and \"Often\" mean it uses them a lot, and a dot means sometimes. The marks are hidden while an Exotic type is on. Nothing else changes. ProgressionShaper and RhythmShaper use the same genre.";
inline const char* const sound     = "Sound\nThe built-in sound. Choose \"Off (MIDI only)\" when you're playing another synth from this track.";
inline const char* const volume    = "Volume\nHow loud the built-in sound is. It doesn't change the MIDI sent to other synths.";

// Chord pads, by row
inline const char* const padRows[] {
    "In key\nThe seven chords that belong to your key and scale. These always sound right together.",
    "Leads to\nEach chord here pulls towards the \"In key\" chord directly above it. Play it just before that chord.",
    "Borrowed\nChords taken from the minor version of your key, or the major version if you're in a minor scale. Good for a surprise." };
inline const char* const padUse    = " Click to hear one, or drag it into a slot below or onto a MIDI track.";
inline const char* const padUsed[] { "", " The dot means {genre} sometimes uses this chord.", " The outline means {genre} often uses this chord." };
inline const char* const padAdd    = "Add to progression\nPuts this chord in the next empty slot.";

// Chord shape
inline const char* const type      = "Chord\nWhich notes each chord has, from a plain triad to a rich 11.";
inline const char* const exotic    = "Exotic\nTen stranger chord shapes, such as 7#9, dim7 and augmented. The one you pick goes on all the chords above, whatever the scale, so drag the ones you like into slots. Pick Triad, 6, 7 and so on to go back.";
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
inline const char* const bass      = "Bass note\nAdds a low note underneath each chord. It is the chord's root, unless you chose another one for that chord.";
inline const char* const keys      = "Trigger keys\nLets your keyboard play slots from {slots}, chords from {chords} and melody from {melody} up. Turn it off to pass notes straight through.";
inline const char* const slotKeys  = "Slots from C1\nStarts the 16 slot keys at C1 instead of C0, for keyboards that don't reach C0. C1 is the leftmost key of a 49-key keyboard. Chord and melody keys move up an octave to make room. Needs Trigger keys on.";
inline const char* const strum     = "Strum\nPlays the notes of each chord one after another, like a guitar. Further right is slower, up to 80 ms between notes.";
inline const char* const human     = "Humanise\nAdds small random changes to timing and loudness, so chords sound less like a machine.";
inline const char* const melody    = "Melody\nWhat happens to notes you play from {melody} up. Leave them as played, or move each one to the nearest note in the scale, pentatonic scale or current chord.";

// Progression
inline const char* const play      = "Play\nLoops the progression without starting Live. Click again to stop.";
inline const char* const sync      = "Follow Live\nPlays the progression in time whenever Live is playing.";
inline const char* const presets   = "Progressions\nFills the slots with a ready-made progression in your key. This replaces the chords already there.";
inline const char* const clear     = "Clear\nEmpties all 16 slots.";
inline const char* const fromMelody = "Chords from melody\nMakes eight chord versions that fit a melody. You can also drop a .mid file anywhere on this window.";
inline const char* const handle    = "Drag chords\nDrag this onto a MIDI track to make a clip of the whole progression with its rhythm, or click it to save a .mid file. Use a track without ChordShaper on it, or turn off Trigger keys there.";
inline const char* const bassHandle = "Drag bass\nDrag this onto a bass track to make a clip of only the bass note of each chord, or click it to save a .mid file. It follows the bass row in RhythmShaper while Rhythm is on. Turn off Bass note if you don't want those notes in the chords as well.";
inline const char* const bassGrip  = "Bass\nDrag from here onto a bass track to make a clip of only this chord's root note.";
inline const char* const slotBass  = "Bass\nClick to choose which note goes under this chord, such as Cm/F. Drag from here onto a bass track to make a clip of only the bass note.";
inline const char* const slotEmpty = "Empty slot\nDrag a chord here, or press + on a chord. The slots play from left to right, the top row first.";
inline const char* const slot      = "Progression slot\nClick the top half to hear it. Delete then removes it. Drag it to another slot to swap them, or onto a MIDI track to make a clip. Right-click to change its bass note.";
inline const char* const slotShorter = "Shorter\nMakes this chord one bar shorter. Right-click to pick any length, including single beats.";
inline const char* const slotLonger = "Longer\nMakes this chord one bar longer. Right-click to pick any length, including single beats.";
inline const char* const slotRemove = "Remove\nEmpties this slot.";

// Build a chord
inline const char* const buildChord = "Build a chord\nMake any chord: pick its root, its type or its notes, and its bass note.";
inline const char* const builderName = "Your chord\nClick to hear it, or drag it into a slot or onto a MIDI track. After the / is the bass note, if it isn't the root.";
inline const char* const builderRoot = "Root\nThe note the chord is built on. Changing it moves the whole chord, but a bass note you chose stays where it is.";
inline const char* const builderShape = "Type\nThe usual chord shapes. Pick one to start from, then change its notes below if you like.";
inline const char* const builderNotes = "Notes\nClick keys to add or take away notes. The root always stays. Voicing and Smooth decide which octave each note is played in.";
inline const char* const builderBass = "Bass\nThe low note under the chord. Keep the same one under several chords for a classic progressive house move. It is heard while Bass note is on, and Drag bass always uses it.";
inline const char* const builderAdd = "Add\nPuts this chord in the first empty slot.";
inline const char* const builderReplace = "Replace\nPuts this chord in the slot you clicked last, instead of the one there. Click a slot below to change its chord here.";
inline const char* const builderClose = "Close\nGoes back to the chord pads. Chords you have added stay in their slots.";

// Sketchpad
inline const char* const sketchpad = "ProgressionShaper\nBuild a progression one chord at a time. Pick a chord, and the ones that could follow it fan out for you to try.";
inline const char* const build = "Build\nThe version, build number and build time of the plugin that is loaded. After an update, restart Live and check that the number went up.";
inline const char* const mainScreen = "ChordShaper\nThe chord pads and the settings for how chords sound. All three screens share the same slots.";
inline const char* const genre     = "Genre\nPuts that style's usual chords near the middle and marks its likeliest next ones. Many also add their own extra notes. Progressive house, Dubstep, Trance and other plainer styles use the Chord setting on the ChordShaper tab.";
inline const char* const sketchStage = "Chord map\nHigher chords are brighter and lower ones are darker. The further from the middle, the more experimental.";
inline const char* const sketchRing = "Starting chords\nThe seven chords in your key. Rest on one or click it to hear it. Double-click to begin on it.";
inline const char* const sketchOption = "\nRest here or click to hear it. Double-click to make it the next chord. Any chords after that stay where they are.";
inline const char* const sketchChosen = "\nThis is the chord that already comes next. Rest here or click to hear it. Double-click to move on to it.";
inline const char* const sketchPast = "\nRest here or click to hear it. Double-click to use it again as the next chord. To see its options again, click its slot below.";
inline const char* const sketchFold = " earlier chords\nThere wasn't room for them all. Double-click to go back to the last of them.";
inline const char* const sketchActive = "\nRest here or click to hear it. The chords to the right are ideas for what could follow this one.";
inline const char* const sketchMore = "More ideas\nSwaps the less common and experimental chords for different ones.";
inline const char* const sketchCut  = "Cut after this\nRemoves every chord after the open one.";
inline const char* const sketchSlot = "Progression slot\nClick it to open this chord and choose what follows it, using the genre picked above. Delete then removes it. - and + change its length. Drag it to another slot to swap them.";
inline const char* const sketchEmpty = "Empty slot\nThe next chord you pick goes in the first of these. The top row plays first.";

// Rhythmpad
inline const char* const rhythmpad = "RhythmShaper\nPlay your chords as a rhythm or an arp. Pick an example, roll a random one, or draw your own.";
inline const char* const rhythm    = "Rhythm on or off\nOff holds every chord for its full length, in playback and in the MIDI you drag out. Your rhythms are kept for when you turn it back on.";
inline const char* const rhythmGenre = "Genre\nChooses which examples are listed, and the practice drums that go with them. It doesn't change the rhythm you have.";
inline const char* const drums     = "Practice drums\nA simple beat to hear your rhythm against when you press Play. It stops when Live plays, and is never part of your MIDI.";
inline const char* const modes[] {
    "Chords\nEvery step plays the whole chord.",
    "Arp\nEvery step plays one note of the chord, in the direction you choose. Your rhythm stays the same." };
inline const char* const dice      = "Random\nMakes up a new rhythm on the current step size. In Arp it also picks a direction and octaves. Each one is numbered and goes at the start of the list. The list keeps the last 8, and the oldest one that isn't locked drops off.";
inline const char* const example   = "\nClick to use this rhythm, or drag it onto one chord below. You can change it afterwards.";
inline const char* const madeRandom = "\nMade by Random. Click to use it, or drag it onto one chord below. A chord keeps its rhythm even after it drops off this list.";
inline const char* const lock      = "Lock\nKeeps this rhythm in the list. Without a lock, it drops off as newer ones are made.";
inline const char* const unlock    = "Unlock\nLets this rhythm drop off the list when it's the oldest and there are 8. If all 8 are locked, unlock one to make another.";
inline const char* const heldExample = "Held\nPlays each chord once and holds it, as if there were no rhythm.";
inline const char* const scopes[] {
    "All chords\nThe rhythm you pick or draw plays on every chord, except those that have their own. To change one chord alone, click its slot, then click Only beside this.",
    "Only this chord\nThe rhythm you pick or draw plays on the selected chord alone. Its slot then shows a dot. You can also drag a rhythm from the list onto a slot." };
inline const char* const useShared = "Use shared\nRemoves this chord's own rhythm, so it plays the shared one again.";
inline const char* const stepSize  = "Step size\nHow long each step is, from half a bar to a sixteenth. Triplet fits three steps into every beat. Notes move to the nearest new step.";
inline const char* const patternBars = "Length\nHow long the rhythm is before it repeats. The second bar starts as a copy of the first.";
inline const char* const directions[] {
    "Up\nFrom the lowest note to the highest, then again.", "Down\nFrom the highest note to the lowest, then again.",
    "Up-down\nUp, then back down.", "Down-up\nDown, then back up.",
    "Outside in\nThe lowest note, the highest, then the ones between them.",
    "Random\nA mixed-up order that stays the same each time, so your clip matches what you heard. Click it again for a different one." };
inline const char* const octaves   = "Octaves\nRepeats the chord one or two octaves higher, so the arp climbs further.";
inline const char* const chordRow  = "Chord steps\nClick an empty step to add a hit, or a hit to remove it. Drag to the right to tie steps into one longer note.";
inline const char* const arpRow    = "Arp steps\nEach hit plays the next note of the arp. Click to add or remove one, and drag to the right to hold it for longer.";
inline const char* const arpNotes  = "Arp notes\nWhat the arp plays over the selected chord. Higher notes are higher up.";
inline const char* const bassRow   = "Bass steps\nWhen the bass note plays. Click to add or remove a hit, and drag to the right to tie steps. Needs Bass note on, on the ChordShaper tab.";
inline const char* const loudness  = "Loudness\nHow hard each step is played. Drag up or down, or across several steps.";
inline const char* const swing     = "Swing\nDelays every second sixteenth for a looser feel. It only works with 1/16 steps.";
inline const char* const gate      = "Note length\nShorter makes the notes choppier. 100% lets each one run into the next.";
inline const char* const nudge     = "Nudge\nMoves the whole rhythm one step earlier or later.";
inline const char* const undo      = "Undo\nTakes back your last change to a rhythm.";
inline const char* const clearRhythm = "Clear rhythm\nGoes back to held chords, and removes the rhythms of single chords too. Undo brings them back.";
inline const char* const rhythmSlot = "Progression slot\nClick it to hear this chord with its rhythm. To give it one of its own, click Only at the top left, or drag a rhythm from the list onto it. Delete then removes it. - and + change its length. Drag it to another slot to swap them.";
inline const char* const rhythmEmpty = "Empty slot\nAdd chords in ChordShaper or ProgressionShaper.";

// Keyboard
inline const char* const keyboard  = "Keyboard\nLights up the keys you press. The notes being played show in a softer green. Click a key to play it.";
inline const char* const keySlots  = "Slot keys, {slots}\nEach key plays one progression slot, from 1 to 16. The first eight keys are the top row and the next eight are the bottom row.";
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
