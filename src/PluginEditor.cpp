#include "BuildInfo.h"
#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

namespace ui
{
Font font (float size, bool bold)
{
    static const auto load = [] (const char* d, int n) { return Typeface::createSystemTypefaceFor (d, (size_t) n); };
    static const Typeface::Ptr regular = load (BinaryData::BarlowMedium_ttf, BinaryData::BarlowMedium_ttfSize),
                               strong  = load (BinaryData::BarlowSemiBold_ttf, BinaryData::BarlowSemiBold_ttfSize);
    return Font (bold ? strong : regular).withHeight (size * 1.12f);
}
const Colours darkColours  { Colour (0xff141f25), Colour (0xff20313a), Colour (0xff293d47), Colour (0xff18262d), Colour (0xff36505c), Colour (0xff0d161a),
                             Colour (0xfff1ece0), Colour (0xffa3b8bd), Colour (0xfff1ece0), ink, Colour (0xff8cc5ae),
                             Colour (0xff293d47), Colour (0xff223540), Colour (0xff34505c), Colour (0xff142128), Colour (0xffe6e1d5), Colour (0xff17242a) };
const Colours lightColours { Colour (0xffb3c1c3), Colour (0xffdbe3e2), Colour (0xffccd7d7), Colour (0xfff7f8f5), Colour (0xffc6d5d6), Colour (0xff7f9498),
                             ink, Colour (0xff455a61), Colour (0xff24505f), Colour (0xfff7f8f5), Colour (0xff8cc5ae),
                             Colour (0xfff7f8f5), Colour (0xffe6ecea), Colour (0xfffbfcfa), Colour (0xffbccacb), Colour (0xffffffff), Colour (0xff2b3a41) };
Colours now = darkColours;
void useDark (bool d) { now = d ? darkColours : lightColours; }
Colour lineColour (Colour c) { return now.ground.getPerceivedBrightness() < 0.5f ? c : c.withMultipliedSaturation (1.5f).withMultipliedBrightness (0.68f); }

bool desktopIsDark()
{
   #if JUCE_WINDOWS
    // Read from the registry, because JUCE's own check only hears of a change through messages the host may not pass on.
    return WindowsRegistry::getValue ("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize\\AppsUseLightTheme", "1").getIntValue() == 0;
   #else
    return Desktop::getInstance().isDarkModeActive();
   #endif
}

void drawBox (Graphics& g, Rectangle<float> r, Colour fill, float edge)
{
    g.setColour (fill); g.fillRect (r);
    g.setColour (now.frame.withMultipliedAlpha (edge)); g.drawRect (r, 1.0f);
}
Rectangle<float> slim (Rectangle<int> r) { return r.getHeight() == 32 ? r.toFloat().reduced (0, 3) : r.toFloat(); }

Colour degreeColour (int d) { return d == 4 || d == 6 ? tense : d == 1 || d == 3 ? moving : stable; }

//==============================================================================
Look::Look() { updateColours(); }
void Look::updateColours()
{
    for (int id : { (int) PopupMenu::backgroundColourId, (int) TooltipWindow::backgroundColourId, (int) BubbleComponent::backgroundColourId }) setColour (id, now.well);
    for (int id : { (int) PopupMenu::textColourId, (int) ComboBox::textColourId, (int) TooltipWindow::textColourId, (int) PopupMenu::highlightedTextColourId }) setColour (id, now.text);
    for (int id : { (int) TooltipWindow::outlineColourId, (int) BubbleComponent::outlineColourId }) setColour (id, now.frame);
    setColour (PopupMenu::headerTextColourId, now.dim);
    setColour (PopupMenu::highlightedBackgroundColourId, now.hover);
}

void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b)
{
    drawBox (g, slim ({ w, h }), b.isMouseOver (true) ? now.hover : now.well);
    Path p; const float x = (float) w - 14, y = (float) h * 0.5f;
    p.addTriangle (x - 4, y - 2.5f, x + 4, y - 2.5f, x, y + 3);
    g.setColour (now.dim); g.fillPath (p);
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (5, 0, b.getWidth() - 26, b.getHeight()); l.setFont (font (14.5f)); }

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    drawBox (g, slim (b.getLocalBounds()), ! b.isEnabled() ? now.ground : b.getToggleState() ? now.accent : over || down ? now.hover : now.well, b.isEnabled() ? 1.0f : 0.4f);
}
void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? now.onAccent.withAlpha (b.isEnabled() ? 1.0f : 0.6f) : now.text.withAlpha (b.isEnabled() ? 1.0f : 0.45f));
    g.setFont (font (14.5f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred, 1);
}
void Look::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s)
{
    // A flat bar that fills up, with the value written on it.
    const auto r = Rectangle<int> (x - 6, y, w + 12, h).toFloat().withSizeKeepingCentre ((float) w + 12, 20);
    const auto filled = r.withWidth (r.getWidth() * jlimit (0.0f, 1.0f, (pos - (float) x) / (float) jmax (1, w)));
    drawBox (g, r, now.well);
    g.setColour (now.fill); g.fillRect (filled.getIntersection (r.reduced (1)));
    if (! s.getProperties().contains ("plain"))
    {
        g.setFont (font (13.0f));
        const auto words = s.getTextFromValue (s.getValue());
        for (int part = 0; part < 2; ++part)                       // readable on both halves
        {
            Graphics::ScopedSaveState state (g);
            if (part == 0) g.excludeClipRegion (filled.toNearestInt()); else g.reduceClipRegion (filled.toNearestInt());
            g.setColour (part == 0 ? now.text : ink);
            g.drawText (words, r, Justification::centred, false);
        }
    }
}

//==============================================================================
static TextLayout helpLayout (const String& t)
{
    AttributedString s;
    s.setLineSpacing (1.0f);
    s.append (t.upToFirstOccurrenceOf ("\n", false, false) + "\n", font (16.0f, true), now.text);
    s.append (t.fromFirstOccurrenceOf ("\n", false, false), font (15.0f), now.text);
    TextLayout l;
    l.createLayoutWithBalancedLineLengths (s, 290.0f);
    return l;
}
Rectangle<int> Look::getTooltipBounds (const String& t, Point<int> pos, Rectangle<int> area)
{
    const auto l = helpLayout (t);
    const int w = (int) std::ceil (l.getWidth()) + 24, h = (int) std::ceil (l.getHeight()) + 18;
    return Rectangle<int> (pos.x > area.getCentreX() ? pos.x - w - 8 : pos.x + 14,
                           pos.y > area.getCentreY() ? pos.y - h - 12 : pos.y + 22, w, h).constrainedWithin (area.reduced (4));
}
void Look::drawTooltip (Graphics& g, const String& t, int w, int h)
{
    const auto r = Rectangle<int> (w, h).toFloat();
    drawBox (g, r, now.well);
    helpLayout (t).draw (g, r.withTrimmedLeft (12).withTrimmedTop (9));
}
String helpFor (const Component* c, Point<int> p)
{
    for (; c != nullptr; c = c->getParentComponent())
    {
        String t;
        if (auto* area = dynamic_cast<const HelpArea*> (c)) t = area->helpAt (p);
        else if (auto* client = dynamic_cast<TooltipClient*> (const_cast<Component*> (c))) t = client->getTooltip();
        if (t.isNotEmpty()) return t;
        if (auto* parent = c->getParentComponent()) p = parent->getLocalPoint (c, p);
    }
    return {};
}
String keyHelp (const char* t, const zones::Layout& z)
{
    const auto name = [] (int n) { return MidiMessage::getMidiNoteName (n, true, true, 3); };
    return String (t).replace ("{slots}", name (z.slotLow) + " to " + name (z.slotHigh))
                     .replace ("{chords}", name (z.padLow) + " to " + name (z.padHigh))
                     .replace ("{melody}", name (z.melodyLow));
}
String HelpWindow::getTipFor (Component& c)
{
    // Asking about the button checks that no menu is open, no mouse button is down and the window is in front.
    if (TooltipWindow::getTipFor (button).isEmpty() || ! (on || &c == &button)) return {};
    return helpFor (&c, c.getMouseXYRelative());
}

