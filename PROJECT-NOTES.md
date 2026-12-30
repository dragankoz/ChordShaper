# ChordShaper: project notes

Handover notes as of 30 December 2026. They are written so that a new Claude project, or another developer, can pick this up without the original chat. Keep them next to the source code.

## What it is

ChordShaper is Dragan Kocovski's chord-writing plugin, similar in basic function to Scaler. The goal is a public release on Windows and Mac from one codebase with one interface.

- **Format now:** Windows VST3, version 0.1.0
- **Set up but never built:** Mac VST3 and Audio Unit
- **Built with:** C++17, JUCE 7.0.12, CMake
- **Main host:** Ableton Live 12.4 on Windows 11
- **GitHub account:** dragankoz. Source: github.com/dragankoz/ChordShaper.

## Where things stand

| Area | Status |
|---|---|
| Chords, voicings, progressions, key detection | Working, covered by automated tests |
| Chords from a melody | Working in tests. "Listen to track" has not been confirmed in Live |
| Drag the whole progression into Live | Confirmed in Live 12.4.16 on 30 December, using the previous build |
| Drag a single pad or slot into Live | New in the latest build. Passed in a test host, not yet tried in Live |
| Exported clips playing correctly on the plugin's own track | Fixed in the latest build. Passed automated tests, not yet tried in Live |
| ProgressionShaper and 16 slots | Built. Covered by automated tests, not yet tried in Live |
| RhythmShaper: rhythms and arps | Built. Covered by automated tests, not yet tried in Live |
| Build a chord, and bass notes other than the root | Built. Covered by automated tests, not yet tried in Live |
| Mac version | Not built or tested |
| Installer and code signing | Not started |

## Decisions made

- **Name:** ChordShaper, chosen by Dragan. It was called Chord Bench in the first build.
- **Release:** it will be released publicly.
- **Platforms:** Windows and Mac, shared code, same interface.
- **Screen names:** ProgressionShaper and RhythmShaper, renamed by Dragan on 30 December 2026. In the code and in saved sets they are still Sketchpad and Rhythmpad, so older sets keep loading.
- **Look:** flat panels, square corners and thin outlines, in ChordShaper's own light and dark colours. It follows the desktop's light or dark setting, not Ableton's theme.
- **Melody feature:** take a solo MIDI line and offer several chord versions that fit it.

## Features

- **Scales:** 14 seven-note scales, any key
- **Chord rows:** "In key", "Leads to" (the chord that pulls towards each degree) and "Borrowed" (from the parallel major or minor)
- **Chord types:** Triad, 6, 7, 9, 11, add9, sus2, sus4
- **Exotic chord types:** aug, dim7, m7b5, m(maj7), maj7#11, maj7#5, 7#9, 7b9, 7#5, 9#11. Fixed shapes on every pad. They have their own parameter so automation of the Chord type stays right.
- **Genre on the ChordShaper screen:** marks the chords the genre uses, "Often" for those in at least two of every five of its loops in `src/Sketch.h`, a dot for the rest. Chords that aren't on a pad, such as Db in C minor, can't be marked.
- **Voicings:** Close, Open, Drop 2, Spread, Shell, plus inversions, octave and an added bass note
- **Smooth:** picks the inversion closest to the previous chord. It overrides the Inversion setting.
- **Feel:** strum (0 to 80 ms) and humanise
- **ProgressionShaper:** a second screen where the chords that could follow fan out from the one you picked. Brighter is higher, darker is lower, experimental is further out. 27 genres plus "Any genre", 19 of them electronic
- **Progression:** 16 slots in two rows, 11 ready-made progressions, follows Live or plays by itself. Each slot is two buttons: the top half plays the chord, the bottom half has - and + to change its length by one bar (right-click for any length)
- **Melody notes:** as played, or snapped to the scale, pentatonic or current chord
- **Detect key:** listens, then lists the likeliest keys
- **Chords from melody:** 8 styles (Simple, Emotional, Jazzy, Borrowed, Pulling, Dreamy, Busy, Slow) and a "More ideas" button
- **Sounds:** Keys, Pad and Pluck built in, or "Off (MIDI only)" to play another synth
- **Export:** drag the progression, a slot or a pad to a track, or click the green button to save a .mid file

