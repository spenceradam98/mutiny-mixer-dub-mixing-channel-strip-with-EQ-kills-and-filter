#include "Themes.h"

using namespace juce;

namespace
{
Colour hex (uint32 rgb) { return Colour (0xff000000 | rgb); }
}

const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        { // speaker-box tolex, brass lettering, lamp pads like an old dub desk
            Theme t; t.name = "Sound System";
            t.backdrop = Theme::Backdrop::Tolex; t.knobStyle = Theme::KnobStyle::Chunky; t.padStyle = Theme::PadStyle::Lamp;
            t.bg = hex (0x16130f); t.panel = hex (0x221d17); t.panelEdge = hex (0x050403); t.text = hex (0xe9c46a); t.textDim = hex (0x9c8456); t.accent = hex (0xf4a259);
            t.knobBody = hex (0x111010); t.knobPointer = hex (0xf6eedb);
            t.capLow = hex (0xc0392b); t.capMid = hex (0xe9c46a); t.capHigh = hex (0x2a9d5c); t.capFx = hex (0xb8865b); t.capGlobal = hex (0x8a8072);
            t.padOff = hex (0x2b241c); t.kill = hex (0xff4433); t.drop = hex (0xffb627); t.stutter = hex (0x55dd77); t.sub = hex (0xe9c46a);
            t.meterLow = hex (0x55dd77); t.meterMid = hex (0xffd23a); t.meterHigh = hex (0xff4433); t.meterOff = hex (0x0f0c09); t.screen = hex (0x0b0907);
            v.push_back (t);
        }
        { // grey large-format console: coloured caps, square push buttons with LEDs
            Theme t; t.name = "Studio Desk";
            t.backdrop = Theme::Backdrop::Brushed; t.knobStyle = Theme::KnobStyle::Chunky; t.padStyle = Theme::PadStyle::Square;
            t.bg = hex (0x8d969e); t.panel = hex (0x9ea7af); t.panelEdge = hex (0x5d656c); t.text = hex (0x15181b); t.textDim = hex (0x3c4248); t.accent = hex (0xd23b2a);
            t.knobBody = hex (0x2a2d30); t.knobPointer = hex (0xf4f4f0);
            t.capLow = hex (0x6b4a2e); t.capMid = hex (0x2d5fa8); t.capHigh = hex (0xf0f0ea); t.capFx = hex (0xc8372b); t.capGlobal = hex (0xe8e2d0);
            t.padOff = hex (0xd8dadc); t.kill = hex (0xe23a2a); t.drop = hex (0xf2b134); t.stutter = hex (0x3f9be0); t.sub = hex (0x3ec060);
            t.meterLow = hex (0x3ee05a); t.meterMid = hex (0xf4d03a); t.meterHigh = hex (0xff3b2a); t.meterOff = hex (0x1a1f22); t.screen = hex (0x10171c);
            v.push_back (t);
        }
        { // black vinyl with grooves, gold label: flat knobs with value arcs, round pads
            Theme t; t.name = "Dubplate";
            t.backdrop = Theme::Backdrop::Grooves; t.knobStyle = Theme::KnobStyle::Flat; t.padStyle = Theme::PadStyle::Round;
            t.bg = hex (0x0b0b0c); t.panel = hex (0x141416); t.panelEdge = hex (0x2a2a2e); t.text = hex (0xf1e3b5); t.textDim = hex (0x8f8670); t.accent = hex (0xd4af37);
            t.knobBody = hex (0x1c1c20); t.knobPointer = hex (0xf1e3b5);
            t.capLow = hex (0xd4af37); t.capMid = hex (0xd4af37); t.capHigh = hex (0xd4af37); t.capFx = hex (0xe07a5f); t.capGlobal = hex (0xa8a39a);
            t.padOff = hex (0x1d1d21); t.kill = hex (0xe07a5f); t.drop = hex (0xd4af37); t.stutter = hex (0x81b29a); t.sub = hex (0xa8a39a);
            t.meterLow = hex (0x81b29a); t.meterMid = hex (0xd4af37); t.meterHigh = hex (0xe07a5f); t.meterOff = hex (0x1a1a1d); t.screen = hex (0x060607);
            v.push_back (t);
        }
        { // warehouse flyer: neon on deep purple, grid floor, glowing pads
            Theme t; t.name = "Rave Flyer";
            t.backdrop = Theme::Backdrop::Grid; t.knobStyle = Theme::KnobStyle::Flat; t.padStyle = Theme::PadStyle::Glow;
            t.bg = hex (0x140a26); t.panel = hex (0x1d1036); t.panelEdge = hex (0x5b2a9e); t.text = hex (0xf3e8ff); t.textDim = hex (0x9f86c9); t.accent = hex (0x00f0ff);
            t.knobBody = hex (0x0d0619); t.knobPointer = hex (0x00f0ff);
            t.capLow = hex (0xff2bd6); t.capMid = hex (0xfff200); t.capHigh = hex (0x00f0ff); t.capFx = hex (0x7cff4f); t.capGlobal = hex (0xb69cff);
            t.padOff = hex (0x24123f); t.kill = hex (0xff2bd6); t.drop = hex (0xfff200); t.stutter = hex (0x00f0ff); t.sub = hex (0x7cff4f);
            t.meterLow = hex (0x7cff4f); t.meterMid = hex (0xfff200); t.meterHigh = hex (0xff2bd6); t.meterOff = hex (0x1a0d30); t.screen = hex (0x0a0514);
            v.push_back (t);
        }
        { // photocopied zine: paper, black ink, one spot colour, outline knobs
            Theme t; t.name = "Paper Cut";
            t.backdrop = Theme::Backdrop::Paper; t.knobStyle = Theme::KnobStyle::Outline; t.padStyle = Theme::PadStyle::Ink;
            t.bg = hex (0xefe9dc); t.panel = hex (0xf7f3ea); t.panelEdge = hex (0x1b1b1b); t.text = hex (0x1b1b1b); t.textDim = hex (0x6b6558); t.accent = hex (0xe63946);
            t.knobBody = hex (0xf7f3ea); t.knobPointer = hex (0x1b1b1b);
            t.capLow = hex (0x1b1b1b); t.capMid = hex (0x1b1b1b); t.capHigh = hex (0x1b1b1b); t.capFx = hex (0xe63946); t.capGlobal = hex (0x1b1b1b);
            t.padOff = hex (0xf7f3ea); t.kill = hex (0xe63946); t.drop = hex (0x1b1b1b); t.stutter = hex (0x1d6fb8); t.sub = hex (0x1b1b1b);
            t.meterLow = hex (0x1b1b1b); t.meterMid = hex (0x1b1b1b); t.meterHigh = hex (0xe63946); t.meterOff = hex (0xddd6c6); t.screen = hex (0x1b1b1b);
            v.push_back (t);
        }
        return v;
    }();
    return list;
}