//==============================================================================
Segments::Segments (ChordShaperProcessor& p, const char* id, StringArray h) : helpTexts (std::move (h))
{
    auto* param = p.params.getParameter (id);
    options = param->getAllValueStrings();
    attachment = std::make_unique<ParameterAttachment> (*param, [this] (float v) { selected = roundToInt (v); repaint(); });
    attachment->sendInitialUpdate();
    setMouseCursor (MouseCursor::PointingHandCursor);
}
String Segments::helpAt (Point<int> p) const
{
    return helpTexts[helpTexts.size() == 1 ? 0 : optionAt (p.x)] + (isEnabled() ? "" : help::inversionOff);
}
void Segments::paint (Graphics& g) { drawOptions (g, getLocalBounds(), options, overruled ? -1 : selected, isEnabled()); }
void drawOptions (Graphics& g, Rectangle<int> area, const StringArray& options, int selected, bool enabled)
{
    const auto r = slim (area);
    const float w = r.getWidth() / (float) options.size();
    drawBox (g, r, now.well, enabled ? 1.0f : 0.4f);
    for (int i = 0; i < options.size(); ++i)
    {
        const auto c = r.withX (r.getX() + (float) i * w).withWidth (w);
        if (i > 0) { g.setColour (now.frame.withAlpha (0.4f)); g.fillRect (c.withWidth (1).reduced (0, 1)); }
        if (i == selected) { g.setColour (now.accent.withAlpha (enabled ? 1.0f : 0.35f)); g.fillRect (c.getIntersection (r.reduced (1))); }
        g.setColour (i == selected && enabled ? now.onAccent : now.text.withAlpha (enabled ? 1.0f : 0.5f));
        g.setFont (font (14.5f));
        g.drawFittedText (options[i], c.reduced (3, 0).toNearestInt(), Justification::centred, 1, 0.7f);
    }
}
void Segments::mouseDown (const MouseEvent& e)
{
    if (! isEnabled()) return;
    attachment->setValueAsCompleteGesture ((float) optionAt (e.x));
    if (onPick != nullptr) onPick();
}

//==============================================================================
static void drawChordName (Graphics& g, const String& name, Rectangle<float> r, float size)
{
    g.setFont (font (size, true));
    g.drawFittedText (name, r.toNearestInt(), Justification::centredLeft, 1, 0.6f);
}

static void drawBassGrip (Graphics& g, Rectangle<int> r, Colour back, Colour front)
{
    g.setColour (back); g.fillRect (r);
    g.setColour (front); g.setFont (font (12.0f, true));
    g.drawText ("Bass", r, Justification::centred, false);
}

Pad::Pad (ChordShaperProcessor& p, int r, int d) : proc (p), row (r), degree (d)
{
    setMouseCursor (MouseCursor::PointingHandCursor);
    refresh();
}
String Pad::helpAt (Point<int> p) const { return addArea().contains (p) ? String (help::padAdd) : bassArea().contains (p) ? String (help::bassGrip)
    : String (help::padRows[row]) + help::padUse + String (help::padUsed[use]).replace ("{genre}", theory::genres()[(size_t) proc.genre.load()].say); }
void Pad::refresh()
{
    const int k = proc.choice ("key"), s = proc.choice ("scale");
    chord = theory::gridChord (row, k, s, degree, proc.chordType());
    name = String::fromUTF8 (theory::chordName (chord).c_str());
    label = String::fromUTF8 (theory::gridLabel (row, k, s, degree).c_str());
    use = theory::isExotic (proc.chordType()) ? 0 : theory::genreUse (proc.sketchSettings())[(size_t) (row * 7 + degree)];   // the genre's Cm is no C7#9
    repaint();
}
void Pad::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto colour = row == theory::leadRow ? tense : degreeColour (degree);
    const bool on = lit || pressed;
    const bool solid = row == theory::scaleRow || on;
    const auto words = on ? now.onAccent : solid ? ink : now.text;
    drawBox (g, r, on ? now.accent : solid ? colour : now.well);
    if (! solid) { g.setColour (colour); g.fillRect (r.reduced (1).removeFromLeft (5)); }
    if (isMouseOver() && ! on) { g.setColour ((solid ? juce::Colours::white : now.text).withAlpha (solid ? 0.18f : 0.08f)); g.fillRect (r.reduced (1)); }

    auto t = r.reduced (12, 6);
    g.setColour (solid ? words.withAlpha (0.8f) : now.dim);
    g.setFont (font (14.0f));
    const auto line = t.removeFromTop (18);
    g.drawText (label, line, Justification::topLeft, false);
    if (use > 0)                                                     // the genre's own chords
    {
        const float x = line.getX() + g.getCurrentFont().getStringWidthFloat (label) + 7;
        g.setColour (solid ? words : now.text);
        if (use == 1) g.fillEllipse (x, line.getY() + 5, 6, 6);
        else { g.setFont (font (13.0f, true)); g.drawText ("Often", line.withLeft (x), Justification::topLeft, false); }
        if (use == 2 && ! on) { g.setColour (now.accent); g.drawRect (r, 3.0f); }
    }
    g.setColour (words);
    drawChordName (g, name, isMouseOver() ? t.withRight ((float) bassArea().getX() - 2) : t, row == theory::scaleRow ? 23.0f : 18.0f);
    if (isMouseOver()) drawBassGrip (g, bassArea(), on ? now.onAccent : solid ? ink : now.hover, on ? now.accent : solid ? pale : now.text);

    const auto a = addArea().toFloat().withSizeKeepingCentre (10, 10);
    g.setColour (solid ? words.withAlpha (0.8f) : now.dim);
    g.fillRect (a.withSizeKeepingCentre (10, 1.8f)); g.fillRect (a.withSizeKeepingCentre (1.8f, 10));
}
void Pad::mouseDown (const MouseEvent& e)
{
    if (addArea().contains (e.getPosition()))
    {
        if (const int i = proc.firstEmptySlot(); i >= 0) proc.setSlot (i, chord);
        if (auto* p = getParentComponent()) p->repaint();
        return;
    }
    bassOnly = bassArea().contains (e.getPosition());
    pressed = true; proc.audition (chord); repaint();
}
void Pad::mouseDrag (const MouseEvent& e)
{
    if (! pressed || e.getDistanceFromDragStart() < 8) return;
    if (auto* c = DragAndDropContainer::findParentDragContainerFor (this))
        if (! c->isDragAndDropActive()) c->startDragging ((bassOnly ? "basspad:" : "pad:") + String ((int64) chord.pack()), this);
}
void Pad::mouseUp (const MouseEvent&) { if (pressed) { pressed = false; proc.stopAudition(); repaint(); } }