### Keyboard zones (Ableton note names, C3 = 60)

| Keys | MIDI notes | What they do |
|---|---|---|
| C0 to D#1 | 24 to 39 | Play slots 1 to 16 |
| C2 to B2, white | 48 to 59 | Chords I to vii |
| C2 to B2, black | 48 to 59 | Leading chords. A# leads to IV, the others lead to the white key above |
| C3 and up | 60+ | Melody |

E1 to B1 do nothing. With "Slots from C1" on (parameter `slotkeys`, off by default, called "16 slot keys" before), the slots are on C1 to D#2 (36 to 51), chords on C3 to B3 (60 to 71) and melody from C4 (72). E2 to B2 do nothing. Both layouts are in `zones` in `PluginProcessor.h`. Until 30 December 2026 the default was slots 1 to 8 on C1 to G1, and sets saved then now use C0 too.

The editor takes the keyboard when clicked, for the Delete key. It uses up every Delete and Backspace, also with nothing to remove, so they can't delete something in Live. All other keys are passed on (`ChordShaperEditor::keyPressed`).

On the plugin's keyboard, keys you press are coral and the notes being played are a softer green.

## Code map

| File | What is in it |
|---|---|
| `src/Theory.h` | Scales, chord types, naming, voicings, progressions, key detection. No JUCE. |
| `src/Harmonise.h` | Melody styles and the search that picks chords. No JUCE. |
| `src/Sketch.h` | What ProgressionShaper offers: the chord table, genres and ranking. No JUCE. |
| `src/PluginProcessor.*` | MIDI, timing, melody capture, saving, MIDI export |
| `src/PluginEditor.*` | The interface |
| `src/Sketchpad.cpp` | The ProgressionShaper screen (declared in `PluginEditor.h`) |
| `src/Rhythm.h` | Rhythms and arps: Random, editing, and the notes each one plays. No JUCE. Playback and MIDI export both use `rhythmEvents`, so they match. |
| `src/RhythmPresets.h` | The example rhythms and arps for each genre. Written from general knowledge of the styles, not copied from tracks. No JUCE. |
| `src/Rhythmpad.cpp` | The RhythmShaper screen (declared in `PluginEditor.h`) |
| `src/Drums.h` | The practice drums, which are only heard and never sent as MIDI |
| `src/Help.h` | The wording of the popup help. Shown while the Help button is on. |
| `src/Synth.h` | Built-in sounds |
| `tests/Tests.cpp` | Automated tests, and optional interface screenshots |
| `tools/test-host` | Tiny host that opens the plugin and acts as a drag target |
| `.github/workflows/build.yml` | Builds and tests Windows and Mac on GitHub |

### How the main parts work

- **Chords** are a root plus a bit mask of intervals, packed into 64 bits so the interface and audio thread can share them without locks.
- **Notes** are tracked in groups with a count per pitch, so overlapping chords that share notes don't leave notes hanging.
- **Slots** are always voiced from slot 1 onwards, so playback and exported MIDI match.
- **Melody chords** come from a best-path (Viterbi) search. It scores how well each chord fits the melody, how strong the move from the last chord is, and what the style prefers. Each new version is nudged away from the earlier ones.
- **ProgressionShaper** edits the same slots as the main screen. The chord table is placed by hand for major and minor. The other 12 scales put their own seven chords in the middle and borrow the rest. The electronic genres follow counts from real tracks where there were enough charts, and the rest are general knowledge: see `docs/genre-chords.md`. A genre whose style isn't `plainStyle` decides the chord type, otherwise the Chord setting does. Genre and the open screen are saved as state properties, not parameters.
- **"% fit"** is the share of melody time that lands on chord notes. It is not a quality score.
- **Three or more notes starting at exactly the same moment** are treated as a chord from a clip and passed through untouched. This stops exported clips from triggering other chords.
- **The interface** is drawn at 980 x 640 and scaled. Positions are in `ChordShaperEditor::layout()`.

### Identifiers