// ---------------------------------------------------------------- pads
namespace
{
// shrinks the current font until the label fits the width
void fitFont (Graphics& g, const String& label, float width)
{
    auto f = g.getCurrentFont();
    while (f.getHeight() > 8.0f && f.getStringWidthFloat (label) > width) f = f.withHeight (f.getHeight() - 0.5f);
    g.setFont (f);
}
}

void drawPad (Graphics& g, const Theme& t, Rectangle<float> r, const String& label, bool on, Colour lit, float progress, bool blink, bool hover)
{
    const float h = r.getHeight();
    auto font = Font (FontOptions (jlimit (10.0f, 18.0f, h * 0.26f), Font::bold)).withExtraKerningFactor (0.12f);
    g.setFont (font);

    switch (t.padStyle)
    {
        case Theme::PadStyle::Lamp:   // bakelite push button with a lamp behind a coloured lens
        {
            g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 3), 5.0f);
            g.setGradientFill (ColourGradient (t.padOff.brighter (0.25f), 0, r.getY(), t.padOff.darker (0.3f), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 5.0f);
            auto lens = r.reduced (r.getWidth() * 0.12f, h * 0.14f).withTrimmedBottom (h * 0.24f);
            const auto c = on ? lit : lit.withMultipliedSaturation (0.5f).darker (0.85f);
            if (on) { g.setColour (lit.withAlpha (0.35f)); g.fillRoundedRectangle (lens.expanded (5), 6.0f); }
            g.setGradientFill (ColourGradient (c.brighter (on ? 0.6f : 0.1f), lens.getCentreX(), lens.getCentreY(), c, lens.getX(), lens.getY(), true));
            g.fillRoundedRectangle (lens, 3.0f);
            g.setColour (Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (lens, 3.0f, 1.2f);
            g.setColour (on ? Colours::black.withAlpha (0.8f) : t.text.withAlpha (0.75f));
            fitFont (g, label, lens.getWidth() - 8);
            g.drawText (label, lens, Justification::centred);
            if (progress > 0.001f && progress < 0.999f)
            {
                auto bar = r.reduced (r.getWidth() * 0.12f, 0).removeFromBottom (h * 0.16f).withTrimmedBottom (h * 0.05f);
                g.setColour (t.meterOff); g.fillRect (bar);
                g.setColour (lit); g.fillRect (bar.withWidth (bar.getWidth() * progress));
            }
            break;
        }
        case Theme::PadStyle::Square:   // console push switch with an LED strip above the label
        {
            g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (0, 2), 3.0f);
            g.setGradientFill (ColourGradient (t.padOff.brighter (0.15f), 0, r.getY(), t.padOff.darker (on ? 0.25f : 0.08f), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (hover ? t.accent : t.panelEdge); g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.2f);
            auto led = r.reduced (r.getWidth() * 0.2f, 0).withHeight (h * 0.12f).withY (r.getY() + h * 0.16f);
            if (on) { g.setColour (lit.withAlpha (0.4f)); g.fillRoundedRectangle (led.expanded (3), 3.0f); }
            g.setColour (on ? lit : t.meterOff.withAlpha (0.8f)); g.fillRoundedRectangle (led, 2.0f);
            g.setColour (t.text);
            fitFont (g, label, r.getWidth() - 8);
            g.drawText (label, r.withTrimmedTop (h * 0.3f), Justification::centred);
            if (progress > 0.001f && progress < 0.999f)
            {
                g.setColour (lit); g.fillRect (r.reduced (4, 0).removeFromBottom (4).withWidth ((r.getWidth() - 8) * progress));
            }
            break;
        }
        case Theme::PadStyle::Round:   // a record label: round pad, progress as a ring
        {
            const float d = jmin (r.getWidth(), h) - 4;
            auto c = Rectangle<float> (d, d).withCentre (r.getCentre());
            g.setColour (on ? lit : t.padOff); g.fillEllipse (c);
            g.setColour (on ? lit.brighter (0.4f) : t.panelEdge.brighter (0.3f)); g.drawEllipse (c, 1.5f);
            g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (d * 0.08f, d * 0.08f).withCentre (c.getCentre()).translated (0, d * 0.28f));
            g.setColour (on ? Colours::black : t.text);
            g.setFont (font.withHeight (jmin (font.getHeight(), d * 0.2f)));
            fitFont (g, label, d * 0.82f);
            g.drawText (label, c.translated (0, -d * 0.05f), Justification::centred);
            if (progress > 0.001f && progress < 0.999f)
            {
                Path ring; ring.addCentredArc (c.getCentreX(), c.getCentreY(), d * 0.5f + 3, d * 0.5f + 3, 0, 0, MathConstants<float>::twoPi * progress, true);
                g.setColour (lit); g.strokePath (ring, PathStrokeType (3.0f));
            }
            break;
        }
        case Theme::PadStyle::Glow:   // neon outline that floods when on
        {
            if (on)
            {
                for (int i = 3; i >= 1; --i) { g.setColour (lit.withAlpha (0.12f)); g.fillRoundedRectangle (r.expanded ((float) i * 3), 8.0f); }
                g.setColour (lit.withAlpha (0.85f)); g.fillRoundedRectangle (r, 6.0f);
            }
            else { g.setColour (t.padOff); g.fillRoundedRectangle (r, 6.0f); }
            g.setColour (lit.withAlpha (on ? 1.0f : (hover ? 0.9f : 0.55f))); g.drawRoundedRectangle (r.reduced (1), 6.0f, 2.0f);
            g.setColour (on ? t.bg : lit);
            fitFont (g, label, r.getWidth() - 10);
            g.drawText (label, r, Justification::centred);
            if (progress > 0.001f && progress < 0.999f)
            {
                g.setColour (on ? t.bg : lit); g.fillRect (r.reduced (6, 0).removeFromBottom (5).translated (0, -3).withWidth ((r.getWidth() - 12) * progress));
            }
            break;
        }
        case Theme::PadStyle::Ink:   // hand-inked box, cross-hatched when on
        default:
        {
            g.setColour (t.panel); g.fillRect (r);
            if (on)
            {
                g.saveState();
                g.reduceClipRegion (r.toNearestInt());
                g.setColour (lit);
                for (float x = r.getX() - h; x < r.getRight(); x += 5) g.drawLine (x, r.getBottom(), x + h, r.getY(), 1.6f);
                g.restoreState();
            }
            g.setColour (t.text); g.drawRect (r, 2.0f);
            g.drawLine (r.getX() + 3, r.getBottom() + 2, r.getRight() + 2, r.getBottom() + 2, 2.0f);   // offset shadow line
            g.drawLine (r.getRight() + 2, r.getY() + 3, r.getRight() + 2, r.getBottom() + 2, 2.0f);
            fitFont (g, label, r.getWidth() - 20);
            font = g.getCurrentFont();
            auto tag = r.withSizeKeepingCentre (jmin (r.getWidth() - 8, font.getStringWidthFloat (label) + 12), font.getHeight() + 6);
            g.setColour (t.panel); g.fillRect (tag);
            g.setColour (t.text); g.drawText (label, tag, Justification::centred);
            if (progress > 0.001f && progress < 0.999f)
            {
                g.setColour (lit == t.text ? t.accent : lit); g.fillRect (r.reduced (4, 0).removeFromBottom (5).translated (0, -3).withWidth ((r.getWidth() - 8) * progress));
            }
            break;
        }
    }

    if (blink)   // waiting for the next beat or bar: a small flashing marker in the corner
    {
        auto dot = Rectangle<float> (9, 9).withPosition (r.getRight() - 14, r.getY() + 5);
        g.setColour (lit); g.fillEllipse (dot);
        g.setColour (Colours::black.withAlpha (0.5f)); g.drawEllipse (dot, 1.0f);
    }
}

