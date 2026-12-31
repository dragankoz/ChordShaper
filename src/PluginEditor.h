#pragma once
#include "PluginProcessor.h"
#include "Help.h"
#include <random>

namespace ui
{
// ChordShaper's own colours, a dark set and a light one. useDark() swaps them, and everything reads them as it draws.
struct Colours
{
    juce::Colour gap, ground, panel, well, hover, frame,           // between sections, a section, an empty slot, a control, under the mouse, thin outlines
                 text, dim, accent, onAccent, fill,                // accent marks what is on, fill is how far a slider is
                 cellA, cellB, bandTop, bandBottom, whiteKey, blackKey;
};
extern const Colours darkColours, lightColours;
extern Colours now;
const juce::Colour stable { 0xff8cc5ae }, moving { 0xffe9bf62 }, tense { 0xffe5846a }, ink { 0xff17242a }, pale { 0xfff1ece0 };   // the chord colours, and what is written on them
juce::Colour lineColour (juce::Colour);                            // a chord colour for thin lines: deeper when the background is light
void useDark (bool);
bool desktopIsDark();                                              // the light or dark setting in Windows or macOS
inline bool (*isDark)() = desktopIsDark;                           // the tests replace it

void drawBox (juce::Graphics&, juce::Rectangle<float>, juce::Colour fill, float edge = 1.0f);   // flat, with a thin outline
juce::Rectangle<float> slim (juce::Rectangle<int>);                // where a control's box is drawn, a little less high than the area it can be clicked in
juce::Font font (float size, bool bold = false);
juce::Colour degreeColour (int degree);
juce::File writeMidiFile (const juce::MidiFile&, const juce::String& name);   // in the temp folder
void drawOptions (juce::Graphics&, juce::Rectangle<int>, const juce::StringArray&, int selected, bool enabled);

struct Look : juce::LookAndFeel_V4
{
    Look();
    void updateColours();
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15.0f); }
    juce::Font getPopupMenuFont() override { return font (16.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
};

// A component whose help depends on where the mouse is.
struct HelpArea
{
    virtual ~HelpArea() = default;
    virtual juce::String helpAt (juce::Point<int>) const = 0;
};
juce::String helpFor (const juce::Component*, juce::Point<int>);
juce::String keyHelp (const char* text, const zones::Layout&);     // fills in which keys do what

// The popup descriptions. Only the Help button has one while help is off.
struct HelpWindow : juce::TooltipWindow
{
    HelpWindow (juce::Component& parent, juce::Component& b) : TooltipWindow (&parent, 350), button (b)
    { setOpaque (false); setInterceptsMouseClicks (false, false); }
    juce::String getTipFor (juce::Component&) override;
    juce::Component& button; bool on = false;
};

// A row of options, one selected.
struct Segments : juce::Component, HelpArea
{
    Segments (ChordShaperProcessor&, const char* id, juce::StringArray helpTexts);
    juce::String helpAt (juce::Point<int>) const override;
    int optionAt (int x) const { return juce::jlimit (0, options.size() - 1, x * options.size() / juce::jmax (1, getWidth())); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::StringArray options, helpTexts; int selected = 0;   // one help text for each option, or one for them all
    bool overruled = false;                                    // something else is in charge, so none is shown as selected
    std::function<void()> onPick;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// The same row of options for something that isn't a parameter.
struct Choice : juce::Component, HelpArea
{
    Choice (juce::StringArray o, juce::StringArray h) : options (std::move (o)), helpTexts (std::move (h)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    int optionAt (int x) const { return juce::jlimit (0, options.size() - 1, x * options.size() / juce::jmax (1, getWidth())); }
    juce::String helpAt (juce::Point<int> p) const override { return helpTexts[helpTexts.size() == 1 ? 0 : optionAt (p.x)]; }
    void paint (juce::Graphics& g) override { drawOptions (g, getLocalBounds(), options, selected, isEnabled()); }
    void mouseDown (const juce::MouseEvent& e) override { if (isEnabled() && onPick != nullptr) onPick (optionAt (e.x)); }
    void show (int option) { if (option != selected) { selected = option; repaint(); } }
    juce::StringArray options, helpTexts; int selected = 0;
    std::function<void (int)> onPick;
};

struct Pad : juce::Component, HelpArea
{
    juce::String helpAt (juce::Point<int>) const override;
    Pad (ChordShaperProcessor&, int row, int degree);
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::Rectangle<int> addArea() const { return getLocalBounds().removeFromRight (30).removeFromTop (30); }
    juce::Rectangle<int> bassArea() const { return getLocalBounds().removeFromRight (42).removeFromBottom (28).reduced (4); }   // drag from here for the bass note alone
    ChordShaperProcessor& proc; const int row, degree;
    theory::Chord chord; juce::String name, label; int use = 0;     // how much the genre uses it, see theory::genreUse
    bool lit = false, pressed = false, bassOnly = false;
};

struct Slot : juce::Component, juce::DragAndDropTarget, HelpArea
{
    juce::String helpAt (juce::Point<int>) const override;
    Slot (ChordShaperProcessor&, int index, bool compact = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInDragSource (const SourceDetails& d) override 
    {
        const auto s = d.description.toString();
        return ! s.startsWith ("bass") && (s != "rhythm" || (onRhythm != nullptr && proc.getSlot (index).valid()));
    }
    void itemDragEnter (const SourceDetails&) override { over = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { over = false; repaint(); }
    void itemDropped (const SourceDetails&) override;
    juce::Rectangle<int> removeArea() const { return compact ? juce::Rectangle<int>() : getLocalBounds().removeFromRight (26).removeFromTop (getHeight() / 2); }
    juce::Rectangle<int> bassArea() const { return { getWidth() - (compact ? 32 : 58) - (proc.hasOwnRhythm (index) ? 10 : 0), 3, 28, getHeight() / 2 - 5 }; }          // drag from here for the bass note alone
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::Rectangle<int> lengthArea() const { return getLocalBounds().withTrimmedTop (getHeight() / 2); }   // the rest plays the chord
    juce::Rectangle<int> minusArea() const { return lengthArea().withWidth (compact ? 24 : getWidth() / 2); }     // in Sketchpad the words between them open the chord
    juce::Rectangle<int> plusArea() const { return lengthArea().withTrimmedLeft (compact ? getWidth() - 24 : getWidth() / 2); }
    juce::String lengthText (int beats) const;
    void showLengths();
    void showBass();
    void chooseBass (int semitones);                               // above the chord's root
    ChordShaperProcessor& proc; const int index; const bool compact; bool over = false, pressed = false, selected = false, bassOnly = false;
    std::function<void()> onSelect;                                // Sketchpad and Rhythmpad: a click opens the chord instead of only playing it
    std::function<void()> onHighlight;                             // the main screen: a click also marks the slot, for the Delete key
    std::function<void()> onRhythm;                                // Rhythmpad: a rhythm from the list was dropped here
    const char *openHelp = help::sketchSlot, *emptyHelp = help::sketchEmpty;
};

struct DragHandle : juce::Component, juce::SettableTooltipClient
{
    DragHandle (ChordShaperProcessor&, bool bassOnly);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool ready() const;
    juce::File writeFile() const;
    ChordShaperProcessor& proc; const bool bassOnly; bool dragging = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

struct Keyboard : juce::Component, HelpArea
{
    juce::String helpAt (juce::Point<int>) const override;
    explicit Keyboard (ChordShaperProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> keyBounds (int note) const;
    int noteAt (juce::Point<float>) const;
    enum Light { off, pressed, playing };
    Light lightOf (int note) const;
    static juce::Colour colourOf (Light, bool black);
    void press (int note);
    static constexpr int low = 24, high = 96;
    ChordShaperProcessor& proc; int held = -1;
};

// The three screens, across the top of the window.
void drawLogo (juce::Graphics&, juce::Rectangle<float>);           // the Grooves mark, the same drawing as logo/icon.svg

struct Tabs : juce::Component, HelpArea
{
    static constexpr int height = 32, tabWidth = 156;
    Tabs() { setMouseCursor (juce::MouseCursor::NormalCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (const int t = tabAt (e.getPosition()); t >= 0 && t != open && onPick != nullptr) onPick (t); }
    void mouseMove (const juce::MouseEvent& e) override { if (const int t = tabAt (e.getPosition()); t != hover) { hover = t; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    juce::String helpAt (juce::Point<int>) const override;
    juce::Rectangle<int> tabArea (int i) const { return { 38 + i * (tabWidth + 2), 4, tabWidth, height - 4 }; }
    juce::Rectangle<int> logoArea() const { return { 9, 4, 24, 24 }; }
    juce::Rectangle<int> buildArea() const { return { getWidth() - 340, 4, 324, height - 4 }; }
    static juce::String buildText();                               // version, build number, and when it was built in this computer's time
    int tabAt (juce::Point<int> p) const { for (int i = 0; i < 3; ++i) if (tabArea (i).contains (p)) return i; return -1; }
    void show (int tab) { open = tab; repaint(); }
    int open = 0, hover = -1;                                      // 0 ChordShaper, 1 ProgressionShaper, 2 RhythmShaper
    std::function<void (int)> onPick;
};

// Chord versions built around a melody. Covers the chord pads while it is open.
struct MelodyPanel : juce::Component, HelpArea
{
    juce::String helpAt (juce::Point<int> p) const override { return rowAt (p) >= 0 ? help::variation : help::melodyPanel; }
    explicit MelodyPanel (ChordShaperProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { const int r = rowAt (e.getPosition()); if (r != hover) { hover = r; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void visibilityChanged() override { proc.hearMelody = isVisible() && hear.getToggleState(); }
    void tick();
    void listen();
    void load (const juce::File&);
    void melodyArrived();
    void regenerate();
    void choose (int row);
    juce::Rectangle<int> rowBounds (int i) const { return { 336, 6 + i * 43, 624, 39 }; }
    int rowAt (juce::Point<int> p) const { for (int i = 0; i < (int) variations.size(); ++i) if (rowBounds (i).contains (p)) return i; return -1; }
    ChordShaperProcessor& proc;
    juce::TextButton record { "Listen to track" }, open { "Load MIDI file" }, hear { "Hear melody" }, more { "More ideas" }, close { "Close" };
    juce::String message;
    std::vector<theory::Variation> variations;
    theory::Melody melody;
    std::unique_ptr<juce::FileChooser> chooser;
    unsigned seed = 0; int selected = -1, hover = -1, keyHash = -1;
};

// Build a chord: any root, any shape or notes, and any bass note. Covers the chord pads while it is open.
struct Builder : juce::Component, HelpArea
{
    static constexpr int top = 58, gridX = 108, gridW = 852, maxNotes = 10;
    explicit Builder (ChordShaperProcessor&);
    juce::String helpAt (juce::Point<int>) const override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void start (int slot);                                         // on that slot's chord, or the key's own if there is none
    void open (int slot);                                          // the slot that Replace changes, or -1. Shows its chord
    void tick();
    void setRoot (int pc);                                         // moves the shape. A chosen bass note stays where it is
    void setShape (uint32_t mask) { chord.mask = mask; repaint(); }
    void toggleNote (int interval);
    void setBass (int pc) { chord.bass = theory::mod12 (pc - chord.root); repaint(); }
    void putIn (int slot);
    static juce::Rectangle<int> cell (int i, int y, int h) { const int a = gridX + i * gridW / 12, b = gridX + (i + 1) * gridW / 12; return { a, y, b - a, h }; }
    static juce::Rectangle<int> nameArea() { return { gridX, 8, 210, 46 }; }
    static juce::Rectangle<int> rootArea (int pc) { return cell (pc, 64, 28); }
    static juce::Rectangle<int> shapeArea (int i) { return cell (i % 12, 102 + i / 12 * 29, 28); }
    static juce::Rectangle<float> keyArea (int key);               // three octaves from C, so any root has two octaves above it
    static juce::Rectangle<int> bassArea (int pc) { return cell (pc, 296, 28); }
    int intervalOf (int key) const { const int i = key - chord.root; return i < 0 ? i + 12 : i > 23 ? i - 12 : i; }   // keys out of reach count as the same note in reach
    int keyAt (juce::Point<int>) const;                            // or -1

    ChordShaperProcessor& proc;
    theory::Chord chord;
    int slot = -1;
    juce::TextButton add, replace, close { "Close" };
    std::function<void (int)> onSlot;                              // a chord was put there

private:
    juce::uint64 seen = 0;                                         // the slot's chord when it was last read
    bool pressed = false, onName = false;
};

// Sketchpad: pick a chord and the ones that could follow fan out to the right. It edits the same slots as the main screen,
// and covers everything between the top row and the keyboard while it is open.
struct Sketchpad : juce::Component, HelpArea, private juce::Timer
{
    static constexpr int top = 58;                                 // its place in the window. Positions inside count from the window's top
    explicit Sketchpad (ChordShaperProcessor&);
    juce::String helpAt (juce::Point<int>) const override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { held = false; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;
    void tick();                                                   // 30 times a second while it is open
    void setGenre (int);

    struct Node
    {
        enum Kind { ring, past, active, option } kind; int slot;   // the slot it stands for, or -1
        theory::Chord chord; juce::String name, why; juce::Colour colour;
        juce::Rectangle<float> area; float size = 15;              // text size
        bool solid = true, dashed = false, chosen = false, fold = false;
        juce::Path link; float linkWidth = 0;
    };
    const Node* nodeAt (juce::Point<int>) const;
    void press (const Node&);                                      // a double click: picks it
    void preview (const theory::Chord&);                           // a click: only plays it
    void select (int slot);
    void removeSelected();                                         // the Delete key
    void moreIdeas();
    void cutAfter();
    void clearAll();
    void finishMoving() { moveStart = 0; stopTimer(); repaint(); }

    ChordShaperProcessor& proc;
    std::vector<Node> nodes;
    juce::TextButton more { "More ideas" }, cut { "Cut after this" }, play { "Play" }, sync { "Follow Live" }, clear { "Clear" };
    juce::OwnedArray<Slot> slots;
    DragHandle handle, bassHandle;
    int activeSlot = -1, page = 0;
    bool full = false;                                             // the open chord is in the last slot, so nothing can follow

private:
    std::vector<int> filled() const;                               // the slots in use, in order
    int activePosition (const std::vector<int>&) const;            // where the open chord is among them
    void keepStart();                                              // puts the first chord in slot 1 if there are none yet
    void hear (const theory::Chord&);
    void rebuild();
    void moveIn (juce::Point<float> from);
    void timerCallback() override;
    juce::uint64 stateHash() const;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;
    juce::Point<float> activeAt, cameFrom;
    float spineFrom = 0;
    bool ringOn = true, held = false, hearing = false;
    juce::uint64 lastHash = 0;
    int hover = -1, lastPlaying = -2;
    double moveStart = 0, hoverSince = 0, hearUntil = 0;
};

// Rhythmpad: pick, make up or draw the rhythm or arp the chords are played with. In the same place as Sketchpad.
struct Rhythmpad : juce::Component, HelpArea, private juce::ScrollBar::Listener
{
    static constexpr int top = 58, gridX = 306, gridW = 654;       // positions inside count from the window's top
    explicit Rhythmpad (ChordShaperProcessor&);
    juce::String helpAt (juce::Point<int>) const override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void visibilityChanged() override;
    void tick();                                                   // 30 times a second while it is open

    theory::Rhythm viewed() const { return proc.getRhythm (target()); }
    int target() const { return one ? slot : ChordShaperProcessor::allSlots; }
    void store (const theory::Rhythm&);                            // a step that Undo can take back
    void select (int slot);
    void removeSelected();                                         // the Delete key
    void setScope (bool onlyThisChord);
    void setMode (bool arp);
    void pick (int row);                                           // on the shared rhythm or the chord's own, whichever is open
    void assign (int slot, const theory::Rhythm&);                 // gives one chord its own
    void random();
    void undo();
    void clearAll();
    juce::Rectangle<int> laneArea (int lane) const;                // where each row of steps is, without this component's offset
    juce::Rectangle<int> loudArea() const { return { gridX, 333, gridW, 44 }; }
    // The list on the left: the rhythms Random made, then Held, then the genre's examples
    struct Row { theory::Rhythm rhythm; int random = -1; bool locked = false; };
    std::vector<Row> rows() const;
    static juce::Rectangle<int> listSpace() { return { 14, 190, 178, 249 }; }
    juce::Rectangle<int> listArea (int row) const { return { 14, 190 + row * 36 - scroll, 178, 33 }; }
    juce::Rectangle<int> lockArea (int row) const { return listArea (row).removeFromRight (30); }
    int rowAt (juce::Point<int>) const;                            // or -1
    void scrollTo (int pixels);
    int scroll = 0;

    ChordShaperProcessor& proc;
    int slot = 0;                                                  // the chord it shows and plays
    bool one = false;                                              // editing that chord's own rhythm, not the shared one
    Choice mode, scope, sizes, bars, direction, octaves;
    juce::TextButton dice { "Random" }, shared { "Use shared" }, left, right, undoButton { "Undo" }, play { "Play" }, sync { "Follow Live" }, clear { "Clear rhythm" };
    juce::Slider swing, gate;
    juce::ScrollBar listBar { true };
    juce::OwnedArray<Slot> slots;
    DragHandle handle, bassHandle;

private:
    struct Snapshot { theory::Rhythm shared; std::array<theory::Rhythm, ChordShaperProcessor::numSlots> own; std::array<bool, ChordShaperProcessor::numSlots> has; bool one; int slot; };
    void keep();
    template <typename Edit> void change (Edit&& edit, bool undoable = true) { auto r = viewed(); if (undoable) keep(); edit (r); proc.setRhythm (target(), r); refresh(); }
    void refresh();                                                // puts the controls where the rhythm says
    void hear (bool wholeBar);
    void showCurrent();                                            // scrolls the list to the rhythm in use
    void scrollBarMoved (juce::ScrollBar*, double start) override { scrollTo (juce::roundToInt (start)); }
    void setLoud (juce::Point<int>);
    int stepAt (int x) const { const int n = viewed().total(); return juce::jlimit (0, n - 1, (x - gridX) * n / gridW); }

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;
    std::vector<Snapshot> past;
    std::mt19937 rng { std::random_device {}() };
    theory::Rhythm before, last;                                   // as it was when the drag began, and when last drawn
    int dragLane = -1, dragStart = 0, hover = -1, step = -1, pressedRow = -1, listGenre = -1;
    theory::Rhythm carried;                                        // the one being dragged out of the list
    bool onNote = false, moved = false, dragLoud = false, hearing = false;
    double hearUntil = 0;
    juce::String lastState;
};
} // namespace ui

class ChordShaperEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit ChordShaperEditor (ChordShaperProcessor&);
    ~ChordShaperEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshNow() { timerCallback(); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1 && juce::File (f[0]).hasFileExtension ("mid;midi"); }
    void filesDropped (const juce::StringArray& f, int, int) override { showMelody (true); melodyPanel.load (juce::File (f[0])); }
    void showMelody (bool);
    void showBuilder (bool);
    ui::Builder& getBuilder() { return builder; }
    void showSketchpad (bool);
    void showRhythmpad (bool);
    ui::Rhythmpad& getRhythmpad() { return rhythmpad; }
    ui::Sketchpad& getSketchpad() { return sketchpad; }
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray&, bool&) override;
    ui::MelodyPanel& getMelodyPanel() { return melodyPanel; }
    void setHelp (bool);
    juce::Component& getContent() { return content; }
    static constexpr int designW = 980, designH = 640;                       // the screens, under the tabs
    // Delete empties the highlighted slot. The key is always used up here, so it can't go on to delete something in Live.
    // Every other key is left alone and reaches Live as usual.
    bool keyPressed (const juce::KeyPress&) override;
    void letGoOfDelete() { deleteHeld = false; }
    void highlight (int slot);                                     // on the ChordShaper screen; the other two have their own
    int highlighted = -1;
    static constexpr int windowH = designH + ui::Tabs::height;
    ui::Tabs& getTabs() { return tabs; }
    void showScreen (int tab);

private:
    struct Content : juce::Component, ui::HelpArea { juce::String helpAt (juce::Point<int>) const override; ChordShaperEditor& e; explicit Content (ChordShaperEditor& x) : e (x) { setWantsKeyboardFocus (true); } void paint (juce::Graphics&) override; };
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void timerCallback() override;
    void layout();
    void showProgressions();
    void showExotic();
    void updateKeyHelp();
    void updateScreen();
    void toggleListening();
    void setupCombo (juce::ComboBox&, const char* id);

    ChordShaperProcessor& proc;
    ui::Look look;
    bool dark = true;
    int ticks = 0;
    void updateTheme();
    Content content { *this };
    ui::Tabs tabs;
    juce::ComboBox key, scale, sound, melody, genre;
    juce::TextButton detect { "Detect key" }, play { "Play" }, sync { "Follow Live" }, presets { "Progressions" }, clear { "Clear" },
                     smooth { "Smooth" }, bass { "Bass note" }, keys { "Trigger keys" }, slotKeys { "Slots from C1" }, fromMelody { "Chords from melody" }, build { "Build a chord" }, helpButton { "Help" },
                     rhythm { "Rhythm on" }, exotic { "Exotic" }, drums { "Practice drums" };
    juce::Slider volume, strum, human;
    ui::Segments type, voicing, inversion, octave;
    juce::OwnedArray<ui::Pad> pads;
    juce::OwnedArray<ui::Slot> slots;
    ui::DragHandle handle, bassHandle;
    ui::Keyboard keyboard;
    ui::MelodyPanel melodyPanel;
    ui::Builder builder;
    ui::Sketchpad sketchpad;
    ui::Rhythmpad rhythmpad;
    juce::OwnedArray<ComboAttachment> comboAttachments;
    juce::OwnedArray<ButtonAttachment> buttonAttachments;
    juce::OwnedArray<SliderAttachment> sliderAttachments;
    ui::HelpWindow helpWindow { content, helpButton };
    bool deleteHeld = false; int lastKeyHash = -1, lastPlaying = -2, lastBeatsPerBar = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordShaperEditor)
};