//==============================================================================
Slot::Slot (ChordShaperProcessor& p, int i, bool c) : proc (p), index (i), compact (c) {}
String Slot::helpAt (Point<int> p) const
{
    return ! proc.getSlot (index).valid() ? (compact ? emptyHelp : help::slotEmpty) : removeArea().contains (p) ? help::slotRemove : bassArea().contains (p) ? help::slotBass
         : minusArea().contains (p) ? help::slotShorter : plusArea().contains (p) ? help::slotLonger : compact ? openHelp : help::slot;
}
void Slot::paint (Graphics& g)
{
    const auto c = proc.getSlot (index);
    const bool light = pressed || (c.valid() && proc.playingSlot.load() == index);
    const auto r = getLocalBounds().toFloat();
    if (! c.valid())
    {
        drawBox (g, r, now.panel, 0.5f);
        g.setColour (now.dim); g.setFont (font (14.0f));
        g.drawText (String (index + 1), r, Justification::centred, false);
    }
    else
    {
        // Two tones, two buttons: the top half plays the chord, the bottom half has - and + for its length.
        const auto bottom = lengthArea(), top = getLocalBounds().withBottom (bottom.getY());
        const auto mouse = getMouseXYRelative();
        const auto half = [&] (Rectangle<int> area, Colour colour, Colour front)
        {
            g.setColour (isMouseOver() && area.contains (mouse) ? colour.interpolatedWith (front, 0.12f) : colour);
            g.fillRect (area);
        };
        const auto settings = proc.sketchSettings();                    // the same colour as in Sketchpad
        const auto info = theory::identifyChord (c, theory::sketchPool (settings.scale), settings);
        half (top, info.to >= 0 ? tense : degreeColour (info.degree), pale);
        const auto words = bottom.withTrimmedLeft (minusArea().getWidth()).withTrimmedRight (plusArea().getWidth());
        const auto low = light ? now.well.interpolatedWith (now.accent, 0.22f) : now.well;       // playing
        if (! words.isEmpty()) half (words, low, now.text);
        half (minusArea(), low, now.text);
        half (plusArea(), low, now.text);
        g.setColour (now.frame); g.drawRect (getLocalBounds()); g.fillRect (0, bottom.getY() - 1, getWidth(), 1);

        const float middle = (float) top.getCentreY(), left = light ? 21.0f : compact ? 8.0f : 10.0f;
        g.setColour (ink);
        if (light) { Path p; p.addTriangle (8, middle - 5, 8, middle + 5, 16, middle); g.fillPath (p); }
        auto space = top.toFloat().withTrimmedLeft (left).withTrimmedRight ((compact ? 4.0f : 26.0f) + (proc.hasOwnRhythm (index) ? 10.0f : 0.0f));
        if (isMouseOver()) space.setRight ((float) bassArea().getX() - 2);
        drawChordName (g, String::fromUTF8 (theory::chordName (c).c_str()), space, 17.0f);
        if (isMouseOver()) drawBassGrip (g, bassArea(), ink, pale);
        const auto x = removeArea().toFloat().withSizeKeepingCentre (8, 8);
        g.setColour (ink.withAlpha (0.8f));
        if (! compact) { g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 1.6f); g.drawLine ({ x.getBottomLeft(), x.getTopRight() }, 1.6f); }

        if (proc.hasOwnRhythm (index))                        // it has its own rhythm
        {
            g.setColour (ink.withAlpha (proc.rhythmOn() ? 1.0f : 0.4f));
            g.fillEllipse (Rectangle<float> (7, 7).withCentre ({ (float) getWidth() - (compact ? 9.0f : 30.0f), (float) top.getCentreY() }));
        }

        g.setColour (now.text);
        g.setFont (font (14.0f));
        const int beats = proc.getBeats (index), edge = compact ? 22 : 26;
        g.drawFittedText (lengthText (beats), bottom.reduced (edge - 2, 0), Justification::centred, 1, 0.75f);
        const auto sign = [&] (Rectangle<int> area, int direction)
        {
            const auto a = area.toFloat();
            g.setColour (now.text.withAlpha (proc.steppedBeats (index, direction) == beats ? 0.25f : 1.0f));   // faint at the limit
            g.fillRect (a.withSizeKeepingCentre (10, 1.8f));
            if (direction > 0) g.fillRect (a.withSizeKeepingCentre (1.8f, 10));
        };
        sign (bottom.withWidth (edge), -1);
        sign (bottom.withLeft (getWidth() - edge), 1);
    }
    // The outline marks only the slot that Delete removes, never the one playing.
    if (over || pressed || (selected && c.valid())) { g.setColour (now.accent); g.drawRect (getLocalBounds(), 2); }
}
String Slot::lengthText (int b) const
{
    const int perBar = proc.getBeatsPerBar();
    const bool whole = b % perBar == 0;
    const int n = whole ? b / perBar : b;
    return String (n) + (whole ? " bar" : " beat") + (n == 1 ? "" : "s");
}
void Slot::showLengths()
{
    PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    const int perBar = proc.getBeatsPerBar(), now = proc.getBeats (index);
    for (int b = 1; b < perBar; ++b) m.addItem (b, lengthText (b), true, b == now);
    m.addSeparator();
    for (int n = 1; n <= proc.maxBars(); ++n) m.addItem (n * perBar, lengthText (n * perBar), true, n * perBar == now);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Slot> (this)] (int b)
    { if (safe != nullptr && b > 0) { safe->proc.setBeats (safe->index, b); safe->repaint(); } });
}
// Which note goes under the chord: its own notes first, then the rest.
void Slot::showBass()
{
    const auto c = proc.getSlot (index);
    if (! c.valid()) return;
    PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    auto plain = c; plain.bass = 0;
    m.addSectionHeader ("Bass note under " + String (theory::chordName (plain)));
    if (proc.choice ("bass") == 0) m.addSectionHeader ("Bass note is off, so only Drag bass uses it");
    for (int own = 1; own >= 0; --own)
    {
        for (int i = 0; i < 12; ++i)
        {
            if (((c.mask >> i | c.mask >> (i + 12)) & 1u) != (uint32_t) own) continue;
            auto x = c; x.bass = i;
            m.addItem (i + 1, String (theory::noteName (theory::bassSpelling (x))) + (i == 0 ? "   (root)" : "   " + String (theory::chordName (x))), true, i == c.bass);
        }
        if (own == 1) m.addSeparator();
    }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Slot> (this), c] (int r)
    { if (safe != nullptr && r > 0 && safe->proc.getSlot (safe->index) == c) safe->chooseBass (r - 1); });
}
void Slot::chooseBass (int semitones)
{
    proc.setSlotBass (index, semitones);
    proc.audition (proc.getSlot (index));                           // hear it for a moment
    Timer::callAfterDelay (900, [safe = SafePointer<Slot> (this)] { if (safe != nullptr && ! safe->pressed) safe->proc.stopAudition(); });
    if (auto* p = getParentComponent()) p->repaint();
}
void Slot::mouseDown (const MouseEvent& e)
{
    const auto c = proc.getSlot (index);
    if (! c.valid()) return;
    if (removeArea().contains (e.getPosition())) { proc.setSlot (index, {}); repaint(); return; }
    const bool longer = plusArea().contains (e.getPosition()), sized = longer || minusArea().contains (e.getPosition());
    if (sized || (e.mods.isPopupMenu() && lengthArea().contains (e.getPosition())))
    {
        if (e.mods.isPopupMenu()) showLengths(); else { proc.setBeats (index, proc.steppedBeats (index, longer ? 1 : -1)); repaint(); }
        return;
    }
    if (e.mods.isPopupMenu()) { showBass(); return; }
    bassOnly = bassArea().contains (e.getPosition());
    pressed = true;
    if (onHighlight != nullptr) onHighlight();
    if (onSelect != nullptr) onSelect();
    else if (proc.rhythmPlaying (index).held) proc.audition (c);
    else proc.auditionSlot (index, true);
    repaint();
}
void Slot::mouseDrag (const MouseEvent& e)
{
    if (! pressed || e.getDistanceFromDragStart() < 8) return;
    if (auto* c = DragAndDropContainer::findParentDragContainerFor (this))
        if (! c->isDragAndDropActive()) c->startDragging ((bassOnly ? "bassslot:" : "slot:") + String (index), this);
}
void Slot::mouseUp (const MouseEvent& e)
{
    if (! pressed) return;
    pressed = false;
    if (onSelect == nullptr) proc.stopAudition();
    repaint();
    if (bassOnly && e.getDistanceFromDragStart() < 8) showBass();   // clicked, not dragged
}
void Slot::itemDropped (const SourceDetails& d)
{
    over = false;
    const auto s = d.description.toString();
    const auto v = s.fromFirstOccurrenceOf (":", false, false);
    if (s.startsWith ("pad:")) proc.setSlot (index, theory::Chord::unpack ((uint64_t) v.getLargeIntValue()));
    else if (s == "rhythm") { if (onRhythm != nullptr) onRhythm(); }
    else if (s.startsWith ("slot:") && isPositiveAndBelow (v.getIntValue(), ChordShaperProcessor::numSlots))
    {
        proc.swapSlots (v.getIntValue(), index);
        if (onHighlight != nullptr) onHighlight();                  // the mark goes with the chord
    }
    if (auto* p = getParentComponent()) p->repaint();
}

