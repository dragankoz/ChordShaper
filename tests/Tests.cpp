#include "BuildInfo.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <random>
#include <map>
#include <set>
using namespace theory;
static int fails = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++fails; std::cout << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (0)

struct Host : juce::AudioPlayHead
{
    bool playing = false; double ppq = 0, bpm = 120; int numerator = 4;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setIsPlaying (playing); p.setPpqPosition (ppq); p.setBpm (bpm); p.setTimeSignature (TimeSignature { numerator, 4 }); return p; }
};
struct Ev { juce::int64 t; int note; bool on; };

// Rhythms: what they play, live and in the exported MIDI, and that nothing is ever left hanging
static void rhythmTests()
{
    const auto noteList = [] (const Rhythm& r, int count) { std::string s; for (int i = 0; i < count; ++i) s += std::to_string (arpNote ({ 60, 64, 67 }, r, i) - 60) + " "; return s; };
    const auto expect = [] (std::string a, std::string b) { ++checks; if (a != b) { ++fails; std::cout << "FAIL got '" << a << "' want '" << b << "'\n"; } };
    Rhythm r = heldRhythm(); r.arp = true; r.octaves = 1;
    r.direction = arpUp;        expect (noteList (r, 5), "0 4 7 0 4 ");
    r.direction = arpDown;      expect (noteList (r, 5), "7 4 0 7 4 ");
    r.direction = arpUpDown;    expect (noteList (r, 6), "0 4 7 4 0 4 ");
    r.direction = arpDownUp;    expect (noteList (r, 6), "7 4 0 4 7 4 ");
    r.direction = arpOutsideIn; expect (noteList (r, 6), "0 7 4 0 7 4 ");
    r.octaves = 2; r.direction = arpUp; expect (noteList (r, 7), "0 4 7 12 16 19 0 ");
    r.direction = arpRandom; { std::set<int> all; bool twice = false; for (int i = 0; i < 200; ++i) { all.insert (arpNote ({ 60, 64, 67 }, r, i)); twice = twice || arpNote ({ 60, 64, 67 }, r, i) == arpNote ({ 60, 64, 67 }, r, i + 1); } CHECK (all.size() == 6 && ! twice); }

    const auto row = [] (const Rhythm& x, int lane) { std::string s; for (int i = 0; i < x.total(); ++i) { const int n = x.noteAt (lane, i); s += n < 0 ? '.' : n == i ? 'x' : '-'; } return s; };
    std::vector<Rhythm> all { heldRhythm() }; std::set<std::string> names;
    for (auto& g : rhythmGenres())
        for (auto* list : { &g.chords, &g.arps })
        {
            CHECK ((int) list->size() >= (list == &g.arps ? 5 : 6) && list->size() < 20); std::set<std::string> here;
            for (auto& p : *list)
            {
                const auto x = makeRhythm (p); auto tidy = x; tidy.tidy(); const auto loud = std::strlen (p.loud), bass = std::strlen (p.bass);
                CHECK (x == tidy && x.arp == (list == &g.arps) && (x.bars == 1 || x.bars == 2) && x.total() == (int) std::strlen (p.chord));
                CHECK ((loud == 0 || (int) loud == x.total()) && (bass == 0 || (int) bass == x.total())); expect (row (x, chordLane), p.chord);
                CHECK (here.insert (p.name).second); names.insert (g.name + std::string (p.name)); all.push_back (x);
            }
        }
    CHECK (names.size() > 280); for (auto& g : genres()) if (g.electronic) CHECK (rhythmGenreFor (g.name) > 0 && g.name == std::string (rhythmGenres()[(size_t) rhythmGenreFor (g.name)].name));
    for (auto& g : genres()) { const int n = rhythmGenreFor (g.name); CHECK (n >= 0 && n < (int) rhythmGenres().size()); }
    CHECK (rhythmGenreFor ("Pop") == 0 && rhythmGenreFor ("Trap, drill") == rhythmGenreFor ("Dubstep"));

    {   // editing
        Rhythm x; x.steps = 8; x.loud.fill (80); x.tidy(); addNote (x, chordLane, 0); addNote (x, chordLane, 2); addNote (x, chordLane, 5); tieTo (x, chordLane, 5, 7);
        expect (row (x, chordLane), "x.x..x--"); tieTo (x, chordLane, 0, 5); expect (row (x, chordLane), "x-----x-");   // ties in the second, keeps the rest of the third
        nudge (x, 1); expect (row (x, chordLane), ".x-----x"); nudge (x, -1); expect (row (x, chordLane), "x-----x.");
        regrid (x, 16, 1); expect (row (x, chordLane), "x-----------x-.."); regrid (x, 8, 2); expect (row (x, chordLane), "x-----x.x-----x.");
        removeNote (x, chordLane, 3); expect (row (x, chordLane), "......x.x-----x."); CHECK (x.edited);
        std::mt19937 rng (3);
        for (int i = 0; i < 3000; ++i)
        {
            const int step = (int) (rng() % (unsigned) x.total()), lane = (int) (rng() % 2), sizes[] { 2, 4, 8, 12, 16 };
            switch (rng() % 7) { case 0: case 1: addNote (x, lane, step); break; case 2: tieTo (x, lane, x.noteAt (lane, step), step + (int) (rng() % 6)); break; case 3: removeNote (x, lane, step); break;
                                 case 4: nudge (x, rng() % 2 ? 1 : -1); break; case 5: regrid (x, sizes[rng() % 5], 1 + (int) (rng() % 2)); break; default: if (rng() % 4 == 0) x = randomRhythm (x, rng); }
            auto tidy = x; tidy.tidy(); CHECK (tidy == x); if (! (tidy == x)) break;
            if (i % 100 == 0) all.push_back (x);
        }
    }

    // Each rhythm plays the same notes at the same times from the transport as it does in the exported clip
    struct Hit { double beat; int note; bool on; };
    int compared = 0, bassSame = 0, bassHeld = 0;
    for (size_t which = 0; which < all.size(); ++which)
    {
        const int block = which % 3 == 0 ? 64 : which % 3 == 1 ? 441 : 1024;
        ChordShaperProcessor p; Host h; p.setPlayHead (&h); h.bpm = 128; p.setChoice ("human", 0); p.setChoice ("type", 2); p.setChoice ("sound", 0); p.prepareToPlay (44100, block);
        p.loadProgression (0); p.setBeats (1, 6); p.setBeats (2, 3); p.setRhythm (p.allSlots, all[which]); if (which % 4 == 1) p.setRhythm (2, all[(which * 7) % all.size()]);
        std::vector<Hit> live, clip; double at = 0; std::map<int, int> open; bool bad = false; const bool host = which % 2 == 0; h.playing = host; if (! host) p.preview = true;
        const auto run = [&] (juce::MidiBuffer m)
        {
            juce::AudioBuffer<float> buf (2, block); p.processBlock (buf, m); const double per = h.bpm / 60 / 44100;
            for (auto x : m) { const auto q = x.getMessage(); if (! q.isNoteOnOrOff()) continue; live.push_back ({ at + x.samplePosition * per, q.getNoteNumber(), q.isNoteOn() }); int& c = open[q.getNoteNumber()]; c += q.isNoteOn() ? 1 : -1; if (c < 0 || c > 1) bad = true; }
            at += block * per; if (h.playing) h.ppq += block * per;
        };
        while (at < 16.8) run ({});
        const auto f = p.createMidiFile(); const auto& track = *f.getTrack (0);
        for (auto* e : track) if (e->message.isNoteOnOrOff()) clip.push_back ({ e->message.getTimeStamp() / 960, e->message.getNoteNumber(), e->message.isNoteOn() });
        CHECK (track.getEndTime() == 17 * 960); CHECK (! bad);
        const auto tidy = [] (std::vector<Hit> v) { v.erase (std::remove_if (v.begin(), v.end(), [] (auto& x) { return x.beat > 16.7; }), v.end()); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.note != b.note ? a.note < b.note : a.on != b.on ? a.on : a.beat < b.beat; }); return v; };
        live = tidy (live); clip = tidy (clip); bool same = live.size() == clip.size(); double worst = 0;
        for (size_t i = 0; same && i < live.size(); ++i) { same = live[i].note == clip[i].note && live[i].on == clip[i].on; worst = std::max (worst, std::abs (live[i].beat - clip[i].beat)); }
        CHECK (same && worst < 0.003); compared += (int) live.size();
        if (! same || worst >= 0.003) std::cout << "rhythm " << which << " " << all[which].name << " own " << (which % 4 == 1) << ": live " << live.size() << " clip " << clip.size() << " worst " << worst << "\n";

        // The bass alone is exactly the bass in the full clip, and is there with the Bass note button off. A rhythm without a bass row gives one long note.
        {
            const auto notes = [] (const juce::MidiFile& m, int below) { std::vector<std::array<double, 4>> v; for (auto* e : *m.getTrack (0)) if (e->message.isNoteOn() && e->message.getNoteNumber() < below) v.push_back ({ e->message.getTimeStamp(), e->noteOffObject->message.getTimeStamp(), (double) e->message.getNoteNumber(), (double) e->message.getVelocity() }); std::sort (v.begin(), v.end()); return v; };
            bool everyRow = true; for (int i = 0; i < 4; ++i) { const auto x = p.getRhythm (i); bool any = false; for (auto n : x.hits[bassLane]) any = any || n > 0; everyRow = everyRow && any;
                if (! any) { const auto one = notes (p.createSlotBassMidiFile (i), 128); CHECK (one.size() == 1 && one[0][0] == 0 && one[0][1] == p.getBeats (i) * 960 - 1); } }
            const auto withChords = notes (f, 48), alone = notes (p.createBassMidiFile(), 128), slot = notes (p.createSlotBassMidiFile (2), 128); const auto slotFull = notes (p.createSlotMidiFile (2), 48);
            CHECK (p.createBassMidiFile().getTrack (0)->getEndTime() == 17 * 960); if (everyRow) { CHECK (alone == withChords && slot == slotFull); ++bassSame; } else ++bassHeld;
            p.setChoice ("bass", 0); CHECK (notes (p.createBassMidiFile(), 128) == alone && notes (p.createSlotBassMidiFile (2), 128) == slot && notes (p.createMidiFile(), 48).empty()); p.setChoice ("bass", 1);
            p.setChoice ("rhythm", 0); const auto held = notes (p.createBassMidiFile(), 128); CHECK (held.size() == 4 && held[1][0] == 3840 && held[1][1] == 9599); p.setChoice ("rhythm", 1);
        }

        // Turned off, it is as if there were no rhythms, but they are still there
        p.setChoice ("rhythm", 0); const auto off = p.createMidiFile(); int ons = 0; for (auto* e : *off.getTrack (0)) ons += e->message.isNoteOn() ? 1 : 0;
        CHECK (ons == 20 && off.getTrack (0)->getEndTime() == 17 * 960); CHECK (p.getRhythm (p.allSlots) == all[which]);
        live.clear(); while (at < 34.5) run ({}); { std::set<int> beats; for (auto& e : live) if (e.on && e.beat > 17.01) beats.insert ((int) std::round (e.beat * 100)); if (host) CHECK (beats == (std::set<int> { 2100, 2700, 3000, 3400 })); }
        p.preview = false; h.playing = false; run ({}); CHECK (! bad); for (auto& o : open) CHECK (o.second == 0);

        juce::MemoryBlock mb; p.showRhythmpad = true; p.practiceDrums = false; p.getStateInformation (mb); ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.getRhythm (q.allSlots) == all[which] && ! q.rhythmOn() && q.showRhythmpad && ! q.practiceDrums);
        for (int i = 0; i < q.numSlots; ++i) CHECK (q.hasOwnRhythm (i) == p.hasOwnRhythm (i) && q.getRhythm (i) == p.getRhythm (i));
    }
    std::cout << all.size() << " rhythms, " << compared << " notes compared with their clips\n";
    CHECK (bassSame > 40 && bassHeld > 0); std::cout << bassSame << " bass clips match, " << bassHeld << " with a long note\n";

    {   // the rhythms Random made: 8 of each, numbered on and on, and locked ones stay
        ChordShaperProcessor p; p.loadProgression (0); std::mt19937 rng (2); auto like = heldRhythm(), arp = like; arp.held = false; arp.arp = true;
        const auto list = [] (ChordShaperProcessor& x, bool a) { std::string t; for (auto& r : x.getRandoms (a)) t += std::string (r.rhythm.name).substr (7) + (r.locked ? "* " : " "); return t; };
        const auto add = [&] (const Rhythm& l) { auto r = randomRhythm (l, rng); p.addRandom (r); return r; };
        for (int i = 0; i < 3; ++i) add (like);
        expect (list (p, false), "3 2 1 "); expect (list (p, true), ""); add (arp); expect (list (p, true), "1 ");
        const auto first = p.getRandoms (false).back().rhythm; p.setRhythm (1, first);
        for (int i = 0; i < 6; ++i) add (like);
        expect (list (p, false), "9 8 7 6 5 4 3 2 "); CHECK (p.getRhythm (1) == first && p.hasOwnRhythm (1));      // the chord keeps the one that dropped off
        p.lockRandom (false, 7, true); p.lockRandom (false, 5, true); add (like); add (like); expect (list (p, false), "11 10 9 8 7 6 4* 2* ");
        for (int i = 0; i < 8; ++i) p.lockRandom (false, i, true);
        CHECK (! p.canAddRandom (false) && p.canAddRandom (true)); add (like); expect (list (p, false), "11* 10* 9* 8* 7* 6* 4* 2* ");
        p.lockRandom (false, 3, false); CHECK (p.canAddRandom (false));
        juce::MemoryBlock mb; p.getStateInformation (mb); ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        expect (list (q, false), list (p, false)); expect (list (q, true), "1 "); CHECK (q.getRhythm (1) == first);
        for (size_t i = 0; i < 8; ++i) CHECK (q.getRandoms (false)[i].rhythm == p.getRandoms (false)[i].rhythm);
        auto r = randomRhythm (like, rng); q.addRandom (r); expect (list (q, false), "12 11* 10* 9* 7* 6* 4* 2* ");
    }

    {   // slot keys, on their own and in time with Live
        ChordShaperProcessor p; Host h; p.setPlayHead (&h); p.setChoice ("human", 0); p.setChoice ("sync", 0); p.prepareToPlay (44100, 100); p.loadProgression (0);
        p.setRhythm (p.allSlots, makeRhythm (rhythmGenres()[0].chords[0]));     // four on the floor
        std::vector<Ev> ev; juce::int64 now = 0; std::map<int, int> open;
        const auto run = [&] (int note, bool on, double beats) { juce::MidiBuffer m; if (note >= 0) m.addEvent (on ? juce::MidiMessage::noteOn (1, note, 0.75f) : juce::MidiMessage::noteOff (1, note), 0);
            for (const auto end = now + (juce::int64) (beats * 22050); now < end; m.clear()) { juce::AudioBuffer<float> b (2, 100); p.processBlock (b, m); for (auto x : m) { const auto q = x.getMessage(); if (q.isNoteOnOrOff()) { ev.push_back ({ now + x.samplePosition, q.getNoteNumber(), q.isNoteOn() }); open[q.getNoteNumber()] += q.isNoteOn() ? 1 : -1; } } now += 100; if (h.playing) h.ppq += 100 * h.bpm / 60 / 44100; } };
        const auto hits = [&] (int note) { std::vector<double> v; for (auto& e : ev) if (e.on && e.note == note) v.push_back ((double) e.t / 22050); return v; };
        const auto silent = [&] { for (auto& o : open) if (o.second != 0) return false; return true; };
        run (24, true, 6.5); { const auto v = hits (67); CHECK (v.size() == 7); for (size_t i = 0; i < v.size(); ++i) CHECK (std::abs (v[i] - (double) i) < 0.001); } CHECK (hits (36).size() == 2);   // the bass once a bar
        run (24, false, 0.1); CHECK (silent()); run (-1, false, 2); CHECK (silent());
        ev.clear(); now = 0; h.playing = true; h.ppq = 0.3; run (-1, false, 0.2); const double start = (double) now / 22050; run (24, true, 4); { const auto v = hits (67); CHECK (v.size() == 5); for (size_t i = 1; i < v.size(); ++i) CHECK (std::abs (v[i] + 0.3 - (double) i) < 0.003); CHECK (std::abs (v[0] - start) < 0.003); }
        p.setChoice ("rhythm", 0); ev.clear(); run (-1, false, 3); CHECK (hits (67).size() == 1 && ! silent()); p.setChoice ("rhythm", 1); run (-1, false, 1); run (24, false, 0.1); CHECK (silent()); h.playing = false;
        p.auditionSlot (1, true); run (-1, false, 2.5); CHECK (p.rhythmSlot == 1); CHECK (! silent()); p.stopAudition(); run (-1, false, 0.1); CHECK (silent() && p.rhythmSlot == -1);
        p.setSlot (5, p.getSlot (0)); p.setRhythm (5, makeRhythm (rhythmGenres()[1].arps[0])); p.swapSlots (5, 2); CHECK (p.hasOwnRhythm (2) && ! p.hasOwnRhythm (5) && p.getSlot (2) == p.getSlot (0)); p.setSlot (2, {}); CHECK (! p.hasOwnRhythm (2));

        // Changing everything at random while keys and the transport play never leaves a note on or turns one off twice
        std::mt19937 rng (9); p.setChoice ("sync", 1); p.setChoice ("strum", 40); p.setChoice ("human", 60); std::set<int> down; bool bad = false;
        for (int i = 0; i < 2500; ++i)
        {
            const int slot = (int) (rng() % 5) - 1, key = 24 + (int) (rng() % 8);
            switch (rng() % 12)
            {
                case 0: p.setRhythm (slot, all[rng() % all.size()]); break;
                case 1: p.setRhythm (slot, randomRhythm (p.getRhythm (slot), rng)); break;
                case 2: p.setChoice ("rhythm", (int) (rng() % 2)); break;
                case 3: h.playing = ! h.playing; break;
                case 4: h.ppq = (int) (rng() % 40); break;
                case 5: p.preview = rng() % 2 == 0; break;
                case 6: p.setBeats ((int) (rng() % 4), 1 + (int) (rng() % 8)); break;
                case 7: if (slot >= 0) p.useSharedRhythm (slot); break;
                case 8: h.numerator = 3 + (int) (rng() % 3); break;
                case 9: p.setSlot (4 + (int) (rng() % 3), rng() % 2 ? Chord() : p.getSlot (0)); break;
                case 10: if (rng() % 2) p.auditionSlot ((int) (rng() % 4), rng() % 2 == 0); else p.stopAudition(); break;
                default: break;
            }
            if (rng() % 3 == 0) { const bool on = down.count (key) == 0; if (on) down.insert (key); else down.erase (key); run (key, on, 0.1); }
            run (-1, false, 0.05 * (double) (rng() % 12));
            for (auto& o : open) bad = bad || o.second < 0 || o.second > 1;
        }
        CHECK (! bad); while (! down.empty()) { run (*down.begin(), false, 0.01); down.erase (down.begin()); }
        h.playing = false; p.preview = false; p.stopAudition(); run (-1, false, 0.2); CHECK (silent()); if (! silent()) for (auto& o : open) if (o.second) std::cout << "stuck " << o.first << "\n";
    }

    {   // the practice drums are heard with Play on that screen only, and never sent as MIDI
        ChordShaperProcessor p; Host h; p.setPlayHead (&h); p.setChoice ("sound", 0); p.prepareToPlay (44100, 512); p.loadProgression (0);
        const auto peak = [&] { float v = 0; juce::AudioBuffer<float> b (2, 512); for (int i = 0; i < 90; ++i) { juce::MidiBuffer m; p.processBlock (b, m); v = std::max (v, b.getMagnitude (0, 512)); if (h.playing) h.ppq += 512 * 2.0 / 44100; } return v; };
        p.preview = true; CHECK (peak() == 0); p.showRhythmpad = true; const float loud = peak(); CHECK (loud > 0.1f && loud < 1.0f); std::cout << "drums peak " << loud << "\n";
        p.practiceDrums = false; peak(); CHECK (peak() == 0); p.practiceDrums = true; p.preview = false; peak(); h.playing = true; CHECK (peak() == 0);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc == 2 && juce::String (argv[1]) == "rhythm") { rhythmTests(); std::cout << checks << " rhythm checks, " << fails << " failed\n"; return fails != 0; }   // only these, which is quicker
    rhythmTests();
    auto row = [] (int k, int s, int t) { std::string r; for (int d = 0; d < 7; ++d) r += (d ? " " : "") + chordName (diatonicChord (k, s, d, t)); return r; };
    auto expect = [] (std::string a, std::string b) { ++checks; if (a != b) { ++fails; std::cout << "FAIL got '" << a << "' want '" << b << "'\n"; } };
    expect (row (0,0,0), "C Dm Em F G Am Bdim");
    expect (row (0,0,2), "Cmaj7 Dm7 Em7 Fmaj7 G7 Am7 Bm7b5");
    expect (row (9,1,0), "Am Bdim C Dm Em F G");
    expect (row (9,2,2), "Am(maj7) Bm7b5 Cmaj7#5 Dm7 E7 Fmaj7 G#dim7");
    expect (row (3,0,0), "Eb Fm Gm Ab Bb Cm Ddim");
    expect (row (4,0,0), "E F#m G#m A B C#m D#dim");
    expect (row (1,1,0), "C#m D#dim E F#m G#m A B");
    expect (row (0,0,3), "Cmaj9 Dm9 Em7b9 Fmaj9 G9 Am9 Bm7b5b9");
    expect (row (0,0,7), "Csus4 Dsus4 Esus4 Fsus(#4) Gsus4 Asus4 Bsus4b5");
    expect (chordName (leadingChord (0,0,1,2)) + " " + chordName (leadingChord (0,0,4,2)) + " " + chordName (leadingChord (0,0,3,2)), "A7 D7 C7");
    expect (chordName (borrowedChord (0,0,3,0)) + " " + gridLabel (2,0,0,5) + " " + chordName (borrowedChord (0,0,5,0)), "Fm bVI Ab");

    for (int k = 0; k < 12; ++k) for (int s = 0; s < (int) scales().size(); ++s) for (int r = 0; r < 3; ++r) for (int d = 0; d < 7; ++d) for (int t = 0; t < (int) (chordTypes().size() + exoticTypes().size()); ++t)
    {
        auto c = gridChord (r,k,s,d,t);
        CHECK (c.valid() && Chord::unpack (c.pack()) == c && ! chordName (c).empty());
        for (int v = 0; v < 5; ++v) for (int o = -2; o <= 2; ++o) for (int inv = 0; inv < 4; ++inv)
        {
            VoicingOptions vo { v, inv, o, inv == 0, true };
            auto n = withBass (voiceUpper (c, vo, inv ? Notes{} : Notes {60,64,67}), c, vo);
            bool ok = n.size() >= 3 && std::is_sorted (n.begin(), n.end()) && std::adjacent_find (n.begin(), n.end()) == n.end();
            for (int x : n) ok = ok && x >= 0 && x <= 127 && ([&]{ for (int i : c.intervals()) if (mod12 (c.root + i) == mod12 (x)) return true; return false; })();
            CHECK (ok);
        }
    }
    // smooth voicing moves less than root position
    VoicingOptions vo; Notes a = voiceUpper (diatonicChord (0,0,0,0), vo, {}), b = voiceUpper (diatonicChord (0,0,4,0), vo, a);
    CHECK ((a == Notes {60,64,67})); CHECK (movement (a, b) <= 6);
    { std::array<double,12> w {}; for (int p : {9,11,0,2,4,4,5,7,9,9,0,4}) w[(size_t)p] += 1; auto g = guessKeys (w); CHECK (g[0].key == 9 && g[0].scale == 1); }
    { std::array<double,12> w {}; for (int p : {7,11,2,0,4,7,2,6,9,7}) w[(size_t)p] += 1; auto g = guessKeys (w); CHECK (g[0].key == 7 && g[0].scale == 0); }

    // Run the processor like a host would
    for (int block : { 64, 441, 1024 })
    {
        ChordShaperProcessor p; Host h; p.setPlayHead (&h);
        p.setChoice ("human", 0);
        p.prepareToPlay (44100, block);
        std::vector<Ev> ev; std::map<int,int> open; juce::int64 now = 0; float peak = 0; bool bad = false;
        auto run = [&] (juce::MidiBuffer m) {
            juce::AudioBuffer<float> buf (2, block);
            p.processBlock (buf, m);
            peak = juce::jmax (peak, buf.getMagnitude (0, block));
            for (auto x : m) { auto q = x.getMessage(); if (! q.isNoteOnOrOff()) continue; ev.push_back ({ now + x.samplePosition, q.getNoteNumber(), q.isNoteOn() });
                int& c = open[q.getNoteNumber()]; c += q.isNoteOn() ? 1 : -1; if (c < 0 || c > 1) bad = true; }
            now += block; if (h.playing) h.ppq += block * h.bpm / 60 / 44100; };
        auto silent = [&] { for (auto& o : open) if (o.second) return false; return ! bad; };
        auto on = [] (int n) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 5); return m; };
        auto off = [] (int n) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOff (1, n), 9); return m; };

        run (on (48)); CHECK (open[60] && open[64] && open[67] && open[36]);           // C chord with bass
        run (on (52)); CHECK (open[64] && open[67] && open[59]);                       // overlap with Em
        run (off (48)); CHECK (open[64] && open[67] && ! open[60]);
        run (off (52)); CHECK (silent());
        run (on (61)); CHECK (open[60]); run (off (61)); CHECK (silent());             // melody snaps
        {   // an exported chord played back on the plugin's own track comes out exactly as written
            const Notes chord { 39, 51, 58, 63, 67 };
            juce::MidiBuffer m; for (int n : chord) m.addEvent (juce::MidiMessage::noteOn (1, n, 0.7f), 7);
            ev.clear(); run (m); Notes got; for (auto& e : ev) if (e.on) got.push_back (e.note); std::sort (got.begin(), got.end()); CHECK (got == chord);
            juce::MidiBuffer o; for (int n : chord) o.addEvent (juce::MidiMessage::noteOff (1, n), 3); run (o); CHECK (silent());
            auto f = p.createMidiFile (diatonicChord (0,0,0,0), 4); CHECK (f.getTrack (0)->getEventPointer (0)->message.getTextFromTextMetaEvent() == "C" && f.getTrack (0)->getEndTime() == 3840);
        }
        p.setChoice ("strum", 80); run (on (48)); run (off (48)); for (int i = 0; i < 400; ++i) run ({}); CHECK (silent()); p.setChoice ("strum", 0);

        p.loadProgression (0); ev.clear(); now = 0; h.playing = true; h.ppq = 0;
        while (h.ppq < 32.5) run ({});
        std::vector<juce::int64> starts; for (auto& e : ev) if (e.on && (starts.empty() || starts.back() != e.t)) starts.push_back (e.t);
        CHECK (starts.size() == 9);
        for (size_t i = 0; i < starts.size(); ++i) CHECK (std::llabs (starts[i] - (juce::int64) i * 88200) <= 1);
        h.ppq = 0; auto n = ev.size(); run ({}); CHECK (ev.size() > n);                // Live's loop jumps back
        h.playing = false; run ({}); CHECK (silent()); CHECK (p.playingSlot == -1);
        p.preview = true; for (int i = 0; i < 50; ++i) run ({}); CHECK (! silent()); p.preview = false; run ({}); CHECK (silent());
        CHECK (peak > 0.05f && peak < 1.0f); std::cout << "block " << block << " peak " << peak << "\n";

        // Capture a melody while Live plays from bar 3, which then loops back
        {
            const int tune[] { 69, 72, 76, 74, 72, 71, 69, 67, 65, 69, 72, 71, 68, 71, 69, 69 };
            p.startCapture(); h.ppq = 8; h.playing = true; int cur = -1;
            while (h.ppq < 24.0 && ! p.captureEnded) {
                juce::MidiBuffer m; int idx = (int) std::floor (h.ppq - 8 + 1e-9);
                if (idx != cur) { if (cur >= 0) m.addEvent (juce::MidiMessage::noteOff (1, tune[cur]), 0); cur = idx; if (idx < 16) m.addEvent (juce::MidiMessage::noteOn (1, tune[idx], 0.8f), 0); }
                run (m); }
            { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOff (1, tune[15]), 0); run (m); }
            h.ppq = 8; run ({}); CHECK (p.captureEnded); CHECK (p.finishCapture());
            auto mel = p.getMelody(); CHECK (mel.notes.size() == 16);
            for (size_t i = 0; i < mel.notes.size(); ++i) CHECK (mel.notes[i].pitch == tune[i] && std::abs (mel.notes[i].start - (double) i) < 0.06 && std::abs (mel.notes[i].length - 1) < 0.12);
            auto g = guessKeys (mel); CHECK (g[0].key == 9 && g[0].scale == 1);
            h.playing = false; run ({}); CHECK (silent());
            auto vs = harmoniseAll (mel, 9, 1, 8, 0); CHECK (vs.size() == 8);
            p.applyVariation (vs[0]); p.hearMelody = true; ev.clear(); now = 0; p.restartPreview();
            while (now < 44100 * 15.9) run ({});
            int melCount = 0; for (int i = 0; i < 32; ++i) for (auto& e : ev) if (e.on && e.note == tune[i % 16] && std::llabs (e.t - (juce::int64) i * 22050) <= block + 2) { ++melCount; break; }
            CHECK (melCount == 32); if (melCount != 32) { std::cout << "mel " << melCount << " block " << block << ":"; for (auto& e : ev) if (e.on && e.t < 200000) std::cout << " " << e.t << "/" << e.note; std::cout << "\n"; } CHECK (! bad);
            p.preview = false; run ({}); CHECK (silent()); p.hearMelody = false;
        }
        p.loadProgression (0);

        juce::MemoryBlock mb; p.setBeats (2, 8); p.setChoice ("key", 5); p.getStateInformation (mb);
        ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.choice ("key") == 5 && q.getBeats (2) == 8 && q.getSlot (3) == p.getSlot (3) && ! q.getSlot (4).valid());
        auto f = p.createMidiFile(); CHECK (f.getNumTracks() == 1 && f.getTrack (0)->getEndTime() == 20 * 960);
    }

    // Harmoniser sanity over many random melodies: right sizes, and clearly better than chance
    {
        std::mt19937 rng (1); double sum = 0; int cnt = 0, worst = 100;
        for (int trial = 0; trial < 300; ++trial)
        {
            Melody m; const int k = (int) (rng() % 12), s = (int) (rng() % 4); m.beatsPerBar = trial % 5 == 0 ? 3 : 4;
            const double len = m.beatsPerBar * (1 + (int) (rng() % 40)); double t = 0; int d = 7;
            while (t < len) { double l = 0.5 * (1 + (int) (rng() % 4)); d = std::clamp (d + (int) (rng() % 5) - 2, 0, 14);
                m.notes.push_back ({ t, std::min (l, len - t), 48 + k + scales()[(size_t) s].steps[(size_t) d % 7] + 12 * (d / 7) }); t += l; }
            for (unsigned seed = 0; seed < 2; ++seed) for (auto& v : harmoniseAll (m, k, s, 8, seed))
            {
                CHECK (v.chords.size() >= 1 && v.chords.size() <= 8 && v.functions.size() == v.chords.size() && v.beatsEach >= 1 && v.beatsEach <= 32);
                if (len <= m.beatsPerBar * 32) CHECK (v.beatsEach * (int) v.chords.size() >= len - 0.11);
                if (len <= m.beatsPerBar * 8) { sum += v.fit; ++cnt; worst = std::min (worst, (int) (v.fit * 100)); }
            }
        }
        std::cout << "average fit " << sum / cnt << " worst " << worst << "\n"; CHECK (sum / cnt > 0.6);
        Melody odd; odd.notes = { { 0, 4, 60 }, { 7, 1, 61 } }; for (auto& v : harmoniseAll (odd, 0, 0, 8, 0)) CHECK (! v.chords.empty());

        Melody m; m.beatsPerBar = 4; const int tune[] { 64,67,72,71, 69,72,76,74, 72,69,65,67, 67,71,74,72 };   // a plain tune in C
        for (int i = 0; i < 16; ++i) m.notes.push_back ({ (double) i, 1, tune[i] });
        for (unsigned seed = 0; seed < 2; ++seed) for (auto& v : harmoniseAll (m, 0, 0, 8, seed)) { std::cout << "  " << v.name << " (" << v.beatsEach << ")"; for (auto& c : v.chords) std::cout << " | " << chordName (c); std::cout << "  " << (int) (v.fit * 100) << "%\n"; }
    }

    // Keyboard: every key lights up while it is held, including black keys that play other notes
    {
        ChordShaperProcessor p; p.prepareToPlay (44100, 512); p.loadProgression (0);
        ui::Keyboard k (p); k.setSize (940, 76);
        juce::AudioBuffer<float> buf (2, 512);
        auto send = [&] (juce::MidiMessage msg) { juce::MidiBuffer m; m.addEvent (msg, 0); p.processBlock (buf, m); };
        auto lit = [&] (int n) {
            const auto img = k.createComponentSnapshot (k.getLocalBounds());
            const auto r = k.keyBounds (n);
            return img.getPixelAt (juce::roundToInt (r.getCentreX()), juce::roundToInt (r.getY() + 25)) == ui::tense; };
        for (int sixteen = 0; sixteen < 2; ++sixteen)
        for (int n = 24; n <= 96; ++n)
        {
            p.setChoice ("slotkeys", sixteen); CHECK (! lit (n));
            send (juce::MidiMessage::noteOn (1, n, 0.8f)); CHECK (lit (n));
            for (int other = 24; other <= 96; ++other)              // the rest only show the softer colour, on the notes being played
            {
                const auto light = k.lightOf (other); if (other == n) continue;
                CHECK (light == (p.sounding[(size_t) other].load() ? ui::Keyboard::playing : ui::Keyboard::off));
            }
            send (juce::MidiMessage::noteOff (1, n));      CHECK (! lit (n));
        }
        send (juce::MidiMessage::noteOn (1, 49, 0.8f)); send (juce::MidiMessage::allNotesOff (1)); CHECK (! lit (49));
        k.press (54); send (juce::MidiMessage::controllerEvent (1, 1, 0)); CHECK (lit (54));   // clicked with the mouse
        k.press (-1); send (juce::MidiMessage::controllerEvent (1, 1, 0)); CHECK (! lit (54));
    }

    // Pressed, playing and resting keys are easy to tell apart, in light and dark
    for (bool d : { true, false }) for (bool black : { true, false })
    {
        ui::useDark (d);
        const auto far = [&] (ui::Keyboard::Light a, ui::Keyboard::Light b) { const auto x = ui::Keyboard::colourOf (a, black), y = ui::Keyboard::colourOf (b, black);
            return std::abs (x.getRed() - y.getRed()) + std::abs (x.getGreen() - y.getGreen()) + std::abs (x.getBlue() - y.getBlue()); };
        CHECK (far (ui::Keyboard::pressed, ui::Keyboard::playing) > 100 && far (ui::Keyboard::playing, ui::Keyboard::off) > 90 && far (ui::Keyboard::pressed, ui::Keyboard::off) > 150);
    }

    // The build label fits beside the tabs and gives a recent time
    {
        const auto t = ui::Tabs::buildText(); std::cout << t << "\n"; ui::Tabs tabs; tabs.setSize (980, ui::Tabs::height);
        CHECK (t.startsWith ("v0.") && t.containsIgnoreCase ("build ") && (t.endsWith (" am") || t.endsWith (" pm")));
        CHECK (ui::font (13.5f).getStringWidth (t) < tabs.buildArea().getWidth() && ! tabs.buildArea().intersects (tabs.tabArea (2)));
        CHECK (tabs.getLocalBounds().contains (tabs.logoArea()) && ! tabs.logoArea().intersects (tabs.tabArea (0)) && tabs.tabAt (tabs.logoArea().getCentre()) == -1);
        {
            juce::Image img (juce::Image::ARGB, 204, 204, true); juce::Graphics g (img); ui::drawLogo (g, img.getBounds().toFloat());      // three separate grooves, open on the right
            const auto solid = [&] (int x) { return img.getPixelAt (102 + x, 102).getAlpha() > 128; };
            for (int x : { -92, -64, -36, 0 }) CHECK (solid (x));
            for (int x : { -78, -50, -20, 36, 64, 92 }) CHECK (! solid (x));
        }
        CHECK (std::abs (juce::Time::currentTimeMillis() / 1000 - buildinfo::seconds) < 24 * 3600 && tabs.helpAt (tabs.buildArea().getCentre()) == help::build);
    }

    // Light and dark: the plugin follows the desktop, also while it is open, and its words can be read in both
    {
        static bool dark; dark = true;
        ui::isDark = [] { return dark; };
        ChordShaperProcessor p; p.prepareToPlay (44100, 512); p.loadProgression (0);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        const auto contrast = [] (juce::Colour a, juce::Colour b)
        {
            const auto light = [] (juce::Colour c) { const auto f = [] (float v) { return v <= 0.03928f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); }; return 0.2126f * f (c.getFloatRed()) + 0.7152f * f (c.getFloatGreen()) + 0.0722f * f (c.getFloatBlue()); };
            const float x = light (a), y = light (b); return (std::max (x, y) + 0.05f) / (std::min (x, y) + 0.05f);
        };
        for (bool want : { true, false, true })
        {
            dark = want; for (int i = 0; i < 15; ++i) ce->refreshNow();
            const auto& c = want ? ui::darkColours : ui::lightColours;
            CHECK (ui::now.ground == c.ground && ui::now.text == c.text);
            for (int screen = 0; screen < 3; ++screen)
            {
                ce->showSketchpad (screen == 1); ce->showRhythmpad (screen == 2);
                const auto img = e->createComponentSnapshot (e->getLocalBounds());
                const auto at = [&] (int x, int y) { return img.getPixelAt (x * img.getWidth() / 980, (y + 32) * img.getHeight() / 672); };
                CHECK (at (10, 10) == c.ground && at (10, 60) == c.gap && at (10, 460) == c.ground);
                for (int tab = 0; tab < 3; ++tab) CHECK (at (ce->getTabs().tabArea (tab).getX() + 3, -4) == (tab == screen ? c.ground : c.panel));
            }
            ce->showRhythmpad (false);
            CHECK (ce->getLookAndFeel().findColour (juce::PopupMenu::backgroundColourId) == c.well);
            for (auto back : { c.ground, c.well, c.panel, c.hover }) CHECK (contrast (c.text, back) >= 4.5f);
            for (auto back : { c.ground, c.well, c.panel }) CHECK (contrast (c.dim, back) >= 4.5f);
            for (auto back : { c.bandTop, c.bandBottom }) CHECK (contrast (c.text, back) >= 4.5f);
            CHECK (contrast (c.onAccent, c.accent) >= 4.5f);
        }
        for (auto back : { ui::stable, ui::moving, ui::tense }) CHECK (contrast (ui::ink, back) >= 4.5f);
        ui::isDark = ui::desktopIsDark;
    }

    // The tabs open each screen from any other, and a double click in ProgressionShaper picks a chord while a click only plays it
    {
        ChordShaperProcessor p; p.prepareToPlay (44100, 512); juce::AudioBuffer<float> buf (2, 512);
        const auto block = [&] { juce::MidiBuffer m; p.processBlock (buf, m); int n = 0; for (auto& s : p.sounding) n += s.load() ? 1 : 0; return n; };
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        const auto now = juce::Time::getCurrentTime();
        const auto event = [&] (juce::Component& c, juce::Point<float> at, int clicks) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &c, &c, now, at, now, clicks, false); };
        auto& tabs = ce->getTabs();
        for (int from = 0; from < 3; ++from) for (int to = 0; to < 3; ++to)
            for (int t : { from, to })
            {
                tabs.mouseDown (event (tabs, tabs.tabArea (t).getCentre().toFloat(), 1));
                CHECK (tabs.open == t && p.showSketchpad == (t == 1) && p.showRhythmpad == (t == 2) && ce->getSketchpad().isVisible() == (t == 1) && ce->getRhythmpad().isVisible() == (t == 2));
                CHECK (tabs.helpAt (tabs.tabArea (t).getCentre()).isNotEmpty());
            }

        ce->showScreen (1); auto& pad = ce->getSketchpad(); pad.clearAll(); pad.finishMoving(); p.stopAudition(); block();
        const auto click = [&] (ui::Sketchpad::Node::Kind kind, int clicks)
        {
            for (auto& n : pad.nodes)
                if (n.kind == kind && ! n.chosen)
                {
                    const auto c = n.chord; const auto at = n.area.getCentre().translated (0, -58.0f);
                    for (int i = 1; i <= clicks; ++i) { pad.mouseDown (event (pad, at, i)); pad.mouseUp (event (pad, at, i)); }
                    return c;
                }
            return Chord();
        };
        const auto used = [&] { int n = 0; for (int i = 0; i < 16; ++i) n += p.getSlot (i).valid() ? 1 : 0; return n; };
        CHECK (block() == 0);
        const auto rest = [&]                                                                  // on the first option, without clicking
        {
            pad.mouseExit (event (pad, {}, 0));
            for (auto& n : pad.nodes) if (n.kind == ui::Sketchpad::Node::option) { pad.mouseMove (event (pad, n.area.getCentre().translated (0, -58.0f), 0)); break; }
            juce::Thread::sleep (260); pad.tick();
        };
        rest(); CHECK (used() == 0 && block() > 0); p.stopAudition(); CHECK (block() == 0);
        click (ui::Sketchpad::Node::option, 1); CHECK (used() == 0 && block() > 0); p.stopAudition(); CHECK (block() == 0);
        click (ui::Sketchpad::Node::ring, 1);   CHECK (used() == 0 && block() > 0); p.stopAudition(); block();
        { const auto c = click (ui::Sketchpad::Node::ring, 2);   CHECK (used() == 1 && p.getSlot (0) == c); }
        { const auto c = click (ui::Sketchpad::Node::option, 2); CHECK (used() == 2 && p.getSlot (1) == c && pad.activeSlot == 1); }
        click (ui::Sketchpad::Node::past, 1); CHECK (pad.activeSlot == 1); { const auto c = click (ui::Sketchpad::Node::past, 2); CHECK (c == p.getSlot (0) && p.getSlot (2) == c && pad.activeSlot == 2 && used() == 3); }
        { pad.select (1); const auto c = click (ui::Sketchpad::Node::past, 2); CHECK (p.getSlot (2) == c && pad.activeSlot == 2 && used() == 3); }     // like an option, it takes the place of the next chord
        pad.select (0); p.setSlot (2, {}); pad.tick();
        p.stopAudition(); block(); p.preview = true; block(); CHECK (p.playingSlot >= 0);     // over the progression too
        { const auto before = block(); rest(); CHECK (block() == before); click (ui::Sketchpad::Node::option, 1); CHECK (block() > before && used() == 2); }
    }

    // Delete removes the highlighted chord on each screen, once per press, and is always used up. Other keys are left for the host.
    {
        const auto down = [] (ChordShaperEditor& ce, int code, juce::ModifierKeys mods = {}) { return ce.keyPressed (juce::KeyPress (code, mods, 0)); };
        for (int screen = 0; screen < 3; ++screen) for (int code : { juce::KeyPress::deleteKey, juce::KeyPress::backspaceKey })
        {
            ChordShaperProcessor p; p.prepareToPlay (44100, 512); const auto chord = [] (int i) { return diatonicChord (0, 0, i, 0); };
            for (int i = 0; i < 4; ++i) p.setSlot (i, chord (i));
            std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
            ce->showScreen (screen);
            const auto used = [&] { int n = 0; for (int i = 0; i < 16; ++i) n += p.getSlot (i).valid() ? 1 : 0; return n; };
            const auto release = [&] { ce->letGoOfDelete(); };
            juce::Component& parent = screen == 0 ? ce->getContent() : screen == 1 ? (juce::Component&) ce->getSketchpad() : ce->getRhythmpad();
            std::vector<ui::Slot*> slots; for (auto* c : parent.getChildren()) if (auto* s = dynamic_cast<ui::Slot*> (c)) slots.push_back (s);
            CHECK (slots.size() == 16);
            if (screen == 0) { CHECK (down (*ce, code) && used() == 4); release(); }              // nothing highlighted: nothing removed, still kept from the host
            const auto now = juce::Time::getCurrentTime();
            const auto click = [&] (int i) { auto& s = *slots[(size_t) i]; const juce::MouseEvent m (juce::Desktop::getInstance().getMainMouseSource(), { 8, 8 }, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &s, &s, now, { 8, 8 }, now, 1, false); s.mouseDown (m); s.mouseUp (m); };
            click (2); CHECK (slots[2]->selected && ! slots[1]->selected);
            for (int other : { (int) ' ', (int) 'a', (int) juce::KeyPress::returnKey, (int) juce::KeyPress::escapeKey, (int) juce::KeyPress::leftKey, (int) juce::KeyPress::F1Key }) CHECK (! down (*ce, other));
            CHECK (! down (*ce, 'z', juce::ModifierKeys::ctrlModifier) && used() == 4);
            CHECK (down (*ce, code, juce::ModifierKeys::ctrlModifier) && used() == 4);
            CHECK (down (*ce, code) && used() == 3 && ! p.getSlot (2).valid() && p.getSlot (3).valid() && (screen == 2 || ! slots[2]->selected));   // RhythmShaper keeps its place, without a mark
            CHECK (down (*ce, code) && down (*ce, code) && used() == 3);                          // held down
            release(); CHECK (down (*ce, code) && used() == (screen == 1 ? 2 : 3));               // ProgressionShaper moves on to the chord before
            // From wherever the click left the keyboard, the key reaches the editor
            for (juce::Component* c = slots[0]; c != nullptr; c = c->getParentComponent()) if (c->getWantsKeyboardFocus()) { CHECK (c == &parent); break; }
        }
    }

    // Help: every control has a description, and the button's state is saved with the set
    {
        ChordShaperProcessor p; p.loadProgression (0); CHECK (! p.showHelp);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get());
        auto& content = ce->getContent();
        std::set<juce::String> seen;
        for (int screen = 0; screen < 5; ++screen)
        {
            if (screen < 2) ce->showMelody (screen == 1); else if (screen == 2) ce->showSketchpad (true); else ce->showRhythmpad (true);
            if (screen > 2) { auto& pad = ce->getRhythmpad(); pad.setScope (screen == 4); pad.setMode (screen == 4); CHECK (! ce->getSketchpad().isVisible() && p.showRhythmpad && ! p.showSketchpad); }
            for (auto* parent : { &content, static_cast<juce::Component*> (&ce->getMelodyPanel()), static_cast<juce::Component*> (&ce->getSketchpad()), static_cast<juce::Component*> (&ce->getRhythmpad()) })
                for (auto* c : parent->getChildren())
                {
                    if (! c->isVisible() || c->getWidth() == 0) continue;
                    for (int x = 2; x < c->getWidth(); x += 4) for (int y = 2; y < c->getHeight(); y += 4)
                    {
                        const auto t = ui::helpFor (c, { x, y });
                        const bool ok = t.containsChar ('\n') && t.fromFirstOccurrenceOf ("\n", false, false).isNotEmpty();
                        CHECK (ok); if (! ok) std::cout << "no help: " << c->getBounds().toString() << "\n";
                        seen.insert (t);
                    }
                }
        }
        std::cout << seen.size() << " different help texts\n"; CHECK (seen.size() >= 95);
        CHECK (std::size (help::types) == chordTypes().size());
        CHECK (std::size (help::voicings) == (size_t) p.params.getParameter ("voicing")->getAllValueStrings().size());
        CHECK (std::size (help::inversions) == (size_t) p.params.getParameter ("inversion")->getAllValueStrings().size());
        ce->setHelp (true); CHECK (p.showHelp);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.showHelp);
    }

    // Sketchpad's suggestions: every key, scale, genre and chord type, on random walks
    {
        for (int s = 0; s < (int) scales().size(); ++s)
        {
            const auto pool = sketchPool (s); std::set<int> ids; int inKey = 0;
            for (auto& c : pool) { ids.insert (c.id()); inKey += c.inKey; CHECK (c.triad != 0 && (c.to >= 0 || ! c.why.empty())); }
            CHECK (ids.size() == pool.size() && inKey == 7 && sketchRing (s).size() == 7);
            for (int g = 0; g < (int) genres().size(); ++g) for (auto& l : genreLoops (g, scaleFamily (s))) { CHECK (l.size() >= 2); for (int id : l) CHECK (ids.count (id) == 1); }
            for (int k = 0; k < 12; ++k) for (auto& c : pool)               // chords in the key are spelled and built like the pads
                if (c.inKey) CHECK (chordName (dressChord (c, { k, s, 2, 0 })) == chordName (diatonicChord (k, s, c.degree, 2)));
        }
        std::mt19937 rng (3); int offered = 0;
        for (int k = 0; k < 12; ++k) for (int s = 0; s < (int) scales().size(); ++s) for (int g = 0; g < (int) genres().size(); ++g) for (int t = 0; t < (int) chordTypes().size(); ++t)
        {
            const SketchSettings set { k, s, t, g };
            Chord cur = sketchStart (set); CHECK (cur.valid() && cur.root == k);
            for (int step = 0; step < 6; ++step)
            {
                // sometimes a chord already follows, from another key or type altogether
                const Chord next = step % 2 ? gridChord ((int) (rng() % 3), step == 5 ? (int) (rng() % 12) : k, s, (int) (rng() % 7), (int) (rng() % 8)) : Chord();
                const auto list = suggestChords (cur, next, next.valid() ? 1 + step % 3 : 0, set, (int) (rng() % 9));
                CHECK (list.size() >= 6 && list.size() <= 12); offered += (int) list.size();
                int chosen = 0; bool ok = true;
                for (size_t i = 0; i < list.size(); ++i)
                {
                    const auto& a = list[i];
                    chosen += a.chosen; ok = ok && ! a.why.empty() && ! chordName (a.chord).empty() && a.row >= 0 && a.row <= 5 && (a.chosen ? a.chord == next : ! (a.chord == cur));
                    for (size_t j = 0; j < i; ++j)
                    {
                        const auto& b = list[j];
                        ok = ok && ! (a.chord == b.chord);
                        const double dy = 30 * std::abs ((a.row + 0.517) * a.info.side - (b.row + 0.517) * b.info.side);
                        ok = ok && (a.column != b.column || dy >= 46);                 // circles don't touch
                    }
                }
                CHECK (ok); CHECK (chosen == (next.valid() ? 1 : 0));
                cur = list[rng() % list.size()].chord;
            }
        }
        std::cout << offered << " suggestions checked\n";

        const auto find = [] (const std::vector<Suggestion>& l, const std::string& name) { for (auto& x : l) if (chordName (x.chord) == name) return x; return Suggestion(); };
        const auto start = sketchStart ({ 0, 0, 0, 0 }); expect (chordName (start), "C");
        auto l = suggestChords (start, {}, 0, { 0, 0, 0, 0 }, 0);
        std::string centre; for (auto& x : l) if (x.band == 0) centre += chordName (x.chord) + " ";
        expect (centre, "F G Dm Am Em "); expect (find (l, "A").why, "Pulls to Dm");
        l = suggestChords (diatonicChord (0,0,1,2), {}, 0, { 0, 0, 0, genreNamed ("Jazz, lo-fi") }, 0);           // jazz: ii7 wants V7
        CHECK (find (l, "G7").typical && find (l, "G7").row == 0); expect (find (l, "G7").why, "Typical next");
        l = suggestChords (diatonicChord (9,1,0,3), {}, 0, { 9, 1, 0, genreNamed ("Deep house") }, 0);           // deep house in A minor
        expect (find (l, "Dm9").why, "Typical next");
        l = suggestChords (diatonicChord (9,1,0,0), {}, 0, { 9, 1, 0, genreNamed ("Techno") }, 0);         // techno slides one minor shape around
        expect (find (l, "Cm").why, "Typical next"); expect (find (l, "Gm").why, "Typical next"); CHECK (find (l, "Cm").band <= 1);
        expect (chordName (sketchStart ({ 9, 1, 0, genreNamed ("Melodic techno") })), "Am(add9)");
        for (auto& x : std::vector<std::array<std::string, 3>> { { "Progressive house", "Am", "D" }, { "Progressive house", "G", "Dm" }, { "EDM progressive", "F", "G" }, { "EDM progressive", "Am", "C" }, { "Tech house", "Am7", "Em7" }, { "Dubstep", "Am", "Bb" }, { "Dubstep", "Am", "G" }, { "Melodic dubstep", "G", "Am" },
                                                                  { "Trance", "Am", "E" }, { "UK garage", "Am7", "D7" }, { "Deep house", "Am9", "Em9" } })
        {
            const SketchSettings set { 9, 1, 0, genreNamed (x[0]) }; bool found = false;                     // in A minor
            for (auto& c : sketchPool (1)) if (chordName (dressChord (c, set)) == x[1]) { found = true; expect (find (suggestChords (dressChord (c, set), {}, 0, set, 0), x[2]).why, "Typical next"); }
            CHECK (found);
        }
        std::set<std::string> names; for (size_t i = 0; i < genres().size(); ++i) { CHECK (names.insert (genres()[i].name).second); CHECK (genreNamed (genres()[i].name) == (int) i); }
        for (int g = 1; g < (int) genres().size(); ++g) for (int f = 0; f < 2; ++f) CHECK (genreLoops (g, f).size() >= 2);
        l = suggestChords (leadingChord (0,0,5,2), {}, 0, { 0, 0, 2, 0 }, 0);            // E7 in C
        expect (find (l, "Am7").why, "E7 pulls here"); expect (find (l, "Cmaj7").why, "Home");
        l = suggestChords (diatonicChord (0,0,4,0), {}, 0, { 0, 0, 0, 0 }, 0); CHECK (find (l, "C").band == 0);
    }

    // 16 slots: sets saved with eight still open, both rows play in order, and exports hold them all
    {
        ChordShaperProcessor p;
        juce::ValueTree old ("ChordShaper"); juce::StringArray s;
        for (int i = 0; i < 8; ++i) s.add (juce::String ((juce::int64) diatonicChord (0,0,i % 7,0).pack()) + ":" + juce::String (i + 1));
        old.setProperty ("slots", s.joinIntoString (","), nullptr);
        juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary (*old.createXml(), mb);
        p.setSlot (12, diatonicChord (0,0,0,0)); p.setStateInformation (mb.getData(), (int) mb.getSize());
        for (int i = 0; i < 16; ++i) CHECK (p.getSlot (i).valid() == (i < 8) && p.getBeats (i) == (i < 8 ? i + 1 : 4));
        CHECK (p.genre == 0 && ! p.showSketchpad);
        old.setProperty ("genre", "Trance, techno", nullptr); juce::AudioProcessor::copyXmlToBinary (*old.createXml(), mb);
        p.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (p.genre == genreNamed ("Trance"));

        Host h; p.setPlayHead (&h); p.prepareToPlay (44100, 512);
        for (int i = 0; i < 16; ++i) { p.setSlot (i, diatonicChord (0,0,i % 7,0)); p.setBeats (i, i == 9 ? 2 : 1); }
        CHECK (p.createMidiFile().getTrack (0)->getEndTime() == 17 * 960);
        juce::AudioBuffer<float> buf (2, 512); std::vector<int> order; h.playing = true;
        while (h.ppq < 17.5) { juce::MidiBuffer m; p.processBlock (buf, m); if (order.empty() || order.back() != p.playingSlot) order.push_back (p.playingSlot); h.ppq += 512 * 2 / 44100.0; }
        CHECK (order.size() == 17 && order.back() == 0); for (int i = 0; i < 16 && i < (int) order.size(); ++i) CHECK (order[(size_t) i] == i);
        p.genre = genreNamed ("UK garage"); p.showSketchpad = true; p.getStateInformation (mb);
        ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.genre == genreNamed ("UK garage") && q.showSketchpad && q.getSlot (15) == p.getSlot (15) && q.getBeats (9) == 2);
    }

    // Slot keys: every slot has a key from C0, or from C1 with the chord and melody keys an octave up
    {
        ChordShaperProcessor p; p.setChoice ("human", 0); p.setChoice ("smooth", 0); p.prepareToPlay (44100, 512);
        juce::AudioBuffer<float> buf (2, 512);
        const auto send = [&] (juce::MidiMessage msg) { juce::MidiBuffer m; m.addEvent (msg, 0); p.processBlock (buf, m); };
        const auto sounding = [&] { Notes r; for (int n = 0; n < 128; ++n) if (p.sounding[(size_t) n]) r.push_back (n); return r; };
        const auto play = [&] (int n) { send (juce::MidiMessage::noteOn (1, n, 0.8f)); auto r = sounding(); send (juce::MidiMessage::noteOff (1, n)); CHECK (sounding().empty()); return r; };
        const auto fileNotes = [&] (int slot) { Notes r; const auto f = p.createSlotMidiFile (slot); for (auto* e : *f.getTrack (0)) if (e->message.isNoteOn()) r.push_back (e->message.getNoteNumber()); std::sort (r.begin(), r.end()); return r; };
        for (int i = 0; i < 16; ++i) p.setSlot (i, gridChord (i / 7, 0, 0, i % 7, 0));
        CHECK (p.choice ("slotkeys") == 0);
        for (int i = 0; i < 16; ++i) CHECK (play (24 + i) == fileNotes (i));
        for (int n = 40; n < 48; ++n) CHECK (play (n).empty());
        std::vector<Notes> chords; for (int n = 48; n < 60; ++n) { chords.push_back (play (n)); CHECK (chords.back().size() >= 4); }
        CHECK ((play (61) == Notes { 60 }));

        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        ui::Keyboard k (p); k.setSize (940, 76);
        const auto keyTip = [&] (int n) { return k.helpAt (k.keyBounds (n).getCentre().toInt()).upToFirstOccurrenceOf ("\n", false, false).toStdString(); };
        const auto tip = [&] (int x, int y) { ce->refreshNow(); return ui::helpFor (&ce->getContent(), { x, y }) + ui::helpFor (ce->getContent().getComponentAt (x, y), {}); };
        expect (keyTip (24), "Slot keys, C0 to D#1"); expect (keyTip (39), "Slot keys, C0 to D#1"); expect (keyTip (40), "Keyboard"); expect (keyTip (59), "Chord keys, C2 to B2"); expect (keyTip (60), "Melody keys, C3 and up");
        CHECK (tip (900, 340).contains ("slots from C0 to D#1, chords from C2 to B2 and melody from C3 up")); CHECK (tip (600, 380).contains ("from C3 up"));

        p.setChoice ("slotkeys", 1);
        for (int i = 0; i < 16; ++i) CHECK (play (36 + i) == fileNotes (i));
        for (int n = 52; n < 60; ++n) CHECK (play (n).empty());
        for (int n = 60; n < 72; ++n) CHECK (play (n) == chords[(size_t) n - 60]);             // the same chords, an octave up the keyboard
        CHECK ((play (73) == Notes { 72 }));
        expect (keyTip (51), "Slot keys, C1 to D#2"); expect (keyTip (55), "Keyboard"); expect (keyTip (60), "Chord keys, C3 to B3"); expect (keyTip (72), "Melody keys, C4 and up");
        CHECK (tip (900, 340).contains ("slots from C1 to D#2, chords from C3 to B3 and melody from C4 up")); CHECK (tip (600, 380).contains ("from C4 up"));
        p.setSlot (15, {}); CHECK (play (51).empty());                                          // an empty slot is silent

        send (juce::MidiMessage::noteOn (1, 50, 0.8f)); p.setChoice ("slotkeys", 0);            // switched while a key is down
        send (juce::MidiMessage::noteOff (1, 50)); CHECK (sounding().empty());
        p.setChoice ("slotkeys", 1); p.setChoice ("keys", 0); CHECK ((play (50) == Notes { 50 })); p.setChoice ("keys", 1);

        juce::MemoryBlock mb; p.getStateInformation (mb);
        ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.choice ("slotkeys") == 1);
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());   // sets saved before the option use the usual keys
        for (auto* c : xml->getChildIterator()) if (c->getStringAttribute ("id") == "slotkeys") { xml->removeChildElement (c, true); break; }
        juce::AudioProcessor::copyXmlToBinary (*xml, mb); q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.choice ("slotkeys") == 0);
    }

    // Bass alone: the root of each chord, the same notes the Bass note button adds, whether or not it is on
    {
        ChordShaperProcessor p; p.prepareToPlay (44100, 512); p.loadProgression (0); p.setBeats (1, 8);
        struct N { int note; double on, off; bool operator== (const N& o) const { return note == o.note && on == o.on && off == o.off; } };
        const auto read = [] (const juce::MidiFile& f) { std::vector<N> r; for (auto* e : *f.getTrack (0)) if (e->message.isNoteOn()) r.push_back ({ e->message.getNoteNumber(), e->message.getTimeStamp(), e->noteOffObject->message.getTimeStamp() }); return r; };
        const auto lowest = [&] (const juce::MidiFile& f) { std::map<double, N> m; for (auto& n : read (f)) { auto [it, isNew] = m.insert ({ n.on, n }); if (! isNew && n.note < it->second.note) it->second = n; } std::vector<N> r; for (auto& x : m) r.push_back (x.second); return r; };
        p.setSlot (5, gridChord (1, 0, 0, 3, 2)); p.setSlot (9, diatonicChord (6, 2, 6, 3));      // gaps between chords close up
        for (int oct : { 0, 1, 2, 3, 4 }) for (int voicing = 0; voicing < 5; ++voicing) for (int smooth : { 0, 1 })
        {
            p.setChoice ("octave", oct); p.setChoice ("voicing", voicing); p.setChoice ("smooth", smooth); p.setChoice ("bass", 1);
            const auto want = lowest (p.createMidiFile()), slot = lowest (p.createSlotMidiFile (1)), pad = lowest (p.createMidiFile (p.getSlot (2), 4));
            CHECK (want.size() == 6);
            for (int bass : { 1, 0 })
            {
                p.setChoice ("bass", bass);
                CHECK (read (p.createBassMidiFile()) == want && read (p.createSlotBassMidiFile (1)) == slot && read (p.createBassMidiFile (p.getSlot (2), 4)) == pad);
                CHECK (p.createBassMidiFile().getTrack (0)->getEndTime() == p.createMidiFile().getTrack (0)->getEndTime());
            }
        }
        for (int i = 0, k = 0; i < 16; ++i) if (p.getSlot (i).valid()) CHECK (read (p.createBassMidiFile())[(size_t) k++].note % 12 == p.getSlot (i).root);

        // what each drag hands to Live
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        const auto dropped = [&] (juce::String description)
        {
            juce::StringArray files; bool move = true; std::vector<N> r;
            if (! ce->shouldDropFilesWhenDraggedExternally ({ description, nullptr, {} }, files, move)) return r;
            CHECK (files.size() == 1 && ! move && juce::File (files[0]).getFileName().startsWith ("Bass-") == description.startsWith ("bass"));
            juce::FileInputStream in (juce::File { files[0] }); juce::MidiFile f; CHECK (f.readFrom (in)); return read (f);
        };
        p.setChoice ("bass", 0);
        CHECK (dropped ("bassslot:1") == read (p.createSlotBassMidiFile (1)) && dropped ("bassslot:1").size() == 1 && dropped ("slot:1").size() == 3);
        const auto packed = juce::String ((juce::int64) p.getSlot (2).pack());
        CHECK (dropped ("basspad:" + packed).size() == 1 && dropped ("pad:" + packed).size() == 3 && dropped ("bassslot:8").empty());

        // both handles, and the Bass corner of slots and pads
        int handles = 0, slots = 0, pads = 0;
        for (auto* c : ce->getContent().getChildren())
        {
            if (auto* h = dynamic_cast<ui::DragHandle*> (c)) { ++handles; const auto f = h->writeFile(); CHECK (f.existsAsFile() && f.getFileName().startsWith ("Bass-") == h->bassOnly); }
            if (auto* s = dynamic_cast<ui::Slot*> (c); s != nullptr && s->index == 1)
            {
                ++slots; CHECK (! s->bassArea().intersects (s->removeArea()) && ! s->bassArea().intersects (s->lengthArea()) && s->helpAt (s->bassArea().getCentre()) == help::slotBass);
                CHECK (! s->isInterestedInDragSource ({ "bassslot:0", nullptr, {} }) && s->isInterestedInDragSource ({ "slot:0", nullptr, {} }));
            }
            if (auto* d = dynamic_cast<ui::Pad*> (c)) { ++pads; CHECK (! d->bassArea().intersects (d->addArea()) && d->helpAt (d->bassArea().getCentre()) == help::bassGrip); }
        }
        CHECK (handles == 2 && slots == 1 && pads == 21);
        for (auto* s : ce->getSketchpad().slots) CHECK (s->getWidth() > 0 && ! s->bassArea().intersects (s->lengthArea()));
    }

    // Exotic chord types: the same shape on every pad, a set keeps it, and older sets keep their own chord type
    {
        for (int x = 0; x < (int) exoticTypes().size(); ++x) for (int k = 0; k < 12; ++k) for (int sc = 0; sc < (int) scales().size(); ++sc) for (int i = 0; i < 21; ++i)
        {
            const auto c = gridChord (i / 7, k, sc, i % 7, 8 + x);
            CHECK (c.root == gridChord (i / 7, k, sc, i % 7, 0).root); expect (chordName (c), noteName (c.spelling) + exoticTypes()[(size_t) x].name);
        }
        ChordShaperProcessor p; CHECK (p.params.getParameter ("type")->getAllValueStrings().size() == 8);   // Live's automation counts on it
        p.setChoice ("type", 3); juce::MemoryBlock before, with; p.getStateInformation (before);
        auto xml = juce::AudioProcessor::getXmlFromBinary (before.getData(), (int) before.getSize()); xml->removeChildElement (xml->getChildByAttribute ("id", "exotic"), true);
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
        p.setChoice ("exotic", 7); CHECK (p.chordType() == 14 && p.sketchSettings().type == 3); p.getStateInformation (with);
        p.loadProgression (0); expect (chordName (p.getSlot (0)) + " " + chordName (p.getSlot (1)), "C7#9 G7#9");
        p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.choice ("type") == 3 && p.choice ("exotic") == 0);
        p.setStateInformation (with.getData(), (int) with.getSize()); CHECK (p.chordType() == 14 && p.choice ("type") == 3);

        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get()); ce->refreshNow();
        ui::Segments* type = nullptr; ui::Pad* pad = nullptr; juce::TextButton* button = nullptr;
        for (auto* c : ce->getContent().getChildren())
        {
            if (auto* s = dynamic_cast<ui::Segments*> (c)) if (s->options.size() == 8) type = s;
            if (auto* d = dynamic_cast<ui::Pad*> (c)) if (pad == nullptr) pad = d;
            if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText() == "7#9") button = b;
        }
        CHECK (type != nullptr && pad != nullptr && button != nullptr);
        if (type != nullptr && pad != nullptr && button != nullptr)
        {
            CHECK (pad->name == "C7#9" && type->overruled && button->getToggleState() && ! button->getBounds().intersects (type->getBounds()));
            const auto source = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime(); const juce::Point<float> at (4, 10);      // Triad
            type->mouseDown (juce::MouseEvent (source, at, {}, juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation,
                                               juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY, type, type, now, at, now, 1, false));
            ce->refreshNow(); CHECK (p.chordType() == 0 && pad->name == "C" && ! type->overruled && button->getButtonText() == "Exotic");
        }
    }

    // The genre on the main screen: which pads it marks, and that picking one changes nothing else
    {
        const auto marked = [] (int key, int scale, const char* genre, int level)
        {
            juce::StringArray out; const auto use = genreUse ({ key, scale, 0, genreNamed (genre) });
            for (int i = 0; i < 21; ++i) if (use[(size_t) i] == level) out.add (juce::String (i / 7) + ":" + juce::String (chordName (gridChord (i / 7, key, scale, i % 7, 0))));
            return out.joinIntoString (" ").toStdString();
        };
        expect (marked (0, 1, "Any genre", 2) + marked (0, 1, "Any genre", 1), "");
        expect (marked (0, 1, "Progressive house", 2), "0:Cm 0:Fm 0:Ab 0:Bb"); expect (marked (0, 1, "Progressive house", 1), "0:Eb 0:Gm 2:F");
        expect (marked (0, 1, "Blues", 2), "0:Cm 0:Fm 1:G");                     // G pulls to Cm, so it is marked under it and not in Borrowed
        expect (marked (0, 5, "Psytrance", 2), "0:Cm 0:Db");                     // in Phrygian its flat second is in key
        expect (marked (9, 1, "House", 2), "0:Am 0:Dm 0:F");
        for (int k = 0; k < 12; ++k) for (int sc = 0; sc < (int) scales().size(); ++sc) for (int g = 1; g < (int) genres().size(); ++g)
        {
            const auto use = genreUse ({ k, sc, 0, g }); std::set<std::pair<int, uint32_t>> seen; bool any = false;
            for (int i = 0; i < 21; ++i) if (use[(size_t) i] > 0) { any = true; const auto c = gridChord (i / 7, k, sc, i % 7, 0); CHECK (seen.insert ({ c.root, c.mask }).second); }
            CHECK (any); CHECK (use == genreUse ({ k, sc, 3, g }) && use == genreUse ({ (k + 5) % 12, sc, 0, g }));
        }

        ChordShaperProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        juce::ComboBox* box = nullptr; juce::Array<ui::Pad*> pads;
        for (auto* c : ce->getContent().getChildren())
        {
            if (auto* b = dynamic_cast<juce::ComboBox*> (c)) if (b->getItemText (0) == "Any genre") box = b;
            if (auto* d = dynamic_cast<ui::Pad*> (c)) pads.add (d);
        }
        CHECK (box != nullptr && box->isVisible() && pads.size() == 21);
        for (auto* c : ce->getContent().getChildren()) if (box != nullptr && c != box && c->isVisible() && c->getY() < 58) CHECK (! c->getBounds().intersects (box->getBounds()));
        p.loadProgression (0); const auto first = p.getSlot (0); const int scale = p.choice ("scale");
        if (box != nullptr) box->setSelectedId (genreNamed ("Blues") + 1, juce::sendNotificationSync);
        ce->refreshNow(); const auto use = genreUse (p.sketchSettings());
        CHECK (p.genre == genreNamed ("Blues") && p.getSlot (0) == first && p.choice ("scale") == scale);
        for (int i = 0; i < pads.size(); ++i) CHECK (pads[i]->use == use[(size_t) i]);
        CHECK (pads[0]->use == 2 && pads[0]->helpAt ({ 40, 30 }).contains ("blues often uses"));
        p.setChoice ("exotic", 7); ce->refreshNow(); for (auto* d : pads) CHECK (d->use == 0);
        p.setChoice ("exotic", 0); ce->refreshNow(); CHECK (pads[0]->use == 2);
        ce->showSketchpad (true); CHECK (box != nullptr && box->isVisible()); ce->showSketchpad (false);
        p.genre = 0; ce->refreshNow(); for (auto* d : pads) CHECK (d->use == 0);
        CHECK (box != nullptr && box->getSelectedId() == 1);
    }

    // A chosen bass note: names, storage, playing, dragging out, and Build a chord
    {
        const auto over = [] (Chord c, int pc) { c.bass = mod12 (pc - c.root); return c; };
        const auto cm = diatonicChord (0, 1, 0, 0), ab = diatonicChord (0, 1, 5, 0);
        expect (chordName (over (cm, 5)) + " " + chordName (over (ab, 10)) + " " + chordName (over (cm, 3)) + " " + chordName (over (cm, 0)), "Cm/F Ab/Bb Cm/Eb Cm");
        expect (chordName (over (diatonicChord (2, 0, 0, 0), 6)) + " " + chordName (over (diatonicChord (9, 1, 0, 0), 8)), "D/F# Am/G#");
        for (int r = 0; r < 12; ++r) for (int b = 0; b < 12; ++b)
        {
            Chord c; c.root = r; c.mask = 0xffffff; c.spelling = defaultSpelling (r); c.bass = b;
            const auto d = Chord::unpack (c.pack()); CHECK (d == c && d.spelling.letter == c.spelling.letter && d.spelling.acc == c.spelling.acc && (juce::int64) c.pack() > 0);
            const auto s = bassSpelling (c); CHECK (mod12 (letterPc (s.letter) + s.acc) == mod12 (r + b));
        }
        {   // every shape has a name of its own, and custom notes get sensible ones
            std::set<std::string> names; for (auto m : builderShapes()) names.insert (suffix (m)); CHECK (names.size() == 36 && builderShapes().size() == 36);
            expect (suffix (maskOf ({0,4})) + " " + suffix (maskOf ({0,3})) + " " + suffix (maskOf ({0,16,19})) + " " + suffix (maskOf ({0,12,15,19,22})) + " " + suffix (maskOf ({0,3,7,10,17})) + " " + suffix (maskOf ({0,4,5,7})), "(no5) m(no5)  m7 m711 add11");
            for (uint32_t m = 1; m < (1u << 24); m += 2 * 37) { const auto n = suffix (m); if (n.size() > 60) { CHECK (false); break; } }
        }

        ChordShaperProcessor p; p.setChoice ("human", 0); p.setChoice ("rhythm", 0); p.prepareToPlay (44100, 512);
        juce::AudioBuffer<float> buf (2, 512);
        const auto block = [&] { juce::MidiBuffer m; p.processBlock (buf, m); };
        const auto sounding = [&] { Notes r; for (int n = 0; n < 128; ++n) if (p.sounding[(size_t) n]) r.push_back (n); return r; };
        const auto fileNotes = [] (const juce::MidiFile& f) { Notes r; for (auto* e : *f.getTrack (0)) if (e->message.isNoteOn()) r.push_back (e->message.getNoteNumber()); return r; };
        p.setSlot (0, over (cm, 5)); p.setSlot (1, over (ab, 5)); p.setSlot (2, over (diatonicChord (0, 1, 6, 0), 5)); p.setSlot (3, cm);
        CHECK ((fileNotes (p.createBassMidiFile()) == Notes { 41, 41, 41, 36 }));                  // one F held under changing chords
        for (int bass : { 1, 0 }) { p.setChoice ("bass", bass); CHECK ((fileNotes (p.createSlotBassMidiFile (0)) == Notes { 41 })); CHECK (p.slotNotes (0).bass.empty() == (bass == 0)); }
        p.setChoice ("bass", 1); p.audition (p.getSlot (0)); block(); CHECK (! sounding().empty() && sounding().front() == 41 && sounding().size() == 4); p.stopAudition(); block(); CHECK (sounding().empty());
        p.setChoice ("rhythm", 1); p.auditionSlot (0, true); block(); CHECK (! sounding().empty() && sounding().front() == 41); p.stopAudition(); block(); CHECK (sounding().empty());

        // saved and loaded, and a set from before there was a bass note
        juce::MemoryBlock mb; p.getStateInformation (mb);
        { ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.progressionName() == p.progressionName() && q.getSlot (0).bassPc() == 5); expect (q.progressionName().toStdString(), "Cm/F Ab/F Bb/F Cm"); }
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        const auto old = [] (int root, uint32_t mask, int letter, int acc) { return juce::String ((juce::int64) ((uint64_t) mask | ((uint64_t) root << 24) | ((uint64_t) letter << 28) | ((uint64_t) (acc + 1) << 31))); };
        xml->setAttribute ("slots", old (8, 0x91, 5, -1) + ":8," + old (0, 0x489, 0, 0) + ":4," + old (6, 0x91, 3, 1) + ":4");
        juce::AudioProcessor::copyXmlToBinary (*xml, mb);
        { ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); expect (q.progressionName().toStdString(), "Ab Cm7 F#"); for (int i = 0; i < 3; ++i) CHECK (q.getSlot (i).bass == 0); }

        // the panel, with real clicks
        p.setChoice ("key", 0); p.setChoice ("scale", 1); p.setChoice ("smooth", 0); for (int i = 0; i < 16; ++i) p.setSlot (i, {});
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get()); auto& b = ce->getBuilder();
        const auto mouse = [] (juce::Component& c, juce::Point<int> at)
        {
            const auto now = juce::Time::getCurrentTime();
            return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at.toFloat(), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &c, &c, now, at.toFloat(), now, 1, false);
        };
        const auto click = [&] (juce::Rectangle<int> r) { const auto ev = mouse (b, r.getCentre()); b.mouseDown (ev); block(); const auto s = sounding(); b.mouseUp (ev); block(); CHECK (sounding().empty()); return s; };
        const auto name = [&] { return chordName (b.chord); };
        const auto key = [&] (int k) { auto r = ui::Builder::keyArea (k); return r.removeFromBottom (12).toNearestInt(); };
        CHECK (! b.isVisible()); ce->showBuilder (true); ce->refreshNow(); CHECK (b.isVisible()); expect (name(), "Cm");
        for (int i = 0; i < 12; ++i) for (int j = 0; j < 12; ++j) CHECK (! b.rootArea (i).intersects (b.shapeArea (j)) && ! b.shapeArea (24 + i).toFloat().intersects (b.keyArea (j)) && ! b.bassArea (i).toFloat().intersects (b.keyArea (j)));
        { const auto s = click (b.bassArea (5)); expect (name(), "Cm/F"); CHECK (! s.empty() && s.front() == 41); }
        click (b.rootArea (8)); expect (name(), "Ab" + std::string ("m/F")); click (b.shapeArea (0)); expect (name(), "Ab/F");        // the bass stays where it is
        click (b.rootArea (5)); expect (name(), "F"); click (b.rootArea (0)); expect (name(), "C");                                    // until it is the root
        click (b.rootArea (9)); click (b.shapeArea (13)); expect (name(), "Am7");                                                     // any type on any root
        click (key (9 + 14)); expect (name(), "Am9"); click (key (9 + 14)); expect (name(), "Am7"); click (key (9)); expect (name(), "Am7");
        click (key (4)); expect (name(), "Am7(no5)"); click (key (4)); expect (name(), "Am7");                                          // E below the root is the fifth
        for (int k = 0; k < 36; ++k) { CHECK (b.keyAt (key (k).getCentre()) == k); click (key (k)); CHECK ((b.chord.mask & 1u) != 0 && (int) b.chord.intervals().size() <= b.maxNotes); }
        for (int shape = 0; shape < 36; ++shape) for (int voicing = 0; voicing < 5; ++voicing) { p.setChoice ("voicing", voicing); const auto s = click (b.shapeArea (shape)); CHECK (s.size() >= 3); if (s.front() % 12 != 9) CHECK (false); }
        p.setChoice ("voicing", 0);
        b.setRoot (0); b.setShape (builderShapes()[1]); b.setBass (5); b.tick(); expect (b.add.getButtonText().toStdString(), "Add to slot 1"); CHECK (! b.replace.isEnabled());
        b.add.onClick(); b.setRoot (8); b.setShape (builderShapes()[0]); b.add.onClick(); expect (p.progressionName().toStdString(), "Cm/F Ab/F"); CHECK (ce->highlighted == 1 && b.slot == 1);
        ce->highlight (0); expect (name(), "Cm/F"); expect (b.replace.getButtonText().toStdString(), "Replace slot 1"); b.setBass (10); b.replace.onClick(); expect (p.progressionName().toStdString(), "Cm/Bb Ab/F");
        p.setSlotBass (0, 7); ce->refreshNow(); expect (name(), "Cm/G");                                                             // changed on the slot itself
        for (auto* c : ce->getContent().getChildren()) if (auto* s = dynamic_cast<ui::Slot*> (c); s != nullptr && s->index == 1) { s->chooseBass (0); block(); CHECK (! sounding().empty() && sounding().front() == 44); p.stopAudition(); block(); }
        expect (p.progressionName().toStdString(), "Cm/G Ab");
        { const auto f = ui::writeMidiFile (p.createSlotMidiFile (0), "Cm/G Ab"); CHECK (f.getFileName() == "Cm_G-Ab.mid" && f.existsAsFile()); }
        p.setSlot (0, {}); ce->refreshNow(); CHECK (b.slot == -1 && ! b.replace.isEnabled());
        for (int i = 0; i < 16; ++i) p.setSlot (i, cm); ce->refreshNow(); CHECK (! b.add.isEnabled()); b.add.onClick();
        ce->showMelody (true); CHECK (! b.isVisible()); ce->showBuilder (true); CHECK (! ce->getMelodyPanel().isVisible()); ce->showSketchpad (true); CHECK (! b.isVisible());
        p.setSlotBass (15, 5); ce->getSketchpad().select (15); ce->getSketchpad().tick(); p.setSlotBass (3, 5); ce->getSketchpad().select (3); ce->getSketchpad().tick();
        ce->showSketchpad (false);
        {   // nothing in the row under the pads overlaps
            std::vector<juce::Rectangle<int>> row; for (auto* c : ce->getContent().getChildren()) if (c->isVisible() && c->getY() == 410) row.push_back (c->getBounds());
            CHECK (row.size() == 9); for (size_t i = 0; i < row.size(); ++i) for (size_t j = 0; j < i; ++j) CHECK (! row[i].intersects (row[j]));
        }
    }

    // Sketchpad on screen: picking, going back, cutting, gaps, a full progression, genres
    {
        ChordShaperProcessor p; p.prepareToPlay (44100, 512);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get()); auto& pad = ce->getSketchpad();
        juce::AudioBuffer<float> buf (2, 512); const auto block = [&] { juce::MidiBuffer m; p.processBlock (buf, m); };
        const auto sounding = [&] { for (auto& s : p.sounding) if (s) return true; return false; };
        const auto path = [&] { return p.progressionName().toStdString(); };
        const auto click = [&] (juce::String name, int kind)
        {
            for (auto& n : pad.nodes) if (n.name == name && n.kind == kind) { CHECK (pad.nodeAt (n.area.getCentre().translated (0, -58.0f).toInt()) == &n); pad.press (n); pad.tick(); return; }
            CHECK (false); std::cout << "no node " << name << "\n";
        };
        const auto has = [&] (juce::String name, int kind) { for (auto& n : pad.nodes) if (n.name == name && n.kind == kind) return true; return false; };
        using N = ui::Sketchpad::Node;
        CHECK (! pad.isVisible()); ce->showSketchpad (true); CHECK (pad.isVisible() && p.showSketchpad);
        CHECK (path().empty() && has ("C", N::active));                          // looking changes nothing
        click ("Am", N::option); expect (path(), "C Am"); block(); CHECK (sounding());
        click ("F", N::option); p.setBeats (2, 8); click ("G", N::option); expect (path(), "C Am F G"); CHECK (p.getBeats (2) == 8 && pad.activeSlot == 3);
        pad.select (1); pad.tick(); CHECK (pad.activeSlot == 1 && has ("F", N::option) && pad.cut.isVisible());
        click ("Dm", N::option); expect (path(), "C Am Dm G"); CHECK (p.getBeats (2) == 8);           // later chords and lengths stay
        pad.select (0); pad.tick(); click ("G", N::ring); expect (path(), "G Am Dm G");
        click ("Am", N::option); CHECK (pad.activeSlot == 1); pad.cutAfter(); expect (path(), "G Am"); CHECK (p.getBeats (2) == 4 && ! pad.cut.isVisible());
        click ("G", N::past); expect (path(), "G Am G"); click ("Am", N::past); expect (path(), "G Am G Am"); CHECK (pad.activeSlot == 3 && p.getBeats (3) == 4); // back and forth
        pad.select (1); pad.cutAfter();
        for (int i = 0; i < 12; ++i) { pad.moreIdeas(); CHECK (pad.nodes.size() > 8); }
        p.setSlot (0, {}); p.setSlot (1, {}); p.setSlot (5, diatonicChord (0,0,0,0)); p.setSlot (15, diatonicChord (0,0,3,0)); p.setBeats (15, 12);
        pad.select (15); CHECK (! pad.full && has ("C", N::past));
        p.setSlot (15, {}); pad.tick(); CHECK (pad.activeSlot == 5);             // its slot was emptied elsewhere
        p.setSlot (5, {}); for (int i = 1; i < 16; ++i) p.setSlot (i, diatonicChord (0,0,i % 3,0)); pad.select (15); CHECK (! pad.full && has ("+8", N::past));
        { const int back = [&] { for (auto& n : pad.nodes) if (n.fold) return n.slot; return -1; }(); const auto before = path(); click ("+8", N::past); CHECK (pad.activeSlot == back && path() == before); pad.select (15); }   // it only goes back
        click ("G", N::option); CHECK (p.getSlot (15) == diatonicChord (0,0,4,0) && p.getBeats (14) == 12 && pad.activeSlot == 15 && pad.full);   // gap closed up
        CHECK (! pad.more.isVisible()); for (auto& n : pad.nodes) CHECK (n.kind != N::option);
        pad.clearAll(); CHECK (path().empty());
        pad.setGenre (genreNamed ("Deep house")); CHECK (p.choice ("scale") == 1 && has ("Cm9", N::active)); click ("Fm9", N::option); expect (path(), "Cm9 Fm9");
        pad.setGenre (genreNamed ("Blues")); expect (path(), "Cm9 Fm9"); CHECK (p.choice ("scale") == 1);   // chords already picked are left alone
        p.preview = true; for (int i = 0; i < 4; ++i) block(); CHECK (p.playingSlot == 0);
        p.preview = false; block();
        ce->showMelody (true); CHECK (! pad.isVisible() && ce->getMelodyPanel().isVisible()); ce->showSketchpad (true); CHECK (! ce->getMelodyPanel().isVisible());
        ce->showSketchpad (false); CHECK (! p.showSketchpad);

        // A sequence made on the main screen: real clicks on its slots open each chord, with ideas from the chosen genre
        ce->showSketchpad (false); p.setChoice ("key", 9); p.setChoice ("scale", 1); p.setChoice ("type", 0); p.genre = genreNamed ("Tech house");
        for (int i = 0; i < 16; ++i) { p.setSlot (i, i < 4 ? diatonicChord (9,1,(i * 5) % 7,0) : Chord()); p.setBeats (i, 4); }
        pad.activeSlot = -1; ce->showSketchpad (true); CHECK (pad.activeSlot == 3);
        const auto clickSlot = [&] (int index, int x, int y)
        {
            auto* s = pad.slots[index]; const juce::Point<float> at ((float) x, (float) y); const auto now = juce::Time::getCurrentTime();
            const juce::MouseEvent ev (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, s, s, now, at, now, 1, false);
            s->mouseDown (ev); s->mouseUp (ev); pad.tick();
        };
        for (int y : { 2, 21, 23, 42 }) for (int i : { 2, 0, 1 })                 // the name, and the length beneath it
        {
            clickSlot (i, 40, y); CHECK (pad.activeSlot == i && p.getBeats (i) == 4 && pad.slots[i]->selected);
            const auto want = suggestChords (p.getSlot (i), p.getSlot (i + 1), 3 - i, p.sketchSettings(), 0); int options = 0, same = 0;
            for (auto& n : pad.nodes) if (n.kind == N::option) { ++options; for (auto& w : want) same += w.chord == n.chord && juce::String (w.why) == n.why; }
            CHECK (options == (int) want.size() && same == options);
        }
        clickSlot (2, 78, 40); CHECK (p.getBeats (2) == 8 && pad.activeSlot == 1); clickSlot (2, 3, 40); CHECK (p.getBeats (2) == 4 && pad.activeSlot == 1);
        clickSlot (0, 40, 30); CHECK (has ("Em7", N::option)); click ("Em7", N::option);          // choose the second chord again
        CHECK (p.getSlot (1) == diatonicChord (9,1,4,2) && p.getSlot (2) == diatonicChord (9,1,3,0) && pad.activeSlot == 1);
        clickSlot (9, 40, 10); CHECK (pad.activeSlot == 1);                      // an empty slot does nothing
        for (int i = 4; i < 16; ++i) p.setSlot (i, diatonicChord (9,1,0,0));
        ce->showSketchpad (false); ce->showSketchpad (true); CHECK (pad.activeSlot == 1);                // stays where it was
        pad.select (15); ce->showSketchpad (false); ce->showSketchpad (true); CHECK (pad.activeSlot == 0 && ! pad.full);   // but never opens on the last of 16, which has no ideas

        // every circle stays inside the map and clear of the others, however long the trail
        std::mt19937 rng (5);
        for (int walk = 0; walk < 300; ++walk)
        {
            p.setChoice ("key", (int) (rng() % 12)); p.setChoice ("scale", (int) (rng() % 14)); p.setChoice ("type", (int) (rng() % 8)); p.genre = walk % 3 ? (int) (rng() % genres().size()) : 0;
            pad.clearAll(); if (! pad.isVisible()) ce->showSketchpad (true);
            for (int i = 0; i < 16; ++i)
            {
                pad.tick(); bool ok = true; std::vector<const N*> options;
                for (auto& a : pad.nodes)
                {
                    ok = ok && a.area.getX() >= 19 && a.area.getRight() < 960 && a.area.getY() >= 62 && a.area.getBottom() <= 445;
                    for (auto& b : pad.nodes) if (&a < &b && a.area.getCentre().getDistanceFrom (b.area.getCentre()) < 30) ok = false;
                    if (a.kind == N::option) options.push_back (&a);
                }
                CHECK (ok); if (! options.empty()) { CHECK (i < 15); const N n = *options[rng() % options.size()]; pad.press (n); }
            }
            CHECK (pad.full);
        }
        ce->showSketchpad (false);
    }

    // Rhythmpad: the mouse on the grid, the list and the slots, Undo, and what it does to playback
    {
        ChordShaperProcessor p; p.setChoice ("human", 0); p.prepareToPlay (44100, 512); p.loadProgression (0);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get()); ce->showRhythmpad (true); auto& pad = ce->getRhythmpad();
        const auto mouse = [&] (juce::Point<int> from, juce::Point<int> to)
        {
            const auto now = juce::Time::getCurrentTime(); const auto at = [&] (juce::Point<int> q) { return q.translated (0, -pad.top).toFloat(); };
            const auto make = [&] (juce::Point<int> q) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at (q), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &pad, &pad, now, at (from), now, 1, from != to); };
            pad.mouseDown (make (from)); if (from != to) { pad.mouseDrag (make ({ (from.x + to.x) / 2, to.y })); pad.mouseDrag (make (to)); } pad.mouseUp (make (to));
        };
        const auto cell = [&] (int lane, int step) { const auto a = pad.laneArea (lane); const int n = pad.viewed().total(); return juce::Point<int> (a.getX() + a.getWidth() * step / n + 4, a.getCentreY()); };
        const auto row = [&] (int lane) { const auto r = pad.viewed(); std::string t; for (int i = 0; i < r.total(); ++i) { const int n = r.noteAt (lane, i); t += n < 0 ? '.' : n == i ? 'x' : '-'; } return t; };
        CHECK (pad.viewed().held);
        mouse (pad.listArea (1).getCentre(), pad.listArea (1).getCentre()); expect (pad.viewed().name, "Four on the floor"); expect (row (chordLane), "xxxx");
        mouse (cell (chordLane, 1), cell (chordLane, 1)); expect (row (chordLane), "x.xx"); mouse (cell (chordLane, 1), cell (chordLane, 1)); expect (row (chordLane), "xxxx");
        mouse (cell (chordLane, 0), cell (chordLane, 2)); expect (row (chordLane), "x--x"); mouse (cell (chordLane, 0), cell (chordLane, 0)); expect (row (chordLane), "...x");
        pad.undo(); expect (row (chordLane), "x--x"); pad.undo(); pad.undo(); pad.undo(); expect (row (chordLane), "xxxx"); pad.undo(); CHECK (pad.viewed().held); pad.undo();
        mouse (pad.listArea (1).getCentre(), pad.listArea (1).getCentre());
        { const auto a = pad.loudArea(); mouse ({ a.getX() + 5, a.getY() + 2 }, { a.getX() + 5, a.getBottom() - 11 }); CHECK (pad.viewed().loud[0] == 25); }
        pad.select (2); pad.setScope (true); CHECK (! p.hasOwnRhythm (2)); pad.setMode (true); CHECK (p.hasOwnRhythm (2) && p.getRhythm (2).arp && ! p.getRhythm (0).arp); expect (row (chordLane), "xxxx");
        pad.select (0); CHECK (! pad.one); pad.select (2); CHECK (pad.one); pad.shared.triggerClick(); juce::ignoreUnused (pad.shared); pad.clearAll(); CHECK (! p.hasOwnRhythm (2) && p.getRhythm (0).held); pad.undo(); CHECK (p.hasOwnRhythm (2)); pad.clearAll();
        const juce::String name = "Rhythm on"; juce::TextButton* onOff = nullptr;
        for (auto* c : ce->getContent().getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == name) onOff = b;
        CHECK (onOff != nullptr && onOff->isVisible()); ce->showSketchpad (false); ce->showRhythmpad (false);
        CHECK (onOff != nullptr && onOff->isVisible() && ! p.showRhythmpad); if (onOff != nullptr) { onOff->setToggleState (false, juce::sendNotificationSync); CHECK (! p.rhythmOn()); ce->refreshNow(); CHECK (onOff->getButtonText() == "Rhythm off"); onOff->setToggleState (true, juce::sendNotificationSync); CHECK (p.rhythmOn()); }

        {   // Random goes at the start of the list, its lock can be clicked, and a rhythm can be given to one chord
            ce->showRhythmpad (true); pad.select (0); pad.setMode (false); pad.random(); expect (pad.viewed().name, "Random 1"); pad.random(); pad.random();
            auto list = pad.rows(); CHECK (list.size() > 10 && list[3].rhythm.held && list[4].random < 0); expect (list[0].rhythm.name, "Random 3"); expect (list[2].rhythm.name, "Random 1");
            mouse (pad.lockArea (2).getCentre(), pad.lockArea (2).getCentre()); CHECK (pad.rows()[2].locked && std::string (pad.viewed().name) == "Random 3");
            mouse (pad.listArea (1).getCentre(), pad.listArea (1).getCentre()); expect (pad.viewed().name, "Random 2"); CHECK (! p.hasOwnRhythm (0));
            pad.assign (3, list[2].rhythm); CHECK (pad.one && pad.slot == 3 && p.hasOwnRhythm (3) && p.getRhythm (3) == list[2].rhythm); expect (p.getRhythm (0).name, "Random 2");
            pad.undo(); CHECK (! p.hasOwnRhythm (3)); pad.assign (9, list[2].rhythm); CHECK (! p.hasOwnRhythm (9));
            for (int i = 0; i < 9; ++i) pad.random();
            expect (pad.rows()[7].rhythm.name, "Random 1"); expect (pad.rows()[0].rhythm.name, "Random 12");
            pad.setMode (true); expect (pad.viewed().name, "Random 12 as arp"); pad.random(); expect (pad.viewed().name, "Random 1"); pad.setMode (false); expect (pad.viewed().name, "Random 1 as chords");
            for (int i = 0; i < 8; ++i) p.lockRandom (false, i, true);
            pad.tick(); CHECK (! pad.dice.isEnabled()); pad.random(); expect (pad.viewed().name, "Random 1 as chords");
            pad.scrollTo (10000); const int last = (int) pad.rows().size() - 1; CHECK (pad.scroll > 0 && pad.listSpace().contains (pad.listArea (last)));
            mouse (pad.listArea (last).getCentre(), pad.listArea (last).getCentre()); expect (pad.viewed().name, pad.rows()[(size_t) last].rhythm.name);
            pad.scrollTo (0); for (int i = 0; i < 8; ++i) p.lockRandom (false, i, false); ce->refreshNow();
            const theory::Rhythm four = makeRhythm (rhythmGenres()[0].chords[0]); juce::Component source; juce::DragAndDropTarget::SourceDetails d ("rhythm", &source, {});
            CHECK (pad.slots[1]->isInterestedInDragSource (d) && ! pad.slots[12]->isInterestedInDragSource (d)); for (auto* c : ce->getContent().getChildren()) if (auto* s = dynamic_cast<ui::Slot*> (c)) CHECK (! s->isInterestedInDragSource (d));
            pad.assign (1, four); pad.select (1); CHECK (pad.one); pad.clearAll();
        }

        // Anything at all on the screen leaves a rhythm that can be played, and draws
        ce->showRhythmpad (true); std::mt19937 rng (11);
        for (int i = 0; i < 1500; ++i)
        {
            const auto any = [&] { return juce::Point<int> (14 + (int) (rng() % 946), 62 + (int) (rng() % 340)); };
            switch (rng() % 9)
            {
                case 0: pad.select ((int) (rng() % 4)); break;          case 1: pad.setScope (rng() % 2 == 0); break;
                case 2: pad.setMode (rng() % 2 == 0); break;            case 3: pad.random(); break;
                case 4: if (pad.undoButton.isEnabled()) pad.undo(); break;
                case 5: pad.sizes.onPick ((int) (rng() % 5)); break;    case 6: pad.bars.onPick ((int) (rng() % 2)); break;
                case 7: p.genre = (int) (rng() % genres().size()); break;
                default: break;
            }
            const auto from = any(); mouse (from, rng() % 2 ? from : any()); pad.tick();
            const auto r = pad.viewed(); auto tidy = r; tidy.tidy(); CHECK (r == tidy);
            if (i % 50 == 0) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); pad.createComponentSnapshot (pad.getLocalBounds()); }
        }
    }

    // Slot buttons: the top half plays the chord, the bottom half has - and +, one bar each
    {
        ChordShaperProcessor p; Host h; p.setPlayHead (&h); p.prepareToPlay (44100, 512); p.loadProgression (0);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        ui::Slot* slot = nullptr;
        for (auto* c : static_cast<ChordShaperEditor*> (e.get())->getContent().getChildren())
            if (auto* s = dynamic_cast<ui::Slot*> (c); s != nullptr && s->index == 0) slot = s;
        juce::AudioBuffer<float> buf (2, 512);
        const auto block = [&] { juce::MidiBuffer m; p.processBlock (buf, m); };
        const auto sounding = [&] { for (auto& s : p.sounding) if (s) return true; return false; };
        const auto click = [&] (int y, bool left = false)
        {
            const juce::Point<float> at (left ? 30.0f : 80.0f, (float) y); const auto now = juce::Time::getCurrentTime();
            const juce::MouseEvent ev (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier,
                                       1.0f, 0, 0, 0, 0, slot, slot, now, at, now, 1, false);
            slot->mouseDown (ev); block(); const bool played = sounding();
            slot->mouseUp (ev); for (int i = 0; i < 4; ++i) block();
            return played;
        };
        CHECK (slot != nullptr);
        if (slot != nullptr)
        {
            const int half = slot->getHeight() / 2;
            for (int y : { 1, half - 1 }) { CHECK (click (y)); CHECK (p.getBeats (0) == 4); CHECK (! sounding()); }
            CHECK (! click (half)); CHECK (p.getBeats (0) == 8);
            CHECK (! click (slot->getHeight() - 1)); CHECK (p.getBeats (0) == 12 && slot->lengthText (12) == "3 bars");
            for (int want : { 8, 4, 4 }) { CHECK (! click (half, true)); CHECK (p.getBeats (0) == want); }   // stops at 1 bar
            for (int want : { 28, 32, 32 }) { click (half); if (want == 28) p.setBeats (0, 24), click (half); CHECK (p.getBeats (0) == want); }   // stops at 8
            p.setBeats (0, 6); click (half);       CHECK (p.getBeats (0) == 8);     // part bars go to the nearest whole one
            p.setBeats (0, 6); click (half, true); CHECK (p.getBeats (0) == 4);
            p.setBeats (0, 2); click (half, true); CHECK (p.getBeats (0) == 2);
            CHECK (p.getBeats (1) == 4 && slot->lengthText (4) == "1 bar" && slot->lengthText (6) == "6 beats");
            h.numerator = 3; block(); p.setBeats (0, 3); click (half);              // 3/4 time: a bar is three beats
            CHECK (p.getBeats (0) == 6 && slot->lengthText (6) == "2 bars");
        }
    }

    if (argc > 1)                                                    // draws a screen to a file. Set LIGHT=1 for the light colours
    {
        ui::isDark = [] { return juce::SystemStats::getEnvironmentVariable ("LIGHT", {}).isEmpty(); };
        ChordShaperProcessor p; const bool sketch = argc > 2 && juce::String (argv[2]) == "sketch"; p.setChoice ("type", argc > 3 ? 3 : 2); if (argc > 3 && ! sketch) { p.setChoice ("key", 6); p.setChoice ("scale", 2); p.setChoice ("smooth", 0); }
        if (argc == 3 && juce::String (argv[2]) == "fromC1") p.setChoice ("slotkeys", 1);
        p.prepareToPlay (44100, 512); p.loadProgression (argc > 3 ? 10 : 0); p.setBeats (1, 8); p.setBeats (2, 2);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer m, m0; p.preview = true; for (int i = 0; i < 200; ++i) { m.clear(); p.processBlock (buf, m); }
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get());
        if (argc == 3 && juce::String (argv[2]) == "melody")                                               // out.png melody
        {
            Melody m; const int tune[] { 69, 72, 76, 74, 72, 71, 69, 67, 65, 69, 72, 71, 68, 71, 69, 69 };
            for (int i = 0; i < 32; ++i) m.notes.push_back ({ (double) i, i % 3 == 0 ? 0.5 : 0.95, tune[i % 16] });
            p.setMelody (m); ce->showMelody (true); ce->getMelodyPanel().melodyArrived(); ce->getMelodyPanel().choose (2);
            for (int i = 0; i < 100; ++i) p.processBlock (buf, m0);
        }
        if (argc == 4 && juce::String (argv[2]) == "pads")           // out.png pads <genre name>. Set EXOTIC=7 for 7#9
        {
            p.setChoice ("key", 0); p.setChoice ("scale", 1); p.setChoice ("type", 0); p.setChoice ("smooth", 1); p.loadProgression (6); p.genre = genreNamed (argv[3]);
            p.setChoice ("exotic", juce::SystemStats::getEnvironmentVariable ("EXOTIC", "0").getIntValue());
        }
        if (argc > 2 && juce::String (argv[2]) == "build")                                                 // out.png build
        {
            p.preview = false; p.processBlock (buf, m0); p.setChoice ("key", 0); p.setChoice ("scale", 1); p.setChoice ("type", 0); p.loadProgression (7);
            for (int i = 0; i < 3; ++i) p.setSlotBass (i, 5 - p.getSlot (i).root); ce->highlight (0); ce->showBuilder (true);
        }
        if (argc > 2 && juce::String (argv[2]) == "sketch")          // out.png sketch <number of chords, 0 to 16> <which one is open> [genre name]
        {
            const int chords = juce::String (argv[3]).getIntValue(), open = juce::String (argv[4]).getIntValue();
            p.preview = false; p.processBlock (buf, m0); p.setChoice ("type", 0); p.setChoice ("key", 0); p.setChoice ("scale", 0);
            auto& pad = ce->getSketchpad(); ce->showSketchpad (true); pad.clearAll(); if (argc > 5) pad.setGenre (genreNamed (argv[5]));
            std::mt19937 rng (4);
            for (int i = 1; i < chords; ++i) { std::vector<ui::Sketchpad::Node> o; for (auto& n : pad.nodes) if (n.kind == n.option) o.push_back (n); pad.press (o[rng() % o.size()]); }
            if (chords > 0) pad.select (open);
            pad.tick(); pad.finishMoving();
        }
        if (argc > 2 && juce::String (argv[2]) == "rhythm")          // out.png rhythm <genre name> <row in the list> [arp] [own] [off]
        {
            const juce::StringArray more (argv + 3, argc - 3); p.preview = false; m0.clear(); p.processBlock (buf, m0); p.setChoice ("type", 3); p.setChoice ("key", 0); p.setChoice ("scale", 1); p.setChoice ("smooth", 1); p.loadProgression (0);
            p.genre = genreNamed (more[0].toStdString()); ce->showRhythmpad (true); auto& pad = ce->getRhythmpad(); ce->refreshNow(); pad.setMode (more.contains ("arp"));
            if (more.contains ("own")) { pad.pick (2); pad.select (1); pad.setScope (true); } for (int i = 0; i < 10 && more.contains ("random"); ++i) { pad.random(); if (i == 4 || i == 8) p.lockRandom (more.contains ("arp"), 0, true); } pad.pick (more[1].getIntValue()); if (more.contains ("off")) p.setChoice ("rhythm", 0); if (more.contains ("none")) for (int i = 0; i < 16; ++i) p.setSlot (i, {});
            p.stopAudition(); p.preview = true; for (int i = 0; i < 60; ++i) { m0.clear(); p.processBlock (buf, m0); }
        }
        ce->refreshNow();
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); f.deleteFile(); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (img, s);
    }
    std::cout << checks << " checks, " << fails << " failed\n";
    return fails != 0;
}
