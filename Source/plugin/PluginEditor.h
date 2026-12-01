#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

// A performance pad bound to a Bool parameter. Latches on click, or acts only while held when the
// processor is in Momentary mode (shift-click always does the opposite of the mode).
class PadButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadButton (MutinyMixerProcessor&, int param, juce::String label, juce::Colour Theme::* lit);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    bool isOn() const { return on; }
    float progress = 0.0f;   // drop fade, drawn by the pad
    bool blink = false;      // drop waiting for the next beat or bar

private:
    MutinyMixerProcessor& proc;
    int param;
    juce::String label;
    juce::Colour Theme::* lit;
    bool on = false, held = false;
    juce::ParameterAttachment attach;
};

// All controls live in a fixed-size content component that is scaled to the window.
class MutinyMixerContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1360, H = 540;

    explicit MutinyMixerContent (MutinyMixerProcessor&);
    ~MutinyMixerContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // the snapshot tool uses this to show moving meters in still images
    void setMeterPreview (float low, float mid, float high, float out, float drop, bool pending);

private:
    struct Knob
    {
        int param = 0;
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Box
    {
        int param = 0;
        juce::String label;
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
    };
    struct Section { juce::String title; juce::Rectangle<int> bounds; juce::Colour Theme::* stripe; };

    Knob& addKnob (int param, const juce::String& label, juce::Colour Theme::* cap, bool bipolar = false);
    Box& addBox (int param, const juce::String& label);
    PadButton& addPad (int param, const juce::String& label, juce::Colour Theme::* lit);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;
    void drawBackdrop (juce::Graphics&);
    void drawSection (juce::Graphics&, const Section&);
    void drawMeter (juce::Graphics&, juce::Rectangle<float>, float db, juce::Colour);
    void drawKnobLabel (juce::Graphics&, const Knob&);

    MutinyMixerProcessor& proc;
    MutinyLookAndFeel lnf;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Box>> boxes;
    std::vector<std::unique_ptr<PadButton>> pads;
    std::vector<Section> sections;

    Knob *inK = nullptr, *outK = nullptr, *subK = nullptr, *bandK[3] {}, *lowXK = nullptr, *highXK = nullptr, *killTimeK = nullptr;
    Knob *sweepK = nullptr, *resK = nullptr, *rateK = nullptr, *depthK = nullptr, *dutyK = nullptr, *smoothK = nullptr;
    Knob *fadeK = nullptr, *syncK = nullptr;
    Box *quantBox = nullptr, *targetBox = nullptr;
    PadButton *subPad = nullptr, *killPad[3] {}, *stutPad = nullptr, *dropPad = nullptr;

    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, modeButton;
    juce::ComboBox themeBox;
    juce::Rectangle<int> meterArea[3], outMeterArea, gateArea;
    float bandDb[3] { -60, -60, -60 }, outDb = -60, outHold = -60, gateShown = 1;
    int holdFrames = 0;
    bool frozen = false;
    juce::String shownPreset;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutinyMixerContent)
};

class MutinyMixerEditor : public juce::AudioProcessorEditor
{
public:
    explicit MutinyMixerEditor (MutinyMixerProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    MutinyMixerContent& getContent() { return content; }

private:
    MutinyMixerProcessor& proc;
    MutinyMixerContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutinyMixerEditor)
};
