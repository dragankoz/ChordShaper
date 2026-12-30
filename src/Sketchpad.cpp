#include "PluginEditor.h"

using namespace juce;

// The Sketchpad screen. The chords it offers and the order they come in are in Sketch.h.
namespace ui
{
static constexpr float middle = 253, rowStep = 30;        // the line the open chord sits on, and the gap between option rows
static constexpr double moveMs = 340, hoverMs = 220, hearMs = 1100;
static String nameOf (const theory::Chord& c) { return String (theory::chordName (c)); }
static Rectangle<float> around (float x, float w, float h) { return { x - w / 2, middle - h / 2, w, h }; }

Sketchpad::Sketchpad (ChordShaperProcessor& p) : proc (p), handle (p, false), bassHandle (p, true)
{
    setOpaque (true); setWantsKeyboardFocus (true);
    for (auto* b : { &more, &cut, &play, &sync, &clear }) addAndMakeVisible (b);
    addAndMakeVisible (handle);
    addAndMakeVisible (bassHandle);
    for (int i = 0; i < proc.numSlots; ++i)
    {
        auto* s = slots.add (new Slot (proc, i, true));
        s->onSelect = [this, i] { select (i); };
        addAndMakeVisible (s);
    }
    more.setTooltip (help::sketchMore);  more.onClick = [this] { moreIdeas(); };
    cut.setTooltip (help::sketchCut);    cut.onClick = [this] { cutAfter(); };
    clear.setTooltip (help::clear);      clear.onClick = [this] { clearAll(); };
    play.setTooltip (help::play);
    play.onClick = [this] { if (! proc.preview) keepStart(); proc.preview = ! proc.preview.load(); };
    sync.setTooltip (help::sync);
    sync.setClickingTogglesState (true);
    syncAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "sync", sync);
}

void Sketchpad::resized()
{
    play.setBounds (20, 450 - top, 96, 44);   sync.setBounds (20, 498 - top, 96, 44);
    clear.setBounds (810, 450 - top, 150, 44); handle.setBounds (810, 498 - top, 73, 44); bassHandle.setBounds (887, 498 - top, 73, 44);
    for (int i = 0; i < slots.size(); ++i) slots[i]->setBounds (124 + i % 8 * 85, (i < 8 ? 450 : 498) - top, 81, 44);
}

void Sketchpad::visibilityChanged()
{
    if (hearing) { hearing = false; proc.stopAudition(); }
    held = false; hover = -1;
    if (! isVisible()) { stopTimer(); return; }
    const auto used = filled();
    page = 0;
    if (activeSlot < 0 || ! proc.getSlot (activeSlot).valid()) activeSlot = used.empty() ? -1 : used.back();
    if ((int) used.size() == proc.numSlots && activeSlot == used.back()) activeSlot = used.front();   // nothing can follow the last of 16
    rebuild();
    moveIn (activeAt);
}

//============================================================================== the slots
std::vector<int> Sketchpad::filled() const
{
    std::vector<int> v;
    for (int i = 0; i < proc.numSlots; ++i) if (proc.getSlot (i).valid()) v.push_back (i);
    return v;
}
int Sketchpad::activePosition (const std::vector<int>& used) const
{
    int at = 0;                                           // if its slot was emptied, the chord before it takes over
    for (int i = 0; i < (int) used.size(); ++i) if (used[(size_t) i] <= activeSlot) at = i;
    return at;
}
void Sketchpad::keepStart()
{
    if (! filled().empty()) return;
    proc.setSlot (0, theory::sketchStart (proc.sketchSettings()));
    proc.setBeats (0, proc.getBeatsPerBar());
    activeSlot = 0;
}
void Sketchpad::select (int slot)
{
    if (! proc.getSlot (slot).valid()) return;
    activeSlot = slot; page = 0;
    hear (proc.getSlot (slot));
    rebuild();
    moveIn (activeAt);
}
void Sketchpad::removeSelected()
{
    if (! proc.getSlot (activeSlot).valid()) return;                 // the chord before it opens instead
    if (hearing) { hearing = false; proc.stopAudition(); }
    proc.setSlot (activeSlot, {});
    page = 0;
    rebuild();
    moveIn (activeAt);
}
void Sketchpad::moreIdeas() { ++page; rebuild(); moveIn (activeAt); }
void Sketchpad::cutAfter()
{
    const auto used = filled();
    for (int i = activePosition (used) + 1; i < (int) used.size(); ++i) { proc.setSlot (used[(size_t) i], {}); proc.setBeats (used[(size_t) i], proc.getBeatsPerBar()); }
    rebuild();
}
void Sketchpad::clearAll()
{
    for (int i = 0; i < proc.numSlots; ++i) { proc.setSlot (i, {}); proc.setBeats (i, proc.getBeatsPerBar()); }
    activeSlot = -1; page = 0;
    rebuild();
    moveIn (activeAt);
}
void Sketchpad::setGenre (int g)
{
    if (g == proc.genre || ! isPositiveAndBelow (g, (int) theory::genres().size())) return;
    const auto used = filled();
    proc.genre = g; page = 0;
    // Nothing but a first chord yet: start again in the genre's usual scale. Otherwise the chords are left alone.
    if (used.size() <= 1 && g > 0)
    {
        const int home = theory::genres()[(size_t) g].home;
        if (theory::scaleFamily (proc.choice ("scale")) != home) proc.setChoice ("scale", home);
        if (used.size() == 1) proc.setSlot (used[0], theory::sketchStart (proc.sketchSettings()));
    }
    proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
    rebuild();
    moveIn (activeAt);
}

