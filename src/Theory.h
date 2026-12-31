// ChordShaper - music theory core. Plain C++17, no JUCE, so it is easy to test and change.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace theory
{
inline int mod12 (int x) { return ((x % 12) + 12) % 12; }

//==============================================================================
// SCALES. Seven notes each, as semitones above the key note.
// To add your own, add a line here. That is all that is needed.
struct Scale { const char* name; std::array<int, 7> steps; };

inline const std::vector<Scale>& scales()
{
    static const std::vector<Scale> s {
        { "Major",             { 0, 2, 4, 5, 7, 9, 11 } },
        { "Minor",             { 0, 2, 3, 5, 7, 8, 10 } },
        { "Harmonic Minor",    { 0, 2, 3, 5, 7, 8, 11 } },
        { "Melodic Minor",     { 0, 2, 3, 5, 7, 9, 11 } },
        { "Dorian",            { 0, 2, 3, 5, 7, 9, 10 } },
        { "Phrygian",          { 0, 1, 3, 5, 7, 8, 10 } },
        { "Lydian",            { 0, 2, 4, 6, 7, 9, 11 } },
        { "Mixolydian",        { 0, 2, 4, 5, 7, 9, 10 } },
        { "Locrian",           { 0, 1, 3, 5, 6, 8, 10 } },
        { "Phrygian Dominant", { 0, 1, 4, 5, 7, 8, 10 } },
        { "Hungarian Minor",   { 0, 2, 3, 6, 7, 8, 11 } },
        { "Double Harmonic",   { 0, 1, 4, 5, 7, 8, 11 } },
        { "Harmonic Major",    { 0, 2, 4, 5, 7, 8, 11 } },
        { "Lydian Dominant",   { 0, 2, 4, 6, 7, 9, 10 } },
    };
    return s;
}

//==============================================================================
// CHORD TYPES, as scale steps above the chord's root (2 = a third, 4 = a fifth...).
struct ChordType { const char* name; std::vector<int> steps; };

inline const std::vector<ChordType>& chordTypes()
{
    static const std::vector<ChordType> t {
        { "Triad", { 0, 2, 4 } },       { "6",    { 0, 2, 4, 5 } },
        { "7",     { 0, 2, 4, 6 } },    { "9",    { 0, 2, 4, 6, 8 } },
        { "11",    { 0, 2, 4, 6, 8, 10 } }, { "add9", { 0, 2, 4, 8 } },
        { "sus2",  { 0, 1, 4 } },       { "sus4", { 0, 3, 4 } },
    };
    return t;
}

//==============================================================================
// EXOTIC CHORD TYPES. Fixed shapes, the same on every root whatever the scale, as semitones above the root.
// They carry on counting where chordTypes() stops. Sets store them by position, so add new ones at the end.
struct ExoticType { const char *name, *say; uint32_t mask; };
constexpr uint32_t shape (std::initializer_list<int> iv) { uint32_t m = 0; for (int i : iv) m |= 1u << i; return m; }

inline const std::vector<ExoticType>& exoticTypes()
{
    static const std::vector<ExoticType> t {
        { "aug",     "Augmented. Dreamlike, floating",       shape ({ 0, 4, 8 }) },
        { "dim7",    "Diminished 7. Suspense, horror",       shape ({ 0, 3, 6, 9 }) },
        { "m7b5",    "Half-diminished. Dark, uneasy",        shape ({ 0, 3, 6, 10 }) },
        { "m(maj7)", "Minor with a major 7. Spy film",       shape ({ 0, 3, 7, 11 }) },
        { "maj7#11", "Lydian. Bright, weightless",           shape ({ 0, 4, 7, 11, 18 }) },
        { "maj7#5",  "Major 7, raised fifth. Eerie, glassy", shape ({ 0, 4, 8, 11 }) },
        { "7#9",     "The Hendrix chord. Gritty, funky",     shape ({ 0, 4, 7, 10, 15 }) },
        { "7b9",     "Dark, tense, pulls hard",              shape ({ 0, 4, 7, 10, 13 }) },
        { "7#5",     "Stretched, restless",                  shape ({ 0, 4, 8, 10 }) },
        { "9#11",    "Shimmering, jazzy",                    shape ({ 0, 4, 7, 10, 14, 18 }) },
    };
    return t;
}
inline bool isExotic (int type) { return type >= (int) chordTypes().size(); }
inline uint32_t exoticMask (int type) { return exoticTypes()[(size_t) type - chordTypes().size()].mask; }

//==============================================================================
// Note spelling: letter 0..6 = C..B, accidental -1..1
struct Spelling { int letter = 0, acc = 0; };

inline int letterPc (int letter) { static const int p[] { 0, 2, 4, 5, 7, 9, 11 }; return p[((letter % 7) + 7) % 7]; }

inline Spelling defaultSpelling (int pc)
{
    static const Spelling t[] { {0,0},{1,-1},{1,0},{2,-1},{2,0},{3,0},{3,1},{4,0},{5,-1},{5,0},{6,-1},{6,0} };
    return t[mod12 (pc)];
}

inline int accidentalFor (int letter, int pc)
{
    int d = mod12 (pc - letterPc (letter));
    return d > 6 ? d - 12 : d;
}

inline Spelling spell (int letter, int pc)
{
    letter = ((letter % 7) + 7) % 7;
    const int a = accidentalFor (letter, pc);
    return std::abs (a) <= 1 ? Spelling { letter, a } : defaultSpelling (pc);
}

inline std::string noteName (Spelling s)
{
    return std::string (1, "CDEFGAB"[s.letter]) + (s.acc > 0 ? "#" : s.acc < 0 ? "b" : "");
}

// Picks the spelling of the key note that needs the fewest sharps and flats.
inline Spelling keySpelling (int key, int scaleIndex)
{
    const auto& steps = scales()[(size_t) scaleIndex].steps;
    Spelling best = defaultSpelling (key);
    int bestCost = 1000;
    for (int letter = 0; letter < 7; ++letter)
    {
        const int a = accidentalFor (letter, mod12 (key));
        if (std::abs (a) > 1) continue;
        int cost = 0;
        for (int d = 0; d < 7; ++d)
        {
            const int x = std::abs (accidentalFor ((letter + d) % 7, mod12 (key + steps[(size_t) d])));
            cost += x > 1 ? x * 5 : x;
        }
        if (cost < bestCost) { bestCost = cost; best = { letter, a }; }
    }
    return best;
}

//==============================================================================
// A chord: root pitch class plus a bit mask of semitone intervals above the root (0..23), and which note goes in the bass.
struct Chord
{
    int root = 0;
    uint32_t mask = 0;
    Spelling spelling;
    int bass = 0;                                  // semitones from the root up to the bass note, 0..11. 0 is the root itself

    bool valid() const { return mask != 0; }
    bool operator== (const Chord& o) const { return root == o.root && mask == o.mask && bass == o.bass; }
    int bassPc() const { return mod12 (root + bass); }

    std::vector<int> intervals() const
    {
        std::vector<int> v;
        for (int i = 0; i < 24; ++i) if (mask & (1u << i)) v.push_back (i);
        return v;
    }

    // Packs into 64 bits so the interface and audio thread can swap chords without locks.
    uint64_t pack() const
    {
        return (uint64_t) mask | ((uint64_t) mod12 (root) << 24) | ((uint64_t) spelling.letter << 28)
             | ((uint64_t) (spelling.acc + 1) << 31) | ((uint64_t) mod12 (bass) << 33);        // sets from before there was a bass have 0 there
    }
    static Chord unpack (uint64_t v)
    {
        Chord c;
        c.mask = (uint32_t) (v & 0xffffff);
        c.root = std::min (11, (int) ((v >> 24) & 15));
        c.spelling = { std::min (6, (int) ((v >> 28) & 7)), std::min (2, (int) ((v >> 31) & 3)) - 1 };
        c.bass = std::min (11, (int) ((v >> 33) & 15));
        return c;
    }
};

inline uint32_t maskOf (std::initializer_list<int> iv) { uint32_t m = 0; for (int i : iv) m |= 1u << i; return m; }

inline std::string suffix (uint32_t m)
{
    static const std::vector<std::pair<uint32_t, const char*>> names {
        { maskOf ({0,4,7}), "" },            { maskOf ({0,3,7}), "m" },
        { maskOf ({0,3,6}), "dim" },         { maskOf ({0,4,8}), "aug" },
        { maskOf ({0,4,6}), "(b5)" },
        { maskOf ({0,2,7}), "sus2" },        { maskOf ({0,5,7}), "sus4" },
        { maskOf ({0,4,7,9}), "6" },         { maskOf ({0,3,7,9}), "m6" },
        { maskOf ({0,3,7,8}), "m(b6)" },     { maskOf ({0,4,7,8}), "(b6)" },
        { maskOf ({0,4,7,11}), "maj7" },     { maskOf ({0,4,7,10}), "7" },
        { maskOf ({0,3,7,10}), "m7" },       { maskOf ({0,3,7,11}), "m(maj7)" },
        { maskOf ({0,3,6,10}), "m7b5" },     { maskOf ({0,3,6,9}), "dim7" },
        { maskOf ({0,4,8,11}), "maj7#5" },   { maskOf ({0,4,8,10}), "7#5" },
        { maskOf ({0,4,6,10}), "7b5" },      { maskOf ({0,4,6,11}), "maj7b5" },
        { maskOf ({0,4,7,11,14}), "maj9" },  { maskOf ({0,4,7,10,14}), "9" },
        { maskOf ({0,3,7,10,14}), "m9" },    { maskOf ({0,3,7,11,14}), "m(maj9)" },
        { maskOf ({0,4,7,10,13}), "7b9" },   { maskOf ({0,4,7,10,15}), "7#9" },
        { maskOf ({0,3,7,10,13}), "m7b9" },  { maskOf ({0,3,6,10,13}), "m7b5b9" },
        { maskOf ({0,3,6,10,14}), "m9b5" },
        { maskOf ({0,4,8,11,14}), "maj9#5" }, { maskOf ({0,4,7,11,15}), "maj7#9" },
        { maskOf ({0,3,6,9,13}), "dim7b9" },  { maskOf ({0,3,6,9,14}), "dim9" },
        { maskOf ({0,4,7,14}), "add9" },     { maskOf ({0,3,7,14}), "m(add9)" },
        { maskOf ({0,3,7,13}), "m(addb9)" }, { maskOf ({0,4,7,13}), "(addb9)" },
        { maskOf ({0,3,6,13}), "dim(addb9)" }, { maskOf ({0,3,6,14}), "dim(add9)" },
        { maskOf ({0,4,7,11,14,17}), "maj11" }, { maskOf ({0,4,7,10,14,17}), "11" },
        { maskOf ({0,3,7,10,14,17}), "m11" },   { maskOf ({0,4,7,11,14,18}), "maj9#11" },
        { maskOf ({0,4,7,10,14,18}), "9#11" },
        { maskOf ({0,3,7,10,13,17}), "m11b9" }, { maskOf ({0,3,6,10,13,17}), "m11b5b9" },
        // only from Build a chord
        { maskOf ({0}), " note" },           { maskOf ({0,7}), "5" },
        { maskOf ({0,5,7,10}), "7sus4" },    { maskOf ({0,2,7,10}), "7sus2" },
        { maskOf ({0,5,7,10,14}), "9sus4" }, { maskOf ({0,2,5,7}), "sus2sus4" },
        { maskOf ({0,4,7,9,14}), "6add9" },  { maskOf ({0,3,7,9,14}), "m6add9" },
        { maskOf ({0,4,7,11,18}), "maj7#11" }, { maskOf ({0,4,7,10,18}), "7#11" },
        { maskOf ({0,4,7,10,20}), "7b13" },
        { maskOf ({0,4,7,11,14,21}), "maj13" }, { maskOf ({0,4,7,10,14,21}), "13" }, { maskOf ({0,3,7,10,14,21}), "m13" },
    };
    for (auto& n : names) if (n.first == m) return n.second;

    // The same note an octave up doesn't change the name, and a third, fifth or seventh counts wherever it is.
    uint32_t tidy = m & ~(1u << 12);
    for (int i = 13; i < 24; ++i) if ((tidy & (1u << i)) && (tidy & (1u << (i - 12)))) tidy &= ~(1u << i);
    const auto lower = [&tidy] (int i) { if (tidy & (1u << i)) tidy = (tidy & ~(1u << i)) | (1u << (i - 12)); };
    lower (19); lower (22); lower (23);
    if ((tidy & maskOf ({2,3,4,5})) == 0) { if (tidy & (1u << 16)) lower (16); else lower (15); }
    if (tidy != m) return suffix (tidy);

    // Anything unusual: name the core and list what is altered.
    auto has = [m] (int i) { return (m & (1u << i)) != 0; };
    std::string s;
    if (has (4)) s = has (7) ? "" : has (8) ? "aug" : has (6) ? "(b5)" : "";
    else if (has (3)) s = has (7) ? "m" : has (6) ? "dim" : "m";
    else s = has (2) || has (1) ? (has (1) ? "sus(b2)" : "sus2") : has (5) ? "sus4" : "sus(#4)";
    if (! has (4) && ! has (3) && ! has (7)) s += has (6) ? "b5" : has (8) ? "#5" : "";
    if (has (11)) s += "maj7"; else if (has (10)) s += "7"; else if (has (9)) s += "6";
    const bool third = has (3) || has (4);
    if (has (9) && (has (10) || has (11))) s += "add13";
    if (has (11) && has (10)) s += "add7";
    if (third && has (1)) s += "b9"; if (third && has (2)) s += "add9"; if (has (3) && has (4)) s += "#9";
    if (has (5) && (third || has (2) || has (1))) s += "add11";
    if (has (6) && (has (7) || (has (8) && third)) && (third || has (5) || has (2) || has (1))) s += "#11";
    if (has (8) && has (7)) s += "b6";
    if (has (13)) s += "b9"; if (has (14)) s += "9"; if (has (15)) s += "#9";
    if (has (16)) s += "b11"; if (has (17)) s += "11"; if (has (18)) s += "#11";
    if (has (20)) s += "b13"; if (has (21)) s += "13";
    if (third && ! has (6) && ! has (7) && ! has (8)) s += "(no5)";
    return s;
}

// How a note of a chord is written, from how far it is above the root (0..23).
inline Spelling noteSpelling (const Chord& c, int interval)
{
    const auto has = [&c] (int i) { return (c.mask & (1u << i)) != 0; };
    static const int letters[] { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 };
    int step = letters[mod12 (interval)];
    if (interval == 15 || (interval == 3 && has (4))) step = 1;                     // a sharp 9
    if (interval == 6 && has (6) && ! has (7)) step = 4;                            // a flat 5
    if (interval == 8 && has (8) && ! has (7)) step = 4;                            // a sharp 5
    return spell (c.spelling.letter + step, c.root + interval);
}
inline Spelling bassSpelling (const Chord& c)
{
    return noteSpelling (c, (c.mask & (1u << c.bass)) == 0 && (c.mask & (1u << (c.bass + 12))) != 0 ? c.bass + 12 : c.bass);
}

// Such as Cm7, or Cm7/F with another note in the bass.
inline std::string chordName (const Chord& c)
{
    if (! c.valid()) return {};
    return noteName (c.spelling) + suffix (c.mask) + (c.bass != 0 ? "/" + noteName (bassSpelling (c)) : "");
}

// How a note is written in a key: as in the scale, or the usual way if it isn't in it.
inline Spelling spellingInKey (int key, int scaleIndex, int pc)
{
    for (int d = 0; d < 7; ++d)
        if (mod12 (key + scales()[(size_t) scaleIndex].steps[(size_t) d]) == mod12 (pc)) return spell (keySpelling (key, scaleIndex).letter + d, mod12 (pc));
    return defaultSpelling (pc);
}

// The shapes in Build a chord, plain ones first. suffix() names them.
inline const std::vector<uint32_t>& builderShapes()
{
    static const std::vector<uint32_t> s {
        maskOf ({0,4,7}), maskOf ({0,3,7}), maskOf ({0,7}), maskOf ({0,2,7}), maskOf ({0,5,7}), maskOf ({0,3,6}), maskOf ({0,4,8}),
        maskOf ({0,4,7,9}), maskOf ({0,3,7,9}), maskOf ({0,4,7,9,14}), maskOf ({0,4,7,14}), maskOf ({0,3,7,14}),
        maskOf ({0,4,7,11}), maskOf ({0,3,7,10}), maskOf ({0,4,7,10}), maskOf ({0,3,7,11}), maskOf ({0,5,7,10}), maskOf ({0,3,6,10}), maskOf ({0,3,6,9}),
        maskOf ({0,4,7,11,14}), maskOf ({0,3,7,10,14}), maskOf ({0,4,7,10,14}), maskOf ({0,5,7,10,14}), maskOf ({0,3,7,10,14,17}),
        maskOf ({0,4,7,11,18}), maskOf ({0,4,7,11,14,18}), maskOf ({0,4,7,10,14,18}), maskOf ({0,4,7,10,14,21}), maskOf ({0,3,7,10,14,21}), maskOf ({0,4,7,11,14,21}),
        maskOf ({0,4,7,10,13}), maskOf ({0,4,7,10,15}), maskOf ({0,4,6,10}), maskOf ({0,4,8,10}), maskOf ({0,4,8,11}), maskOf ({0,4,7,10,14,17}),
    };
    return s;
}

//==============================================================================
inline Chord diatonicChord (int key, int scaleIndex, int degree, int type)
{
    const auto& sc = scales()[(size_t) scaleIndex].steps;
    const auto at = [&sc] (int d) { return sc[(size_t) (d % 7)] + 12 * (d / 7); };
    Chord c;
    c.root = mod12 (key + at (degree));
    if (isExotic (type)) c.mask = exoticMask (type);
    else for (int st : chordTypes()[(size_t) type].steps)
        c.mask |= 1u << std::min (23, at (degree + st) - at (degree));
    c.spelling = spell (keySpelling (key, scaleIndex).letter + degree, c.root);
    return c;
}

// The dominant chord that pulls towards a scale degree ("V of ii" and so on).
inline Chord leadingChord (int key, int scaleIndex, int degree, int type)
{
    if (isExotic (type))
    {
        auto c = leadingChord (key, scaleIndex, degree, 0);
        c.mask = exoticMask (type);
        return c;
    }
    const auto target = diatonicChord (key, scaleIndex, degree, 0);
    const bool minorTarget = (target.mask & (1u << 3)) != 0;
    const auto name = std::string (chordTypes()[(size_t) type].name);
    Chord c;
    c.root = mod12 (target.root + 7);
    c.mask = maskOf ({ 0, 4, 7 });
    if (name == "7")                   c.mask = maskOf ({ 0, 4, 7, 10 });
    if (name == "9" || name == "11")   c.mask = minorTarget ? maskOf ({ 0, 4, 7, 10, 13 }) : maskOf ({ 0, 4, 7, 10, 14 });
    if (name == "6")                   c.mask = maskOf ({ 0, 4, 7, 9 });
    if (name == "add9")                c.mask = maskOf ({ 0, 4, 7, 14 });
    if (name == "sus2")                c.mask = maskOf ({ 0, 2, 7 });
    if (name == "sus4")                c.mask = maskOf ({ 0, 5, 7 });
    c.spelling = spell (keySpelling (key, scaleIndex).letter + degree + 4, c.root);
    return c;
}

inline int parallelScale (int scaleIndex) { return scales()[(size_t) scaleIndex].steps[2] == 4 ? 1 : 0; }

// The same degree from the parallel major or minor.
inline Chord borrowedChord (int key, int scaleIndex, int degree, int type)
{
    const int p = parallelScale (scaleIndex);
    auto c = diatonicChord (key, p, degree, type);
    c.spelling = spell (keySpelling (key, scaleIndex).letter + degree, c.root);
    return c;
}

enum Row { scaleRow = 0, leadRow = 1, borrowedRow = 2 };

inline Chord gridChord (int row, int key, int scaleIndex, int degree, int type)
{
    return row == leadRow ? leadingChord (key, scaleIndex, degree, type)
         : row == borrowedRow ? borrowedChord (key, scaleIndex, degree, type)
                              : diatonicChord (key, scaleIndex, degree, type);
}

inline std::string roman (const Chord& triad, int degree)
{
    static const char* up[] { "I","II","III","IV","V","VI","VII" };
    static const char* lo[] { "i","ii","iii","iv","v","vi","vii" };
    const auto has = [&] (int i) { return (triad.mask & (1u << i)) != 0; };
    std::string s = has (4) ? up[degree] : lo[degree];
    if (has (3) && has (6)) s += "\xc2\xb0";
    if (has (4) && has (8)) s += "+";
    return s;
}

inline std::string gridLabel (int row, int key, int scaleIndex, int degree)
{
    const auto here = diatonicChord (key, scaleIndex, degree, 0);
    if (row == leadRow) return "V/" + roman (here, degree);
    if (row == scaleRow) return roman (here, degree);
    const auto b = borrowedChord (key, scaleIndex, degree, 0);
    int d = mod12 (b.root - here.root); if (d > 6) d -= 12;
    return std::string (d < 0 ? "b" : d > 0 ? "#" : "") + roman (b, degree);
}

//==============================================================================
enum Voicing { closeVoicing, openVoicing, drop2Voicing, spreadVoicing, shellVoicing };

struct VoicingOptions
{
    int voicing = closeVoicing, inversion = 0, octave = 0;
    bool smooth = true, bass = false;
};

using Notes = std::vector<int>;

inline Notes invert (Notes n, int times)
{
    for (int i = 0; i < times && ! n.empty(); ++i)
    {
        std::sort (n.begin(), n.end());
        int lowest = n.front();
        n.erase (n.begin());
        do lowest += 12; while (std::find (n.begin(), n.end(), lowest) != n.end());
        n.push_back (lowest);
    }
    std::sort (n.begin(), n.end());
    return n;
}

inline Notes spreadOut (Notes n, int voicing)
{
    std::sort (n.begin(), n.end());
    if (n.size() < 3) return n;
    if (voicing == openVoicing)   n[1] += 12;
    if (voicing == drop2Voicing)  n[n.size() - 2] -= 12;
    if (voicing == spreadVoicing) for (size_t i = 1; i < n.size(); i += 2) n[i] += 12;
    std::sort (n.begin(), n.end());
    n.erase (std::unique (n.begin(), n.end()), n.end());
    return n;
}

inline double movement (const Notes& a, const Notes& b)
{
    double cost = 0;
    for (int x : a) { int m = 99; for (int y : b) m = std::min (m, std::abs (x - y)); cost += m; }
    for (int y : b) { int m = 99; for (int x : a) m = std::min (m, std::abs (x - y)); cost += m; }
    return cost;
}

// Turns a chord into MIDI notes. `previous` (without added bass) is used for smooth voice leading.
inline Notes voiceUpper (const Chord& c, const VoicingOptions& o, const Notes& previous)
{
    if (! c.valid()) return {};
    int root = 48 + c.root;                       // root lands in F2..E3 (53..64)
    if (root < 53) root += 12;
    root += 12 * o.octave;

    Notes base;
    for (int i : c.intervals())
        if (! (o.voicing == shellVoicing && c.intervals().size() > 3 && (i == 7)))
            base.push_back (root + i);

    if (! o.smooth || previous.empty())
        return spreadOut (invert (base, std::min (o.smooth ? 0 : o.inversion, (int) base.size() - 1)), o.voicing);

    Notes best;
    double bestCost = 1e9;
    const double centre = 62.0 + 12 * o.octave;
    for (int inv = 0; inv < (int) base.size(); ++inv)
        for (int shift = -12; shift <= 12; shift += 12)
        {
            auto n = spreadOut (invert (base, inv), o.voicing);
            double mean = 0;
            for (int& x : n) { x += shift; mean += x; }
            mean /= (double) n.size();
            const double cost = movement (previous, n) + 0.6 * std::max (0.0, std::abs (mean - centre) - 4.0);
            if (cost < bestCost) { bestCost = cost; best = n; }
        }
    return best;
}

// The chord's bass note, below its other notes: the root, unless another one was chosen. This is the note the Bass note button adds.
inline int bassNote (const Notes& upper, const Chord& c, const VoicingOptions& o)
{
    int b = c.bassPc() + 36 + 12 * o.octave;               // C1..B1
    while (! upper.empty() && b >= upper.front()) b -= 12;
    return b;
}

inline Notes withBass (Notes upper, const Chord& c, const VoicingOptions& o)
{
    if (upper.empty()) return upper;
    if (o.bass) upper.insert (upper.begin(), bassNote (upper, c, o));
    Notes out;
    for (int n : upper) if (n >= 0 && n <= 127) out.push_back (n);
    return out;
}

//==============================================================================
// Ready-made progressions as scale degrees (0 = I). They follow whatever key and scale is set.
struct Progression { const char* name; std::vector<int> degrees; };

inline const std::vector<Progression>& progressions()
{
    static const std::vector<Progression> p {
        { "I - V - vi - IV",               { 0, 4, 5, 3 } },
        { "vi - IV - I - V",               { 5, 3, 0, 4 } },
        { "I - vi - IV - V",               { 0, 5, 3, 4 } },
        { "ii - V - I - vi",               { 1, 4, 0, 5 } },
        { "I - IV - ii - V",               { 0, 3, 1, 4 } },
        { "IV - V - iii - vi",             { 3, 4, 2, 5 } },
        { "i - VI - III - VII (minor)",    { 0, 5, 2, 6 } },
        { "i - VII - VI - v (minor)",      { 0, 6, 5, 4 } },
        { "i - iv - VI - VII (minor)",     { 0, 3, 5, 6 } },
        { "I - V - vi - iii - IV - I - IV - V", { 0, 4, 5, 2, 3, 0, 3, 4 } },
        { "Circle: I - IV - vii - iii - vi - ii - V - I", { 0, 3, 6, 2, 5, 1, 4, 0 } },
    };
    return p;
}

//==============================================================================
// Key detection: compares how much each note was played with the Krumhansl-Kessler key profiles.
struct KeyGuess { int key; int scale; double score; };

inline std::vector<KeyGuess> guessKeys (const std::array<double, 12>& weight)
{
    static const double maj[] { 6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88 };
    static const double min[] { 6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17 };
    std::vector<KeyGuess> out;
    double total = 0; for (double w : weight) total += w;
    if (total <= 0) return out;
    for (int scale = 0; scale < 2; ++scale)
        for (int key = 0; key < 12; ++key)
        {
            const double* p = scale == 0 ? maj : min;
            double mp = 0, mw = total / 12, a = 0, b = 0, c = 0;
            for (int i = 0; i < 12; ++i) mp += p[i] / 12;
            for (int i = 0; i < 12; ++i)
            {
                const double x = p[i] - mp, y = weight[(size_t) mod12 (i + key)] - mw;
                a += x * y; b += x * x; c += y * y;
            }
            out.push_back ({ key, scale, c > 0 ? a / std::sqrt (b * c) : 0 });
        }
    std::sort (out.begin(), out.end(), [] (auto& l, auto& r) { return l.score > r.score; });
    return out;
}

//==============================================================================
// Melody snapping: moves a note to the nearest allowed one (ties go down).
inline int snapTo (int note, uint32_t allowedPcs)
{
    if (allowedPcs == 0) return note;
    for (int d = 0; d < 12; ++d)
    {
        if (note - d >= 0   && (allowedPcs & (1u << mod12 (note - d)))) return note - d;
        if (note + d <= 127 && (allowedPcs & (1u << mod12 (note + d)))) return note + d;
    }
    return note;
}

inline uint32_t scalePcs (int key, int scaleIndex, bool pentatonic)
{
    const auto& s = scales()[(size_t) scaleIndex].steps;
    uint32_t m = 0;
    const bool major = s[2] == 4;
    for (int d = 0; d < 7; ++d)
    {
        if (pentatonic && (major ? (d == 3 || d == 6) : (d == 1 || d == 5))) continue;
        m |= 1u << mod12 (key + s[(size_t) d]);
    }
    return m;
}
} // namespace theory
