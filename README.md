<picture>
  <source media="(prefers-color-scheme: dark)" srcset="logo/logo-on-dark.svg">
  <img src="logo/logo-on-light.svg" alt="ChordShaper" width="420">
</picture>

# ChordShaper

A chord plugin for Windows and Mac. One codebase, same interface on both, built with JUCE 7.0.12.

## Screens
### ChordShaper
Chords that fit your key, with voicings and 16 progression slots.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/chordshaper-dark.png">
  <img src="docs/screenshots/chordshaper-light.png" alt="The ChordShaper screen" width="820">
</picture>

### ProgressionShaper
Pick a chord and see where it can go next, brighter towards the top and darker towards the bottom.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/progressionshaper-dark.png">
  <img src="docs/screenshots/progressionshaper-light.png" alt="The ProgressionShaper screen" width="820">
</picture>

### RhythmShaper
Give the chords and bass a rhythm or an arpeggio.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/screenshots/rhythmshaper-dark.png">
  <img src="docs/screenshots/rhythmshaper-light.png" alt="The RhythmShaper screen" width="820">
</picture>

## Install
- **Windows (VST3):** copy `ChordShaper.vst3` to `C:\Program Files\Common Files\VST3`
- **Mac (VST3):** copy it to `~/Library/Audio/Plug-Ins/VST3`
- **Mac (Audio Unit, for Logic):** copy `ChordShaper.component` to `~/Library/Audio/Plug-Ins/Components`

Then rescan plugins. In Live: Settings > Plug-Ins > Rescan.
On a Mac, a downloaded build that Apple has not notarised needs this once per file:
`xattr -dr com.apple.quarantine "path/to/ChordShaper.vst3"`

## Help
Click Help at the top right, then point at anything to see what it does. Click it again to turn the descriptions off.

## Use another synth in Live
1. Put ChordShaper on a MIDI track and set Sound to "Off (MIDI only)".
2. On your synth's track, set MIDI From to the ChordShaper track, and pick ChordShaper in the box below it.
3. Set that track's Monitor to In.

Monitor In mutes clips on that track. If you drag chords onto the synth's track to play them from a clip, set Monitor back to Auto.

## Drag chords into Live
- "Drag chords" makes a clip of the whole progression. You can also drag a single pad or slot.
- "Drag bass" makes a clip of only the bass note of each chord, for a separate bass track. For one chord, point at a pad or slot and drag from the "Bass" corner that appears.
- The bass follows the bass row in RhythmShaper. With Rhythm off, or a rhythm that has no bass hits, each root is one long note.
- To keep the bass out of the chord clips, turn Bass note off. "Drag bass" still works.
- Drop it on your synth's track, or on the ChordShaper track itself. Chords in a clip are played as written there and don't trigger other chords.