void Sketchpad::press (const Node& pressed)
{
    const Node n = pressed;                               // rebuilding replaces the list it lives in
    if (n.kind == Node::active) { keepStart(); hear (n.chord); rebuild(); return; }
    if (n.fold) { select (n.slot); return; }              // "+3" opens the trail further back
    if (n.kind == Node::ring)
    {
        const auto used = filled();
        const int slot = used.empty() ? 0 : used[0];
        if (used.empty()) proc.setBeats (slot, proc.getBeatsPerBar());
        proc.setSlot (slot, n.chord);
        select (slot);
        return;
    }

    keepStart();                                          // an option, or an earlier chord to use again: it comes next
    auto used = filled();
    const int at = activePosition (used);
    int slot = at + 1 < (int) used.size() ? used[(size_t) at + 1] : used[(size_t) at] + 1;
    if (slot >= proc.numSlots)                            // the last slot is taken but there are gaps before it: close them up
    {
        if ((int) used.size() >= proc.numSlots) return;
        for (int i = 0; i < (int) used.size(); ++i)
        {
            const int from = used[(size_t) i];
            if (from == i) continue;
            proc.setBeats (i, proc.getBeats (from)); proc.setSlot (i, proc.getSlot (from)); proc.setSlot (from, {});
        }
        slot = (int) used.size();
    }
    if (! proc.getSlot (slot).valid()) proc.setBeats (slot, proc.getBeatsPerBar());
    if (! n.chosen) proc.setSlot (slot, n.chord);
    activeSlot = slot; page = 0;
    hear (n.chord);
    const auto from = n.area.getCentre();
    rebuild();
    moveIn (from);
}

// A picked chord plays for a moment. While the progression plays, it is heard when its turn comes instead.
void Sketchpad::hear (const theory::Chord& c)
{
    if (proc.playingSlot < 0) preview (c);
    else if (hearing) { hearing = false; proc.stopAudition(); }       // the first click of the double click
}
// A clicked chord always plays, over the progression too, like the pads on the main screen.
void Sketchpad::preview (const theory::Chord& c)
{
    proc.audition (c);
    hearing = true;
    hearUntil = Time::getMillisecondCounterHiRes() + hearMs;
}