//==============================================================================
DragHandle::DragHandle (ChordShaperProcessor& p, bool b) : proc (p), bassOnly (b)
{
    setTooltip (bassOnly ? help::bassHandle : help::handle);
    setMouseCursor (MouseCursor::DraggingHandCursor);
}
bool DragHandle::ready() const
{
    for (int i = 0; i < ChordShaperProcessor::numSlots; ++i) if (proc.getSlot (i).valid()) return true;
    return false;
}
void DragHandle::paint (Graphics& g)
{
    const bool on = ready();
    drawBox (g, slim (getLocalBounds()), on ? stable : now.ground, on ? 1.0f : 0.4f);
    g.setColour (on ? ink : now.dim); g.setFont (font (14.5f, true));
    g.drawFittedText (bassOnly ? "Drag bass" : "Drag chords", getLocalBounds().reduced (getHeight() > 40 ? 16 : 3, 0), Justification::centred, getHeight() > 40 ? 2 : 1, 0.8f);
}
File writeMidiFile (const MidiFile& midi, const String& name)
{
    const auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("ChordShaper");
    dir.createDirectory();
    const auto f = dir.getChildFile (File::createLegalFileName (name.replace ("#", "s").replaceCharacter ('/', '_').replaceCharacter (' ', '-')).substring (0, 80) + ".mid");
    f.deleteFile();
    FileOutputStream s (f);
    if (s.openedOk()) midi.writeTo (s);
    return f;
}
File DragHandle::writeFile() const { return bassOnly ? writeMidiFile (proc.createBassMidiFile(), "Bass " + proc.progressionName()) : writeMidiFile (proc.createMidiFile(), proc.progressionName()); }
void DragHandle::mouseDrag (const MouseEvent& e)
{
    if (dragging || ! ready() || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    DragAndDropContainer::performExternalDragDropOfFiles ({ writeFile().getFullPathName() }, false, this,
        [safe = SafePointer<DragHandle> (this)] { if (safe != nullptr) safe->dragging = false; });
}
void DragHandle::mouseUp (const MouseEvent& e)
{
    if (dragging) { dragging = false; return; }
    if (! ready() || ! getLocalBounds().contains (e.getPosition())) return;
    const auto source = writeFile();
    chooser = std::make_unique<FileChooser> ("Save MIDI", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (source.getFileName()), "*.mid");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
        [source] (const FileChooser& c) { if (c.getResult() != File()) source.copyFileTo (c.getResult().withFileExtension ("mid")); });
}

//==============================================================================
static bool isBlack (int n) { return MidiMessage::isMidiNoteBlack (n); }

Rectangle<float> Keyboard::keyBounds (int note) const
{
    int white = 0, count = 0;
    for (int n = low; n <= high; ++n) if (! isBlack (n)) { if (n < note) ++white; ++count; }
    const float w = (float) getWidth() / (float) count, h = (float) getHeight() - 20.0f;
    return isBlack (note) ? Rectangle<float> ((float) white * w - w * 0.3f, 20, w * 0.6f, h * 0.6f)
                          : Rectangle<float> ((float) white * w, 20, w, h);
}
int Keyboard::noteAt (Point<float> p) const
{
    for (int black = 1; black >= 0; --black)
        for (int n = low; n <= high; ++n)
            if (isBlack (n) == (black == 1) && keyBounds (n).contains (p)) return n;
    return -1;
}
String Keyboard::helpAt (Point<int> p) const
{
    const int n = noteAt (p.toFloat());
    if (proc.choice ("keys") == 0 || proc.listening) return help::keyboard;
    const auto& z = proc.keyLayout();
    return keyHelp (n >= z.melodyLow ? help::keyMelody
                  : n >= z.padLow && n <= z.padHigh ? help::keyChords
                  : n >= z.slotLow && n <= z.slotHigh ? help::keySlots : help::keyboard, z);
}
Keyboard::Light Keyboard::lightOf (int n) const
{
    return proc.pressed[(size_t) n].load() ? pressed : proc.sounding[(size_t) n].load() ? playing : off;
}
// Strong for the keys you press, a soft green for the notes being played, so a chord's own notes don't look like wrong keys.
Colour Keyboard::colourOf (Light light, bool black)
{
    const auto key = black ? now.blackKey : now.whiteKey;
    return light == pressed ? tense : light == playing ? key.interpolatedWith (stable, black ? 0.5f : 0.6f) : key;
}
void Keyboard::paint (Graphics& g)
{
    const bool trig = proc.choice ("keys") != 0 && ! proc.listening;
    const auto zone = [&] (int a, int b, const String& t, Colour c)
    {
        const float x0 = keyBounds (a).getX(), x1 = b >= high ? (float) getWidth() : keyBounds (b).getRight();
        g.setColour (c); g.fillRect (x0 + 1, 15.0f, x1 - x0 - 2, 3.0f);
        g.setFont (font (13.0f)); g.setColour (now.text);
        g.drawText (t, Rectangle<float> (x0 + 1, 0, x1 - x0, 14), Justification::centredLeft, false);
    };
    if (trig)
    {
        const auto& z = proc.keyLayout();
        zone (z.slotLow, z.slotHigh, "Slots 1-16", moving);
        zone (z.padLow, z.padHigh, "Chords", stable);
        zone (z.melodyLow, high, "Melody", now.dim);
    }
    for (int black = 0; black < 2; ++black)
        for (int n = low; n <= high; ++n)
        {
            if (isBlack (n) != (black == 1)) continue;
            const auto r = keyBounds (n).reduced (0.75f, 0);
            const auto light = lightOf (n);
            const bool on = light != off;
            g.setColour (colourOf (light, black == 1));
            g.fillRect (r);
            if (! black || on) { g.setColour (now.frame.withAlpha (black ? 1.0f : 0.5f)); g.drawRect (r, 0.75f); }
            if (n % 12 == 0)
            {
                g.setColour (ink.withAlpha (0.75f)); g.setFont (font (12.0f));
                g.drawText ("C" + String (n / 12 - 2), r.withTop (r.getBottom() - 16), Justification::centred, false);
            }
        }
}
void Keyboard::press (int n)
{
    if (n == held) return;
    if (held >= 0) proc.pressKey (held, false);
    held = n;
    if (held >= 0) proc.pressKey (held, true);
}
void Keyboard::mouseDown (const MouseEvent& e) { press (noteAt (e.position)); }
void Keyboard::mouseDrag (const MouseEvent& e) { press (noteAt (e.position)); }
void Keyboard::mouseUp (const MouseEvent&)     { press (-1); }

//==============================================================================
String Tabs::helpAt (Point<int> p) const
{
    const char* const texts[] { help::mainScreen, help::sketchpad, help::rhythmpad };
    const int t = tabAt (p);
    if (buildArea().contains (p)) return help::build;
    return t < 0 ? String() : String (texts[t]);
}
String Tabs::buildText()
{
    const Time t (1000 * (int64) buildinfo::seconds);
    const int hour = t.getHours() % 12;
    return "v" + String (buildinfo::version) + "   " + (buildinfo::number > 0 ? "Build " + String (buildinfo::number) : String ("Local build")) + "   "
         + String (t.getDayOfMonth()) + " " + t.getMonthName (true) + " " + String (t.getYear()) + ", "
         + String (hour == 0 ? 12 : hour) + ":" + String (t.getMinutes()).paddedLeft ('0', 2) + (t.getHours() < 12 ? " am" : " pm");
}
void drawLogo (Graphics& g, Rectangle<float> area)
{
    // Drawn on a 240 x 240 square, with the middle of the grooves at 120, 120.
    const float size = area.getWidth() / 204.0f;
    const auto place = AffineTransform::translation (-120, -120).scaled (size).translated (area.getCentre());
    const auto groove = [&] (float radius, float gap, Colour colour)            // gap: degrees left open above and below the right-hand side
    {
        Path p; p.addCentredArc (120, 120, radius, radius, 0, degreesToRadians (90.0f + gap), degreesToRadians (450.0f - gap), true);
        g.setColour (colour.interpolatedWith (lineColour (colour), 0.45f));      // a little deeper on the light background
        g.strokePath (p, PathStrokeType (18.0f * size, PathStrokeType::curved, PathStrokeType::rounded), place);
    };
    groove (92, 38, stable); groove (64, 62, moving); groove (36, 24, tense);
    Path dot; dot.addEllipse (109, 109, 22, 22);
    g.setColour (now.text); g.fillPath (dot, place);
}
void Tabs::paint (Graphics& g)
{
    g.fillAll (now.gap);
    drawLogo (g, logoArea().toFloat());
    g.setColour (now.dim); g.setFont (font (13.5f));
    g.drawText (buildText(), buildArea(), Justification::centredRight, false);
    const char* const names[] { "ChordShaper", "ProgressionShaper", "RhythmShaper" };
    for (int i = 0; i < 3; ++i)
    {
        const auto r = tabArea (i);
        g.setColour (i == open ? now.ground : i == hover ? now.hover : now.panel);
        g.fillRect (i == open ? r : r.withTrimmedBottom (2));
        if (i == open) { g.setColour (now.accent); g.fillRect (r.withHeight (2)); }
        g.setColour (i == open || i == hover ? now.text : now.dim); g.setFont (font (15.5f, true));
        g.drawText (names[i], r, Justification::centred, false);
    }
}

