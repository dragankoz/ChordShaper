#include "PluginEditor.h"

using namespace juce;

// The Rhythmpad screen. The example rhythms, and what each one plays, are in RhythmPresets.h and Rhythm.h.
namespace ui
{
static constexpr int stepSizes[] { 2, 4, 8, 16, 12 };
static String noteName (int n) { return MidiMessage::getMidiNoteName (n, true, true, 3); }
static double nowMs() { return Time::getMillisecondCounterHiRes(); }
template <int n> static StringArray listOf (const char* const (&texts)[n]) { return StringArray (texts, n); }

Rhythmpad::Rhythmpad (ChordShaperProcessor& p)
    : proc (p), mode ({ "Chords", "Arp" }, listOf (help::modes)), scope ({ "All chords", "" }, listOf (help::scopes)),
      sizes ({ "1/2", "1/4", "1/8", "1/16", "Triplet" }, { help::stepSize }), bars ({ "1 bar", "2 bars" }, { help::patternBars }),
      direction (listOf (theory::arpNames), listOf (help::directions)), octaves ({ "1", "2", "3" }, { help::octaves }), handle (p, false), bassHandle (p, true)
{
    setWantsKeyboardFocus (true);
    setOpaque (true);
    for (auto* c : { &mode, &scope, &sizes, &bars, &direction, &octaves }) addAndMakeVisible (c);
    const auto button = [this] (TextButton& b, const char* tip, std::function<void()> click) { b.setTooltip (tip); b.onClick = std::move (click); addAndMakeVisible (b); };
    mode.onPick = [this] (int i) { setMode (i == 1); };
    scope.onPick = [this] (int i) { setScope (i == 1); };
    sizes.onPick = [this] (int i) { const auto r = viewed(); if (stepSizes[i] != r.steps) change ([i] (auto& x) { theory::regrid (x, stepSizes[i], x.bars); }); };
    bars.onPick = [this] (int i) { if (i + 1 != viewed().bars) change ([i] (auto& x) { theory::regrid (x, x.steps, i + 1); }); };
    direction.onPick = [this] (int i) { change ([i] (auto& x) { if (i == theory::arpRandom && x.direction == i) ++x.seed; x.direction = i; x.edited = true; }); hear (true); };
    octaves.onPick = [this] (int i) { change ([i] (auto& x) { x.octaves = i + 1; x.edited = true; }); hear (true); };

    left.setButtonText (String::fromUTF8 ("\xe2\x80\xb9")); right.setButtonText (String::fromUTF8 ("\xe2\x80\xba"));
    button (dice, help::dice, [this] { random(); });
    button (shared, help::useShared, [this] { keep(); proc.useSharedRhythm (slot); one = false; refresh(); });
    button (left, help::nudge, [this] { change ([] (auto& x) { theory::nudge (x, -1); }); });
    button (right, help::nudge, [this] { change ([] (auto& x) { theory::nudge (x, 1); }); });
    button (undoButton, help::undo, [this] { undo(); });
    button (clear, help::clearRhythm, [this] { clearAll(); });
    button (play, help::play, [this] { proc.preview = ! proc.preview.load(); });
    button (sync, help::sync, nullptr);
    sync.setClickingTogglesState (true);
    syncAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "sync", sync);

    const auto slider = [this] (Slider& s, const char* tip, int low, std::function<void()> moving)
    {
        s.setSliderStyle (Slider::LinearHorizontal); s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        s.getProperties().set ("plain", true); s.setRange (low, 100, 1); s.setTooltip (tip); addAndMakeVisible (s);
        s.onDragStart = [this] { keep(); };
        s.onValueChange = std::move (moving);
    };
    slider (swing, help::swing, 0, [this] { change ([this] (auto& x) { x.swing = (int) swing.getValue(); x.edited = true; }, false); });
    slider (gate, help::gate, 10, [this] { change ([this] (auto& x) { x.gate = (int) gate.getValue(); x.held = x.held && x.gate == 100; x.edited = true; }, false); });