//============================================================================== mouse
const Sketchpad::Node* Sketchpad::nodeAt (Point<int> p) const
{
    const auto at = p.toFloat().translated (0, (float) top);
    for (auto& n : nodes) if (n.area.contains (at)) return &n;
    for (auto& n : nodes)                                 // the words beside an option belong to it too
        if (n.kind == Node::option && Rectangle<float> (n.area.getRight(), n.area.getCentreY() - 9, 110, 18).contains (at)) return &n;
    return nullptr;
}
void Sketchpad::mouseDown (const MouseEvent& e)
{
    if (const auto* n = nodeAt (e.getPosition()))
    {
        held = true; hoverSince = 0;
        if (e.getNumberOfClicks() == 2) press (*n);
        else if (e.getNumberOfClicks() < 2) preview (n->chord);          // a third quick click would land on whatever just moved in
    }
}
void Sketchpad::mouseMove (const MouseEvent& e)
{
    const auto* n = nodeAt (e.getPosition());
    const int now = n == nullptr ? -1 : (int) (n - nodes.data());
    if (now == hover) return;
    hover = now;
    hoverSince = Time::getMillisecondCounterHiRes();
    setMouseCursor (n != nullptr ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    repaint();
}
void Sketchpad::mouseExit (const MouseEvent&) { hover = -1; hoverSince = 0; repaint(); }

String Sketchpad::helpAt (Point<int> p) const
{
    const auto* n = nodeAt (p);
    if (n == nullptr) return help::sketchStage;
    if (n->kind == Node::ring) return help::sketchRing;
    return n->name + (n->kind == Node::option ? (n->chosen ? help::sketchChosen : help::sketchOption) : n->fold ? help::sketchFold : n->kind == Node::past ? help::sketchPast : help::sketchActive);
}

//============================================================================== keeping up to date
uint64 Sketchpad::stateHash() const
{
    uint64 h = 1469598103934665603ull;
    const auto add = [&h] (uint64 v) { h = (h ^ v) * 1099511628211ull; };
    for (int i = 0; i < proc.numSlots; ++i) add (proc.getSlot (i).pack() * (proc.getSlot (i).valid() ? 1u : 0u));
    const auto s = proc.sketchSettings();
    for (int v : { s.key, s.scale, s.type, s.genre, activeSlot, page }) add ((uint64) (v + 1));
    return h;
}
void Sketchpad::tick()
{
    const double now = Time::getMillisecondCounterHiRes();
    if (stateHash() != lastHash) rebuild();               // a new key, a drag between slots, a loaded set
    if (hover >= 0 && hover < (int) nodes.size() && hoverSince > 0 && now - hoverSince > hoverMs)
    {
        hoverSince = 0;
        if (! proc.hostRunning && proc.playingSlot < 0) preview (nodes[(size_t) hover].chord);   // never over the progression or Live
    }
    if (hearing && ! held && now > hearUntil) { hearing = false; proc.stopAudition(); }

    const int playing = proc.playingSlot.load();
    if (playing != lastPlaying) { lastPlaying = playing; repaint(); }
    const int used = (int) filled().size();
    clear.setEnabled (used > 0);
    play.setButtonText (proc.preview ? "Stop" : "Play");
    play.setToggleState (proc.preview, dontSendNotification);
}
void Sketchpad::moveIn (Point<float> from)
{
    cameFrom = from;
    moveStart = Time::getMillisecondCounterHiRes();
    startTimerHz (60);
    repaint();
}
void Sketchpad::timerCallback()
{
    if (Time::getMillisecondCounterHiRes() - moveStart >= moveMs) stopTimer();
    repaint();
}

//============================================================================== where everything goes
void Sketchpad::rebuild()
{
    lastHash = 0;
    nodes.clear();
    hover = -1; hoverSince = 0;
    const auto settings = proc.sketchSettings();
    const auto pool = theory::sketchPool (settings.scale);
    const auto used = filled();
    const int at = activePosition (used), count = (int) used.size(), later = jmax (0, count - at - 1);
    activeSlot = used.empty() ? -1 : used[(size_t) at];
    std::vector<theory::Chord> path;
    for (int i : used) path.push_back (proc.getSlot (i));
    if (path.empty()) path.push_back (theory::sketchStart (settings));
    const auto next = later > 0 ? path[(size_t) at + 1] : theory::Chord();

    const auto look = [&] (Node& n, const theory::Chord& c, const theory::SketchChord& info)
    {
        n.chord = c; n.name = nameOf (c); n.solid = info.inKey;
        n.colour = info.to >= 0 ? tense : degreeColour (info.degree);
    };

    // The trail: earlier chords shrink the further back they are. Past seven, the oldest fold into one "+N" box.
    const int folded = at > 7 ? at - 6 : 0, first = jmax (0, folded - 1);
    const float gap = at - first + 1 > 6 ? 10.0f : 14.0f;
    float x = 20;
    ringOn = at == 0;
    for (int i = first; i <= at; ++i)
    {
        Node n {};
        n.kind = i == at ? Node::active : Node::past;
        n.slot = used.empty() ? -1 : used[(size_t) i];
        look (n, path[(size_t) i], theory::identifyChord (path[(size_t) i], pool, settings));
        n.fold = folded > 0 && i == folded - 1;
        static const float sizes[] { 84, 44, 38, 35, 34 };
        const float d = sizes[jmin (4, at - i)];
        if (n.fold) { n.name = "+" + String (folded); n.solid = false; }
        const int length = n.name.length();
        const float w = i < at && length > 4 ? d + 12 : d;
        n.size = i == at ? (length > 5 ? 19.0f : length > 4 ? 21.0f : 26.0f) : length < 6 ? 13.0f : 11.0f;
        n.area = around (ringOn ? 150.0f : x + w / 2, w, i == at ? 46.0f : 27.0f);
        if (i == first) spineFrom = n.area.getCentreX();
        if (i == at) activeAt = n.area.getCentre();
        x += w + gap;
        nodes.push_back (n);
    }

    const float ax = activeAt.x;
    if (ringOn)
    {
        const auto chords = theory::sketchRing (settings.scale);
        const auto now = theory::identifyChord (path[0], pool, settings);
        for (int i = 0; i < (int) chords.size(); ++i)
        {
            Node n {};
            n.kind = Node::ring; n.slot = used.empty() ? -1 : used[0];
            look (n, theory::dressChord (chords[(size_t) i], settings), chords[(size_t) i]);
            n.chosen = chords[(size_t) i].id() == now.id();
            const float a = MathConstants<float>::twoPi * (float) i / (float) chords.size();
            n.area = Rectangle<float> (50, 26).withCentre ({ ax + 72 * std::sin (a), middle - 72 * std::cos (a) });
            n.size = n.name.length() > 4 ? 11.0f : 13.0f;
            nodes.push_back (n);
        }
    }

    full = at == proc.numSlots - 1;
    if (! full)
    {
        const float edge = ax + (ringOn ? 97.0f : 44.0f), nearX = jmax (430.0f, ax + 160), farX = jmin (nearX + 220, 785.0f);
        const float bendAt = nearX - 40, bend = (bendAt - edge) * 0.55f;
        for (auto& s : theory::suggestChords (path[(size_t) at], next, later, settings, page))
        {
            Node n {};
            n.kind = Node::option; n.slot = -1;
            look (n, s.chord, s.info);
            n.why = String (s.why); n.chosen = s.chosen; n.dashed = s.band == 2 && ! s.chosen;
            const int length = n.name.length();
            const float w = length > 7 ? 80.0f : length > 5 ? 74.0f : 66.0f, cx = s.column == 1 ? farX : nearX;
            const float y = middle - (float) s.info.side * (15.5f + (float) s.row * rowStep);
            n.area = Rectangle<float> (w, 27).withCentre ({ cx, y });
            n.size = length > 5 ? 12.0f : length > 4 ? 13.0f : 15.0f;
            n.link.startNewSubPath (edge, middle);
            n.link.cubicTo (edge + bend, middle, bendAt - bend, y, bendAt, y);
            n.link.lineTo (n.area.getX(), y);
            n.linkWidth = s.chosen || s.typical ? 4.0f : s.band == 0 ? 2.6f : s.band == 1 ? 1.8f : 1.4f;
            nodes.push_back (n);
        }
    }

    more.setVisible (! full); cut.setVisible (later > 0);
    const int by = (int) middle + (ringOn ? 94 : 52) - top;
    int bx = ringOn ? (later > 0 ? 34 : 102) : jmax (20, (int) ax + 40 - (later > 0 ? 232 : 96));
    if (! full) { more.setBounds (bx, by, 96, 32); bx += 104; }
    cut.setBounds (bx, by, 128, 32);
    for (auto* s : slots) { s->selected = s->index == activeSlot; s->repaint(); }
    lastHash = stateHash();
    repaint();
}

//============================================================================== drawing
void Sketchpad::paint (Graphics& g)
{
    g.fillAll (now.gap);
    g.setOrigin (0, -top);
    g.setColour (now.ground); g.fillRect (4, 446, getWidth() - 8, 100);
    const auto& genre = theory::genres()[(size_t) proc.genre];
    const bool any = proc.genre == 0;

    // Bands, brighter to darker
    struct Band { int y, h; float light; String label; bool low; };
    const Band bands[] { { 62, 40, 1.0f, "Brighter, experimental", false },
                         { 102, 60, 0.72f, any ? "Brighter, colourful" : "Brighter, less common", false },
                         { 162, 182, 0.45f, any ? String ("In key") : ringOn ? String ("Most common") : "Common in " + String (genre.say), false }   /* the circle needs the room */,
                         { 344, 60, 0.2f, any ? "Darker, colourful" : "Darker, less common", true },
                         { 404, 40, 0.0f, "Darker, experimental", true } };
    for (auto& b : bands)
    {
        g.setColour (now.bandBottom.interpolatedWith (now.bandTop, b.light)); g.fillRect (4, b.y, getWidth() - 8, b.h);
        g.setColour (now.text.withAlpha (0.85f)); g.setFont (font (14.0f));
        g.drawText (b.label, 20, b.low ? b.y + b.h - 23 : b.y + 5, 220, 18, Justification::centredLeft, false);
    }

    // Everything new slides out from the open chord, which itself slides in from where it was picked.
    const double done = jlimit (0.0, 1.0, (Time::getMillisecondCounterHiRes() - moveStart) / moveMs);
    const float t = (float) (1.0 - std::pow (1.0 - done, 3.0));
    const int playing = proc.playingSlot.load();

    g.setColour (now.dim);
    if (! ringOn) g.fillRect (Rectangle<float> (spineFrom, middle - 1, activeAt.x - spineFrom, 2));
    else { g.setColour (now.dim.withAlpha (0.5f)); g.drawEllipse (Rectangle<float> (144, 144).withCentre (activeAt), 2); }

    for (auto& n : nodes)
        if (n.kind == Node::option)
        {
            g.setColour ((n.chosen ? now.accent : lineColour (n.colour)).withAlpha (t));
            Path dashes;
            const float lengths[] { 3, 5 };
            if (n.dashed) PathStrokeType (n.linkWidth).createDashedStroke (dashes, n.link, lengths, 2);
            if (n.dashed) g.fillPath (dashes); else g.strokePath (n.link, PathStrokeType (n.linkWidth));
        }

    for (int pass = 0; pass < 2; ++pass)                  // the open chord goes on top
        for (int i = 0; i < (int) nodes.size(); ++i)
        {
            const auto& n = nodes[(size_t) i];
            if ((n.kind == Node::active) != (pass == 1)) continue;
            auto r = n.area;
            if (n.kind == Node::option) r.setCentre (activeAt + (n.area.getCentre() - activeAt) * t);
            if (n.kind == Node::active) r.setCentre (cameFrom + (activeAt - cameFrom) * t);
            const bool sounding = n.slot >= 0 && playing >= 0 && (n.fold ? playing <= n.slot : n.kind != Node::ring && playing == n.slot);
            const bool light = sounding || (n.chosen && (n.kind == Node::option || n.kind == Node::ring));
            const bool solid = light || n.solid;
            const float edge = 1.6f;
            drawBox (g, r, light ? now.accent : solid ? n.colour : now.well);
            if (i == hover) { g.setColour ((solid ? juce::Colours::white : now.text).withAlpha (solid ? 0.22f : 0.12f)); g.fillRect (r.reduced (1)); }
            if (! solid)                                   // a chord from outside the key is only outlined
            {
                g.setColour (n.fold ? now.dim : lineColour (n.colour));
                Path ring, dashes; ring.addRectangle (r.reduced (edge / 2));
                const float lengths[] { 4, 4 };
                if (n.dashed) { PathStrokeType (edge).createDashedStroke (dashes, ring, lengths, 2); g.fillPath (dashes); }
                else g.strokePath (ring, PathStrokeType (edge));
            }
            g.setColour (light ? now.onAccent : solid ? ink : now.text); g.setFont (font (n.size, true));
            g.drawFittedText (n.name, r.reduced (4, 0).toNearestInt(), Justification::centred, 1, 0.6f);
            if (n.kind == Node::option)
            {
                g.setColour ((n.chosen ? now.accent : now.text.withAlpha (0.85f)).withMultipliedAlpha (t)); g.setFont (font (13.0f));
                g.drawText (n.why, Rectangle<float> (r.getRight() + 7, r.getCentreY() - 9, 975 - r.getRight() - 7, 18), Justification::centredLeft, true);
            }
        }

    if (full)
    {
        g.setColour (now.text); g.setFont (font (17.0f));
        g.drawFittedText ("All 16 chords are in place. Click an earlier chord to try another route.", 600, 228, 340, 50, Justification::centredLeft, 2, 1.0f);
    }
}
} // namespace ui
