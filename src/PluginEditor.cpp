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
Colour degreeColour (int d) { return d == 4 || d == 6 ? tense : d == 1 || d == 3 ? moving : stable; }

//==============================================================================
Look::Look()
{
    setColour (PopupMenu::backgroundColourId, well);
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::headerTextColourId, dim);
    setColour (PopupMenu::highlightedBackgroundColourId, line);
    setColour (PopupMenu::highlightedTextColourId, text);
    setColour (ComboBox::textColourId, text);
    setColour (TooltipWindow::backgroundColourId, well);
    setColour (TooltipWindow::textColourId, text);
    setColour (TooltipWindow::outlineColourId, line);
}

void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    g.setColour (well); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 5);
    Path p; const float x = (float) w - 16, y = (float) h * 0.5f;
    p.startNewSubPath (x - 4, y - 2); p.lineTo (x, y + 2.5f); p.lineTo (x + 4, y - 2);
    g.setColour (dim); g.strokePath (p, PathStrokeType (1.8f));
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (6, 0, b.getWidth() - 28, b.getHeight()); l.setFont (font (15.0f)); }

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat();
    g.setColour (b.getToggleState() ? accent : over || down ? line : well);
    g.fillRoundedRectangle (r, 5);
    if (b.getProperties().contains ("outline")) { g.setColour (stable); g.drawRoundedRectangle (r.reduced (1), 5, 1.6f); }
}
void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? ink : text.withAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.setFont (font (15.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred, 1);
}
void Look::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&)
{
    const float cy = (float) y + (float) h * 0.5f;
    g.setColour (well); g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3);
    g.setColour (dim);  g.fillRoundedRectangle ((float) x, cy - 3, jmax (0.0f, pos - (float) x), 6, 3);
    g.setColour (accent); g.fillEllipse (pos - 7, cy - 7, 14, 14);
}

