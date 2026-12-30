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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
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

    for (int k = 0; k < 12; ++k) for (int s = 0; s < (int) scales().size(); ++s) for (int r = 0; r < 3; ++r) for (int d = 0; d < 7; ++d) for (int t = 0; t < 8; ++t)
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
        for (int n = 36; n <= 84; ++n)
        {
            p.setChoice ("slotkeys", sixteen); CHECK (! lit (n));
            send (juce::MidiMessage::noteOn (1, n, 0.8f)); CHECK (lit (n));
            send (juce::MidiMessage::noteOff (1, n));      CHECK (! lit (n));
        }
        send (juce::MidiMessage::noteOn (1, 49, 0.8f)); send (juce::MidiMessage::allNotesOff (1)); CHECK (! lit (49));
        k.press (54); send (juce::MidiMessage::controllerEvent (1, 1, 0)); CHECK (lit (54));   // clicked with the mouse
        k.press (-1); send (juce::MidiMessage::controllerEvent (1, 1, 0)); CHECK (! lit (54));
    }

    // Help: every control has a description, and the button's state is saved with the set
    {
        ChordShaperProcessor p; p.loadProgression (0); CHECK (! p.showHelp);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get());
        auto& content = ce->getContent();
        std::set<juce::String> seen;
        for (int screen = 0; screen < 3; ++screen)
        {
            if (screen < 2) ce->showMelody (screen == 1); else ce->showSketchpad (true);
            for (auto* parent : { &content, static_cast<juce::Component*> (&ce->getMelodyPanel()), static_cast<juce::Component*> (&ce->getSketchpad()) })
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
        std::cout << seen.size() << " different help texts\n"; CHECK (seen.size() >= 65);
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
        for (auto& x : std::vector<std::array<std::string, 3>> { { "Progressive house", "Fadd9", "Gadd9" }, { "Tech house", "Am7", "Em7" }, { "Dubstep", "Am", "Bb" }, { "Melodic dubstep", "Gadd9", "Am(add9)" } })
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

    // 16 slot keys: every slot has a key from C1, and the chord and melody keys move up an octave
    {
        ChordShaperProcessor p; p.setChoice ("human", 0); p.setChoice ("smooth", 0); p.prepareToPlay (44100, 512);
        juce::AudioBuffer<float> buf (2, 512);
        const auto send = [&] (juce::MidiMessage msg) { juce::MidiBuffer m; m.addEvent (msg, 0); p.processBlock (buf, m); };
        const auto sounding = [&] { Notes r; for (int n = 0; n < 128; ++n) if (p.sounding[(size_t) n]) r.push_back (n); return r; };
        const auto play = [&] (int n) { send (juce::MidiMessage::noteOn (1, n, 0.8f)); auto r = sounding(); send (juce::MidiMessage::noteOff (1, n)); CHECK (sounding().empty()); return r; };
        const auto fileNotes = [&] (int slot) { Notes r; const auto f = p.createSlotMidiFile (slot); for (auto* e : *f.getTrack (0)) if (e->message.isNoteOn()) r.push_back (e->message.getNoteNumber()); std::sort (r.begin(), r.end()); return r; };
        for (int i = 0; i < 16; ++i) p.setSlot (i, gridChord (i / 7, 0, 0, i % 7, 0));
        CHECK (p.choice ("slotkeys") == 0);
        for (int i = 0; i < 8; ++i) CHECK (play (36 + i) == fileNotes (i));
        for (int n = 44; n < 48; ++n) CHECK (play (n).empty());
        std::vector<Notes> chords; for (int n = 48; n < 60; ++n) { chords.push_back (play (n)); CHECK (chords.back().size() >= 4); }
        CHECK ((play (61) == Notes { 60 }));

        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* ce = static_cast<ChordShaperEditor*> (e.get());
        ui::Keyboard k (p); k.setSize (940, 76);
        const auto keyTip = [&] (int n) { return k.helpAt (k.keyBounds (n).getCentre().toInt()).upToFirstOccurrenceOf ("\n", false, false).toStdString(); };
        const auto tip = [&] (int x, int y) { ce->refreshNow(); return ui::helpFor (&ce->getContent(), { x, y }) + ui::helpFor (ce->getContent().getComponentAt (x, y), {}); };
        expect (keyTip (43), "Slot keys, C1 to G1"); expect (keyTip (59), "Chord keys, C2 to B2"); expect (keyTip (60), "Melody keys, C3 and up");
        CHECK (tip (900, 340).contains ("slots from C1 to G1, chords from C2 to B2 and melody from C3 up")); CHECK (tip (600, 380).contains ("from C3 up"));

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
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());   // sets saved before the option keep the old keys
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
                ++slots; CHECK (! s->bassArea().intersects (s->removeArea()) && ! s->bassArea().intersects (s->lengthArea()) && s->helpAt (s->bassArea().getCentre()) == help::bassGrip);
                CHECK (! s->isInterestedInDragSource ({ "bassslot:0", nullptr, {} }) && s->isInterestedInDragSource ({ "slot:0", nullptr, {} }));
            }
            if (auto* d = dynamic_cast<ui::Pad*> (c)) { ++pads; CHECK (! d->bassArea().intersects (d->addArea()) && d->helpAt (d->bassArea().getCentre()) == help::bassGrip); }
        }
        CHECK (handles == 2 && slots == 1 && pads == 21);
        for (auto* s : ce->getSketchpad().slots) CHECK (s->getWidth() > 0 && ! s->bassArea().intersects (s->lengthArea()));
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
        click ("Am", N::past); CHECK (pad.activeSlot == 1 && has ("F", N::option) && pad.cut.isVisible());
        click ("Dm", N::option); expect (path(), "C Am Dm G"); CHECK (p.getBeats (2) == 8);           // later chords and lengths stay
        click ("C", N::past); click ("G", N::ring); expect (path(), "G Am Dm G");
        click ("Am", N::option); CHECK (pad.activeSlot == 1); pad.cutAfter(); expect (path(), "G Am"); CHECK (p.getBeats (2) == 4 && ! pad.cut.isVisible());
        for (int i = 0; i < 12; ++i) { pad.moreIdeas(); CHECK (pad.nodes.size() > 8); }
        p.setSlot (0, {}); p.setSlot (1, {}); p.setSlot (5, diatonicChord (0,0,0,0)); p.setSlot (15, diatonicChord (0,0,3,0)); p.setBeats (15, 12);
        pad.select (15); CHECK (! pad.full && has ("C", N::past));
        p.setSlot (15, {}); pad.tick(); CHECK (pad.activeSlot == 5);             // its slot was emptied elsewhere
        p.setSlot (5, {}); for (int i = 1; i < 16; ++i) p.setSlot (i, diatonicChord (0,0,i % 3,0)); pad.select (15); CHECK (! pad.full && has ("+8", N::past));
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

    if (argc > 1)
    {
        ChordShaperProcessor p; const bool sketch = argc > 2 && juce::String (argv[2]) == "sketch"; p.setChoice ("type", argc > 3 ? 3 : 2); if (argc > 3 && ! sketch) { p.setChoice ("key", 6); p.setChoice ("scale", 2); p.setChoice ("smooth", 0); }
        if (argc == 3 && juce::String (argv[2]) == "16keys") p.setChoice ("slotkeys", 1);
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
        ce->refreshNow();
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); f.deleteFile(); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (img, s);
    }
    std::cout << checks << " checks, " << fails << " failed\n";
    return fails != 0;
}