//==============================================================================
MelodyPanel::MelodyPanel (ChordShaperProcessor& p) : proc (p)
{
    for (auto* b : { &record, &open, &hear, &more, &close }) addAndMakeVisible (b);
    hear.setClickingTogglesState (true); hear.setToggleState (true, dontSendNotification);
    hear.onClick = [this] { visibilityChanged(); };
    hear.setTooltip (help::hear);
    record.setTooltip (help::record);
    more.setTooltip (help::more);
    open.setTooltip (help::open); close.setTooltip (help::close);
    record.onClick = [this] { listen(); };
    more.onClick = [this] { ++seed; regenerate(); };
    open.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Open a melody", File::getSpecialLocation (File::userDocumentsDirectory), "*.mid;*.midi");
        SafePointer<MelodyPanel> safe (this);   // not in the capture list: Visual Studio takes "this" there as the outer lambda
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
            [safe] (const FileChooser& c) { if (safe != nullptr && c.getResult() != File()) safe->load (c.getResult()); });
    };
    setMouseCursor (MouseCursor::NormalCursor);
}
void MelodyPanel::resized()
{
    record.setBounds (20, 232, 148, 32); open.setBounds (176, 232, 148, 32);
    hear.setBounds (20, 272, 148, 32);   more.setBounds (176, 272, 148, 32);
    close.setBounds (20, 312, 148, 32);
}
void MelodyPanel::listen()
{
    if (! proc.capturing) { proc.startCapture(); message = {}; return; }
    if (proc.finishCapture()) { seed = 0; melodyArrived(); }
    else message = "No notes heard. Put the melody clip on this track and try again.";
}
void MelodyPanel::load (const File& f)
{
    if (proc.capturing) proc.finishCapture();
    if (proc.loadMelody (f)) { seed = 0; melodyArrived(); }
    else { message = "Couldn't find any notes in that file."; repaint(); }
}
void MelodyPanel::melodyArrived()
{
    melody = proc.getMelody();
    message = {};
    // Keep the current key if it suits the melody about as well as the likeliest one. Otherwise switch.
    const auto guesses = theory::guessKeys (melody);
    const int key = proc.choice ("key"), scale = proc.choice ("scale");
    bool change = ! guesses.empty();
    if (change && scale > 1)
        change = theory::scaleFit (melody, key, scale) + 0.02 < theory::scaleFit (melody, guesses[0].key, guesses[0].scale);
    for (auto& g : guesses)
        if (g.key == key && g.scale == scale && g.score > guesses[0].score - 0.05) change = false;
    if (change)
    {
        proc.setChoice ("key", guesses[0].key);
        proc.setChoice ("scale", guesses[0].scale);
    }
    regenerate();
}
void MelodyPanel::regenerate()
{
    melody = proc.getMelody();
    keyHash = proc.choice ("key") + 12 * proc.choice ("scale");
    variations = theory::harmoniseAll (melody, proc.choice ("key"), proc.choice ("scale"), theory::maxMelodyChords, seed);
    selected = -1; hover = -1;
    repaint();
}
void MelodyPanel::choose (int row)
{
    selected = row;
    proc.applyVariation (variations[(size_t) row]);
    if (! proc.hostRunning) proc.restartPreview();
    if (auto* p = getParentComponent()) p->repaint();
}
void MelodyPanel::mouseDown (const MouseEvent& e) { if (const int r = rowAt (e.getPosition()); r >= 0) choose (r); }
void MelodyPanel::tick()
{
    if (proc.capturing && proc.captureEnded) listen();
    if (! proc.capturing && keyHash != proc.choice ("key") + 12 * proc.choice ("scale")) regenerate();
    record.setButtonText (proc.capturing ? "Done" : "Listen to track");
    record.setToggleState (proc.capturing, dontSendNotification);
    more.setEnabled (! variations.empty());
    if (proc.capturing) repaint();
}
void MelodyPanel::paint (Graphics& g)
{
    g.fillAll (now.gap);
    g.setColour (now.ground); g.fillRect (4, 4, getWidth() - 8, getHeight() - 8);
    g.setColour (now.text); g.setFont (font (20.0f, true));
    g.drawText ("Chords from a melody", 20, 6, 304, 26, Justification::centredLeft, false);

    String status;
    if (proc.capturing) { const int n = proc.capturedCount; status = n == 0 ? String ("Listening. Press play in Live.") : "Listening. " + String (n) + (n == 1 ? " note so far." : " notes so far."); }
    else if (message.isNotEmpty()) status = message;
    else if (melody.notes.empty()) status = "Play a melody clip on this track, or load a MIDI file.";
    else
    {
        const int bars = jmax (1, (int) std::ceil ((theory::melodyEnd (melody) - 0.1) / melody.beatsPerBar));
        const int used = variations.empty() ? bars : (int) variations[0].chords.size() * variations[0].beatsEach / melody.beatsPerBar;
        status = String ((int) melody.notes.size()) + " notes, " + String (bars) + (bars == 1 ? " bar" : " bars")
               + (used > 0 && used < bars ? ". Chords cover the first " + String (used) + "." : ". Click a row to hear it.");
    }
    g.setColour (now.dim); g.setFont (font (15.0f));
    g.drawFittedText (status, 20, 34, 304, 38, Justification::topLeft, 2, 1.0f);

    // The melody, drawn as a piano roll
    const Rectangle<float> roll (20, 80, 304, 140);
    drawBox (g, roll, now.well);
    if (! melody.notes.empty())
    {
        int lo = 127, hi = 0;
        for (auto& n : melody.notes) { lo = jmin (lo, n.pitch); hi = jmax (hi, n.pitch); }
        const float len = (float) (std::ceil (jmax (1.0, theory::melodyEnd (melody) - 0.1) / melody.beatsPerBar) * melody.beatsPerBar);
        const auto in = roll.reduced (10);
        const float h = jmin (10.0f, in.getHeight() / (float) (hi - lo + 1));
        const float top = in.getCentreY() - h * (float) (hi - lo + 1) * 0.5f;
        g.setColour (now.panel);
        const int step = melody.beatsPerBar * jmax (1, (int) (len / (float) melody.beatsPerBar / 32.0f));
        for (int b = 0; b <= (int) len; b += step) g.fillRect (in.getX() + in.getWidth() * (float) b / len, in.getY(), 1.0f, in.getHeight());
        g.setColour (lineColour (moving));
        for (auto& n : melody.notes)
        {
            const float x = in.getX() + in.getWidth() * (float) n.start / len;
            const float w = jmin (in.getRight() - x, jmax (2.0f, in.getWidth() * (float) n.length / len - 1.0f));
            g.fillRect (x, top + h * (float) (hi - n.pitch), w, jmax (2.0f, h - 1));
        }
    }

    if (variations.empty())
    {
        drawBox (g, { 336, 8, 624, 332 }, now.well);
        g.setColour (now.dim); g.setFont (font (16.0f));
        g.drawFittedText ("Eight chord versions of your melody will show up here.", 436, 150, 424, 60, Justification::centred, 2);
        return;
    }
    for (int i = 0; i < (int) variations.size(); ++i)
    {
        const auto& v = variations[(size_t) i];
        const bool sel = i == selected;
        auto r = rowBounds (i).toFloat();
        drawBox (g, r, sel ? now.accent : i == hover ? now.hover : now.well);
        g.setColour (sel ? now.onAccent : now.text); g.setFont (font (16.0f, true));
        g.drawText (v.name, r.removeFromLeft (100).withTrimmedLeft (12), Justification::centredLeft, false);
        g.setColour (sel ? now.onAccent.withAlpha (0.85f) : now.dim); g.setFont (font (14.0f));
        g.drawText (String (roundToInt (v.fit * 100)) + "% fit", r.removeFromRight (62).withTrimmedRight (10), Justification::centredRight, false);
        const float w = r.getWidth() / (float) jmax (4, (int) v.chords.size());
        for (int c = 0; c < (int) v.chords.size(); ++c)
        {
            auto cell = Rectangle<float> (r.getX() + w * (float) c, r.getY(), w, r.getHeight()).reduced (2, 6);
            drawBox (g, cell, degreeColour (v.functions[(size_t) c]));
            g.setColour (ink); g.setFont (font (15.0f, true));
            g.drawFittedText (String (theory::chordName (v.chords[(size_t) c])), cell.reduced (3, 0).toNearestInt(), Justification::centred, 1, 0.65f);
        }
    }
}
} // namespace ui