## Keys
| Keys | What they do |
|---|---|
| C0 to D#1 | Play progression slots 1-16 |
| C2 to B2, white | Chords I to vii in your key |
| C2 to B2, black | A chord that leads to the white key above (A# leads to IV) |
| C3 and up | Melody, snapped to the scale if you like |

If your keyboard doesn't reach C0, turn on "Slots from C1". The slots then start at the leftmost key of a 49-key keyboard:

| Keys | What they do |
|---|---|
| C1 to D#2 | Play progression slots 1-16 |
| C3 to B3 | Chords, as above |
| C4 and up | Melody |

## Light and dark
ChordShaper follows the light or dark setting of Windows ("Choose your default app mode") or macOS, and changes with it while it is open. There is nothing to set in the plugin.

## Which build is this?
The version, build number and build time are at the top right of every screen. The number is the one in GitHub Actions. "Local build" means it was built by hand.

## Removing a chord
Click a chord slot on any of the three screens and press Delete (or Backspace). It goes straight away, without asking. While ChordShaper has the keyboard, Delete never reaches Live.

## Genre and Exotic chords
- **Genre** on the ChordShaper tab marks the chords that style uses. An outline and "Often" mean a lot, a dot means sometimes. It is the same genre as on the other two tabs, and here it changes nothing else. The marks are hidden while an Exotic type is on.
- **Exotic**, beside sus4, puts one of ten fixed shapes (aug, dim7, 7#9 and so on) on every pad, whatever the scale. Pick a normal chord type to go back. ProgressionShaper's own suggestions keep to the normal type.

## Build a chord
"Build a chord" on the ChordShaper tab makes any chord, in or out of the key.
- Pick a root, a type and a bass note. To change single notes, click them on the keyboard there. The root always stays.
- "Add to slot" puts it in the first empty slot, or drag the chord's name into a slot or onto a MIDI track. Click a slot to open its chord, then "Replace slot" to change it.
- When you change the root, a bass note you chose stays where it is, so you can hold one bass note under changing chords.

## Change a chord's bass note
Point at a chord's slot on any screen and click its "Bass" corner, or right-click the top half. The name then shows both, such as Cm/F. It is heard while Bass note is on, and "Drag bass" always uses it.

## ProgressionShaper
Build a progression one chord at a time, on the second tab at the top.
- The ring on the left sets the first chord. The chords that could follow fan out to the right.
- Higher is brighter, lower is darker. Further from the middle is more experimental.
- Rest on a chord to hear it (while Live is stopped). Click it to hear it any time, also over the progression. Double-click to pick it. Double-click an earlier chord to use it again as the next one, or click its slot below to see its options again. Later chords stay unless you press "Cut after this".
- Genre puts a style's usual chords near the middle and marks its likeliest next ones.
- ProgressionShaper and ChordShaper share the same 16 slots, so Voicing, Smooth, Strum and the rest apply to both. The top row plays first, then the bottom row.

## RhythmShaper
Play the chords as a rhythm or an arp, on the third tab at the top.
- **Examples** are on the left, and change with the genre. Chords plays whole chords. Arp plays one note at a time: up, down, up-down, down-up, outside in or random, over 1 to 3 octaves. Scroll for more.
- **Random** makes up a new one and puts it at the start of the list, numbered. The list keeps the last 8 for chords and 8 for arps, and the oldest drops off. Click a padlock to keep one. With all 8 locked, unlock one to make another. A chord keeps its rhythm even after it drops off the list.
- **Draw your own:** click a step to add or remove a hit, drag to the right to tie steps together, and drag the loudness bars. Steps go from 1/2 to 1/16 of a bar, plus triplets, over 1 or 2 bars.
- **One chord with its own rhythm:** drag a rhythm from the list onto its slot. Or click the slot, click Only at the top left, and pick or draw one. The slot then shows a dot. Use shared puts it back.
- **Rhythm on / off** (also on the ChordShaper tab) switches between your rhythms and held chords, for playback and for the MIDI you drag out. Nothing is lost when it's off.
- Slot keys play the rhythm while you hold them, in time with Live when it's running.
- Practice drums are only heard with Play on this screen, never in your MIDI.
- Drag clips with a rhythm to a track without ChordShaper on it, or turn off Trigger keys there. Otherwise single low notes play slots.

## Chords from a melody
Open "Chords from melody", then either press "Listen to track" and play the clip in Live, or load or drop a .mid file.
Click a row to load it into the slots and hear it with the melody.
Each version has up to 8 chords, so long melodies get longer chords, up to 32 beats each.

## Build it yourself
Needs CMake 3.22+ and Visual Studio 2022 (Windows) or Xcode (Mac).

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Pushing this folder to GitHub also builds and tests both versions. Download them from the Actions tab.
To cross-build for Windows from Linux, add `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw.cmake`.

## Where to change things
- `src/Theory.h`: scales, chord types, voicings, ready-made progressions
- `src/Harmonise.h`: the melody styles and how chords are scored
- `src/Sketch.h`: the chords ProgressionShaper offers, where they sit, and the genres
- `src/PluginProcessor.cpp`: MIDI handling, timing, saving
- `src/PluginEditor.cpp`: the interface
- `src/Sketchpad.cpp`: the ProgressionShaper screen
- `src/RhythmPresets.h`: the example rhythms and arps for each genre
- `src/Rhythm.h`: what a rhythm plays, and Random
- `src/Rhythmpad.cpp`: the RhythmShaper screen
- `src/Drums.h`: the practice drums
- `src/Help.h`: the wording of the popup help
- `src/Synth.h`: the built-in sounds

## Licence
JUCE is free under GPLv3, which applies if you give this plugin to others, or you can buy a JUCE licence.
The Barlow font is under the SIL Open Font License (`fonts/OFL.txt`).
