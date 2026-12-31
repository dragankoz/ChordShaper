// Build a chord: any root, any shape or notes, and any bass note.
#include "PluginEditor.h"

using namespace juce;

namespace ui
{
static bool isBlackKey (int n) { return MidiMessage::isMidiNoteBlack (n); }

Builder::Builder (ChordShaperProcessor& p) : proc (p)
{
    for (auto* b : { &add, &replace, &close }) addAndMakeVisible (b);
    add.setTooltip (help::builderAdd); replace.setTooltip (help::builderReplace); close.setTooltip (help::builderClose);
    add.onClick = [this] { putIn (proc.firstEmptySlot()); };
    replace.onClick = [this] { putIn (slot); };
    setMouseCursor (MouseCursor::NormalCursor);
    start (-1);
}
void Builder::resized()
{
    add.setBounds (642, 15, 118, 32); replace.setBounds (768, 15, 118, 32); close.setBounds (894, 15, 66, 32);
}

//============================================================================== the chord
void Builder::start (int s)
{
    if (s < 0) chord = theory::diatonicChord (proc.choice ("key"), proc.choice ("scale"), 0, 0);
    open (s);
}
void Builder::open (int s)
{
    slot = s >= 0 && proc.getSlot (s).valid() ? s : -1;
    if (slot >= 0) { chord = proc.getSlot (slot); seen = chord.pack(); }
    tick();
    repaint();
}
void Builder::tick()
{
    if (slot >= 0 && proc.getSlot (slot).pack() != seen) { open (slot); return; }      // changed from elsewhere, such as its bass menu
    const int empty = proc.firstEmptySlot();
    add.setButtonText (empty >= 0 ? "Add to slot " + String (empty + 1) : String ("Slots are full"));
    add.setEnabled (empty >= 0);
    replace.setButtonText (slot >= 0 ? "Replace slot " + String (slot + 1) : String ("Replace slot"));
    replace.setEnabled (slot >= 0);
}
void Builder::setRoot (int pc)
{
    const int bass = chord.bassPc();
    const bool chosen = chord.bass != 0;
    chord.root = theory::mod12 (pc);
    chord.spelling = theory::spellingInKey (proc.choice ("key"), proc.choice ("scale"), pc);
    chord.bass = chosen ? theory::mod12 (bass - pc) : 0;
    repaint();
}
void Builder::toggleNote (int interval)
{
    const auto bit = 1u << interval;
    if (interval <= 0 || interval > 23 || ((chord.mask & bit) == 0 && (int) chord.intervals().size() >= maxNotes)) return;
    chord.mask ^= bit;
    repaint();
}
void Builder::putIn (int s)
{
    if (s < 0) return;
    proc.setSlot (s, chord);
    if (onSlot != nullptr) onSlot (s); else open (s);
}

//============================================================================== the mouse
Rectangle<float> Builder::keyArea (int key)
{
    int white = 0;
    for (int n = 0; n < key; ++n) if (! isBlackKey (n)) ++white;
    const float w = gridW / 21.0f, x = gridX + (float) white * w;
    return isBlackKey (key) ? Rectangle<float> (x - w * 0.3f, 198, w * 0.6f, 52) : Rectangle<float> (x, 198, w, 88);
}
int Builder::keyAt (Point<int> p) const
{
    for (bool black : { true, false })
        for (int n = 0; n < 36; ++n) if (isBlackKey (n) == black && keyArea (n).contains (p.toFloat())) return n;
    return -1;
}
void Builder::mouseDown (const MouseEvent& e)
{
    const auto p = e.getPosition();
    bool hit = onName = nameArea().contains (p);
    for (int i = 0; i < 12 && ! hit; ++i)
    {
        if (rootArea (i).contains (p)) { setRoot (i); hit = true; }
        else if (bassArea (i).contains (p)) { setBass (i); hit = true; }
    }
    for (int i = 0; i < (int) theory::builderShapes().size() && ! hit; ++i)
        if (shapeArea (i).contains (p)) { setShape (theory::builderShapes()[(size_t) i]); hit = true; }
    if (! hit) if (const int k = keyAt (p); k >= 0) { toggleNote (intervalOf (k)); hit = true; }
    if (! hit) return;
    pressed = true;
    proc.audition (chord);
}
void Builder::mouseDrag (const MouseEvent& e)
{
    if (! pressed || ! onName || e.getDistanceFromDragStart() < 8) return;
    if (auto* c = DragAndDropContainer::findParentDragContainerFor (this))
        if (! c->isDragAndDropActive()) c->startDragging ("pad:" + String ((int64) chord.pack()), this);      // the same as a chord pad
}
void Builder::mouseUp (const MouseEvent&) { if (pressed) { pressed = false; proc.stopAudition(); } }

String Builder::helpAt (Point<int> p) const
{
    if (nameArea().contains (p)) return help::builderName;
    return p.y < 60 ? String() : p.y < 97 ? help::builderRoot : p.y < 193 ? help::builderShape : p.y < 291 ? help::builderNotes : help::builderBass;
}

//============================================================================== drawing
void Builder::paint (Graphics& g)
{
    g.fillAll (now.gap);
    g.setColour (now.ground); g.fillRect (4, 4, getWidth() - 8, getHeight() - 8);

    g.setColour (now.dim); g.setFont (font (14.5f));
    const auto label = [&g] (const char* t, int y, int h) { g.drawText (t, 20, y, 84, h, Justification::centredLeft, false); };
    label ("Your chord", 8, 46); label ("Root", 64, 28); label ("Type", 102, 28); label ("Notes", 198, 88); label ("Bass", 296, 28);

    // The chord, in the colour it will have in a slot
    const auto settings = proc.sketchSettings();
    const auto info = theory::identifyChord (chord, theory::sketchPool (settings.scale), settings);
    drawBox (g, nameArea().toFloat(), info.to >= 0 ? tense : degreeColour (info.degree));
    g.setColour (ink); g.setFont (font (23.0f, true));
    g.drawFittedText (String (theory::chordName (chord)), nameArea().reduced (10, 0), Justification::centred, 1, 0.5f);

    String notes;
    for (int i : chord.intervals()) notes << theory::noteName (theory::noteSpelling (chord, i)) << "  ";
    g.setColour (now.text); g.setFont (font (16.0f));
    g.drawFittedText (notes.trimEnd(), 332, 9, 300, 22, Justification::centredLeft, 1, 0.7f);
    g.setColour (now.dim); g.setFont (font (14.0f));
    g.drawFittedText ("Bass: " + String (theory::noteName (theory::bassSpelling (chord))) + (proc.choice ("bass") == 0 ? "  (Bass note is off, so you won't hear it)" : chord.bass == 0 ? "  (the root)" : ""),
                      332, 31, 300, 20, Justification::centredLeft, 1, 0.7f);

    const auto option = [&g] (Rectangle<int> r, const String& t, bool on, bool faint = false)
    {
        drawBox (g, r.toFloat().withTrimmedRight (2), on ? now.accent : now.well);
        g.setColour (on ? now.onAccent : faint ? now.dim : now.text); g.setFont (font (14.5f, on));
        g.drawFittedText (t, r.withTrimmedRight (2).reduced (3, 0), Justification::centred, 1, 0.7f);
    };
    const int key = proc.choice ("key"), scale = proc.choice ("scale");
    const auto inKey = theory::scalePcs (key, scale, false);
    for (int i = 0; i < 12; ++i)
    {
        const bool outside = (inKey & (1u << i)) == 0;               // notes outside the key are fainter
        option (rootArea (i), theory::noteName (i == chord.root ? chord.spelling : theory::spellingInKey (key, scale, i)), i == chord.root, outside);
        auto c = chord; c.bass = theory::mod12 (i - chord.root);
        option (bassArea (i), theory::noteName (theory::bassSpelling (c)), i == chord.bassPc(), outside);
    }
    for (int i = 0; i < (int) theory::builderShapes().size(); ++i)
    {
        const auto mask = theory::builderShapes()[(size_t) i];
        option (shapeArea (i), i == 0 ? String ("Major") : i == 1 ? String ("Minor") : String (theory::suffix (mask)), mask == chord.mask);
    }

    // The keyboard shows the chord from its root up
    for (bool black : { false, true })
        for (int n = 0; n < 36; ++n)
        {
            if (isBlackKey (n) != black) continue;
            const int interval = n - chord.root;
            const bool on = interval >= 0 && interval < 24 && (chord.mask & (1u << interval)) != 0;
            const auto r = keyArea (n).reduced (0.75f, 0);
            g.setColour (on ? (interval == 0 ? tense : stable) : black ? now.blackKey : now.whiteKey); g.fillRect (r);
            if (! black || on) { g.setColour (now.frame.withAlpha (black ? 1.0f : 0.5f)); g.drawRect (r, 0.75f); }
            if (! on) continue;
            g.setColour (ink); g.setFont (font (13.0f, true));
            g.drawText (String (theory::noteName (theory::noteSpelling (chord, interval))), r.withTop (r.getBottom() - 20), Justification::centred, false);
        }
}
} // namespace ui