//==============================================================================
ChordShaperEditor::ChordShaperEditor (ChordShaperProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      type (p, "type", StringArray (help::types, numElementsInArray (help::types))),
      voicing (p, "voicing", StringArray (help::voicings, numElementsInArray (help::voicings))),
      inversion (p, "inversion", StringArray (help::inversions, numElementsInArray (help::inversions))),
      octave (p, "octave", { help::octave }), handle (p, false), bassHandle (p, true), keyboard (p), melodyPanel (p), builder (p), sketchpad (p), rhythmpad (p)
{
    dark = ui::isDark(); ui::useDark (dark); look.updateColours();   // before anything takes its colours from them
    setLookAndFeel (&look);
    helpWindow.setLookAndFeel (&look);
    addAndMakeVisible (content);
    addAndMakeVisible (tabs);
    setWantsKeyboardFocus (true);                                    // for the Delete key
    tabs.onPick = [this] (int t) { showScreen (t); };

    setupCombo (key, "key"); setupCombo (scale, "scale"); setupCombo (sound, "sound"); setupCombo (melody, "melody");
    key.setTooltip (help::key); scale.setTooltip (help::scale); sound.setTooltip (help::sound);

    for (auto* b : { &detect, &play, &presets, &clear }) content.addAndMakeVisible (b);
    const auto toggle = [this] (TextButton& b, const char* id, const char* tip)
    {
        b.setClickingTogglesState (true); b.setTooltip (tip); content.addAndMakeVisible (b);
        buttonAttachments.add (new ButtonAttachment (proc.params, id, b));
    };
    toggle (sync, "sync", help::sync);
    toggle (smooth, "smooth", help::smooth);
    toggle (bass, "bass", help::bass);
    toggle (keys, "keys", help::keys);
    toggle (slotKeys, "slotkeys", help::slotKeys);
    toggle (rhythm, "rhythm", help::rhythm);
    updateKeyHelp();
    detect.setTooltip (help::detect);
    detect.onClick = [this] { toggleListening(); };
    play.onClick = [this] { proc.preview = ! proc.preview.load(); };
    play.setTooltip (help::play);
    presets.setTooltip (help::presets); clear.setTooltip (help::clear);
    presets.onClick = [this] { showProgressions(); };
    exotic.setTooltip (help::exotic); exotic.onClick = [this] { showExotic(); };
    content.addAndMakeVisible (exotic);
    type.onPick = [this] { if (proc.choice ("exotic") != 0) proc.setChoice ("exotic", 0); };
    clear.onClick = [this] { for (int i = 0; i < proc.numSlots; ++i) { proc.setSlot (i, {}); proc.setBeats (i, 4); } content.repaint(); };

    const auto slider = [this] (Slider& s, const char* id, const char* tip)
    {
        s.setSliderStyle (Slider::LinearHorizontal); s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        s.setTooltip (tip); s.setPopupDisplayEnabled (true, true, this); content.addAndMakeVisible (s);
        sliderAttachments.add (new SliderAttachment (proc.params, id, s));
    };
    slider (volume, "volume", help::volume);
    slider (strum, "strum", help::strum); strum.setTextValueSuffix (" ms");
    slider (human, "human", help::human); human.setTextValueSuffix (" %");

    for (auto* s : { &type, &voicing, &inversion, &octave }) content.addAndMakeVisible (s);
    for (int r = 0; r < 3; ++r) for (int d = 0; d < 7; ++d) content.addAndMakeVisible (pads.add (new ui::Pad (proc, r, d)));
    for (int i = 0; i < proc.numSlots; ++i)
    {
        content.addAndMakeVisible (slots.add (new ui::Slot (proc, i)));
        slots.getLast()->onHighlight = [this, i] { highlight (i); };
    }
    content.addAndMakeVisible (handle);
    content.addAndMakeVisible (bassHandle);
    content.addAndMakeVisible (keyboard);

    content.addAndMakeVisible (fromMelody);
    fromMelody.setTooltip (help::fromMelody);
    fromMelody.onClick = [this] { showMelody (! melodyPanel.isVisible()); };
    melodyPanel.close.onClick = [this] { showMelody (false); };
    content.addChildComponent (melodyPanel);
    melodyPanel.regenerate();

    content.addAndMakeVisible (build);
    build.setTooltip (help::buildChord);
    build.onClick = [this] { showBuilder (! builder.isVisible()); };
    builder.close.onClick = [this] { showBuilder (false); };
    builder.onSlot = [this] (int slot) { highlight (slot); content.repaint(); };
    content.addChildComponent (builder);

    content.addChildComponent (drums);
    drums.setTooltip (help::drums);
    drums.onClick = [this] { proc.practiceDrums = ! proc.practiceDrums.load(); drums.setToggleState (proc.practiceDrums, dontSendNotification); };
    for (size_t i = 0; i < theory::genres().size(); ++i)
    {
        const auto& g = theory::genres()[i];
        if (i == 1 || (i > 1 && g.electronic != theory::genres()[i - 1].electronic)) genre.addSectionHeading (g.electronic ? "Electronic" : "Other styles");
        genre.addItem (g.name, (int) i + 1);
    }
    genre.setSelectedId (proc.genre + 1, dontSendNotification);
    genre.onChange = [this]
    {
        const int g = genre.getSelectedId() - 1;
        if (sketchpad.isVisible()) { sketchpad.setGenre (g); return; }      // may also start again in the genre's usual scale
        if (g == proc.genre) return;
        proc.genre = g;
        proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
        rhythmpad.repaint();
    };
    content.addAndMakeVisible (genre);
    content.addChildComponent (sketchpad);
    content.addChildComponent (rhythmpad);

    content.addAndMakeVisible (helpButton);
    helpButton.setTooltip (help::button);
    helpButton.onClick = [this] { setHelp (! proc.showHelp); };
    setHelp (proc.showHelp);

    if (proc.showRhythmpad) showRhythmpad (true); else showSketchpad (proc.showSketchpad);              // also lays everything out
    const int w = proc.editorWidth;                  // read first: setting the limits below resizes the window
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designW / windowH);
    setResizeLimits (735, 735 * windowH / designW, 1960, 1960 * windowH / designW);
    setSize (w, roundToInt (w * (double) windowH / designW));
    startTimerHz (30);
}

