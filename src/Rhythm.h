// The rhythms and arps behind the Rhythmpad screen: the ready-made ones, editing, and what each one plays. No JUCE.
#pragma once
#include "Theory.h"
#include <cstring>
#include <random>

namespace theory
{
enum RhythmLane { chordLane, bassLane, numLanes };            // in an arp, the chord lane says when the next note plays
enum ArpDirection { arpUp, arpDown, arpUpDown, arpDownUp, arpOutsideIn, arpRandom, numDirections };
inline const char* const arpNames[numDirections] { "Up", "Down", "Up-down", "Down-up", "Outside in", "Random" };

// One or two bars of steps. Plain data, so the interface can hand it to the audio thread as it is.
struct Rhythm
{
    static constexpr int maxSteps = 32;
    char name[32] = "Held";
    int steps = 16, bars = 1;                                 // steps in a 4/4 bar: 2, 4, 8, 12 (triplets) or 16
    std::array<std::array<uint8_t, maxSteps>, numLanes> hits {};   // how many steps the note starting here lasts, or 0
    std::array<uint8_t, maxSteps> loud {};                    // 10 to 100
    int swing = 0, gate = 100;                                // per cent. Swing delays every second 1/16
    bool arp = false;
    int direction = arpUp, octaves = 1, seed = 1;
    bool held = false;                                        // plays each chord once and holds it, as if there were no rhythm
    bool edited = false;

    int total() const { return steps * bars; }
    double stepBeats() const { return 4.0 / steps; }
    void setName (const std::string& s) { std::memset (name, 0, sizeof (name)); s.copy (name, sizeof (name) - 1); }

