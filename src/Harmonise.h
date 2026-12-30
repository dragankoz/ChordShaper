// ChordShaper - finds chord progressions that fit a melody. Plain C++17, no JUCE.
#pragma once
#include "Theory.h"
#include <random>

namespace theory
{
constexpr int maxMelodyChords = 8;             // chords in each version

struct MelodyNote { double start = 0, length = 0; int pitch = 60; };   // in beats
struct Melody { std::vector<MelodyNote> notes; int beatsPerBar = 4; };

struct Variation
{
    std::string name;
    std::vector<Chord> chords;
    std::vector<int> functions;      // scale degree of each root, used for colour
    int beatsEach = 4;
    double fit = 0;                  // share of the melody that lands on chord notes
};

// STYLES. Each one steers the same search in a different direction. Tweak or add your own.
struct Style
{
    const char* name;
    std::vector<int> types;          // chord types allowed (index into chordTypes)
    std::array<double, 7> degree;    // liking for each scale degree, I..vii
    double leading, borrowed;        // liking for "leads to" and "borrowed" chords (-9 = never)
    double repeat;                   // liking for staying on the same chord
    double length;                   // chord length: 0.5 = twice as many changes, 2 = half as many
};

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> s {
        { "Simple",    { 0 },       {  .35, 0,   -.2, .3,  .3,  .2, -.5 }, -9,  -9,  -.3, 1 },
        { "Emotional", { 0, 5 },    { -.1,  .1,  .25, .35, -.1, .45,-.4 }, -9,  -9,  -.4, 1 },
        { "Jazzy",     { 2, 3 },    {  .1,  .35, .15, 0,   .3,  .15,-.1 },  .15, -9,  -.6, 1 },
        { "Borrowed",  { 0, 2 },    {  .2,  0,   0,   .1,  .1,  .1, -.4 }, -9,   .45,-.5, 1 },
        { "Pulling",   { 0, 2 },    {  .1,  .2,  .1,  .1,  .1,  .2, -.4 },  .9,  -9,  -.6, 1 },
        { "Dreamy",    { 5, 6, 3 }, {  .2,  .1,  .1,  .35, 0,   .2, -.6 }, -9,  -9,  -.3, 1 },
        { "Busy",      { 0, 2 },    {  .1,  .1,  .1,  .1,  .1,  .1, -.3 },  .1,  -9, -1.0, .5 },
        { "Slow",      { 0, 5 },    {  .2,  0,   0,   .3,  .1,  .3, -.5 }, -9,  -9,  -.4, 2 },
    };
    return s;
}

inline double melodyEnd (const Melody& m)
{
    double e = 0;
    for (auto& n : m.notes) e = std::max (e, n.start + n.length);
    return e;
}

// Default chord length in beats so the whole melody fits in `maxChords`.
inline int chordLength (const Melody& m, int maxChords)
{
    const double end = std::max (1.0, melodyEnd (m) - 0.1);        // ignore a tiny overhang
    int len = std::max (1, m.beatsPerBar);
    while (std::ceil (end / len) > maxChords && len * 2 <= 32) len *= 2;
    while (std::ceil (end / len) <= 2 && len % 2 == 0 && len > 2) len /= 2;
    return len;
}

// How well one chord suits the melody between two beats: about -1 (clashes) to 1 (all chord notes).
inline double chordFit (const Melody& m, const Chord& c, double from, double to, double* onChord = nullptr, double* total = nullptr)
{
    uint32_t pcs = 0;
    for (int i : c.intervals()) pcs |= 1u << (i % 12);
    double score = 0, weight = 0;
    for (auto& n : m.notes)
    {
        const double overlap = std::min (to, n.start + n.length) - std::max (from, n.start);
        if (overlap <= 0.01) continue;
        const int iv = mod12 (n.pitch - c.root);
        const bool inside = (pcs & (1u << iv)) != 0;
        const bool clash = ! inside && (pcs & (1u << mod12 (iv - 1))) != 0;   // a semitone above a chord note
        const double beat = n.start - std::floor (n.start);
        const double w = overlap * (beat < 0.05 || beat > 0.95 ? 1.4 : 1.0) * (n.start <= from + 0.05 ? 1.3 : 1.0);
        score += w * (inside ? 1.0 : clash ? -1.0 : -0.15);
        weight += w;
        if (onChord != nullptr && inside) *onChord += overlap;
        if (total != nullptr) *total += overlap;
    }
    return weight > 0 ? score / weight : 0;
}

inline double rootMove (int from, int to)
{
    static const double byStep[] { 0, .15, 0, .35, .15, .2, .1 };             // up a fourth is the strongest move
    return byStep[(to - from + 7) % 7];
}