    addAndMakeVisible (listBar);
    listBar.setSingleStepSize (36);
    listBar.addListener (this);
    addAndMakeVisible (handle);
    addAndMakeVisible (bassHandle);
    for (int i = 0; i < proc.numSlots; ++i)
    {
        auto* s = slots.add (new Slot (proc, i, true));
        s->onSelect = [this, i] { select (i); };
        s->onRhythm = [this, i] { assign (i, carried); };
        s->openHelp = help::rhythmSlot; s->emptyHelp = help::rhythmEmpty;
        addAndMakeVisible (s);
    }
    refresh();
}

void Rhythmpad::resized()
{
    const auto place = [] (Component& c, int x, int y, int w, int h) { c.setBounds (x, y - top, w, h); };
    place (scope, 14, 82, 178, 32);      place (mode, 14, 116, 178, 32);  place (dice, 14, 152, 178, 32);
    place (listBar, 194, 190, 7, 249);   place (shared, 428, 70, 88, 32);
    place (sizes, 524, 70, 294, 32);     place (bars, 826, 70, 134, 32);
    place (direction, gridX, 110, 460, 32); place (octaves, 846, 110, 114, 32);
    place (swing, 262, 396, 130, 32);    place (gate, 530, 396, 130, 32);
    place (left, 768, 396, 36, 32);      place (right, 810, 396, 36, 32);  place (undoButton, 862, 396, 98, 32);
    place (play, 20, 450, 96, 44);       place (sync, 20, 498, 96, 44);
    place (clear, 810, 450, 150, 44);    place (handle, 810, 498, 73, 44); place (bassHandle, 887, 498, 73, 44);
    for (int i = 0; i < slots.size(); ++i) place (*slots[i], 124 + i % 8 * 85, i < 8 ? 450 : 498, 81, 44);
}

void Rhythmpad::visibilityChanged()
{
    if (hearing) { hearing = false; proc.stopAudition(); }
    dragLane = -1; dragLoud = false;
    if (! isVisible()) return;
    if (! proc.getSlot (slot).valid())
    {
        slot = 0;
        for (int i = proc.numSlots; --i >= 0;) if (proc.getSlot (i).valid()) slot = i;
        one = false;
    }
    refresh();
}

Rectangle<int> Rhythmpad::laneArea (int lane) const
{
    if (viewed().arp) return { gridX, lane == theory::chordLane ? 170 : 293, gridW, 28 };
    return lane == theory::chordLane ? Rectangle<int> (gridX, 134, gridW, 147) : Rectangle<int> (gridX, 285, gridW, 37);
}

std::vector<Rhythmpad::Row> Rhythmpad::rows() const
{
    const auto& g = theory::rhythmGenres()[(size_t) theory::rhythmGenreFor (theory::genres()[(size_t) proc.genre.load()].name)];
    std::vector<Row> v;
    const bool arp = viewed().arp;
    for (auto& r : proc.getRandoms (arp)) v.push_back ({ r.rhythm, (int) v.size(), r.locked });
    if (! arp) v.push_back ({ theory::heldRhythm() });
    for (auto& p : arp ? g.arps : g.chords) v.push_back ({ theory::makeRhythm (p) });
    return v;
}
int Rhythmpad::rowAt (Point<int> p) const
{
    if (! listSpace().contains (p)) return -1;
    const int row = (p.y - listSpace().getY() + scroll) / 36;
    return listArea (row).contains (p) && row < (int) rows().size() ? row : -1;
}
void Rhythmpad::scrollTo (int pixels)
{
    const int height = (int) rows().size() * 36 - 3, shown = listSpace().getHeight();
    scroll = jlimit (0, jmax (0, height - shown), pixels);
    listBar.setRangeLimits (0, jmax (height, shown), dontSendNotification);
    listBar.setCurrentRange (scroll, shown, dontSendNotification);
    repaint (listSpace().translated (0, -top));
}
void Rhythmpad::showCurrent()
{
    const auto list = rows();
    const String name (viewed().name);
    for (int i = 0; i < (int) list.size(); ++i)
        if (name == list[(size_t) i].rhythm.name)
        {
            const auto area = listArea (i), space = listSpace();
            if (area.getY() < space.getY()) scrollTo (i * 36);
            if (area.getBottom() > space.getBottom()) scrollTo (i * 36 + 33 - space.getHeight());
            return;
        }
}
void Rhythmpad::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (e.getPosition().x < 204) scrollTo (scroll - roundToInt (w.deltaY * (w.isReversed ? -180.0f : 180.0f)));
}