ChordShaperEditor::~ChordShaperEditor()
{
    proc.stopAudition();
    proc.listening = false; proc.capturing = false; proc.hearMelody = false;
    helpWindow.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void ChordShaperEditor::setupCombo (ComboBox& c, const char* id)
{
    c.addItemList (proc.params.getParameter (id)->getAllValueStrings(), 1);
    content.addAndMakeVisible (c);
    comboAttachments.add (new ComboAttachment (proc.params, id, c));
}

void ChordShaperEditor::paint (Graphics& g) { g.fillAll (ui::now.gap); }

void ChordShaperEditor::resized()
{
    const auto scale = AffineTransform::scale ((float) getWidth() / designW);
    tabs.setBounds (0, 0, designW, ui::Tabs::height);          tabs.setTransform (scale);
    content.setBounds (0, ui::Tabs::height, designW, designH); content.setTransform (scale);
    proc.editorWidth = getWidth();
}

void ChordShaperEditor::layout()
{
    // The top row starts with what belongs to the open screen, and ends the same on all three.
    if (rhythmpad.isVisible()) { genre.setBounds (20, 18, 166, 32); rhythm.setBounds (194, 18, 92, 32); drums.setBounds (294, 18, 116, 32); }
    else
    {
        key.setBounds (20, 18, 84, 32); scale.setBounds (112, 18, 154, 32); genre.setBounds (274, 18, 150, 32); detect.setBounds (432, 18, 144, 32);
        rhythm.setBounds (180, 410, 86, 32);
    }
    sound.setBounds (636, 18, 140, 32);
    sketchpad.setBounds (0, ui::Sketchpad::top, designW, 490);
    rhythmpad.setBounds (0, ui::Rhythmpad::top, designW, 490);
    volume.setBounds (786, 18, 98, 32); helpButton.setBounds (896, 18, 64, 32);

    const int heights[] { 64, 60, 60 };
    int y = 68;
    for (int r = 0; r < 3; ++r)
    {
        for (int d = 0; d < 7; ++d) pads[r * 7 + d]->setBounds (108 + d * 122, y, 120 - (d == 6 ? 0 : 6), heights[r]);
        y += heights[r] + 8;
    }
    type.setBounds (108, 284, 366, 32); exotic.setBounds (480, 284, 80, 32);  voicing.setBounds (642, 284, 318, 32);
    inversion.setBounds (108, 324, 200, 32); octave.setBounds (376, 324, 184, 32);
    smooth.setBounds (642, 324, 102, 32); bass.setBounds (750, 324, 102, 32); keys.setBounds (858, 324, 102, 32);
    strum.setBounds (108, 364, 200, 32); human.setBounds (400, 364, 160, 32); melody.setBounds (642, 364, 210, 32); slotKeys.setBounds (858, 364, 102, 32);

    play.setBounds (20, 410, 60, 32); sync.setBounds (86, 410, 88, 32); presets.setBounds (272, 410, 108, 32); clear.setBounds (386, 410, 58, 32);
    build.setBounds (450, 410, 110, 32); fromMelody.setBounds (566, 410, 146, 32); handle.setBounds (718, 410, 124, 32); bassHandle.setBounds (848, 410, 112, 32);
    builder.setBounds (0, ui::Builder::top, designW, 348);
    melodyPanel.setBounds (0, 58, designW, 348);
    for (int i = 0; i < slots.size(); ++i) slots[i]->setBounds (20 + i % 8 * 118, i < 8 ? 450 : 498, 114, 44);
    keyboard.setBounds (20, 552, 940, 76);
}

void ChordShaperEditor::Content::paint (Graphics& g)
{
    const auto section = [&g] (int top, int bottom) { g.setColour (ui::now.ground); g.fillRect (4, top, designW - 8, bottom - top); };
    section (0, 58); section (550, designH - 4);
    if (e.sketchpad.isVisible() || e.rhythmpad.isVisible()) section (446, 546);
    else { section (62, 274); section (278, 402); section (406, 546); }

    g.setFont (ui::font (14.5f));
    g.setColour (ui::now.dim);
    const auto label = [&g] (const char* t, int x, int y, int w, Justification j = Justification::centredLeft) { g.drawText (t, x, y, w, 32, j, false); };
    label ("Sound", 576, 18, 52, Justification::centredRight);
    if (e.sketchpad.isVisible() || e.rhythmpad.isVisible()) return;               // they draw the rest themselves

    label ("In key", 20, 84, 84); label ("Leads to", 20, 154, 84); label ("Borrowed", 20, 222, 84);
    label ("Chord", 20, 284, 84); label ("Voicing", 576, 284, 62);
    label ("Inversion", 20, 324, 84); label ("Octave", 320, 324, 54);
    label ("Strum", 20, 364, 84); label ("Humanise", 324, 364, 72); label ("Melody", 576, 364, 62);
}

// The words beside a control give the same help as the control.
String ChordShaperEditor::Content::helpAt (Point<int> p) const
{
    if (e.sketchpad.isVisible() || e.rhythmpad.isVisible()) return Rectangle<int> (576, 18, 60, 32).contains (p) ? help::sound : "";
    const std::pair<Rectangle<int>, String> labels[] {
        { { 576, 18, 60, 32 }, help::sound },
        { { 20, 68, 88, 64 }, help::padRows[0] }, { { 20, 140, 88, 60 }, help::padRows[1] }, { { 20, 208, 88, 60 }, help::padRows[2] },
        { { 20, 284, 88, 32 }, help::type },
        { { 576, 284, 66, 32 }, help::voicing },
        { { 20, 324, 88, 32 }, help::inversion }, { { 320, 324, 56, 32 }, help::octave },
        { { 20, 364, 88, 32 }, help::strum }, { { 324, 364, 76, 32 }, help::human }, { { 576, 364, 66, 32 }, e.melody.getTooltip() } };
    for (auto& l : labels) if (l.first.contains (p)) return l.second;
    return {};
}

// These name the keys to press, which depend on the Slots from C1 button.
void ChordShaperEditor::updateKeyHelp()
{
    keys.setTooltip (ui::keyHelp (help::keys, proc.keyLayout()));
    melody.setTooltip (ui::keyHelp (help::melody, proc.keyLayout()));
    slotKeys.setEnabled (proc.choice ("keys") != 0);
}

void ChordShaperEditor::setHelp (bool on)
{
    proc.showHelp = helpWindow.on = on;
    helpButton.setToggleState (on, dontSendNotification);
    if (! on) helpWindow.hideTip();
    for (auto* s : { &volume, &strum, &human }) s->setPopupDisplayEnabled (true, ! on, this);   // the value on hover would cover the help
}

void ChordShaperEditor::showScreen (int tab)
{
    if (tab == 1) showSketchpad (true);
    else if (tab == 2) showRhythmpad (true);
    else { showSketchpad (false); showRhythmpad (false); }
}

void ChordShaperEditor::showSketchpad (bool show)
{
    proc.showSketchpad = show;
    if (show) { proc.showRhythmpad = false; rhythmpad.setVisible (false); }
    updateScreen();
    sketchpad.setVisible (show);
    layout();
}

void ChordShaperEditor::showRhythmpad (bool show)
{
    proc.showRhythmpad = show;
    if (show) { proc.showSketchpad = false; sketchpad.setVisible (false); }
    updateScreen();
    rhythmpad.setVisible (show);
    layout();
}

// Shows the top row that goes with the open screen.
void ChordShaperEditor::updateScreen()
{
    const bool pads = proc.showRhythmpad, other = pads || proc.showSketchpad;
    if (other)
    {
        showMelody (false);
        showBuilder (false);
        if (proc.listening)                              // its button is about to disappear
        {
            proc.listening = false;
            detect.setButtonText ("Detect key"); detect.setToggleState (false, dontSendNotification);
        }
    }
    tabs.show (pads ? 2 : other ? 1 : 0);
    genre.setTooltip (pads ? help::rhythmGenre : other ? help::genre : help::mainGenre);
    detect.setVisible (! other);
    key.setVisible (! pads); scale.setVisible (! pads); drums.setVisible (pads);
    rhythm.setVisible (! proc.showSketchpad);
    content.repaint();
}

void ChordShaperEditor::showMelody (bool show)
{
    if (show && sketchpad.isVisible()) showSketchpad (false);
    if (show && rhythmpad.isVisible()) showRhythmpad (false);
    if (show) showBuilder (false);
    if (! show && proc.capturing) proc.finishCapture();
    melodyPanel.setVisible (show);
    fromMelody.setToggleState (show, dontSendNotification);
}

void ChordShaperEditor::showBuilder (bool show)
{
    if (show == builder.isVisible()) return;
    if (show) { showMelody (false); builder.start (highlighted); }
    builder.setVisible (show);
    build.setToggleState (show, dontSendNotification);
}

// A chord pad or slot dragged out of the window becomes a MIDI clip, of the bass note alone if dragged by its Bass corner.
bool ChordShaperEditor::shouldDropFilesWhenDraggedExternally (const DragAndDropTarget::SourceDetails& d, StringArray& files, bool& canMove)
{
    auto s = d.description.toString();
    const auto v = s.fromFirstOccurrenceOf (":", false, false);
    const bool bassOnly = s.startsWith ("bass");
    if (bassOnly) s = s.substring (4);
    const auto file = [bassOnly] (const MidiFile& midi, const theory::Chord& c) { return ui::writeMidiFile (midi, (bassOnly ? "Bass " : "") + String (theory::chordName (c))).getFullPathName(); };
    canMove = false;
    proc.stopAudition();
    if (s.startsWith ("pad:"))
    {
        const auto c = theory::Chord::unpack ((uint64_t) v.getLargeIntValue());
        if (c.valid()) files.add (file (bassOnly ? proc.createBassMidiFile (c, 4) : proc.createMidiFile (c, 4), c));
    }
    else if (s.startsWith ("slot:") && isPositiveAndBelow (v.getIntValue(), ChordShaperProcessor::numSlots))
    {
        const auto c = proc.getSlot (v.getIntValue());
        if (c.valid()) files.add (file (bassOnly ? proc.createSlotBassMidiFile (v.getIntValue()) : proc.createSlotMidiFile (v.getIntValue()), c));
    }
    return ! files.isEmpty();
}

void ChordShaperEditor::showProgressions()
{
    PopupMenu m;
    m.setLookAndFeel (&look);
    m.addSectionHeader ("Fills the slots using the current key and scale");
    for (size_t i = 0; i < theory::progressions().size(); ++i) m.addItem ((int) i + 1, theory::progressions()[i].name);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presets), [safe = SafePointer<ChordShaperEditor> (this)] (int r)
    { if (safe != nullptr && r > 0) { safe->proc.loadProgression (r - 1); safe->content.repaint(); } });
}