inline Variation harmonise (const Melody& m, int key, int scale, const Style& style, int maxChords,
                            const std::vector<Variation>& avoid, unsigned seed)
{
    struct Candidate { Chord chord; int root, target; double liking; };
    std::vector<Candidate> cands;
    for (int row = 0; row < 3; ++row)
        for (int d = 0; d < 7; ++d)
            for (size_t ti = 0; ti < style.types.size(); ++ti)
            {
                const int t = style.types[ti];
                if (row == leadRow && style.leading < -5) continue;
                if (row == borrowedRow && style.borrowed < -5) continue;
                if (row == leadRow && diatonicChord (key, scale, d, 0).mask & (1u << 6)) continue;   // nothing leads to a diminished chord
                Candidate c { gridChord (row, key, scale, d, t), row == leadRow ? (d + 4) % 7 : d, row == leadRow ? d : -1, 0 };
                const bool diminished = (c.chord.mask & (1u << 6)) && ! (c.chord.mask & (1u << 7));
                c.liking = row == scaleRow ? style.degree[(size_t) d] : row == leadRow ? style.leading : style.borrowed + (d == 3 || d == 5 || d == 6 ? .15 : 0);
                if (diminished && row != scaleRow) c.liking -= .6;
                if (diminished && ! (c.chord.mask & (1u << 10))) c.liking -= .5;              // bare diminished chords sound harsh here
                if ((c.chord.mask & (1u << 13)) && ! (c.chord.mask & (1u << 4))) c.liking -= .5;  // and so does a minor chord with a flat 9
                if (std::none_of (cands.begin(), cands.end(), [&] (auto& x) { return x.chord == c.chord; })) cands.push_back (c);
            }

    Variation v;
    v.name = style.name;
    v.beatsEach = chordLength (m, maxChords);
    const double end = std::max (1.0, melodyEnd (m) - 0.1);
    if (style.length < 1 && v.beatsEach % 2 == 0 && std::ceil (end / (v.beatsEach / 2)) <= maxChords) v.beatsEach /= 2;
    if (style.length > 1 && std::ceil (end / (v.beatsEach * 2)) >= 2 && v.beatsEach * 2 <= 32) v.beatsEach *= 2;
    const int count = std::min (maxChords, (int) std::ceil (end / v.beatsEach));

    std::mt19937 rng (seed * 7919u + (unsigned) (style.name[0] * 31 + style.name[1]));
    std::uniform_real_distribution<double> noise (0.0, seed == 0 ? 0.0 : 0.7);

    // Best path through all the candidates (Viterbi)
    const size_t nc = cands.size();
    std::vector<std::vector<double>> best ((size_t) count, std::vector<double> (nc, -1e9));
    std::vector<std::vector<int>> back ((size_t) count, std::vector<int> (nc, 0));
    for (int i = 0; i < count; ++i)
        for (size_t c = 0; c < nc; ++c)
        {
            auto& cand = cands[c];
            double s = 2.2 * chordFit (m, cand.chord, i * v.beatsEach, (i + 1) * v.beatsEach) + cand.liking + noise (rng);
            if (i == 0) s += cand.target >= 0 ? -.8 : cand.root == 0 ? .3 : cand.root == 5 ? .15 : 0;
            if (i == count - 1) s += cand.target >= 0 ? -1.0 : cand.root == 0 ? .3 : cand.root == 4 ? .2 : 0;
            for (auto& a : avoid)                                                     // be different from the others
                if (a.beatsEach == v.beatsEach && i < (int) a.chords.size() && a.chords[(size_t) i].root == cand.chord.root) s -= .14;
            if (i == 0) { best[0][c] = s; continue; }
            for (size_t p = 0; p < nc; ++p)
            {
                const auto& prev = cands[p];
                double tr = prev.chord.root == cand.chord.root ? style.repeat : rootMove (prev.root, cand.root);
                if (prev.target >= 0) tr += (cand.target < 0 && cand.root == prev.target) ? .5 : -.9;  // leading chords should resolve
                if (best[(size_t) i - 1][p] + tr + s > best[(size_t) i][c]) { best[(size_t) i][c] = best[(size_t) i - 1][p] + tr + s; back[(size_t) i][c] = (int) p; }
            }
        }

    int at = (int) (std::max_element (best.back().begin(), best.back().end()) - best.back().begin());
    double on = 0, total = 0;
    for (int i = count - 1; i >= 0; --i)
    {
        v.chords.insert (v.chords.begin(), cands[(size_t) at].chord);
        v.functions.insert (v.functions.begin(), cands[(size_t) at].root);
        chordFit (m, cands[(size_t) at].chord, i * v.beatsEach, (i + 1) * v.beatsEach, &on, &total);
        at = back[(size_t) i][(size_t) at];
    }
    v.fit = total > 0 ? on / total : 0;
    return v;
}

inline std::vector<Variation> harmoniseAll (const Melody& m, int key, int scale, int maxChords, unsigned seed)
{
    std::vector<Variation> out;
    if (! m.notes.empty())
        for (auto& s : styles()) out.push_back (harmonise (m, key, scale, s, maxChords, out, seed));
    return out;
}

// Share of the melody that sits inside a scale.
inline double scaleFit (const Melody& m, int key, int scale)
{
    const auto pcs = scalePcs (key, scale, false);
    double in = 0, all = 0;
    for (auto& n : m.notes) { all += n.length; if (pcs & (1u << mod12 (n.pitch))) in += n.length; }
    return all > 0 ? in / all : 0;
}

inline std::vector<KeyGuess> guessKeys (const Melody& m)
{
    std::array<double, 12> w {};
    for (auto& n : m.notes) w[(size_t) mod12 (n.pitch)] += n.length + 0.1;
    if (! m.notes.empty())                                   // melodies tend to end on, and lean on, the key note
    {
        const auto last = std::max_element (m.notes.begin(), m.notes.end(), [] (auto& a, auto& b) { return a.start < b.start; });
        w[(size_t) mod12 (last->pitch)] += 0.5;
    }
    return guessKeys (w);
}
} // namespace theory