//============================================================================== changing it
void Rhythmpad::keep()
{
    Snapshot s { proc.getRhythm (proc.allSlots), {}, {}, one, slot };
    for (int i = 0; i < proc.numSlots; ++i) { s.has[(size_t) i] = proc.hasOwnRhythm (i); s.own[(size_t) i] = proc.getRhythm (i); }
    past.push_back (s);
    if (past.size() > 30) past.erase (past.begin());
}
void Rhythmpad::undo()
{
    if (past.empty()) return;
    const auto s = past.back();
    past.pop_back();
    proc.setRhythm (proc.allSlots, s.shared);
    for (int i = 0; i < proc.numSlots; ++i)
        if (s.has[(size_t) i] && proc.getSlot (i).valid()) proc.setRhythm (i, s.own[(size_t) i]); else proc.useSharedRhythm (i);
    slot = s.slot; one = s.one && proc.getSlot (slot).valid();
    refresh();
}
void Rhythmpad::store (const theory::Rhythm& r) { keep(); proc.setRhythm (target(), r); refresh(); }
void Rhythmpad::pick (int row)
{
    const auto list = rows();
    if (row >= 0 && row < (int) list.size()) { store (list[(size_t) row].rhythm); hear (true); }
}
void Rhythmpad::assign (int i, const theory::Rhythm& r)
{
    if (! proc.getSlot (i).valid()) return;
    keep();
    proc.setRhythm (i, r);
    slot = i; one = true;
    refresh();
    hear (true);
}
void Rhythmpad::random()
{
    auto r = theory::randomRhythm (viewed(), rng);
    if (! proc.canAddRandom (r.arp)) return;
    proc.addRandom (r);
    store (r);
    scrollTo (0);
    hear (true);
}
void Rhythmpad::setMode (bool arp)
{
    const auto r = viewed();
    if (arp == r.arp) return;
    scrollTo (0);
    if (arp && r.held)                                             // there is no rhythm to keep, so start from an example
        store (theory::makeRhythm (theory::rhythmGenres()[(size_t) theory::rhythmGenreFor (theory::genres()[(size_t) proc.genre.load()].name)].arps.front()));
    else change ([arp] (auto& x)
    {
        // Both lists have a Random 1, so one that changes sides says so in its name.
        const String name (x.name), to (arp ? " as arp" : " as chords"), back (arp ? " as chords" : " as arp");
        if (name.startsWith ("Random ")) x.setName ((name.endsWith (back) ? name.dropLastCharacters (back.length()) : name + to).toStdString());
        x.arp = arp; x.held = false; x.edited = true;
    });
    hear (true);
}
void Rhythmpad::setScope (bool only) { one = only && proc.getSlot (slot).valid(); refresh(); showCurrent(); }
void Rhythmpad::select (int i) { slot = i; one = proc.hasOwnRhythm (i); refresh(); showCurrent(); hear (true); }
void Rhythmpad::removeSelected()
{
    if (! proc.getSlot (slot).valid()) return;
    if (hearing) { hearing = false; proc.stopAudition(); }
    proc.setSlot (slot, {});
    one = false;
    refresh();
}
void Rhythmpad::clearAll()
{
    keep();
    proc.setRhythm (proc.allSlots, theory::heldRhythm());
    for (int i = 0; i < proc.numSlots; ++i) proc.useSharedRhythm (i);
    one = false;
    refresh();
}

