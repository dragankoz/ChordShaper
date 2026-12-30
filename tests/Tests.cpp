#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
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
        for (int n = zones::slotLow; n <= 84; ++n)
        {
            CHECK (! lit (n));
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
        for (bool melodyOpen : { false, true })
        {
            ce->showMelody (melodyOpen);
            for (auto* parent : { &content, static_cast<juce::Component*> (&ce->getMelodyPanel()) })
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
        std::cout << seen.size() << " different help texts\n"; CHECK (seen.size() >= 50);
        CHECK (std::size (help::types) == chordTypes().size());
        CHECK (std::size (help::voicings) == (size_t) p.params.getParameter ("voicing")->getAllValueStrings().size());
        CHECK (std::size (help::inversions) == (size_t) p.params.getParameter ("inversion")->getAllValueStrings().size());
        ce->setHelp (true); CHECK (p.showHelp);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        ChordShaperProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.showHelp);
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
        ChordShaperProcessor p; p.setChoice ("type", argc > 3 ? 3 : 2); if (argc > 3) { p.setChoice ("key", 6); p.setChoice ("scale", 2); p.setChoice ("smooth", 0); }
        p.prepareToPlay (44100, 512); p.loadProgression (argc > 3 ? 10 : 0); p.setBeats (1, 8); p.setBeats (2, 2);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer m, m0; p.preview = true; for (int i = 0; i < 200; ++i) p.processBlock (buf, m);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto* ce = static_cast<ChordShaperEditor*> (e.get());
        if (argc == 3)
        {
            Melody m; const int tune[] { 69, 72, 76, 74, 72, 71, 69, 67, 65, 69, 72, 71, 68, 71, 69, 69 };
            for (int i = 0; i < 32; ++i) m.notes.push_back ({ (double) i, i % 3 == 0 ? 0.5 : 0.95, tune[i % 16] });
            p.setMelody (m); ce->showMelody (true); ce->getMelodyPanel().melodyArrived(); ce->getMelodyPanel().choose (2);
            for (int i = 0; i < 100; ++i) p.processBlock (buf, m0);
        }
        ce->refreshNow();
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); f.deleteFile(); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (img, s);
    }
    std::cout << checks << " checks, " << fails << " failed\n";
    return fails != 0;
}
