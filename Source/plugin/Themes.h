// UI themes. Each theme changes how things are drawn (panel texture, knob style, pad style),
// not only the colours.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

struct Theme
{
    enum class Backdrop { Tolex, Brushed, Grooves, Grid, Paper };
    enum class KnobStyle { Chunky, Flat, Outline };
    enum class PadStyle { Lamp, Square, Round, Glow, Ink };

    juce::String name;
    Backdrop backdrop = Backdrop::Brushed;
    KnobStyle knobStyle = KnobStyle::Chunky;
    PadStyle padStyle = PadStyle::Square;

    juce::Colour bg, panel, panelEdge, text, textDim, accent;
    juce::Colour knobBody, knobPointer;
    juce::Colour capLow, capMid, capHigh, capFx, capGlobal;
    juce::Colour padOff, kill, drop, stutter, sub;
    juce::Colour meterLow, meterMid, meterHigh, meterOff, screen;
};

const std::vector<Theme>& themes();

// Draws a performance pad (kill, drop, stutter, mono sub) in the theme's pad style.
// `progress` (0..1) draws a fade ring or bar, `blink` marks a drop waiting for the next beat or bar.
void drawPad (juce::Graphics&, const Theme&, juce::Rectangle<float>, const juce::String& label,
              bool on, juce::Colour lit, float progress, bool blink, bool hover);

class MutinyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MutinyLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip, const juce::Rectangle<float>& body) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;

private:
    Theme t;
};