// Plays the selected chord: one bar of its rhythm, or a short tap. Not while everything is playing already.
void Rhythmpad::hear (bool wholeBar)
{
    if (proc.preview || (proc.hostRunning && proc.choice ("sync") != 0) || ! proc.getSlot (slot).valid()) return;
    proc.auditionSlot (slot, wholeBar);
    hearing = true;
    hearUntil = nowMs() + (wholeBar ? proc.getBeatsPerBar() * 60000.0 / proc.getBpm() - 20 : 220);
}

void Rhythmpad::refresh()
{
    const auto r = viewed();
    mode.show (r.arp ? 1 : 0);
    const auto c = proc.getSlot (slot);
    const auto name = c.valid() ? String::fromUTF8 (theory::chordName (c).c_str()) : String ("one chord");
    if (scope.options[1] != "Only " + name) { scope.options.set (1, "Only " + name); scope.repaint(); }
    scope.show (one ? 1 : 0);
    for (int i = 0; i < numElementsInArray (stepSizes); ++i) if (stepSizes[i] == r.steps) sizes.show (i);
    bars.show (r.bars - 1);
    direction.show (r.direction); octaves.show (r.octaves - 1);
    direction.setVisible (r.arp); octaves.setVisible (r.arp);
    shared.setVisible (one && proc.hasOwnRhythm (slot));
    swing.setValue (r.swing, dontSendNotification); swing.setEnabled (r.steps == 16);
    gate.setValue (r.gate, dontSendNotification);
    const bool room = proc.canAddRandom (r.arp);
    dice.setEnabled (room);
    dice.setButtonText (room ? "Random" : "Unlock one for more");
    listBar.setColour (ScrollBar::thumbColourId, now.dim.withAlpha (0.6f));
    scrollTo (scroll);
    undoButton.setEnabled (! past.empty());
    for (int i = 0; i < slots.size(); ++i) { slots[i]->selected = i == slot; slots[i]->repaint(); }
    repaint();
}

void Rhythmpad::tick()
{
    if (hearing && (nowMs() > hearUntil || proc.preview)) { hearing = false; proc.stopAudition(); }
    if (one && ! proc.getSlot (slot).valid()) one = false;

    const auto r = viewed();
    const int playing = proc.rhythmSlot.load();
    const bool shown = playing >= 0 && proc.rhythmOn() && (one && proc.hasOwnRhythm (slot) ? playing == slot : ! proc.hasOwnRhythm (playing));
    const int now = shown ? theory::stepAt (r, proc.rhythmBeat.load(), proc.getBeatsPerBar()) : -1;
    String state;                                                  // everything else this screen depends on
    if (listGenre != proc.genre) { listGenre = proc.genre; scrollTo (0); }
    state << proc.randomVersion.load() << " " << listGenre << " " << proc.playingSlot.load() << " " << proc.getBeatsPerBar() << " " << (int) proc.rhythmOn() << " " << proc.choice ("bass") << " " << proc.choice ("voicing") << " " << proc.choice ("octave") << " " << proc.choice ("inversion") << proc.choice ("smooth");
    for (int i = 0; i < proc.numSlots; ++i) state << " " << (int64) proc.getSlot (i).pack() << (proc.hasOwnRhythm (i) ? "*" : ":") << proc.getBeats (i);
    if (! (r == last) || state != lastState) { last = r; lastState = state; step = now; refresh(); }
    else if (now != step) { step = now; repaint (gridX, 100 - top, gridW, 285); }

    play.setButtonText (proc.preview ? "Stop" : "Play");
    play.setToggleState (proc.preview, dontSendNotification);
}