//==============================================================================
static TextLayout helpLayout (const String& t)
{
    AttributedString s;
    s.setLineSpacing (1.0f);
    s.append (t.upToFirstOccurrenceOf ("\n", false, false) + "\n", font (16.0f, true), text);
    s.append (t.fromFirstOccurrenceOf ("\n", false, false), font (15.0f), text);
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
    g.setColour (well); g.fillRoundedRectangle (r, 6);
    g.setColour (dim);  g.drawRoundedRectangle (r.reduced (0.5f), 6, 1);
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
void Segments::paint (Graphics& g) { drawOptions (g, getLocalBounds(), options, selected, isEnabled()); }
void drawOptions (Graphics& g, Rectangle<int> area, const StringArray& options, int selected, bool enabled)
{
    const auto r = area.toFloat();
    g.setColour (well); g.fillRoundedRectangle (r, 5);
    const float w = r.getWidth() / (float) options.size();
    for (int i = 0; i < options.size(); ++i)
    {
        const auto c = Rectangle<float> (r.getX() + (float) i * w, r.getY(), w, r.getHeight());
        if (i == selected) { g.setColour (accent); g.fillRoundedRectangle (c.reduced (2), 4); }
        g.setColour ((i == selected ? ink : text).withAlpha (enabled ? 1.0f : 0.4f));
        g.setFont (font (15.0f));
        g.drawFittedText (options[i], c.reduced (3, 0).toNearestInt(), Justification::centred, 1, 0.7f);
    }
}
void Segments::mouseDown (const MouseEvent& e)
{
    if (isEnabled())
        attachment->setValueAsCompleteGesture ((float) optionAt (e.x));
}

//==============================================================================
static void drawChordName (Graphics& g, const String& name, Rectangle<float> r, float size)
{
    g.setFont (font (size, true));
    g.drawFittedText (name, r.toNearestInt(), Justification::centredLeft, 1, 0.6f);
}

static void drawBassGrip (Graphics& g, Rectangle<int> r, Colour back, Colour front)
{
    g.setColour (back); g.fillRoundedRectangle (r.toFloat(), 4);
    g.setColour (front); g.setFont (font (12.0f, true));
    g.drawText ("Bass", r, Justification::centred, false);
}

Pad::Pad (ChordShaperProcessor& p, int r, int d) : proc (p), row (r), degree (d)
{
    setMouseCursor (MouseCursor::PointingHandCursor);
    refresh();
}
String Pad::helpAt (Point<int> p) const { return addArea().contains (p) ? String (help::padAdd) : bassArea().contains (p) ? String (help::bassGrip) : String (help::padRows[row]) + help::padUse; }
void Pad::refresh()
{
    const int k = proc.choice ("key"), s = proc.choice ("scale");
    chord = theory::gridChord (row, k, s, degree, proc.choice ("type"));
    name = String::fromUTF8 (theory::chordName (chord).c_str());
    label = String::fromUTF8 (theory::gridLabel (row, k, s, degree).c_str());
    repaint();
}
void Pad::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto colour = row == theory::leadRow ? tense : degreeColour (degree);
    const bool on = lit || pressed;
    const bool solid = row == theory::scaleRow || on;
    g.setColour (on ? accent : solid ? colour : panel);
    g.fillRoundedRectangle (r, 6);
    if (! solid) { g.setColour (colour); g.fillRoundedRectangle (r.removeFromLeft (4), 2); }
    if (isMouseOver() && ! on) { g.setColour (Colours::white.withAlpha (0.10f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6); }

    auto t = getLocalBounds().toFloat().reduced (12, 7);
    g.setColour (solid ? ink.withAlpha (0.8f) : dim);
    g.setFont (font (14.0f));
    g.drawText (label, t.removeFromTop (18), Justification::topLeft, false);
    g.setColour (solid ? ink : text);
    drawChordName (g, name, isMouseOver() ? t.withRight ((float) bassArea().getX() - 2) : t, row == theory::scaleRow ? 25.0f : 19.0f);
    if (isMouseOver()) drawBassGrip (g, bassArea(), solid ? ink : line, text);

    const auto a = addArea().toFloat().withSizeKeepingCentre (10, 10);
    g.setColour (solid ? ink.withAlpha (0.8f) : dim);
    g.fillRect (a.withSizeKeepingCentre (10, 1.8f)); g.fillRect (a.withSizeKeepingCentre (1.8f, 10));
}
void Pad::mouseDown (const MouseEvent& e)
{
    if (addArea().contains (e.getPosition()))
    {
        for (int i = 0; i < ChordShaperProcessor::numSlots; ++i)
            if (! proc.getSlot (i).valid()) { proc.setSlot (i, chord); break; }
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
    return ! proc.getSlot (index).valid() ? (compact ? emptyHelp : help::slotEmpty) : removeArea().contains (p) ? help::slotRemove : bassArea().contains (p) ? help::bassGrip
         : minusArea().contains (p) ? help::slotShorter : plusArea().contains (p) ? help::slotLonger : compact ? openHelp : help::slot;
}
void Slot::paint (Graphics& g)
{
    const auto c = proc.getSlot (index);
    const bool light = pressed || (c.valid() && proc.playingSlot.load() == index);
    const auto r = getLocalBounds().toFloat();
    if (! c.valid())
    {
        g.setColour (well); g.fillRoundedRectangle (r, 6);
        g.setColour (dim); g.setFont (font (15.0f));
        g.drawText (String (index + 1), r, Justification::centred, false);
    }
    else
    {
        // Two tones, two buttons: the top half plays the chord, the bottom half has - and + for its length.
        const auto bottom = lengthArea(), top = getLocalBounds().withBottom (bottom.getY());
        const auto mouse = getMouseXYRelative();
        const auto half = [&] (Rectangle<int> area, Colour colour)
        {
            Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (area);
            g.setColour (isMouseOver() && area.contains (mouse) ? colour.brighter (0.12f) : colour);
            g.fillRoundedRectangle (r, 6);
        };
        half (top, light ? accent : line);
        const auto words = bottom.withTrimmedLeft (minusArea().getWidth()).withTrimmedRight (plusArea().getWidth());
        if (! words.isEmpty()) half (words, panel);
        half (minusArea(), panel);
        half (plusArea(), panel);

        g.setColour (light ? ink : text);
        auto space = top.toFloat().withTrimmedLeft (compact ? 10.0f : 12.0f).withTrimmedRight ((compact ? 4.0f : 26.0f) + (proc.hasOwnRhythm (index) ? 10.0f : 0.0f));
        if (isMouseOver()) space.setRight ((float) bassArea().getX() - 2);
        drawChordName (g, String::fromUTF8 (theory::chordName (c).c_str()), space, 18.0f);
        if (isMouseOver()) drawBassGrip (g, bassArea(), light ? ink : well, text);
        const auto x = removeArea().toFloat().withSizeKeepingCentre (8, 8);
        g.setColour (light ? ink.withAlpha (0.8f) : dim);
        if (! compact) { g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 1.6f); g.drawLine ({ x.getBottomLeft(), x.getTopRight() }, 1.6f); }

        if (proc.hasOwnRhythm (index))                        // it has its own rhythm
        {
            g.setColour ((light ? ink : moving).withAlpha (proc.rhythmOn() ? 1.0f : 0.4f));
            g.fillEllipse (Rectangle<float> (7, 7).withCentre ({ (float) getWidth() - (compact ? 9.0f : 30.0f), (float) top.getCentreY() }));
        }

        g.setColour (text);
        g.setFont (font (14.0f));
        const int beats = proc.getBeats (index), edge = compact ? 22 : 26;
        g.drawFittedText (lengthText (beats), bottom.reduced (edge - 2, 0), Justification::centred, 1, 0.75f);
        const auto sign = [&] (Rectangle<int> area, int direction)
        {
            const auto a = area.toFloat();
            g.setColour (text.withAlpha (proc.steppedBeats (index, direction) == beats ? 0.25f : 1.0f));   // faint at the limit
            g.fillRect (a.withSizeKeepingCentre (10, 1.8f));
            if (direction > 0) g.fillRect (a.withSizeKeepingCentre (1.8f, 10));
        };
        sign (bottom.withWidth (edge), -1);
        sign (bottom.withLeft (getWidth() - edge), 1);
    }
    if (selected && c.valid()) { g.setColour (accent); g.drawRoundedRectangle (r.reduced (1), 6, 2); }
    if (over) { g.setColour (accent); g.drawRoundedRectangle (r.reduced (1), 6, 2); }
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
    bassOnly = bassArea().contains (e.getPosition());
    pressed = true;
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
void Slot::mouseUp (const MouseEvent&) { if (pressed) { pressed = false; if (onSelect == nullptr) proc.stopAudition(); repaint(); } }
void Slot::itemDropped (const SourceDetails& d)
{
    over = false;
    const auto s = d.description.toString();
    const auto v = s.fromFirstOccurrenceOf (":", false, false);
    if (s.startsWith ("pad:")) proc.setSlot (index, theory::Chord::unpack ((uint64_t) v.getLargeIntValue()));
    else if (s.startsWith ("slot:") && isPositiveAndBelow (v.getIntValue(), ChordShaperProcessor::numSlots)) proc.swapSlots (v.getIntValue(), index);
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
    g.setColour (on ? stable : well); g.fillRoundedRectangle (getLocalBounds().toFloat(), 5);
    g.setColour (on ? ink : dim); g.setFont (font (15.0f, true));
    g.drawFittedText (bassOnly ? "Drag bass" : "Drag chords", getLocalBounds().reduced (3, 0), Justification::centred, getHeight() > 40 ? 2 : 1, 0.8f);
}
File writeMidiFile (const MidiFile& midi, const String& name)
{
    const auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("ChordShaper");
    dir.createDirectory();
    const auto f = dir.getChildFile (File::createLegalFileName (name.replace ("#", "s").replaceCharacter (' ', '-')).substring (0, 80) + ".mid");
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
                  : n >= z.slotLow && n <= z.slotHigh ? (z.slotHigh - z.slotLow >= 8 ? help::keySlots16 : help::keySlots) : help::keyboard, z);
}
void Keyboard::paint (Graphics& g)
{
    const bool trig = proc.choice ("keys") != 0 && ! proc.listening;
    const auto zone = [&] (int a, int b, const String& t, Colour c)
    {
        const float x0 = keyBounds (a).getX(), x1 = b >= high ? (float) getWidth() : keyBounds (b).getRight();
        g.setColour (c); g.fillRect (x0 + 1, 15.0f, x1 - x0 - 2, 3.0f);
        g.setFont (font (13.0f));
        g.drawText (t, Rectangle<float> (x0 + 1, 0, x1 - x0, 14), Justification::centredLeft, false);
    };
    if (trig)
    {
        const auto& z = proc.keyLayout();
        zone (z.slotLow, z.slotHigh, "Slots 1-" + String (z.slotHigh - z.slotLow + 1), moving);
        zone (z.padLow, z.padHigh, "Chords", stable);
        zone (z.melodyLow, high, "Melody", dim);
    }
    for (int black = 0; black < 2; ++black)
        for (int n = low; n <= high; ++n)
        {
            if (isBlack (n) != (black == 1)) continue;
            const auto r = keyBounds (n).reduced (0.75f, 0);
            const bool on = proc.sounding[(size_t) n].load() || proc.pressed[(size_t) n].load();
            g.setColour (on ? tense : black ? ink : Colour (0xffe6e1d5));
            g.fillRoundedRectangle (r, 2.5f);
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
    g.fillAll (ground);
    g.setColour (text); g.setFont (font (20.0f, true));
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
    g.setColour (dim); g.setFont (font (15.0f));
    g.drawFittedText (status, 20, 34, 304, 38, Justification::topLeft, 2, 1.0f);

    // The melody, drawn as a piano roll
    const Rectangle<float> roll (20, 80, 304, 140);
    g.setColour (well); g.fillRoundedRectangle (roll, 6);
    if (! melody.notes.empty())
    {
        int lo = 127, hi = 0;
        for (auto& n : melody.notes) { lo = jmin (lo, n.pitch); hi = jmax (hi, n.pitch); }
        const float len = (float) (std::ceil (jmax (1.0, theory::melodyEnd (melody) - 0.1) / melody.beatsPerBar) * melody.beatsPerBar);
        const auto in = roll.reduced (10);
        const float h = jmin (10.0f, in.getHeight() / (float) (hi - lo + 1));
        const float top = in.getCentreY() - h * (float) (hi - lo + 1) * 0.5f;
        g.setColour (panel);
        const int step = melody.beatsPerBar * jmax (1, (int) (len / (float) melody.beatsPerBar / 32.0f));
        for (int b = 0; b <= (int) len; b += step) g.fillRect (in.getX() + in.getWidth() * (float) b / len, in.getY(), 1.0f, in.getHeight());
        g.setColour (moving);
        for (auto& n : melody.notes)
        {
            const float x = in.getX() + in.getWidth() * (float) n.start / len;
            const float w = jmin (in.getRight() - x, jmax (2.0f, in.getWidth() * (float) n.length / len - 1.0f));
            g.fillRoundedRectangle (x, top + h * (float) (hi - n.pitch), w, jmax (2.0f, h - 1), 1.5f);
        }
    }

    if (variations.empty())
    {
        g.setColour (well); g.fillRoundedRectangle (336, 6, 624, 340, 6);
        g.setColour (dim); g.setFont (font (16.0f));
        g.drawFittedText ("Eight chord versions of your melody will show up here.", 436, 150, 424, 60, Justification::centred, 2);
        return;
    }
    for (int i = 0; i < (int) variations.size(); ++i)
    {
        const auto& v = variations[(size_t) i];
        const bool sel = i == selected;
        auto r = rowBounds (i).toFloat();
        g.setColour (sel ? accent : i == hover ? line : panel); g.fillRoundedRectangle (r, 6);
        g.setColour (sel ? ink : text); g.setFont (font (16.0f, true));
        g.drawText (v.name, r.removeFromLeft (100).withTrimmedLeft (12), Justification::centredLeft, false);
        g.setColour (sel ? ink.withAlpha (0.8f) : dim); g.setFont (font (14.0f));
        g.drawText (String (roundToInt (v.fit * 100)) + "% fit", r.removeFromRight (62).withTrimmedRight (10), Justification::centredRight, false);
        const float w = r.getWidth() / (float) jmax (4, (int) v.chords.size());
        for (int c = 0; c < (int) v.chords.size(); ++c)
        {
            auto cell = Rectangle<float> (r.getX() + w * (float) c, r.getY(), w, r.getHeight()).reduced (2, 6);
            g.setColour (degreeColour (v.functions[(size_t) c])); g.fillRoundedRectangle (cell, 4);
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
      octave (p, "octave", { help::octave }), handle (p, false), bassHandle (p, true), keyboard (p), melodyPanel (p), sketchpad (p), rhythmpad (p)
{
    setLookAndFeel (&look);
    helpWindow.setLookAndFeel (&look);
    addAndMakeVisible (content);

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
    for (int i = 0; i < proc.numSlots; ++i) content.addAndMakeVisible (slots.add (new ui::Slot (proc, i)));
    content.addAndMakeVisible (handle);
    content.addAndMakeVisible (bassHandle);
    content.addAndMakeVisible (keyboard);

    content.addAndMakeVisible (fromMelody);
    fromMelody.setTooltip (help::fromMelody);
    fromMelody.onClick = [this] { showMelody (! melodyPanel.isVisible()); };
    melodyPanel.close.onClick = [this] { showMelody (false); };
    content.addChildComponent (melodyPanel);
    melodyPanel.regenerate();

    content.addAndMakeVisible (openSketchpad);
    openSketchpad.setTooltip (help::sketchpad);
    openSketchpad.getProperties().set ("outline", true);
    openSketchpad.onClick = [this] { showSketchpad (true); };
    content.addAndMakeVisible (openRhythmpad);
    openRhythmpad.setTooltip (help::rhythmpad);
    openRhythmpad.getProperties().set ("outline", true);
    openRhythmpad.onClick = [this] { showRhythmpad (true); };
    content.addChildComponent (drums);
    drums.setTooltip (help::drums);
    drums.onClick = [this] { proc.practiceDrums = ! proc.practiceDrums.load(); drums.setToggleState (proc.practiceDrums, dontSendNotification); };
    content.addChildComponent (closeSketchpad);
    closeSketchpad.setTooltip (help::mainScreen);
    closeSketchpad.onClick = [this] { showSketchpad (false); showRhythmpad (false); };
    for (size_t i = 0; i < theory::genres().size(); ++i)
    {
        const auto& g = theory::genres()[i];
        if (i == 1 || (i > 1 && g.electronic != theory::genres()[i - 1].electronic)) genre.addSectionHeading (g.electronic ? "Electronic" : "Other styles");
        genre.addItem (g.name, (int) i + 1);
    }
    genre.setSelectedId (proc.genre + 1, dontSendNotification);
    genre.onChange = [this] { if (rhythmpad.isVisible()) { proc.genre = genre.getSelectedId() - 1; rhythmpad.repaint(); } else sketchpad.setGenre (genre.getSelectedId() - 1); };
    content.addChildComponent (genre);
    content.addChildComponent (sketchpad);
    content.addChildComponent (rhythmpad);

    content.addAndMakeVisible (helpButton);
    helpButton.setTooltip (help::button);
    helpButton.onClick = [this] { setHelp (! proc.showHelp); };
    setHelp (proc.showHelp);

    if (proc.showRhythmpad) showRhythmpad (true); else showSketchpad (proc.showSketchpad);              // also lays everything out
    const int w = proc.editorWidth;                  // read first: setting the limits below resizes the window
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setResizeLimits (735, 480, 1960, 1280);
    setSize (w, roundToInt (w * (double) designH / designW));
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

void ChordShaperEditor::paint (Graphics& g) { g.fillAll (ui::ground); }

void ChordShaperEditor::resized()
{
    content.setBounds (0, 0, designW, designH);
    content.setTransform (AffineTransform::scale ((float) getWidth() / designW));
    proc.editorWidth = getWidth();
}

void ChordShaperEditor::layout()
{
    content.setBounds (0, 0, designW, designH);
    const bool sketch = sketchpad.isVisible();
    if (rhythmpad.isVisible())
    {
        genre.setBounds (146, 18, 166, 32); rhythm.setBounds (320, 18, 90, 32); drums.setBounds (418, 18, 102, 32); sound.setBounds (644, 18, 134, 32);
    }
    else rhythm.setBounds (190, 410, 82, 32);
    if (rhythmpad.isVisible()) {}
    else if (sketch) { key.setBounds (146, 18, 66, 32); scale.setBounds (220, 18, 154, 32); sound.setBounds (644, 18, 134, 32); }
    else        { key.setBounds (166, 18, 84, 32); scale.setBounds (258, 18, 154, 32); sound.setBounds (636, 18, 140, 32); }
    if (sketch) genre.setBounds (382, 18, 136, 32);
    detect.setBounds (420, 18, 156, 32); closeSketchpad.setBounds (526, 18, 110, 32);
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
    type.setBounds (108, 284, 452, 32);  voicing.setBounds (642, 284, 318, 32);
    inversion.setBounds (108, 324, 200, 32); octave.setBounds (376, 324, 184, 32);
    smooth.setBounds (642, 324, 102, 32); bass.setBounds (750, 324, 102, 32); keys.setBounds (858, 324, 102, 32);
    strum.setBounds (108, 364, 200, 32); human.setBounds (400, 364, 160, 32); melody.setBounds (642, 364, 210, 32); slotKeys.setBounds (858, 364, 102, 32);

    play.setBounds (20, 410, 64, 32); sync.setBounds (90, 410, 94, 32); presets.setBounds (278, 410, 108, 32); clear.setBounds (392, 410, 54, 32);
    openSketchpad.setBounds (452, 410, 90, 32); openRhythmpad.setBounds (548, 410, 92, 32); fromMelody.setBounds (646, 410, 146, 32); handle.setBounds (798, 410, 86, 32); bassHandle.setBounds (888, 410, 72, 32);
    melodyPanel.setBounds (0, 58, designW, 348);
    for (int i = 0; i < slots.size(); ++i) slots[i]->setBounds (20 + i % 8 * 118, i < 8 ? 450 : 498, 114, 44);
    keyboard.setBounds (20, 552, 940, 76);
}

void ChordShaperEditor::Content::paint (Graphics& g)
{
    g.setColour (ui::text);
    g.setFont (ui::font (22.0f, true));
    g.drawText (e.sketchpad.isVisible() ? "Sketchpad" : e.rhythmpad.isVisible() ? "Rhythmpad" : "ChordShaper", 20, 18, 140, 32, Justification::centredLeft, false);
    if (e.sketchpad.isVisible() || e.rhythmpad.isVisible()) return;               // they draw the rest themselves

    g.setFont (ui::font (15.0f));
    g.setColour (ui::dim);
    const auto label = [&g] (const char* t, int x, int y, int w, Justification j = Justification::centredLeft) { g.drawText (t, x, y, w, 32, j, false); };
    label ("Sound", 576, 18, 52, Justification::centredRight);
    label ("In key", 20, 84, 84); label ("Leads to", 20, 154, 84); label ("Borrowed", 20, 222, 84);
    label ("Chord", 20, 284, 84); label ("Voicing", 576, 284, 62);
    label ("Inversion", 20, 324, 84); label ("Octave", 320, 324, 54);
    label ("Strum", 20, 364, 84); label ("Humanise", 324, 364, 72); label ("Melody", 576, 364, 62);
}

// The words beside a control give the same help as the control.
String ChordShaperEditor::Content::helpAt (Point<int> p) const
{
    if (e.sketchpad.isVisible() || e.rhythmpad.isVisible()) return {};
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

// These name the keys to press, which depend on the 16 slot keys button.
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
        if (proc.listening)                              // its button is about to disappear
        {
            proc.listening = false;
            detect.setButtonText ("Detect key"); detect.setToggleState (false, dontSendNotification);
        }
    }
    genre.setVisible (other); closeSketchpad.setVisible (other);
    genre.setTooltip (pads ? help::rhythmGenre : help::genre);
    detect.setVisible (! other);
    key.setVisible (! pads); scale.setVisible (! pads); drums.setVisible (pads);
    rhythm.setVisible (! proc.showSketchpad);
    content.repaint();
}

void ChordShaperEditor::showMelody (bool show)
{
    if (show && sketchpad.isVisible()) showSketchpad (false);
    if (show && rhythmpad.isVisible()) showRhythmpad (false);
    if (! show && proc.capturing) proc.finishCapture();
    melodyPanel.setVisible (show);
    fromMelody.setToggleState (show, dontSendNotification);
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

void ChordShaperEditor::timerCallback()
{
    const int hash = proc.choice ("key") + 12 * (proc.choice ("scale") + 32 * proc.choice ("type"));
    if (hash != lastKeyHash) { lastKeyHash = hash; for (auto* p : pads) p->refresh(); }

    if (helpWindow.on != proc.showHelp) setHelp (proc.showHelp);     // a saved set was loaded while the window was open
    if (sketchpad.isVisible() != proc.showSketchpad) showSketchpad (proc.showSketchpad);
    if (rhythmpad.isVisible() != proc.showRhythmpad) showRhythmpad (proc.showRhythmpad);
    if (genre.getSelectedId() != proc.genre + 1) genre.setSelectedId (proc.genre + 1, dontSendNotification);
    if (sketchpad.isVisible()) sketchpad.tick();
    if (rhythmpad.isVisible()) rhythmpad.tick();
    rhythm.setButtonText (proc.rhythmOn() ? "Rhythm on" : "Rhythm off");
    drums.setToggleState (proc.practiceDrums, dontSendNotification);
    if (melodyPanel.isVisible()) melodyPanel.tick();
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
