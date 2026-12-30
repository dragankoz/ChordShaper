# Where the electronic genre chords come from

ProgressionShaper's Genre menu reads `genres()` in `src/Sketch.h`. This page records the evidence behind its electronic genres, gathered on 30 December 2026.

Chords are written as in the code: semitones above the key, `m` for minor. In A minor, `0m 8 3 10` is Am F C G.

## Sources

1. **Hooktheory charts.** People transcribe a section of a real track (usually the hook or drop) on [Hooktheory](https://www.hooktheory.com/theorytab). The [Sheet Sage data set](https://github.com/chrisdonahue/sheetsage-data) holds about 26,000 of those sections. Tracks were assigned to genres by hand, by artist and title, and a few count in two genres. `tools/genre-research/analyse.py` holds the list and does the counting.
2. **Written analyses of named tracks.** Attack Magazine on Kerri Chandler, [part 1](https://www.attackmagazine.com/technique/passing-notes/kerri-chandler-chords/) and [part 2](https://www.attackmagazine.com/technique/passing-notes/kerri-chandler-chords-part2/), and on [Bicep's Feel It](https://www.attackmagazine.com/technique/passing-notes/sampled-chords/). Richard Harding's [2024 PhD thesis](https://salford-repository.worktribe.com/OutputFile/2706131) on harmony in electronic dance music (only part of it could be read).
3. **Chordify.** Chords a computer picked out of the audio. It mishears drums and bass as chords, so these are hints only.

The charts are licensed CC BY-NC-SA 3.0 (non-commercial). They are not in this repository or the plugin, which hold only counts and common progressions.

## How solid each genre is

"Tracks" is the number of charted tracks.

| Genre | Tracks | Evidence |
|---|---|---|
| Progressive house | 1 | Fair to thin. The John Digweed and Nick Muir kind. One chart (Sasha's Xpander) and 28 Chordify readings, listed below |
| EDM progressive | 144 | Strong. deadmau5 is 28 of them. The rest is mainly Avicii, Mat Zo, Zedd, Alesso, Audien, Arty, Hardwell, Above & Beyond and Eric Prydz |
| Future bass | 81 | Strong |
| Trance | 64 | Strong |
| Melodic dubstep | 61 | Strong |
| Ambient | 55 | Good. Mostly Boards of Canada, C418, Aphex Twin |
| Dubstep | 46 | Good for the Skrillex, Nero and Knife Party side. Early UK dubstep is nearly absent |
| House | 46 | Good, leaning to French and vocal house |
| Drum & bass | 29 | Fair. Pendulum is a big share |
| Synthwave | 19 | Fair |
| Deep house | 14 | Fair with the Kerri Chandler analyses, which cover ten more tracks |
| Tech house | 13 | Thin. The charts are the crossover end (Gorgon City, Oliver Heldens), topped up with six Chordify readings |
| Liquid DnB | 9 | Thin |
| Hardstyle | 9 | Thin |
| Psytrance | 6 | Not enough. All Infected Mushroom. Left as it was |
| Techno | 5 | Not enough. One loop added from the thesis |
| Melodic techno | 4 | Not enough. Three Chordify readings of Anyma added |
| UK garage | 3 | Not enough. Two more tracks added from other sites |
| Dub techno | 0 | None. Left as it was |

Major-key loops are weaker than minor ones for progressive house, tech house, dubstep, drum & bass, liquid and hardstyle, which have six major-key tracks or fewer each. For tech house, dubstep and drum & bass, most of the major loops are the minor findings respelled from the relative major (C major for A minor).

## What the tracks showed, and what changed

**Progressive house** (the Bedrock kind). None of the 144 charts filed under progressive house is by John Digweed or Nick Muir, and only Xpander comes from that scene, so the style has its own entry and those charts became EDM progressive. Readings, written from the minor home chord where there is one:

| Track | Reading |
|---|---|
| Bedrock, [Heaven Scent](https://chordify.net/chords/bedrock-songs/heaven-scent-chords) | `0m 10 5m`, sometimes heard as `3` |
| Bedrock, [Heaven Scent (Marsh Remix)](https://chordify.net/chords/bedrock-heaven-scent-marsh-remix-obsessive-progressive) | `8 0m 10` |
| Sasha, [Xpander](https://www.hooktheory.com/theorytab/view/sasha/xpander) (chart) | `8 5m 0m` |
| Young American Primitive, [These Waves (Digweed & Sasha Mix)](https://chordify.net/chords/young-american-primitive-songs/these-waves-chords) | `0m 5` |
| Guy J, [Lamur](https://chordify.net/chords/guy-j-songs/lamur-am-mix-chords) | `8 0m 5m` |
| Guy J, [Nirvana](https://chordify.net/chords/guy-j-songs/nirvana-chords) | `0m 10 3`, `0m 7m 3` |
| Guy J, [Lost & Found](https://chordify.net/chords/guy-j-songs/lost-found-original-mix-chords) | `0m 10 5`, or `0 7m 5` from the major chord |
| Guy J, [Dizzy Moments](https://chordify.net/chords/guy-j-songs/dizzy-moments-chords) | `5m 8 0m 10` |
| Guy J, [Airborne](https://chordify.net/chords/guy-j-songs/airborne-chords) | `0m 5` |
| Guy J, [Pathos](https://chordify.net/chords/guy-j-songs/pathos-original-mix-chords) | `10 7m`, then home, major or minor |
| Guy J, [Once in a Blue Moon](https://chordify.net/chords/guy-j-songs/once-in-a-blue-moon-chords) | `5 0 7 0` (major) |
| Way Out West, [Mindcircus](https://chordify.net/chords/way-out-west-songs/mindcircus-chords) | `0m 7m 8 3` |
| Way Out West, [Killa](https://chordify.net/chords/way-out-west-songs/killa-chords) | `8 3 7m 0m` |
| Way Out West, [Tuesday Maybe (Guy J Remix)](https://chordify.net/chords/way-out-west-songs/tuesday-maybe-guy-j-remix-chords) | `0m 5` |
| Way Out West, [The Gift](https://chordify.net/chords/way-out-west-songs/the-gift-chords) | `0 5` (major) |
| BT, [Mercury & Solace (Quivver's Transatlantic Remix)](https://chordify.net/chords/bt-songs/mercury-and-solace-quivver-s-transatlantic-remix-chords) | Mostly `0m`, with `7m` and `5m` |
| Rodriguez Jr., [Baobab](https://chordify.net/chords/rodriguez-jr-songs/baobab-chords) | `0m 8` |
| Rodriguez Jr., [Mistral](https://chordify.net/chords/rodriguez-jr-songs/mistral-chords) | `0m 8` |
| Rodriguez Jr., [Radian](https://chordify.net/chords/rodriguez-jr-songs/radian-chords) | `5m 0m 8` |
| Rodriguez Jr., [What Is Real](https://chordify.net/chords/rodriguez-jr-songs/what-is-real-chords) | `0 7m 5` (major) |
| Tinlicker, [Fractal](https://chordify.net/chords/tinlicker-songs/fractal-chords) | `0m 8 10 8` |
| Tinlicker, [Nothing Without You](https://chordify.net/chords/tinlicker-feat-thomas-oliver-songs/nothing-without-you-extended-mix-chords) | `0m 5 0m 10` |
| Tinlicker, [Vanishing](https://chordify.net/chords/tinlicker-feat-run-rivers-songs/vanishing-chords) | `0m 3 5`. Not used, see below |
| Tinlicker & Helsloot, [Because You Move Me](https://chordify.net/chords/tinlicker-helsloot-songs/because-you-move-me-chords) | `0m 3 10 5m`, used without the first step |
| Franky Wah, [Come Together](https://chordify.net/chords/franky-wah-come-together-motive) | `0m 8 3 10` |
| Franky Wah, [Should Have Seen It Coming](https://chordify.net/chords/franky-wah-feat-aetho-should-have-seen-it-coming-anjunadeep) | `8 0m 10` |
| Franky Wah, [Hide](https://chordify.net/chords/anna-yvette-spag-heddy-songs/hide-chords) (the page credits another act's Hide, but its video is Franky Wah's) | `8 10 0m` |
| Franky Wah, [Not In Love](https://chordify.net/chords/franky-wah-not-in-love-ft-lowes-frankywahvevo) | `10 0m 10 8` |
| Franky Wah & Cristoph, [Darkest Hour](https://chordify.net/chords/franky-wah-x-cristoph-darkest-hour-ft-diana-miro-mrdeepsense) | `0m 10 8` |

Two more could not be turned into a clear loop (Guy J's Save Me, Way Out West's The Fall). The tracks stay on the home chord for long stretches and use two or three others. The clearest difference from the EDM kind is the major IV over a minor home chord (Am to D, the Dorian sound), read in 6 of the 29. None of the five Franky Wah tracks has it: four use only `0m`, `10` and `8` (Am G F), and the genre already marked every move they make. Two of the major-key tracks share a relative of it, `0 7m 5` (C Gm F). Dropping to the `8` (Am to F) is the other common step.

Going straight from home to `3` turned up twice. It is left unmarked because the middle of the map holds three brighter chords, and `10`, `8` and `5` were commoner.

Nothing was found for DAVI, and only a remix for Quivver. Guy J, Way Out West, Franky Wah, Rodriguez Jr. and Tinlicker make up most of the list.

**EDM progressive** (102 of 144 tracks in minor). Containing each loop: `0m 8 10` 29 tracks, `0m 10 8` 24, `0m 3 10` 19, `3 10 8` 14, `0m 8 7m` 9, `0m 3 8 10` 7, `0m 8 3 10` 6. Three loops that turned up in two tracks or fewer were removed. 79% of chords are plain triads and 5% have an added 9th, so the genre no longer forces an added 9th on every chord.

**Dubstep** (41 of 46 in minor). `0m 10` 21 tracks, `0m 8 10` 14, `0m 5m` 10, `0m 10 8` 8, `0m 3 10` 7, `0m 1` 4. Loops with a tritone minor chord (`0m 6m`), a diminished ii, or `0m 10 8 7` were in none and were removed. The semitone move `0m 1` is real but less common than assumed. 86% triads.

**Tech house**. In the 10 minor charts: `0m 10` 6 tracks, `0m 7m` 4, `0m 5m` 3, `0m 8 10` 2, `0m 8 5m` 2. Chordify readings:

| Track | Reading |
|---|---|
| Fisher, [Losing It](https://chordify.net/chords/fisher-songs/losing-it-chords) | `0m 1`; a [separate breakdown](https://topmusicarts.com/blogs/news/fisher-losing-it-deconstructed-and-hot-to-make-in-ableton) also hears the bass on G and G# |
| Chris Lake, [In The Yuma](https://chordify.net/chords/chris-lake-in-the-yuma-extended-mix-feat-aatig-the-myth-of-nyx) | `0m 10` |
| Chris Lake, [Turn Off The Lights](https://chordify.net/chords/zaena-morisho-songs/turn-off-the-lights-chords) | `5m 7m 0m` |
| Chris Lake, [Ease My Mind](https://chordify.net/chords/chris-lake-abel-balder-songs/ease-my-mind-chords) | `0m 10 5m` |
| Dom Dolla, [Take It](https://chordify.net/chords/dom-dolla-songs/take-it-chords) | `0m 5m 0m 8` |
| Fisher, [Take It Off](https://chordify.net/chords/fisher-songs/take-it-off-chords) | `0m 3`, then unclear. Not used |

The minor chord sliding up a minor third (`0m 3m`) was in none and was removed. Seventh chords stay: the charts are mostly triads, but come from the crossover end, so they don't settle it.

**Melodic dubstep.** `0m 10 8` 12 tracks, `8 10 0m 3` 10, `0m 8 5m` 10. 85% triads, so the forced added 9th is gone. A major IV in minor (`5`) is in 15 of 48 minor tracks, so it was added.

**Trance.** `0m 8 10` 17, `0m 5m` 13, `0m 8 5m` 9, and the classical `0m 7` 9.

**House.** `0m 10` 12, `0m 7m` 11, `5m 8` 6. About 44% of chords have a 7th or 9th, so it keeps sevenths.

**Deep house.** The Kerri Chandler and Bicep analyses show one minor seventh shape moved around: `0m 5m` (The Way It Goes, Keep Me Inside, Feel It), `0m 7m` (Atmosphere), `0m 7m 5m` (Come Home), `0m 10m` (Checkmate). These lead now. The charts, mostly pop-leaning, supplied `0m 8 10`.

**Future bass.** `0m 10 8` 15 tracks, `0 5 9m` 10, `0 2m 5` 9. Triads 54%, sevenths 38%, ninths 12% (some have both), so it now uses sevenths rather than ninths throughout.

**Drum & bass.** `0m 5` 7, `0m 8 10` 6, `0m 3 10` 6, `0m 7` 5. 80% triads, so it now follows the Chord setting.

**Synthwave.** `0m` to `3` is the commonest move (8 of 13 minor tracks). `0m 10 8 5m`, `0m 3 5` and `0m 3 7` replaced loops that were not found.

**Ambient.** `0 5` in 14 of 29 major tracks, `0m 5m` 9 and `0m 5` 8 of 30 minor ones.

**Liquid DnB, UK garage.** Ninths became sevenths on small evidence. Artful Dodger's [Woman Trouble](https://chordify.net/chords/artful-dodger-songs/woman-trouble-original-version-chords) moves `0m7 5(7)`, and Sweet Female Attitude's [Flowers](https://www.cifraclub.com/sweet-female-attitude/flowers/) uses major and minor sevenths (`5 0`, `4m 2m`).

**Hardstyle, techno, melodic techno.** Small changes only. The rest is general knowledge.

A major IV in a minor key now gets its natural seventh (D7 in A minor, not Dmaj7), as in Woman Trouble. This applies in every genre that adds sevenths.

## Limits

- Charts simplify. A transcriber may write a triad where the synth plays a richer voicing.
- Charts favour well-known tracks with a clear hook. One-chord and riff-only tracks are under-represented, which matters most for techno, tech house and dubstep.
- A track counts for a loop if the chords appear in that order anywhere in the charted section, starting from any chord in the loop.