//============================================================================== the mouse
void Rhythmpad::mouseDown (const MouseEvent& e)
{
    const auto p = e.getPosition().translated (0, top);
    pressedRow = -1;
    if (const int row = rowAt (p); row >= 0)
    {
        const auto x = rows()[(size_t) row];
        if (x.random >= 0 && lockArea (row).contains (p)) { proc.lockRandom (viewed().arp, x.random, ! x.locked); refresh(); return; }
        pressedRow = row; carried = x.rhythm;                      // used when the button comes up, unless it is dragged to a chord
        return;
    }
    if (loudArea().contains (p)) { keep(); dragLoud = true; setLoud (p); return; }
    for (int lane = 0; lane < theory::numLanes; ++lane)
        if (laneArea (lane).contains (p))
        {
            keep();
            const int at = stepAt (p.x), note = viewed().noteAt (lane, at);
            dragLane = lane; onNote = note >= 0; moved = false; dragStart = onNote ? note : at;
            if (! onNote) { change ([&] (auto& x) { theory::addNote (x, lane, at); }, false); hear (false); }
            before = viewed();
        }
}
void Rhythmpad::mouseDrag (const MouseEvent& e)
{
    const auto p = e.getPosition().translated (0, top);
    if (dragLoud) { setLoud (p); return; }
    if (pressedRow >= 0 && e.getDistanceFromDragStart() > 8)
    {
        const auto area = listArea (pressedRow).getIntersection (listSpace()).translated (0, -top);
        pressedRow = -1;
        if (auto* c = DragAndDropContainer::findParentDragContainerFor (this); c != nullptr && isShowing() && ! c->isDragAndDropActive())
            c->startDragging ("rhythm", this, ScaledImage (createComponentSnapshot (area)));
        return;
    }
    if (dragLane < 0) return;
    const int at = stepAt (p.x);
    if (! moved && (at == stepAt (e.getMouseDownX()) || at < dragStart)) return;
    moved = true;
    auto r = before;                                               // from the start each time, so dragging back lets go of notes again
    theory::tieTo (r, dragLane, dragStart, jmax (at, dragStart));
    if (! (r == viewed())) { proc.setRhythm (target(), r); refresh(); }
}
void Rhythmpad::mouseUp (const MouseEvent&)
{
    if (pressedRow >= 0) { const int row = pressedRow; pressedRow = -1; pick (row); return; }
    if (dragLane >= 0 && onNote && ! moved) change ([this] (auto& x) { theory::removeNote (x, dragLane, dragStart); }, false);
    dragLane = -1; dragLoud = false;
}
void Rhythmpad::mouseMove (const MouseEvent& e)
{
    const int now = rowAt (e.getPosition().translated (0, top));
    setMouseCursor (now >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    if (now != hover) { hover = now; repaint (listSpace().translated (0, -top)); }
}
void Rhythmpad::setLoud (Point<int> p)
{
    const int at = stepAt (p.x), value = jlimit (10, 100, 100 * (loudArea().getBottom() - p.y) / loudArea().getHeight());
    change ([&] (auto& x) { x.loud[(size_t) at] = (uint8) value; x.held = false; x.edited = true; }, false);
}

String Rhythmpad::helpAt (Point<int> at) const
{
    const auto p = at.translated (0, top);
    if (const int i = rowAt (p); i >= 0)
    {
        const auto x = rows()[(size_t) i];
        if (x.random >= 0 && lockArea (i).contains (p)) return x.locked ? help::unlock : help::lock;
        return x.rhythm.held ? String (help::heldExample) : String (x.rhythm.name) + (x.random >= 0 ? help::madeRandom : help::example);
    }
    if (p.x < 204 && p.y < 116) return help::scopes[one ? 1 : 0];
    const auto row = [&p] (Rectangle<int> r) { return p.y >= r.getY() - 2 && p.y <= r.getBottom() + 2 && p.x >= 206; };
    if (row (loudArea())) return help::loudness;
    if (row (laneArea (theory::chordLane))) return viewed().arp ? help::arpRow : help::chordRow;
    if (row (laneArea (theory::bassLane))) return help::bassRow;
    if (viewed().arp && p.x >= 206 && p.y > 198 && p.y < 291) return help::arpNotes;
    if (viewed().arp && p.y >= 110 && p.y < 142 && p.x >= 206) return p.x < gridX ? help::directions[0] : help::octaves;
    if (p.y >= 396 && p.y < 428 && p.x >= 206) return p.x < 440 ? help::swing : p.x < 712 ? help::gate : help::nudge;
    return help::rhythmpad;
}

//============================================================================== drawing
// A small picture of a rhythm for the list, w wide and 8 high.
static void drawSmall (Graphics& g, const theory::Rhythm& r, float x0, float y0, float w)
{
    const float cell = w / (float) r.total();
    const auto box = [&] (float x, float y, float bw, float h) { g.fillRect (x0 + x, y0 + y, bw, h); };
    int count = 0;
    for (int i = 0; i < r.total(); ++i)
    {
        const int from = r.noteAt (theory::chordLane, i), n = r.hits[theory::chordLane][(size_t) i];
        const float x = (float) i * cell;
        if (r.arp)
        {
            if (n > 0) box (x, 6.0f - 6.0f * (float) theory::arpNote ({ 0, 3, 5, 7 }, r, count++) / (float) (7 + 12 * (r.octaves - 1)), jmax (1.5f, (float) n * cell - 1.5f), 2.4f);
        }
        else if (from < 0) box (x, 4, 1.5f, 1);
        else if (n > 0) { box (x, 0, jmax (1.5f, cell - 1.5f), 8); if (n > 1) box (x + cell - 1.5f, 2, (float) (n - 1) * cell, 4); }
    }
}

void Rhythmpad::paint (Graphics& g)
{
    g.fillAll (now.gap);
    g.setOrigin (0, -top);
    g.setColour (now.ground);
    g.fillRect (4, 62, 198, 380); g.fillRect (206, 62, getWidth() - 210, 380); g.fillRect (4, 446, getWidth() - 8, 100);

    const auto r = viewed();
    const int total = r.total();
    const auto chord = proc.getSlot (slot);
    const auto notes = proc.slotNotes (slot);
    const float cell = (float) gridW / (float) total;

    // The rhythm in use and which chords it plays on, then the list
    g.setColour (now.text); g.setFont (font (17.0f, true));
    g.drawFittedText (r.name, 220, 66, 200, 22, Justification::centredLeft, 1, 0.7f);
    int others = 0;
    for (int i = 0; i < proc.numSlots; ++i) others += proc.getSlot (i).valid() && proc.hasOwnRhythm (i) ? 1 : 0;
    const auto chordText = String::fromUTF8 (theory::chordName (chord).c_str());
    String about = ! one ? "Plays on all chords" + (others > 0 ? " but " + String (others) : String()) : proc.hasOwnRhythm (slot) ? "Plays only on " + chordText : chordText + " uses the shared one";
    if (r.edited) about << ", edited";
    g.setColour (now.dim); g.setFont (font (14.0f));
    g.drawFittedText (about, 220, 87, 200, 18, Justification::centredLeft, 1, 0.7f);

    g.drawText ("Use this rhythm on", 16, 64, 176, 18, Justification::centredLeft, false);

    const auto list = rows();
    g.saveState();
    g.reduceClipRegion (listSpace());
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& x = list[(size_t) i].rhythm;
        const bool made = list[(size_t) i].random >= 0, locked = list[(size_t) i].locked;
        const auto area = listArea (i);
        if (! area.intersects (listSpace())) continue;
        const bool on = String (x.name) == r.name;
        drawBox (g, area.toFloat(), on ? now.accent : i == hover ? now.hover : now.well);
        g.setColour (on ? now.onAccent : now.text); g.setFont (font (14.5f));
        g.drawText (x.name, area.getX() + 11, area.getY() + 2, 160, 18, Justification::centredLeft, false);
        g.setColour (on ? now.onAccent : lineColour (x.held ? stable : moving));
        drawSmall (g, x, (float) area.getX() + 11, (float) area.getY() + 21, made ? 134.0f : 156.0f);
        if (made)
        {
            const auto body = lockArea (i).toFloat().withSizeKeepingCentre (12, 9).translated (0, 3);
            g.setColour ((on ? now.onAccent : now.text).withAlpha (locked ? 1.0f : 0.45f));
            Path hoop;
            hoop.startNewSubPath (body.getX() + 2.5f, body.getY());
            hoop.lineTo (body.getX() + 2.5f, body.getY() - 3); hoop.addArc (body.getX() + 2.5f, body.getY() - 6.5f, 7, 7, -MathConstants<float>::halfPi, MathConstants<float>::halfPi);
            if (locked) hoop.lineTo (body.getRight() - 2.5f, body.getY());
            g.strokePath (hoop, PathStrokeType (1.6f));
            if (locked) g.fillRect (body); else g.drawRect (body, 1.4f);
        }
    }
    g.restoreState();

    // The grid
    const auto label = [&g] (const String& t, int y, int h, Colour c, float size = 14.0f, bool bold = false)
        { g.setColour (c); g.setFont (font (size, bold)); g.drawFittedText (t, 212, y, 86, h, Justification::centredRight, 1, 0.7f); };
    const auto cells = [&] (Rectangle<int> area)
    {
        for (int i = 0; i < total; ++i)
        {
            const Rectangle<float> c ((float) area.getX() + (float) i * cell, (float) area.getY(), cell, (float) area.getHeight());
            g.setColour (i == step ? now.cellA.interpolatedWith (now.accent, 0.3f) : i * 4 / r.steps % 2 ? now.cellB : now.cellA); g.fillRect (c);
            g.setColour (now.frame.withAlpha (i * 4 % r.steps == 0 ? 0.7f : 0.25f)); g.fillRect (c.withWidth (1));
        }
        g.setColour (now.frame); g.drawRect (area);
    };
    const int rulerY = r.arp ? 148 : 112;
    g.setColour (now.dim); g.setFont (font (13.0f));
    for (int b = 0; b < 4 * r.bars; ++b)
        g.drawText (r.bars > 1 ? String (b / 4 + 1) + "." + String (b % 4 + 1) : "Beat " + String (b + 1), gridX + b * gridW / (4 * r.bars) + 2, rulerY, 60, 20, Justification::centredLeft, false);

    for (int lane = 0; lane < theory::numLanes; ++lane)
    {
        const auto area = laneArea (lane);
        const bool bass = lane == theory::bassLane, silent = bass && chord.valid() && notes.bass.empty();
        cells (area);
        for (int i = 0; i < total; ++i)
            if (const int n = r.hits[(size_t) lane][(size_t) i])
            {
                const bool on = step >= i && step < i + n;
                const auto note = Rectangle<float> ((float) gridX + (float) i * cell, (float) area.getY(), (float) n * cell + (i + n < total ? 1.0f : 0.0f), (float) area.getHeight());
                drawBox (g, note, now.cellA);
                g.setColour ((on ? now.accent : bass ? tense : r.arp ? moving : stable).withMultipliedAlpha ((on ? 1.0f : 0.45f + 0.0055f * (float) r.loud[(size_t) i]) * (silent ? 0.3f : 1.0f)));
                g.fillRect (note.reduced (1));
                g.setColour (ink.withAlpha (0.3f));
                for (int k = 1; k < n; ++k) g.fillRect (note.getX() + (float) k * cell, note.getY() + 1, 1.0f, note.getHeight() - 2);
            }
        if (bass) label (silent ? String ("Bass is off") : notes.bass.empty() ? String ("Bass") : "Bass " + noteName (notes.bass[0]), area.getY(), area.getHeight(), now.text);
        else if (r.arp) label ("Steps", area.getY(), area.getHeight(), now.text);
        else
        {
            label ("Whole chord", area.getY() + 2, 20, now.text);
            for (int i = 0; i < jmin (7, (int) notes.chord.size()); ++i)
                label (noteName (notes.chord[notes.chord.size() - 1 - (size_t) i]), area.getY() + 24 + i * 17, 17, now.dim, 13.0f);
        }
    }

    if (r.arp)                                                     // what it plays over the chosen chord
    {
        const auto tones = chord.valid() ? notes.chord : theory::Notes { 60, 64, 67 };
        const Rectangle<int> area (gridX, 201, gridW, 88);
        cells (area);
        const int low = tones.front(), high = tones.back() + 12 * (r.octaves - 1);
        label (noteName (high), area.getY() + 1, 16, now.dim, 13.0f); label (noteName (low), area.getBottom() - 17, 16, now.dim, 13.0f);
        std::vector<theory::RhythmEvent> events;
        const int perBar = proc.getBeatsPerBar();
        theory::rhythmEvents (r, one || ! chord.valid() ? 0.0 : proc.rhythmPhase (slot), r.bars * perBar, perBar, tones, 0, events);
        for (auto& e : events)
        {
            if (e.lane != theory::chordLane) continue;
            const bool on = step >= e.step && step < e.step + e.span;
            const float w = (float) jmin (e.span, total - e.step) * cell + (e.step + e.span < total ? 1.0f : 0.0f);
            const auto note = Rectangle<float> ((float) gridX + (float) e.step * cell, (float) area.getY() + 2 + 69.0f * (1.0f - (float) (e.note - low) / (float) jmax (1, high - low)), w, 15);
            drawBox (g, note, on ? now.accent : moving);
            if (w > 26) { g.setColour (on ? now.onAccent : ink); g.setFont (font (12.5f)); g.drawFittedText (noteName (e.note), note.reduced (3, 0).toNearestInt(), Justification::centredLeft, 1, 0.8f); }
        }
        g.setColour (now.text); g.setFont (font (14.0f));
        g.drawText ("Direction", 212, 110, 86, 32, Justification::centredRight, false);
        g.drawText ("Octaves", 774, 110, 64, 32, Justification::centredRight, false);
    }

    const auto loud = loudArea();
    cells (loud);
    label ("Loudness", loud.getY(), loud.getHeight(), now.text);
    for (int i = 0; i < total; ++i)
    {
        const bool used = r.hits[0][(size_t) i] > 0 || r.hits[1][(size_t) i] > 0;
        const float h = (float) (loud.getHeight() * r.loud[(size_t) i]) * 0.01f;
        g.setColour (! used ? now.dim.withAlpha (0.25f) : i == step ? now.accent : now.dim.withAlpha (0.8f));
        g.fillRect ((float) gridX + (float) i * cell + 2, (float) loud.getBottom() - h, cell - 3, h - 1);
    }

    // The row under it
    g.setColour (now.text); g.setFont (font (15.0f));
    g.drawText ("Swing", 212, 396, 46, 32, Justification::centredLeft, false);
    g.drawText ("Note length", 446, 396, 80, 32, Justification::centredLeft, false);
    g.drawText ("Nudge", 716, 396, 48, 32, Justification::centredLeft, false);
    g.setColour (now.dim);
    g.drawText (r.steps == 16 ? String (r.swing) + "%" : "Off", 398, 396, 44, 32, Justification::centredLeft, false);
    g.drawText (String (r.gate) + "%", 666, 396, 46, 32, Justification::centredLeft, false);

    const bool empty = ! handle.ready();
    if (! proc.rhythmOn() || empty)
    {
        if (! proc.rhythmOn()) { g.setColour (now.ground.withAlpha (0.55f)); g.fillRect (gridX, rulerY, gridW, loud.getBottom() - rulerY); }
        const Rectangle<int> note (gridX + gridW / 2 - 220, r.arp ? 226 : 188, 440, 36);
        drawBox (g, note.toFloat(), now.well);
        g.setColour (lineColour (moving)); g.drawRect (note.toFloat(), 1.5f);
        g.setColour (now.text); g.setFont (font (15.0f));
        g.drawText (empty ? "Add chords in ChordShaper or ProgressionShaper first." : "Rhythm is off. Chords are held, and your rhythms are kept.", note, Justification::centred, false);
    }
}
} // namespace ui