void ChordShaperEditor::showExotic()
{
    PopupMenu m;
    m.setLookAndFeel (&look);
    m.addSectionHeader ("The same shape on every chord above");
    const int now = proc.choice ("exotic");
    m.addItem (1, "Off", true, now == 0);
    for (size_t i = 0; i < theory::exoticTypes().size(); ++i)
        m.addItem ((int) i + 2, String (theory::exoticTypes()[i].name) + "   " + theory::exoticTypes()[i].say, true, now == (int) i + 1);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (exotic), [safe = SafePointer<ChordShaperEditor> (this)] (int r)
    { if (safe != nullptr && r > 0) safe->proc.setChoice ("exotic", r - 1); });
}

void ChordShaperEditor::toggleListening()
{
    if (proc.capturing) return;
    if (! proc.listening)
    {
        for (auto& h : proc.heard) h = 0.0f;
        proc.listening = true;
        detect.setButtonText ("Play, then click here"); detect.setToggleState (true, dontSendNotification);
        return;
    }
    proc.listening = false;
    detect.setButtonText ("Detect key"); detect.setToggleState (false, dontSendNotification);

    std::array<double, 12> w {};
    for (size_t i = 0; i < 12; ++i) w[i] = proc.heard[i].load();
    const auto guesses = theory::guessKeys (w);
    PopupMenu m;
    m.setLookAndFeel (&look);
    if (guesses.empty()) m.addItem (1, "No notes heard. Play into this track and try again.", false);
    else m.addSectionHeader ("Most likely first. Pick one to use it");
    for (size_t i = 0; i < jmin ((size_t) 5, guesses.size()); ++i)
        m.addItem ((int) i + 1, String (theory::noteName (theory::keySpelling (guesses[i].key, guesses[i].scale))) + " " + theory::scales()[(size_t) guesses[i].scale].name);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (detect), [safe = SafePointer<ChordShaperEditor> (this), guesses] (int r)
    {
        if (safe == nullptr || r <= 0 || guesses.empty()) return;
        safe->proc.setChoice ("key", guesses[(size_t) r - 1].key);
        safe->proc.setChoice ("scale", guesses[(size_t) r - 1].scale);
    });
}

// Follows the desktop's light or dark setting, also while the window is open.
void ChordShaperEditor::updateTheme()
{
    const bool d = ui::isDark();
    if (d == dark) return;
    dark = d;
    ui::useDark (dark); look.updateColours();
    sendLookAndFeelChange();
    helpWindow.sendLookAndFeelChange();
    repaint();
}

void ChordShaperEditor::highlight (int slot)
{
    highlighted = slot;
    for (auto* s : slots) { s->selected = s->index == slot; s->repaint(); }
    if (builder.isVisible()) builder.open (slot);
}

bool ChordShaperEditor::keyPressed (const KeyPress& k)
{
    if (! k.isKeyCode (KeyPress::deleteKey) && ! k.isKeyCode (KeyPress::backspaceKey)) return false;
    if (deleteHeld || k.getModifiers().isAnyModifierKeyDown()) return true;      // holding the key removes one chord, not all of them
    deleteHeld = true;
    if (sketchpad.isVisible()) sketchpad.removeSelected();
    else if (rhythmpad.isVisible()) rhythmpad.removeSelected();
    else if (highlighted >= 0) { proc.setSlot (highlighted, {}); highlight (-1); }
    return true;
}

void ChordShaperEditor::timerCallback()
{
    if (highlighted >= 0 && ! proc.getSlot (highlighted).valid()) highlight (-1);
    if (deleteHeld && ! KeyPress::isKeyCurrentlyDown (KeyPress::deleteKey) && ! KeyPress::isKeyCurrentlyDown (KeyPress::backspaceKey)) deleteHeld = false;
    if (++ticks % 15 == 0) updateTheme();                            // twice a second
    const int hash = proc.choice ("key") + 12 * (proc.choice ("scale") + 32 * (proc.chordType() + 32 * proc.genre));
    if (hash != lastKeyHash) { lastKeyHash = hash; for (auto* p : pads) p->refresh(); content.repaint(); }

    if (helpWindow.on != proc.showHelp) setHelp (proc.showHelp);     // a saved set was loaded while the window was open
    if (sketchpad.isVisible() != proc.showSketchpad) showSketchpad (proc.showSketchpad);
    if (rhythmpad.isVisible() != proc.showRhythmpad) showRhythmpad (proc.showRhythmpad);
    if (genre.getSelectedId() != proc.genre + 1) genre.setSelectedId (proc.genre + 1, dontSendNotification);
    if (sketchpad.isVisible()) sketchpad.tick();
    if (rhythmpad.isVisible()) rhythmpad.tick();
    const int exoticType = proc.choice ("exotic");
    exotic.setButtonText (exoticType == 0 ? "Exotic" : theory::exoticTypes()[(size_t) exoticType - 1].name);
    exotic.setToggleState (exoticType != 0, dontSendNotification);
    if (type.overruled != (exoticType != 0)) { type.overruled = exoticType != 0; type.repaint(); }
    rhythm.setButtonText (proc.rhythmOn() ? "Rhythm on" : "Rhythm off");
    drums.setToggleState (proc.practiceDrums, dontSendNotification);
    if (melodyPanel.isVisible()) melodyPanel.tick();
    if (builder.isVisible()) builder.tick();
    detect.setEnabled (! proc.capturing);
    updateKeyHelp();
    inversion.setEnabled (proc.choice ("smooth") == 0);
    inversion.repaint();

    bool any = false;
    for (auto& s : proc.sounding) any |= s.load();
    const auto current = theory::Chord::unpack (proc.currentChord.load());
    bool found = false;
    for (auto* p : pads)
    {
        const bool lit = any && ! found && current.valid() && p->chord == current;   // light the first match only
        found |= lit;
        if (lit != p->lit) { p->lit = lit; p->repaint(); }
    }
    const int playing = proc.playingSlot.load();
    const int perBar = proc.getBeatsPerBar();                         // slot lengths are shown in bars
    if (playing != lastPlaying || perBar != lastBeatsPerBar) { lastPlaying = playing; lastBeatsPerBar = perBar; for (auto* s : slots) s->repaint(); }

    play.setButtonText (proc.preview ? "Stop" : "Play");
    play.setToggleState (proc.preview, dontSendNotification);
    handle.repaint();
    bassHandle.repaint();
    keyboard.repaint();
}
