#pragma once
#include "PluginProcessor.h"

namespace ui
{
const juce::Colour ground { 0xff20313a }, panel { 0xff2a3f49 }, well { 0xff18262d }, line { 0xff43606c },
                   text { 0xfff1ece0 }, dim { 0xffa3b8bd }, ink { 0xff17242a }, accent { 0xfff1ece0 },
                   stable { 0xff8cc5ae }, moving { 0xffe9bf62 }, tense { 0xffe5846a };
juce::Font font (float size, bool bold = false);
juce::Colour degreeColour (int degree);

struct Look : juce::LookAndFeel_V4
{
    Look();
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15.0f); }
    juce::Font getPopupMenuFont() override { return font (16.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
};

// A row of options, one selected.
struct Segments : juce::Component
{
    Segments (ChordShaperProcessor&, const char* id);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::StringArray options; int selected = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

struct Pad : juce::Component, juce::SettableTooltipClient
{
    Pad (ChordShaperProcessor&, int row, int degree);
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::Rectangle<int> addArea() const { return getLocalBounds().removeFromRight (30).removeFromTop (30); }
    ChordShaperProcessor& proc; const int row, degree;
    theory::Chord chord; juce::String name, label; bool lit = false, pressed = false;
};

struct Slot : juce::Component, juce::DragAndDropTarget, juce::SettableTooltipClient
{
    Slot (ChordShaperProcessor&, int index);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isInterestedInDragSource (const SourceDetails&) override { return true; }
    void itemDragEnter (const SourceDetails&) override { over = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { over = false; repaint(); }
    void itemDropped (const SourceDetails&) override;
    juce::Rectangle<int> removeArea() const { return getLocalBounds().removeFromRight (28).removeFromTop (28); }
    juce::Rectangle<int> beatsArea() const { return getLocalBounds().removeFromBottom (26); }
    ChordShaperProcessor& proc; const int index; bool over = false, pressed = false;
};

struct DragHandle : juce::Component, juce::SettableTooltipClient
{
    explicit DragHandle (ChordShaperProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool ready() const;
    juce::File writeFile() const;
    ChordShaperProcessor& proc; bool dragging = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

struct Keyboard : juce::Component
{
    explicit Keyboard (ChordShaperProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> keyBounds (int note) const;
    int noteAt (juce::Point<float>) const;
    void press (int note);
    static constexpr int low = 24, high = 96;
    ChordShaperProcessor& proc; int held = -1;
};

// Chord versions built around a melody. Covers the chord pads while it is open.
struct MelodyPanel : juce::Component
{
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
    juce::Rectangle<int> rowBounds (int i) const { return { 336, 6 + i * 45, 624, 41 }; }
    int rowAt (juce::Point<int> p) const { for (int i = 0; i < (int) variations.size(); ++i) if (rowBounds (i).contains (p)) return i; return -1; }
    ChordShaperProcessor& proc;
    juce::TextButton record { "Listen to track" }, open { "Load MIDI file" }, hear { "Hear melody" }, more { "More ideas" }, close { "Close" };
    juce::String message;
    std::vector<theory::Variation> variations;
    theory::Melody melody;
    std::unique_ptr<juce::FileChooser> chooser;
    unsigned seed = 0; int selected = -1, hover = -1, keyHash = -1;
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
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray&, bool&) override;
    ui::MelodyPanel& getMelodyPanel() { return melodyPanel; }
    static constexpr int designW = 980, designH = 640;

private:
    struct Content : juce::Component { ChordShaperEditor& e; explicit Content (ChordShaperEditor& x) : e (x) {} void paint (juce::Graphics&) override; };
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void timerCallback() override;
    void layout();
    void showProgressions();
    void toggleListening();
    void setupCombo (juce::ComboBox&, const char* id);

    ChordShaperProcessor& proc;
    ui::Look look;
    Content content { *this };
    juce::ComboBox key, scale, sound, melody;
    juce::TextButton detect { "Detect key" }, play { "Play" }, sync { "Follow Live" }, presets { "Progressions" }, clear { "Clear" },
                     smooth { "Smooth" }, bass { "Bass note" }, keys { "Trigger keys" }, fromMelody { "Chords from melody" };
    juce::Slider volume, strum, human;
    ui::Segments type, voicing, inversion, octave;
    juce::OwnedArray<ui::Pad> pads;
    juce::OwnedArray<ui::Slot> slots;
    ui::DragHandle handle;
    ui::Keyboard keyboard;
    ui::MelodyPanel melodyPanel;
    juce::OwnedArray<ComboAttachment> comboAttachments;
    juce::OwnedArray<ButtonAttachment> buttonAttachments;
    juce::OwnedArray<SliderAttachment> sliderAttachments;
    juce::TooltipWindow tooltips { this, 600 };
    int lastKeyHash = -1, lastPlaying = -2;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordShaperEditor)
};
