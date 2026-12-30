// ChordShaper - the suggestions behind Sketchpad. Plain C++17, no JUCE.
#pragma once
#include "Theory.h"
#include <set>

namespace theory
{
enum Quality { majorQ, minorQ, dimQ, augQ, otherQ };

// A chord Sketchpad can offer, before it gets its extra notes.
struct SketchChord
{
    int sem = 0, degree = 0;         // semitones above the key note, and the scale degree it is named after
    int quality = majorQ;
    int side = 1;                    // 1 = brighter (above the middle), -1 = darker (below)
    int tier = 0;                    // 0 = in key, 1 = colourful, 2 = experimental
    std::string why;
    int to = -1;                     // the in-key note it pulls to, or -1
    bool inKey = false;
    uint32_t triad = 0;
    int id() const { return sem * 8 + quality; }
};

inline uint32_t triadMask (int quality)
{
    static const uint32_t m[] { maskOf ({0,4,7}), maskOf ({0,3,7}), maskOf ({0,3,6}), maskOf ({0,4,8}) };
    return m[(size_t) std::clamp (quality, 0, 3)];
}
inline int scaleFamily (int scaleIndex) { return scales()[(size_t) scaleIndex].steps[2] == 4 ? 0 : 1; }   // 0 = major, 1 = minor

//==============================================================================
// THE CHORDS ON OFFER, for major and then minor. Placed by hand: change a line to move a chord.
// { semitones above the key, degree, quality, side, tier, the words shown beside it, the note it pulls to, in key }
inline const std::array<std::vector<SketchChord>, 2>& sketchTable()
{
    static const auto c = [] (int sem, int deg, int q, int side, int tier, const char* why, int to = -1, bool in = false)
        { return SketchChord { sem, deg, q, side, tier, why, to, in || tier == 0, triadMask (q) }; };
    static const std::array<std::vector<SketchChord>, 2> t { {
        {
            c (0,0,majorQ,1,0,"Home"), c (5,3,majorQ,1,0,"Lifts, opens up"), c (7,4,majorQ,1,0,"Builds tension"),
            c (9,5,minorQ,-1,0,"Wistful"), c (2,1,minorQ,-1,0,"Gentle, moving"), c (4,2,minorQ,-1,0,"Soft, floating"),
            c (2,1,majorQ,1,1,"",7), c (4,2,majorQ,1,1,"",9), c (9,5,majorQ,1,1,"",2), c (11,6,majorQ,1,1,"",4),
            c (5,3,minorQ,-1,1,"Bittersweet"), c (8,5,majorQ,-1,1,"Cinematic"), c (10,6,majorQ,-1,1,"Bluesy, rocky"),
            c (3,2,majorQ,-1,1,"Moody lift"), c (7,4,minorQ,-1,1,"Deflates"), c (0,0,minorQ,-1,1,"Home turns sad"),
            c (11,6,dimQ,-1,1,"In key, uneasy",-1,true),
            c (0,0,augQ,1,2,"Dreamlike"), c (6,3,majorQ,1,2,"Far away, bright"), c (7,4,augQ,1,2,"Stretched, eager"),
            c (1,1,majorQ,-1,2,"Exotic, heavy"), c (8,5,minorQ,-1,2,"Eerie, filmic"), c (6,3,dimQ,-1,2,"Suspense"), c (3,2,minorQ,-1,2,"Ghostly")
        },
        {
            c (3,2,majorQ,1,0,"Hopeful"), c (8,5,majorQ,1,0,"Big, emotional"), c (10,6,majorQ,1,0,"Driving"),
            c (0,0,minorQ,-1,0,"Home"), c (5,3,minorQ,-1,0,"Sad, moving"), c (7,4,minorQ,-1,0,"Soft, unresolved"),
            c (7,4,majorQ,1,1,"",0), c (5,3,majorQ,1,1,"Warm, soulful"), c (0,0,majorQ,1,1,"Sun comes out"), c (2,1,majorQ,1,1,"",7),
            c (2,1,dimQ,-1,1,"In key, uneasy",-1,true), c (1,1,majorQ,-1,1,"Exotic, heavy"), c (11,6,dimQ,-1,1,"",0), c (10,6,minorQ,-1,1,"Sinks lower"),
            c (3,2,augQ,1,2,"Dreamlike"), c (9,5,majorQ,1,2,"Unexpected light"), c (4,2,majorQ,1,2,"Far away, bright"),
            c (8,5,minorQ,-1,2,"Eerie, filmic"), c (6,4,minorQ,-1,2,"Unsettling"), c (3,2,minorQ,-1,2,"Ghostly")
        } } };
    return t;
}

inline int qualityOf (uint32_t mask)          // -1 for a sus chord, which has no third
{
    const auto has = [mask] (int i) { return (mask & (1u << i)) != 0; };
    if (has (4)) return has (7) ? majorQ : has (8) ? augQ : has (6) ? otherQ : majorQ;
    if (has (3)) return has (6) && ! has (7) ? dimQ : minorQ;
    return -1;
}

// Everything on offer in a scale. Major and Minor use the table as it is. The other scales put their own seven chords
// in the middle, and keep the rest of the table for colour.
inline std::vector<SketchChord> sketchPool (int scaleIndex)
{
    const auto& table = sketchTable()[(size_t) scaleFamily (scaleIndex)];
    if (scaleIndex <= 1) return table;
    std::vector<SketchChord> pool;
    for (int d = 0; d < 7; ++d)
    {
        const auto triad = diatonicChord (0, scaleIndex, d, 0);
        SketchChord c;
        c.sem = triad.root; c.degree = d; c.triad = triad.mask; c.inKey = true;
        const int q = qualityOf (triad.mask);
        c.quality = q < 0 || (q <= augQ && triadMask (q) != triad.mask) ? (int) otherQ : q;
        c.side = c.quality == minorQ || c.quality == dimQ ? -1 : 1;
        c.tier = c.quality <= minorQ ? 0 : 1;
        c.why = d == 0 ? "Home" : c.quality == dimQ ? "In key, uneasy" : c.quality > dimQ ? "In key, strange" : c.side > 0 ? "In key, brighter" : "In key, darker";
        for (auto& t : table) if (t.id() == c.id()) { c.to = t.to; if (! t.why.empty()) c.why = t.why; }
        pool.push_back (c);
    }
    const auto inKeyRoot = [&pool] (int sem) { for (auto& c : pool) if (c.inKey && c.tier == 0 && c.sem == sem) return true; return false; };
    for (auto& c : pool) if (c.to >= 0 && ! inKeyRoot (c.to)) c.to = -1;
    const auto own = pool;
    for (auto c : table)
    {
        if (std::any_of (own.begin(), own.end(), [&c] (auto& x) { return x.id() == c.id(); })) continue;
        c.inKey = false; c.tier = std::max (1, c.tier);
        if (c.to >= 0 && ! inKeyRoot (c.to)) c.to = -1;
        if (c.to < 0 && (c.why.empty() || c.why == "Home" || c.why == "In key, uneasy")) c.why = c.side > 0 ? "Surprise lift" : "Dark turn";
        pool.push_back (c);
    }
    return pool;
}

//==============================================================================
// GENRES. Typical loops in a major and a minor key, written as semitones above the key plus the chord's quality, so 9m is vi
// in major. The menu lists them in this order. The electronic ones follow counts from real
// tracks where there were enough of them: docs/genre-chords.md says which, and what the rest rest on. The others are general knowledge.
// A loop wraps round, so where it starts makes no difference. Tweak or add your own.
enum SketchStyle { plainStyle, sevenStyle, nineStyle, bluesStyle, houseStyle, add9Style };   // the extra notes a genre leans on
struct Genre
{
    const char *name, *say;
    int home;                                                 // the scale it usually uses
    int style;
    std::array<const char*, 2> loops;
    bool electronic = false;                                  // which part of the menu it goes in
};
inline const std::vector<Genre>& genres()
{
    static const std::vector<Genre> g {
        { "Any genre", "", 0, plainStyle, { "", "" } },
        { "Progressive house", "progressive house", 1, plainStyle, { "0 5, 0 7m 5, 0 7 0 5, 9m 2, 9m 7 5", "0m 5, 0m 8, 0m 10 5, 0m 10 5m, 0m 10 8, 0m 8 10, 0m 5m 8, 0m 8 5m, 0m 7m 5m, 0m 10 3, 3 10 5m, 0m 7m 8 3, 0m 8 3 7m, 0m 10 5m 8, 0m 10 7m" }, true },   // John Digweed, Sasha, Quivver, Tinlicker
        { "EDM progressive", "EDM progressive house", 1, plainStyle, { "0 7 9m 5, 0 5 7, 0 5 7 9m, 0 4m 9m 5, 0 2m 9m 5, 0 4m 5", "0m 8 3 10, 0m 3 8 10, 0m 10 8, 0m 8 10, 0m 3 10, 3 10 8, 0m 5m 8 10, 0m 8 7m" }, true },
        { "Tech house", "tech house", 1, sevenStyle, { "9m 7, 9m 4m, 9m 2m 4m, 9m 5 7, 2m 5 9m", "0m 10, 0m 5m, 0m 7m, 0m 5m 7m, 0m 8 10, 0m 10 5m, 0m 8 5m, 0m 1" }, true },
        { "Dubstep", "dubstep", 1, plainStyle, { "9m 5 7, 9m 7, 9m 5 0 7, 0 10 8", "0m 8 10, 0m 10, 0m 10 8, 0m 8 3 10, 0m 3 10, 0m 5m, 0m 1, 0m 8 7" }, true },
        { "Melodic dubstep", "melodic dubstep", 1, plainStyle, { "5 7 9m 0, 0 7 9m 5, 0 5 7 9m, 0 7 5", "8 10 0m 3, 0m 8 3 10, 0m 10 8, 0m 8 5m, 0m 5m 8 10, 10 5m 7m 8, 0m 3 10 5" }, true },
        { "House", "house", 1, sevenStyle, { "0 5 7, 2m 7 0, 2m 5 9m, 5 4m 9m 7", "0m 7m, 0m 5m 7m, 0m 8 5m, 0m 8 10, 0m 10, 5m 8" }, true },
        { "Deep house", "deep house", 1, houseStyle, { "0 5, 0 7 5, 0 7 9m 5, 2m 5", "0m 5m, 0m 7m, 0m 7m 5m, 0m 5m 7m, 0m 10m, 0m 8 10, 0m 8 3 10" }, true },
        { "Melodic techno", "melodic techno", 1, add9Style, { "9m 5 4m, 9m 4m 5 7, 0 4m 5", "0m 8, 0m 5m, 0m 5m 8 7m, 0m 8 7m, 0m 8 10 5m, 0m 1" }, true },
        { "Techno", "techno", 1, plainStyle, { "0m 3m, 0 1, 9m 5m, 9m 4m", "0m 1, 0m 10m, 0m 3m, 0m 5m, 0m 8m, 0m 7m" }, true },
        { "Dub techno", "dub techno", 1, houseStyle, { "9m 2m, 9m 4m, 2m 5", "0m 5m, 0m 10m, 0m 3m, 0m 7m 5m, 0m 8" }, true },
        { "Trance", "trance", 1, plainStyle, { "0 7 9m 5, 5 7 9m, 0 7 5", "0m 8 10, 0m 8 3 10, 0m 5m 8 10, 0m 8 5m, 0m 10 5m 8, 0m 10 7m 8, 0m 5m, 0m 7" }, true },
        { "Psytrance", "psytrance", 1, plainStyle, { "0 1, 0 1 10, 9m 5 4", "0m 1, 0m 1 10m, 0m 8 7, 0m 10 1" }, true },
        { "Hardstyle", "hardstyle", 1, plainStyle, { "9m 5 0 7, 5 7 9m 0, 9m 7 5 4", "0m 8 3 10, 0m 8 10, 0m 5m 8 10, 8 10 0m 3, 0m 8 7" }, true },
        { "Drum & bass", "drum and bass", 1, plainStyle, { "9m 5 7, 9m 0 7, 9m 5 2m", "0m 8 10, 0m 3 10, 0m 8 3, 0m 8 5m, 0m 5, 0m 7, 0m 1" }, true },
        { "Liquid DnB", "liquid drum and bass", 1, sevenStyle, { "2m 9m 7, 9m 5 0 7, 9m 0 4m, 5 4m 9m", "0m 8 3 10, 0m 3 7m, 0m 8 7m, 10 5m 8 3" }, true },
        { "UK garage", "UK garage", 1, sevenStyle, { "5 0, 4m 2m 7, 5 4m 2m, 2m 7 0 9m", "0m 7m 8 10, 0m 5, 0m 5m 7m, 0m 8 7" }, true },
        { "Future bass", "future bass", 0, sevenStyle, { "0 7 9m 5, 0 2m 9m 5, 5 7 9m 0, 0 5 9m, 0 2m 5, 2m 4m 5 7, 5 5m 0", "0m 8 3 10, 0m 10 8, 0m 10 5m 8, 0m 10 7m 8, 8 10 7m 0m, 3 8 5m" }, true },
        { "Synthwave", "synthwave", 1, plainStyle, { "0 10 5, 0 2m 5, 0 9m 5, 9m 5 0 7", "0m 10 8, 0m 10 8 5m, 0m 3 5, 0m 3 7, 0m 8 10" }, true },
        { "Ambient", "ambient music", 0, add9Style, { "0 5, 5 0 9m, 0 2 5, 0 7 5, 0 5m, 0 4m 5", "0m 5m, 0m 5, 0m 8, 0m 3 8, 0m 7m 10, 0m 10" }, true },
        { "Pop", "pop", 0, plainStyle, { "0 7 9m 5, 9m 5 0 7, 0 9m 5 7, 0 4m 5 7, 0 5 9m 7, 0 5 5m", "0m 8 3 10, 0m 10 8 10, 0m 5m 8 10, 0m 7m 8 10" } },
        { "Rock", "rock", 0, plainStyle, { "0 10 5, 0 5 7 5, 0 3 5, 0 8 10, 9m 5 0 7", "0m 10 8 10, 0m 3 10 5, 0m 8 10, 0m 7m 8" } },
        { "Blues", "blues", 0, bluesStyle, { "0 5 0 7 5, 0 9 2 7, 0 5 6dim 0 9 2m 7", "0m 5m 0m 8 7, 0m 5m 0m 7, 0m 2dim 7" } },
        { "Jazz, lo-fi", "jazz and lo-fi", 0, sevenStyle, { "2m 7 0 9m, 0 9 2m 7, 4m 9 2m 7 0, 5m 10 0, 2m 1 0", "2dim 7 0m, 0m 5m 10 3 8 2dim 7" } },
        { "Neo-soul", "neo-soul", 0, nineStyle, { "5 4 9m 0, 2m 7 0, 5 4m 2m, 5 5m 0, 0 4 9m", "0m 5m 7m, 8 7 0m 3, 0m 10 8 7, 2dim 7 0m" } },
        { "Trap, drill", "trap and drill", 1, plainStyle, { "9m 5, 9m 4m 5, 9m 2m 4, 0 4m 5", "0m 8, 0m 1, 0m 8 7, 0m 5m, 0m 8 7m, 0m 10 8" } },
        { "Cinematic", "film music", 1, plainStyle, { "0 5m, 0 8 10, 0 9m 5 7, 0 3 8", "0m 8 3 10, 0m 8 5m 7, 0m 8m" } },
        { "Flamenco", "flamenco", 1, plainStyle, { "9m 7 5 4, 2m 7 0 5 4, 5 4", "0m 10 8 7, 5m 10 3 8 7, 7 1" } },
    };
    return g;
}

inline int genreNamed (const std::string& name)          // 0, any genre, if there is no such name
{
    for (size_t i = 0; i < genres().size(); ++i) if (name == genres()[i].name) return (int) i;
    return 0;
}

// A genre's loops for one family of scales, as chord ids. Empty for "Any genre".
inline std::vector<std::vector<int>> genreLoops (int genre, int family)
{
    std::vector<std::vector<int>> out;
    const std::string s = genres()[(size_t) genre].loops[(size_t) family];
    for (size_t i = 0; i < s.size();)
    {
        if (s[i] < '0' || s[i] > '9') { if (s[i] == ',') out.emplace_back(); ++i; continue; }
        int sem = 0; for (; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i) sem = sem * 10 + (s[i] - '0');
        std::string q; for (; i < s.size() && s[i] >= 'a' && s[i] <= 'z'; ++i) q += s[i];
        if (out.empty()) out.emplace_back();
        out.back().push_back (sem * 8 + (q == "m" ? minorQ : q == "dim" ? dimQ : q == "aug" ? augQ : majorQ));
    }
    return out;
}

//==============================================================================
struct SketchSettings { int key = 0, scale = 0, type = 0, genre = 0; };

// The chord as it would be added: a genre with its own flavour picks the extra notes, otherwise the Chord setting does.
inline Chord dressChord (const SketchChord& c, const SketchSettings& s)
{
    const int style = genres()[(size_t) s.genre].style, family = scaleFamily (s.scale);
    const bool dominant = c.to >= 0 || c.degree == 4 || c.degree == 6 || (family == 0 && c.sem == 1)   // bII7 stands in for V7
                       || (family == 1 && c.sem == 5);                                  // a major IV in a minor key is IV7
    Chord r;
    r.root = mod12 (s.key + c.sem);
    r.spelling = spell (keySpelling (s.key, s.scale).letter + c.degree, r.root);
    r.mask = c.triad;
    if (style == add9Style)
    {
        if (c.quality == majorQ) r.mask = maskOf ({0,4,7,14});
        if (c.quality == minorQ) r.mask = maskOf ({0,3,7,14});
        return r;
    }
    if (style != plainStyle)
    {
        if (c.quality == majorQ)
            r.mask = style == bluesStyle || dominant ? maskOf ({0,4,7,10}) : style == nineStyle ? maskOf ({0,4,7,11,14}) : maskOf ({0,4,7,11});
        if (c.quality == minorQ) r.mask = style == nineStyle || style == houseStyle ? maskOf ({0,3,7,10,14}) : maskOf ({0,3,7,10});
        if (c.quality == dimQ)   r.mask = style == bluesStyle || (family == 1 && c.sem == 11) ? maskOf ({0,3,6,9}) : maskOf ({0,3,6,10});
        return r;
    }
    if (c.inKey) return diatonicChord (s.key, s.scale, c.degree, s.type);
    if (c.quality == majorQ && c.to >= 0)
    {
        const auto& steps = scales()[(size_t) s.scale].steps;
        for (int d = 0; d < 7; ++d) if (steps[(size_t) d] == c.to) r.mask = leadingChord (s.key, s.scale, d, s.type).mask;
        return r;
    }
    const auto pick = [&] (uint32_t major, uint32_t strong, uint32_t minor, uint32_t dim)
        { r.mask = c.quality == majorQ ? (dominant ? strong : major) : c.quality == minorQ ? minor : c.quality == dimQ ? dim : r.mask; };
    const auto d0 = maskOf ({0,3,6}), d7 = maskOf ({0,3,6,10});
    switch (s.type)
    {
        case 1: pick (maskOf ({0,4,7,9}), maskOf ({0,4,7,9}), maskOf ({0,3,7,9}), maskOf ({0,3,6,9})); break;
        case 2: pick (maskOf ({0,4,7,11}), maskOf ({0,4,7,10}), maskOf ({0,3,7,10}), d7); break;
        case 3: pick (maskOf ({0,4,7,11,14}), maskOf ({0,4,7,10,14}), maskOf ({0,3,7,10,14}), d7); break;
        case 4: pick (maskOf ({0,4,7,11,14}), maskOf ({0,4,7,10,14}), maskOf ({0,3,7,10,14,17}), d7); break;
        case 5: pick (maskOf ({0,4,7,14}), maskOf ({0,4,7,14}), maskOf ({0,3,7,14}), d0); break;
        case 6: pick (maskOf ({0,2,7}), maskOf ({0,2,7}), maskOf ({0,2,7}), d0); break;
        case 7: pick (maskOf ({0,5,7}), maskOf ({0,5,7}), maskOf ({0,5,7}), d0); break;
        default: break;
    }
    return r;
}

// Finds where any chord, from any screen or key, belongs in the pool.
inline SketchChord identifyChord (const Chord& c, const std::vector<SketchChord>& pool, const SketchSettings& s)
{
    SketchChord r;
    r.sem = mod12 (c.root - s.key);
    r.quality = qualityOf (c.mask);
    for (auto& p : pool) if (p.sem == r.sem && (r.quality < 0 ? p.inKey : p.quality == r.quality)) return p;
    if (r.quality < 0) r.quality = majorQ;
    for (auto& p : pool) if (p.id() == r.id()) return p;
    r.degree = ((c.spelling.letter - keySpelling (s.key, s.scale).letter) % 7 + 7) % 7;
    r.side = r.quality == minorQ || r.quality == dimQ ? -1 : 1;
    r.tier = 1; r.triad = triadMask (r.quality); r.why = r.side > 0 ? "Surprise lift" : "Dark turn";
    return r;
}

// How much a genre uses each pad on the main screen, row by row: 2 = in many of its loops, 1 = in some, 0 = in none.
// It goes by the plain triad, so the Chord setting makes no difference. A chord that is on two pads is marked on one:
// its own place in the key, then "Leads to" if the pull is the reason to use it, then "Borrowed".
inline std::array<int, 21> genreUse (const SketchSettings& s)
{
    std::array<int, 21> use {};
    const auto loops = genreLoops (s.genre, scaleFamily (s.scale));
    std::array<int, 21> ids {};
    for (int i = 0; i < 21; ++i)
    {
        const auto c = gridChord (i / 7, s.key, s.scale, i % 7, 0);
        const int q = qualityOf (c.mask);
        ids[(size_t) i] = q < 0 ? -1 : mod12 (c.root - s.key) * 8 + q;      // no third: no genre asks for it
    }
    std::set<int> used;
    for (auto& l : loops) used.insert (l.begin(), l.end());
    for (int id : used)
    {
        const int count = (int) std::count_if (loops.begin(), loops.end(), [id] (auto& l) { return std::find (l.begin(), l.end(), id) != l.end(); });
        bool pulls = false;
        for (auto& c : sketchTable()[(size_t) scaleFamily (s.scale)]) if (c.id() == id) pulls = c.to >= 0;
        for (int row : { (int) scaleRow, (int) (pulls ? leadRow : borrowedRow), (int) (pulls ? borrowedRow : leadRow) })
        {
            const auto from = ids.begin() + row * 7, at = std::find (from, from + 7, id);
            if (at == from + 7) continue;
            use[(size_t) (at - ids.begin())] = count >= 2 && count * 5 >= (int) loops.size() * 2 ? 2 : 1;      // two loops in five
            break;
        }
    }
    return use;
}

// The first chord offered on an empty Sketchpad.
inline Chord sketchStart (const SketchSettings& s)
{
    for (auto& c : sketchPool (s.scale)) if (c.inKey && c.degree == 0) return dressChord (c, s);
    return {};
}

// The seven in-key chords around the circle, in fifths so that neighbours sound close.
inline std::vector<SketchChord> sketchRing (int scaleIndex)
{
    const auto pool = sketchPool (scaleIndex);
    std::vector<SketchChord> r;
    for (int i = 0, d = scaleFamily (scaleIndex) == 0 ? 3 : 5; i < 7; ++i, d = (d + 4) % 7)
        for (auto& c : pool) if (c.inKey && c.degree == d) { r.push_back (c); break; }
    return r;
}

struct Suggestion
{
    SketchChord info;
    Chord chord;
    std::string why;
    int band = 0;                    // 0 = nearest the middle, 1 = further out, 2 = at the edge
    double row = 0;                  // rows from the middle, 0 to 5
    int column = 0;                  // 0 = near, 1 = far
    bool typical = false, chosen = false;
};

// The chords that could follow `current`. Six rows each way: three close to the middle, two further out, one at the edge.
// With no genre the middle holds the chords in key. With a genre it holds the ones that genre uses, likeliest first.
// `next` is the chord that already follows, if any: it is always offered. `later` counts the chords after this one.
inline std::vector<Suggestion> suggestChords (const Chord& current, const Chord& next, int later, const SketchSettings& s, int page)
{
    static const double move[] { 1.5, 2.5, 4.5, 3, 3, 6, .5, 4, 4, 4.2, 3.5, 2.5 };   // how naturally a root moves up by 0 to 11
    auto pool = sketchPool (s.scale);
    const auto cur = identifyChord (current, pool, s);
    const auto loops = genreLoops (s.genre, scaleFamily (s.scale));
    const bool hasGenre = ! loops.empty();
    std::set<int> core, typical;
    for (auto& l : loops) for (size_t i = 0; i < l.size(); ++i) { core.insert (l[i]); if (l[i] == cur.id()) typical.insert (l[(i + 1) % l.size()]); }

    int nextId = -1;
    if (next.valid())
    {
        const auto n = identifyChord (next, pool, s);
        nextId = n.id();
        if (std::none_of (pool.begin(), pool.end(), [&] (auto& c) { return c.id() == nextId; })) pool.push_back (n);
        std::stable_partition (pool.begin(), pool.end(), [&] (auto& c) { return c.id() == nextId; });
    }

    // Where the current chord pulls: its place in the key says so, or its own notes do (any dominant seventh).
    int pull = cur.to;
    if (pull < 0 && (current.mask & (1u << 4)) && (current.mask & (1u << 10))) pull = mod12 (cur.sem + 5);

    std::vector<Suggestion> all;
    for (auto& c : pool)
    {
        Suggestion x;
        x.info = c; x.chosen = c.id() == nextId; x.typical = typical.count (c.id()) > 0;
        x.chord = x.chosen ? next : dressChord (c, s);
        if (! x.chosen && (c.id() == cur.id() || x.chord == current)) continue;
        if (std::any_of (all.begin(), all.end(), [&] (auto& a) { return a.chord == x.chord; })) continue;   // sus chords have no third, so two can be the same
        all.push_back (x);
    }

    std::vector<Suggestion> out;
    for (int side : { 1, -1 })
    {
        std::vector<std::pair<double, Suggestion>> ranked;
        for (auto& x : all)
            if (x.info.side == side)
                ranked.push_back ({ move[(size_t) mod12 (x.info.sem - cur.sem)] + (x.info.tier == 0 && x.info.sem == pull ? 10 : 0)
                                      + (x.typical ? 8 : 0) + (hasGenre && x.info.tier == 0 ? 1 : 0), x });
        std::stable_sort (ranked.begin(), ranked.end(), [] (auto& a, auto& b) { return a.first > b.first; });

        std::array<std::vector<Suggestion>, 3> bands;
        std::vector<Suggestion> spare;
        for (auto& r : ranked)
        {
            const auto& x = r.second;
            const bool inner = hasGenre ? core.count (x.info.id()) > 0 : x.info.tier == 0;
            if (inner) (bands[0].size() < 3 ? bands[0] : spare).push_back (x);
        }
        bands[1] = spare;
        for (auto& r : ranked)
            if (! (hasGenre ? core.count (r.second.info.id()) > 0 : r.second.info.tier == 0))
                bands[r.second.info.tier == 2 ? 2 : 1].push_back (r.second);

        static const int counts[] { 3, 2, 1 }, first[] { 0, 3, 5 };
        int zigzag = side > 0 ? 0 : 1;
        for (int b = 0; b < 3; ++b)
        {
            auto& list = bands[(size_t) b];
            const int size = (int) list.size(), count = counts[b];
            if (b > 0 && size > 0)
            {
                std::rotate (list.begin(), list.begin() + (page * count) % size, list.end());
                const auto at = std::find_if (list.begin(), list.end(), [] (auto& x) { return x.chosen; });
                if (at != list.end() && at - list.begin() >= count) std::iter_swap (at, list.begin() + count - 1);
            }
            const int shown = std::min (count, size);
            for (int i = 0; i < shown; ++i)
            {
                auto x = list[(size_t) i];
                x.band = b; x.row = first[b] + i + (count - shown) * 0.5; x.column = zigzag++ % 2;
                x.why = x.info.why;
                if (x.info.to >= 0)
                    for (auto& t : pool) if (t.tier == 0 && t.inKey && t.sem == x.info.to) { x.why = "Pulls to " + chordName (dressChord (t, s)); break; }
                if (x.typical) x.why = "Typical next";
                if (x.info.tier == 0 && x.info.sem == pull) x.why = chordName (current) + " pulls here";
                if (x.chosen) x.why = later > 1 ? "Your next, +" + std::to_string (later - 1) + " more" : "Your next chord";
                out.push_back (x);
            }
        }
    }
    return out;
}
} // namespace theory