// ---------------------------------------------------------------- look and feel
MutinyLookAndFeel::MutinyLookAndFeel() { setTheme (themes().front()); }

void MutinyLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    const bool light = t.panel.getPerceivedBrightness() > 0.55f;
    const auto popupBg = light ? t.panel.brighter (0.1f) : t.bg.darker (0.3f);
    const auto popupText = light ? t.text : t.text.brighter (0.2f);
    setColour (ComboBox::backgroundColourId, Colours::transparentBlack);
    // combo boxes sit on the dark screen colour, except in the ink theme
    setColour (ComboBox::textColourId, t.padStyle == Theme::PadStyle::Ink ? t.text : t.accent);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, popupBg);
    setColour (PopupMenu::textColourId, popupText);
    setColour (PopupMenu::headerTextColourId, t.accent);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, light ? Colours::black : Colours::white);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, Colours::transparentBlack);
    setColour (Label::textColourId, t.text);
    setColour (TextEditor::backgroundColourId, popupBg);
    setColour (TextEditor::textColourId, popupText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (AlertWindow::backgroundColourId, popupBg);
    setColour (AlertWindow::textColourId, popupText);
    setColour (TooltipWindow::backgroundColourId, popupBg);
    setColour (TooltipWindow::textColourId, popupText);
}

void MutinyLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;
    const float angle = start + pos * (end - start);
    const int steps = (int) s.getProperties().getWithDefault ("steps", 0);
    const auto cap = Colour::fromString (s.getProperties().getWithDefault ("cap", t.capGlobal.toString()).toString());
    const bool bipolar = s.getProperties()["bipolar"];
    const float from = bipolar ? (start + end) * 0.5f : start;

    if (t.knobStyle == Theme::KnobStyle::Outline)
    {
        // ink drawing: circle, a pointer line and a scale of dashes; the value arc is drawn thick
        const float ar = r - 4.0f;
        const int ticks = steps > 1 ? steps : 11;
        g.setColour (t.text);
        for (int i = 0; i < ticks; ++i)
        {
            const float a = start + (end - start) * (float) i / (float) (ticks - 1);
            g.drawLine (Line<float> (c.getPointOnCircumference (r, a), c.getPointOnCircumference (r - 4.0f, a)), 1.2f);
        }
        Path val; val.addCentredArc (c.x, c.y, ar - 3, ar - 3, 0, jmin (from, angle), jmax (from, angle), true);
        g.setColour (cap); g.strokePath (val, PathStrokeType (4.0f));
        auto knob = Rectangle<float> (d * 0.62f, d * 0.62f).withCentre (c);
        g.setColour (t.panel); g.fillEllipse (knob);
        g.setColour (t.text); g.drawEllipse (knob, 2.0f);
        g.drawLine (Line<float> (c, c.getPointOnCircumference (knob.getWidth() * 0.5f, angle)), 2.5f);
        return;
    }

    // scale ticks
    const int ticks = steps > 1 ? steps : 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = start + (end - start) * (float) i / (float) (ticks - 1);
        const bool major = steps > 1 || i % 5 == 0;
        g.setColour (t.textDim.withAlpha (major ? 0.9f : 0.5f));
        g.drawLine (Line<float> (c.getPointOnCircumference (r - 0.5f, a), c.getPointOnCircumference (r - (major ? 5.5f : 3.5f), a)), steps > 1 ? 2.0f : 1.2f);
    }

    const float body = d * (steps > 1 ? 0.74f : 0.70f);
    auto knob = Rectangle<float> (body, body).withCentre (c);

    if (t.knobStyle == Theme::KnobStyle::Flat)
    {
        const float ar = r - 8.0f;
        Path track; track.addCentredArc (c.x, c.y, ar, ar, 0, start, end, true);
        g.setColour (t.textDim.withAlpha (0.3f)); g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, jmin (from, angle), jmax (from, angle), true);
        g.setColour (cap); g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        knob = knob.reduced (body * 0.12f);
        g.setColour (t.knobBody); g.fillEllipse (knob);
        g.setColour (t.panelEdge); g.drawEllipse (knob, 1.0f);
        g.setColour (t.knobPointer);
        g.drawLine (Line<float> (c.getPointOnCircumference (knob.getWidth() * 0.12f, angle), c.getPointOnCircumference (knob.getWidth() * 0.42f, angle)), 2.4f);
        return;
    }

    // chunky console knob: drop shadow, ribbed skirt, coloured cap, pointer line
    g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (knob.translated (1.5f, 3.0f));
    g.setGradientFill (ColourGradient (t.knobBody.brighter (0.35f), knob.getX(), knob.getY(), t.knobBody.darker (0.4f), knob.getRight(), knob.getBottom(), false));
    g.fillEllipse (knob);
    const int ribs = steps > 1 ? 12 : 24;
    g.setColour (Colours::black.withAlpha (0.35f));
    for (int i = 0; i < ribs; ++i)
    {
        const float a = angle + MathConstants<float>::twoPi * (float) i / (float) ribs;
        g.drawLine (Line<float> (c.getPointOnCircumference (body * 0.5f - 0.5f, a), c.getPointOnCircumference (body * 0.42f, a)), 1.0f);
    }
    auto top = knob.reduced (body * 0.16f);
    g.setGradientFill (ColourGradient (cap.brighter (0.25f), top.getX(), top.getY(), cap.darker (0.35f), top.getRight(), top.getBottom(), false));
    g.fillEllipse (top);
    g.setColour (Colours::black.withAlpha (0.25f)); g.drawEllipse (top, 1.0f);
    const bool lightCap = cap.getPerceivedBrightness() > 0.6f;
    g.setColour (lightCap ? Colour (0xff15181b) : t.knobPointer);
    g.drawLine (Line<float> (c.getPointOnCircumference (body * 0.08f, angle), c.getPointOnCircumference (body * 0.48f, angle)), steps > 1 ? 3.0f : 2.4f);
}

void MutinyLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool ink = t.padStyle == Theme::PadStyle::Ink;
    g.setColour (t.panel.darker (down ? 0.25f : (highlighted ? 0.12f : 0.05f)));
    g.fillRoundedRectangle (r, ink ? 0.0f : 3.0f);
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, ink ? 0.0f : 3.0f, ink ? 1.6f : 1.0f);
}

void MutinyLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const bool ink = t.padStyle == Theme::PadStyle::Ink;
    g.setColour (ink ? t.panel : t.screen);
    g.fillRoundedRectangle (r, ink ? 0.0f : 3.0f);
    g.setColour (box.isMouseOver() ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, ink ? 0.0f : 3.0f, ink ? 1.6f : 1.0f);
    Path arrow;
    const float ax = (float) w - 10.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (ink ? t.text : t.accent);
    g.fillPath (arrow);
}

Font MutinyLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (13.0f, Font::bold)); }
Font MutinyLookAndFeel::getTextButtonFont (TextButton&, int h) { return Font (FontOptions (jmin (14.0f, (float) h * 0.55f), Font::bold)); }
Font MutinyLookAndFeel::getPopupMenuFont() { return Font (FontOptions (14.0f)); }
Font MutinyLookAndFeel::getSliderPopupFont (Slider&) { return Font (FontOptions (13.0f, Font::bold)); }

void MutinyLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setColour (findColour (TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (body, 4.0f);
    g.setColour (t.accent);
    g.drawRoundedRectangle (body, 4.0f, 1.0f);
}