    // Where the note covering a step starts, or -1
    int noteAt (int lane, int step) const
    {
        for (int i = step; i >= 0; --i) if (const int n = hits[(size_t) lane][(size_t) i]) return i + n > step ? i : -1;
        return -1;
    }
    // Makes any contents safe to play: whole steps, no overlaps, nothing past the end
    void tidy()
    {
        if (steps != 2 && steps != 4 && steps != 8 && steps != 12) steps = 16;
        bars = bars == 2 ? 2 : 1;
        for (auto& lane : hits)
        {
            int next = total();
            for (int i = maxSteps - 1; i >= 0; --i)
            {
                auto& n = lane[(size_t) i];
                if (i >= total()) n = 0;
                else if (n > 0) { n = (uint8_t) std::min ((int) n, next - i); next = i; }
            }
        }
        for (int i = 0; i < maxSteps; ++i) { auto& l = loud[(size_t) i]; l = (uint8_t) (i < total() ? std::max (10, std::min (100, (int) l)) : 78); }
        swing = std::max (0, std::min (100, swing)); gate = std::max (10, std::min (100, gate));
        direction = std::max (0, std::min (numDirections - 1, direction)); octaves = std::max (1, std::min (3, octaves));
        if (arp) held = false;
    }
};
inline bool operator== (const Rhythm& a, const Rhythm& b)
{
    return std::strcmp (a.name, b.name) == 0 && a.steps == b.steps && a.bars == b.bars && a.hits == b.hits && a.loud == b.loud && a.swing == b.swing && a.gate == b.gate
        && a.arp == b.arp && a.direction == b.direction && a.octaves == b.octaves && a.seed == b.seed && a.held == b.held && a.edited == b.edited;
}

//============================================================================== the ready-made ones
// In the steps, x starts a note, - keeps it going and . is silence. Loudness is one figure per step, 1 to 9.
struct RhythmPreset { const char *name, *chord, *bass, *loud; int steps, swing, gate; bool arp = false; int direction = arpUp, octaves = 1; };
struct RhythmGenre { const char* name; bool halfTime; std::vector<RhythmPreset> chords, arps; };

inline const std::vector<RhythmGenre>& rhythmGenres()
{
    static const char *const bar = "x---------------", *const half = "x-------x-------", *const bar8 = "x-------", *const bar12 = "x-----------", *const two = "x---------------x---------------";
    static const std::vector<RhythmGenre> g {
        { "Any genre", false, {
            { "Four on the floor", "xxxx", "x---", "8787", 4, 0, 70 },
            { "Syncopated", "x-.x-.x-..x-.x-.", "x---------x-----", "8558558555755755", 16, 0, 90 },
            { "Offbeats", ".x.x.x.x", "x-x-x-x-", "", 8, 0, 80 },
            { "Charleston", "x--x----", bar8, "85575555", 8, 0, 90 },
            { "Tied across", "x-xx--xx--x-x---", half, "8576557655756555", 16, 0, 90 },
            { "Steady eighths", "xxxxxxxx", bar8, "86756675", 8, 0, 70 } }, {
            { "Simple up", "xxxxxxxx", bar8, "", 8, 0, 80, true, arpUp, 1 },
            { "Simple down", "xxxxxxxx", bar8, "", 8, 0, 80, true, arpDown, 1 },
            { "Up and down", "xxxxxxxxxxxxxxxx", bar, "", 16, 0, 80, true, arpUpDown, 1 },
            { "Two-octave climb", "xxxxxxxxxxxxxxxx", bar, "", 16, 0, 80, true, arpUp, 2 },
            { "Broken up", "x.xx.xx.x.xx.xx.", bar, "", 16, 0, 80, true, arpUpDown, 1 },
            { "Tied steps", "x-xx-xx-x-xx-xx-", bar, "", 16, 0, 95, true, arpUp, 2 },
            { "Scattered", "xxxxxxxxxxxxxxxx", bar, "", 16, 0, 80, true, arpRandom, 2 } } },
        { "Progressive house", false, {
            { "Gated pad", "xx.xxx.xxx.xxx.x", bar, "8657656765676567", 16, 0, 85 },
            { "Anthem pulse", "x-.x-.x-.x-.x-x-", "x-.x-.x-.x-.x-x-", "9557557557557565", 16, 0, 90 },
            { "Offbeat pluck", "..x...x...x...x.", "x---x---x---x---", "", 16, 0, 90 },
            { "Dotted stabs", "x..x..x..x..x.x.", half, "9556556556556565", 16, 0, 75 },
            { "Driving eighths", "x.x.x.x.x.x.x.x.", "x-x-x-x-x-x-x-x-", "6595659565956595", 16, 0, 75 },
            { "Long lift", "x-----------x---x-----x-----x-x-", two, "55555555555566666666667777778899", 16, 0, 90 } }, {
            { "Rolling sixteenths", "xxxxxxxxxxxxxxxx", bar, "8565756585657565", 16, 0, 80, true, arpUpDown, 2 },
            { "Dotted climb", "x--x--x--x--x-x-", bar, "", 16, 0, 85, true, arpUp, 2 },
            { "Rolling fall", "xxxxxxxxxxxxxxxx", bar, "8565756585657565", 16, 0, 80, true, arpDown, 2 },
            { "Syncopated roll", "x.xx.xx.xx.xx.xx", bar, "", 16, 0, 80, true, arpUpDown, 2 },
            { "Outside in", "x.x.x.x.x.x.x.x.", bar, "", 16, 0, 80, true, arpOutsideIn, 2 },
            { "Slow rise", "xxxxxxxx", bar8, "", 8, 0, 95, true, arpUp, 2 },
            { "Long climb", "xxxxxxxxxxxxxxxx", bar, "4444555566667789", 8, 0, 80, true, arpUp, 3 } } },
        { "Tech house", false, {
            { "Offbeat stab", "..x...x...x...x.", "x...............", "", 16, 20, 60 },
            { "Rolling stab", "x..x..x...x..x..", "..x...x...x...x.", "9557556555755655", 16, 25, 55 },
            { "Skippy stab", "...x..x....x..x.", "x.....x...x.....", "7776777777767779", 16, 35, 50 },
            { "Bass answers", "x.....x.........", "..xx...x..xx..x.", "", 16, 25, 70 },
            { "Two-bar call", "x..x......x.........x..x........", "..x...x...x...x...x...x...x..xx.", "95575555557555555555855755555555", 16, 25, 55 },
            { "Late push", "......x-......x-", "x..x....x..x....", "", 16, 20, 70 } }, {
            { "Skippy up", "x..x..x...x.x...", bar, "", 16, 25, 50, true, arpUp, 1 },
            { "Offbeat down", "..x...x...x...x.", bar, "", 16, 20, 60, true, arpDown, 1 },
            { "Bouncing", "x.xx..x.x.xx..x.", bar, "", 16, 30, 50, true, arpUpDown, 1 },
            { "Short bursts", "xxx.....xxx...x.", bar, "", 16, 20, 45, true, arpUp, 2 },
            { "Two-note swap", "x.x.x.x.x.x.x.x.", bar, "", 16, 20, 50, true, arpOutsideIn, 1 },
            { "Random groove", "x..x.xx...xx.x..", bar, "", 16, 30, 50, true, arpRandom, 1 },
            { "Late climb", "........x.xx.xxx", bar, "", 16, 20, 60, true, arpUp, 2 } } },
        { "Dubstep", true, {
            { "Half-time hit", "x-----......x-..", "x-------x-----..", "9555555555556555", 16, 0, 90 },
            { "Triplet chops", "x.xx.x..x.xx", "x-----x-----", "957757557577", 12, 0, 65 },
            { "Dub skank", "....x.......x...", "x--x--x---......", "", 16, 15, 60 },
            { "Drop gaps", "x--x--....x-x-..x--x--......xxxx", "x--x--....x-x-..x--x--......x---", "95575555556565559557555555556789", 16, 0, 80 },
            { "Build-up", "x...x...x...x...x.x.x.x.xxxxxxxx", "", "44444444555555556666666677778899", 16, 0, 65 },
            { "Long swell", "x-----------------------x---x---", two, "55555555555555555555555577778888", 16, 0, 90 } }, {
            { "Triplet up", "xxxxxxxxxxxx", bar12, "", 12, 0, 80, true, arpUp, 2 },
            { "Triplet fall", "xxxxxxxxxxxx", bar12, "", 12, 0, 80, true, arpDown, 2 },
            { "Half-time climb", "x---x---x-x-x-x-", bar, "", 16, 0, 90, true, arpUp, 2 },
            { "Stutter", "xxxx....xxxx..xx", bar, "", 16, 0, 60, true, arpUpDown, 2 },
            { "Wide jumps", "x..x..x.x..x..x.", bar, "", 16, 0, 80, true, arpOutsideIn, 3 },
            { "Glitch", "xx.xxxx..xx.xxxx", bar, "", 16, 0, 50, true, arpRandom, 3 },
            { "Arp build", "x.x.x.x.x.x.x.x.xxxxxxxxxxxxxxxx", two, "44444444555555556666666677778899", 16, 0, 80, true, arpUp, 3 } } } };
    return g;
}

inline Rhythm heldRhythm()
{
    Rhythm r;
    r.held = true;
    r.hits[chordLane][0] = r.hits[bassLane][0] = 16;
    r.loud.fill (75);
    r.tidy();
    return r;
}
inline Rhythm makeRhythm (const RhythmPreset& p)
{
    Rhythm r;
    r.setName (p.name);
    r.steps = p.steps; r.bars = (int) std::strlen (p.chord) / p.steps;
    r.swing = p.swing; r.gate = p.gate; r.arp = p.arp; r.direction = p.direction; r.octaves = p.octaves;
    const char* rows[] { p.chord, p.bass };
    for (int lane = 0; lane < numLanes; ++lane)
        for (int i = 0, start = -1; rows[lane][i] != 0; ++i)
        {
            if (rows[lane][i] == 'x') start = i;
            if (rows[lane][i] == '.') start = -1;
            if (start >= 0) ++r.hits[(size_t) lane][(size_t) start];
        }
    r.loud.fill (78);
    for (int i = 0; p.loud[i] != 0; ++i) r.loud[(size_t) i] = (uint8_t) ((p.loud[i] - '0') * 100 / 9);
    return r;
}

//============================================================================== editing
// Makes the note at a step last until another one. Notes in between are tied into it.
inline void tieTo (Rhythm& r, int lane, int start, int last)
{
    auto& h = r.hits[(size_t) lane];
    last = std::min (last, r.total() - 1);
    if (start < 0 || last < start || h[(size_t) start] == 0) return;
    for (int i = start + 1; i < r.total(); ++i)
        if (const int n = h[(size_t) i])
        {
            if (i > last) break;
            h[(size_t) i] = 0;
            if (i + n - 1 > last) { h[(size_t) last + 1] = (uint8_t) (i + n - 1 - last); break; }   // keep what's left of it
        }
    h[(size_t) start] = (uint8_t) (last - start + 1);
    r.held = false; r.edited = true;
}
inline void addNote (Rhythm& r, int lane, int step)
{
    if (r.noteAt (lane, step) >= 0) return;
    r.hits[(size_t) lane][(size_t) step] = 1; r.held = false; r.edited = true;
}
inline void removeNote (Rhythm& r, int lane, int step)
{
    if (const int at = r.noteAt (lane, step); at >= 0) { r.hits[(size_t) lane][(size_t) at] = 0; r.held = false; r.edited = true; }
}
// Moves everything along, wrapping round. A note that would cross the end is cut there.
inline void nudge (Rhythm& r, int by)
{
    const auto from = r;
    const int n = r.total();
    for (int lane = 0; lane < numLanes; ++lane)
    {
        r.hits[(size_t) lane].fill (0);
        for (int i = 0; i < n; ++i) if (const int len = from.hits[(size_t) lane][(size_t) i]) { const int to = ((i + by) % n + n) % n; r.hits[(size_t) lane][(size_t) to] = (uint8_t) std::min (len, n - to); }
    }
    for (int i = 0; i < n; ++i) r.loud[(size_t) (((i + by) % n + n) % n)] = from.loud[(size_t) i];
    r.held = false; r.edited = true;
}
// Changes the step size or the number of bars. Notes move to the nearest new step. A second bar starts as a copy of the first.
inline void regrid (Rhythm& r, int steps, int bars)
{
    if (steps == r.steps && bars == r.bars) return;
    const auto from = r;
    const double scale = (double) steps / from.steps;
    const int n = steps * bars;
    r.steps = steps; r.bars = bars;
    for (int lane = 0; lane < numLanes; ++lane)
    {
        auto& h = r.hits[(size_t) lane];
        h.fill (0);
        for (int copy = 0; copy < (bars > from.bars ? 2 : 1); ++copy)
            for (int i = 0; i < from.total(); ++i)
                if (const int len = from.hits[(size_t) lane][(size_t) i])
                {
                    const int to = (int) std::lround ((i + copy * from.total()) * scale);
                    if (to < n && h[(size_t) to] == 0) h[(size_t) to] = (uint8_t) std::max (1, std::min (32, (int) std::lround (len * scale)));
                }
    }
    for (int i = 0; i < n; ++i) r.loud[(size_t) i] = from.loud[(size_t) std::min (from.total() - 1, (int) (i / scale + 0.001) % from.total())];
    if (steps != 16) r.swing = 0;
    r.held = false; r.edited = true;
    r.tidy();
}
// A new rhythm on the same grid. Strong beats are likelier, and some hits are tied into the steps after them.
inline Rhythm randomRhythm (const Rhythm& like, std::mt19937& rng)
{
    const auto any = [&rng] { return std::uniform_real_distribution<double> (0.0, 1.0) (rng); };
    Rhythm r;
    r.setName ("Random");
    r.steps = like.steps; r.bars = like.bars; r.arp = like.arp; r.direction = like.direction; r.octaves = like.octaves;
    r.swing = like.steps == 16 ? like.swing : 0;
    r.gate = 60 + 10 * (int) (any() * 4);
    r.seed = 1 + (int) (any() * 1000);
    if (r.arp) { r.direction = (int) (any() * numDirections); r.octaves = 1 + (int) (any() * 3); }
    const int n = r.total(), beat = std::max (1, r.steps / 4);
    const double busy = 0.3 + any() * 0.4, tie = any() * 0.6;
    const auto fill = [&] (int lane, double chance, double ties)
    {
        for (int i = 0; i < n; ++i)
        {
            if (any() >= chance + (i % r.steps == 0 ? 0.45 : i % beat == 0 ? 0.1 : 0.0)) continue;
            int len = 1;
            while (i + len < n && any() < ties) ++len;
            r.hits[(size_t) lane][(size_t) i] = (uint8_t) len;
            i += len - 1;
        }
    };
    fill (chordLane, busy * (r.arp ? 1.35 : 1.0), r.arp ? tie * 0.4 : tie);
    if (any() < 0.5) fill (bassLane, 0.15, 0.5);
    else for (int b = 0; b < r.bars; ++b) r.hits[bassLane][(size_t) (b * r.steps)] = (uint8_t) r.steps;
    bool empty = true;
    for (auto h : r.hits[chordLane]) empty = empty && h == 0;
    if (empty) r.hits[chordLane][0] = r.hits[chordLane][(size_t) n / 2] = 1;
    for (int i = 0; i < n; ++i) r.loud[(size_t) i] = (uint8_t) (100 * std::min (1.0, 0.5 + any() * 0.25 + (i % beat == 0 ? 0.2 : 0.0)));
    r.tidy();
    return r;
}

//============================================================================== what it plays
// The i'th note of an arp since its chord began. The chord is repeated an octave up for each extra octave.
inline int arpNote (const Notes& chord, const Rhythm& r, int i)
{
    std::array<int, 64> pool {};
    int n = 0;
    for (int o = 0; o < r.octaves; ++o)
        for (int note : chord)
            if (n < (int) pool.size() && note + 12 * o <= 127 && std::find (pool.begin(), pool.begin() + n, note + 12 * o) == pool.begin() + n) pool[(size_t) n++] = note + 12 * o;
    std::sort (pool.begin(), pool.begin() + n);
    if (n == 0) return -1;
    if (n == 1) return pool[0];
    const auto bounce = [n] (int k) { k %= 2 * n - 2; return k < n ? k : 2 * n - 2 - k; };
    int at = i % n;
    switch (r.direction)
    {
        case arpDown:      at = n - 1 - at; break;
        case arpUpDown:    at = bounce (i); break;
        case arpDownUp:    at = n - 1 - bounce (i); break;
        case arpOutsideIn: at = at % 2 ? n - 1 - at / 2 : at / 2; break;
        case arpRandom:                                       // the same order every time, so a clip matches what was heard. Never the same note twice running
        {
            uint32_t s = (uint32_t) r.seed * 2654435761u + 1u;
            at = 0;
            for (int k = 0; k <= i; ++k)
            {
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                const int next = (int) ((s >> 8) % (uint32_t) n);
                at = k > 0 && next == at ? (at + 1) % n : next;
            }
            break;
        }
        default: break;
    }
    return pool[(size_t) at];
}

// Which step is playing, by beats since the rhythm began. In time signatures other than 4/4 the rhythm still starts again
// with the bar, so a 3/4 bar plays the first three beats of it.
inline int stepAt (const Rhythm& r, double beat, int beatsPerBar)
{
    const double b = std::max (0.0, beat + 1.0e-6), inBar = std::fmod (b, (double) beatsPerBar);
    return (int) (inBar / r.stepBeats()) % r.steps + ((int) (b / beatsPerBar) % r.bars) * r.steps;
}

struct SlotNotes { Notes chord, bass; };                       // bass is empty when the Bass note setting is off

struct RhythmEvent
{
    double start, end;                                        // in beats from the start of the chord
    int lane, step, span;                                     // span is how many steps it covers
    float loud;
    int note;                                                 // an arp's note, or -1 for everything in the lane
};
// Which of the example lists suits one of theory::genres().
inline int rhythmGenreFor (const std::string& genre)
{
    static const std::pair<const char*, int> closest[] {
        { "Progressive house", 1 }, { "EDM progressive", 1 }, { "Melodic techno", 1 }, { "Trance", 1 }, { "Psytrance", 1 }, { "Hardstyle", 1 }, { "Synthwave", 1 }, { "Future bass", 1 },
        { "Tech house", 2 }, { "House", 2 }, { "Deep house", 2 }, { "Techno", 2 }, { "Dub techno", 2 }, { "UK garage", 2 },
        { "Dubstep", 3 }, { "Melodic dubstep", 3 }, { "Trap, drill", 3 } };
    for (auto& n : closest) if (genre == n.first) return n.second;
    return 0;
}

// Everything one chord plays, in order. phase is how far into the rhythm the chord starts, length how long it lasts, both in beats.
// Returns how many arp notes have gone by, counting from arpCount.
inline int rhythmEvents (const Rhythm& r, double phase, double length, int beatsPerBar, const Notes& chord, int arpCount, std::vector<RhythmEvent>& out)
{
    out.clear();
    const double size = r.stepBeats();
    std::array<int, numLanes> open; open.fill (-1);           // the event still sounding in each lane
    int lastStep = -2;
    const auto close = [&] (int lane) { if (open[(size_t) lane] >= 0) { auto& e = out[(size_t) open[(size_t) lane]]; e.end = std::max (e.start + 0.02, e.end - (100 - r.gate) * 0.01 * size); open[(size_t) lane] = -1; } };
    for (double at = 0; at < length - 1.0e-6;)
    {
        const double inBar = std::fmod (phase + at + 1.0e-6, (double) beatsPerBar);
        const double into = std::fmod (inBar, size) - 1.0e-6;                                   // a chord can start part way through a step
        const double next = std::min ({ at + size - into, at + beatsPerBar - inBar + 1.0e-6, length });
        const int step = stepAt (r, phase + at, beatsPerBar);
        if (at < 1.0e-9 && next < 0.08 && length > 0.1) { at = next; continue; }                 // a key pressed just before the beat waits for it
        for (int lane = 0; lane < numLanes; ++lane)
        {
            const int from = r.noteAt (lane, step);
            // A note already sounding when the chord changes is played again.
            const bool strike = from >= 0 && (from == step || at < 1.0e-9 || step != lastStep + 1);
            if (strike || from < 0) close (lane);
            if (strike)
            {
                const double late = r.steps == 16 && step % 2 == 1 && into < 1.0e-5 ? r.swing / 1200.0 : 0.0;
                open[(size_t) lane] = (int) out.size();
                out.push_back ({ at + late, next, lane, step, 1, r.loud[(size_t) from] * 0.01f, lane == chordLane && r.arp ? arpNote (chord, r, arpCount++) : -1 });
            }
            else if (open[(size_t) lane] >= 0) { auto& e = out[(size_t) open[(size_t) lane]]; e.end = next; ++e.span; }
        }
        lastStep = step;
        at = next;
    }
    for (int lane = 0; lane < numLanes; ++lane) close (lane);
    std::array<double, numLanes> limit; limit.fill (length);
    for (int i = (int) out.size(); --i >= 0;) { auto& e = out[(size_t) i]; e.end = std::min (e.end, limit[(size_t) e.lane]); limit[(size_t) e.lane] = e.start; }
    std::stable_sort (out.begin(), out.end(), [] (const RhythmEvent& a, const RhythmEvent& b) { return a.start < b.start; });
    return arpCount;
}
} // namespace theory