- Bundle ID `com.dragankoz.chordshaper`, manufacturer code `Drgk`, plugin code `Chsh`, company name "Dragan Kocovski"
- Don't change these or the parameter IDs after release, or saved sets will lose the plugin or its settings.

## Build and test

Windows (Visual Studio 2022) or Mac (Xcode), with CMake 3.22 or later:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCHORDSHAPER_TESTS=ON
    cmake --build build --config Release

The Windows builds so far were cross-compiled on Ubuntu 24.04 with MinGW:

    cmake -S . -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw.cmake -DCMAKE_BUILD_TYPE=Release
    cmake --build build-win --target ChordShaper_VST3

Notes for whoever builds next:

- Stay on JUCE 7.0.12 while cross-compiling with MinGW. As far as is known, later JUCE versions dropped MinGW support.
- JUCE 7.0.12 uses a screen capture function that newer Mac SDKs reject. The build targets macOS 10.13 to avoid that, but this is untested.
- pluginval passes at strictness 8 with `--skip-gui-tests` under Wine. Its window test times out there for every plugin tried, including Dexed, so test the window with `tools/test-host` or a real host.
- Wine crashed at start until `MALLOC_TRIM_THRESHOLD_` and `MALLOC_MMAP_THRESHOLD_` were removed from the environment.

## Install and use in Live

1. Close Live and copy `ChordShaper.vst3` to `C:\Program Files\Common Files\VST3`.
2. Open Live and rescan plugins if it isn't listed.
3. To play another synth, set Sound to "Off (MIDI only)". On the synth's track, set MIDI From to the ChordShaper track, then choose ChordShaper in the box below it, with Monitor on In.

**Monitor In mutes clips on that track.** To hear chords dragged onto the synth's track, set Monitor to Auto.

As far as is known, Live doesn't pass its own clips to plugins, so clips can't be dragged from Live into ChordShaper. Use "Listen to track" or drop in a .mid file.

## Open questions

1. **Does the latest build fix the drag problem?** Dragan reported that drag and drop didn't seem to work. The drag did work when tested in his set, so the cause was inferred: clips retriggering chords on the plugin's own track, and Monitor In muting clips on the Zebra2 track. He hasn't confirmed it yet.
2. **Open or closed source?** The build relies on JUCE's GPLv3 option, so anyone given the plugin is entitled to the source. Closed source needs a different JUCE licence. Check current terms.
3. **Free or paid?** Not discussed yet.

## Before release

- [ ] Try the latest build in Live: whole progression, single pad, single slot, "Listen to track"
- [x] Push the source to GitHub and run the build workflow
- [ ] Test the Mac version in Live and Logic
- [ ] Decide on the licence
- [ ] Check the name on IP Australia and the US and EU registers, and ask a trade mark lawyer
- [ ] Secure the domain and social handles (not checked)
- [ ] Get Windows code signing and Apple notarisation, to avoid security warnings
- [ ] Make installers
- [ ] Write a user guide and record a demo

### Name check so far

Web searches only, no trade mark registers. No product called ChordShaper turned up. The closest names are **ChordShapes** (a guitar chord app by Mathieu Routhier, one letter different) and **ChordSpace** (a Windows chord VST). Ask the lawyer about ChordShapes in particular.

## Known limits

- Versions made from a melody have up to 8 chords. For long melodies each chord gets longer, up to 32 beats, so very long melodies are only partly covered.
- The melody feature works best on a single line. It doesn't separate chords or several voices.
- Melody timing depends on Live running. Without it, timing starts from the first note at the current tempo.
- Logic doesn't normally pass MIDI from an instrument to other tracks, so Logic users would use the built-in sounds or drag MIDI out.
- Chord calculations use small memory allocations on the audio thread. No problems seen, but worth tidying before release.

## Ideas, not agreed

- A larger set of progressions by genre, or the Progressions menu grouped by genre
- Several sections
- Rhythm patterns and arpeggios
- A favourites list for melody versions

## Starting point for a new chat

> This project is ChordShaper, my chord plugin for Windows and Mac. Read PROJECT-NOTES.md first, then the source. I want to work on: ...
