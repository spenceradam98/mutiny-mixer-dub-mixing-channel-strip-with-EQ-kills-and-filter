#include "PluginEditor.h"

using namespace juce;

namespace
{
constexpr int kHeaderH = 64, kTop = 76, kMargin = 14, kGap = 10, kTitleH = 34;
constexpr float kStart = MathConstants<float>::pi * -0.75f, kEnd = MathConstants<float>::pi * 0.75f;

Font titleFont (float size) { return Font (FontOptions (size, Font::bold)).withExtraKerningFactor (0.16f); }
int countChoices (const char* c) { int n = 1; for (; *c; ++c) if (*c == '|') ++n; return n; }
}

// ============================================================================ pad
PadButton::PadButton (MutinyMixerProcessor& p, int prm, String l, Colour Theme::* litColour)
    : proc (p), param (prm), label (std::move (l)), lit (litColour),
      attach (*p.apvts.getParameter (mm::paramDefs()[prm].id), [this] (float v) { on = v > 0.5f; repaint(); }, nullptr)
{
    attach.sendInitialUpdate();
    setTooltip (String (mm::paramDefs()[prm].name) + ": click to latch, or hold in Momentary mode (shift-click does the other one)");
    setRepaintsOnMouseActivity (true);
}

void PadButton::paint (Graphics& g)
{
    auto* lf = dynamic_cast<MutinyLookAndFeel*> (&getLookAndFeel());
    if (lf == nullptr) return;
    const auto& t = lf->theme();
    drawPad (g, t, getLocalBounds().toFloat().reduced (4.0f), label, on, t.*lit, progress, blink, isMouseOver());
}

void PadButton::mouseDown (const MouseEvent& e)
{
    const bool momentary = proc.momentary != e.mods.isShiftDown();
    if (momentary) { held = true; proc.setParamFromUi (param, 1.0f); }
    else proc.setParamFromUi (param, on ? 0.0f : 1.0f);
}

void PadButton::mouseUp (const MouseEvent&)
{
    if (held) { held = false; proc.setParamFromUi (param, 0.0f); }
}

// ============================================================================ content
MutinyMixerContent::MutinyMixerContent (MutinyMixerProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    using namespace mm;

    inK = &addKnob (InGain, "INPUT", &Theme::capGlobal, true);
    subPad = &addPad (SubOn, "MONO SUB", &Theme::sub);
    subK = &addKnob (SubFreq, "MONO BELOW", &Theme::capGlobal);

    const char* bandNames[3] = { "LOW", "MID", "HIGH" };
    Colour Theme::* caps[3] = { &Theme::capLow, &Theme::capMid, &Theme::capHigh };
    for (int b = 0; b < 3; ++b)
    {
        bandK[b] = &addKnob (LowGain + b, bandNames[b], caps[b]);
        killPad[b] = &addPad (LowKill + b, "KILL " + String (bandNames[b]), &Theme::kill);
    }
    lowXK = &addKnob (LowX, "LOW / MID", &Theme::capGlobal);
    highXK = &addKnob (HighX, "MID / HIGH", &Theme::capGlobal);
    killTimeK = &addKnob (KillTime, "KILL TIME", &Theme::capGlobal);

    sweepK = &addKnob (Sweep, "SWEEP", &Theme::capFx, true);
    resK = &addKnob (Resonance, "RESONANCE", &Theme::capFx);

    stutPad = &addPad (StutOn, "STUTTER", &Theme::stutter);
    rateK = &addKnob (StutRate, "RATE", &Theme::capFx);
    depthK = &addKnob (StutDepth, "DEPTH", &Theme::capFx);
    dutyK = &addKnob (StutDuty, "LENGTH", &Theme::capFx);
    smoothK = &addKnob (StutSmooth, "SMOOTH", &Theme::capFx);

    dropPad = &addPad (DropOn, "DROP", &Theme::drop);
    fadeK = &addKnob (DropFade, "FADE", &Theme::capFx);
    syncK = &addKnob (DropSync, "SYNC", &Theme::capFx);
    targetBox = &addBox (DropTarget, "TARGET");
    quantBox = &addBox (DropQuant, "ON NEXT");

    outK = &addKnob (OutGain, "OUTPUT", &Theme::capGlobal, true);

    sweepK->slider.setTooltip ("Sweep: left is a low-pass, right is a high-pass, the middle is off");
    targetBox->box.setTooltip ("What the drop takes out: everything, everything but the lows, or only the lows");
    quantBox->box.setTooltip ("Wait for the next beat or bar before dropping (while the host plays)");
    subK->slider.setTooltip ("Everything below this frequency is made mono, so the sub stays centred and phase-safe");

    presetButton.onClick = [this] { showPresetMenu(); };
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };
    modeButton.onClick = [this] { proc.momentary = ! proc.momentary; repaint(); };
    presetButton.setTooltip ("Browse presets");
    saveButton.setTooltip ("Save the current settings as a user preset");
    modeButton.setTooltip ("Latch: pads toggle on click. Momentary: pads act only while held, for live dub mixing.");
    for (auto* b : { &presetButton, &prevButton, &nextButton, &saveButton, &modeButton }) addAndMakeVisible (*b);

    for (int i = 0; i < (int) themes().size(); ++i) themeBox.addItem (themes()[(size_t) i].name, i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedId() - 1); };
    themeBox.setTooltip ("Theme");
    themeBox.setJustificationType (Justification::centred);
    addAndMakeVisible (themeBox);

    setSize (W, H);
    applyTheme (jlimit (0, (int) themes().size() - 1, proc.themeIndex));
    themeBox.setSelectedId (proc.themeIndex + 1, dontSendNotification);
    startTimerHz (30);
}

MutinyMixerContent::~MutinyMixerContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

MutinyMixerContent::Knob& MutinyMixerContent::addKnob (int param, const String& label, Colour Theme::* cap, bool bipolar)
{
    auto k = std::make_unique<Knob>();
    const auto& d = mm::paramDefs()[param];
    k->param = param;
    k->label = label;
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k->slider.setRotaryParameters (MathConstants<float>::twoPi + kStart, MathConstants<float>::twoPi + kEnd, true);
    k->slider.setPopupDisplayEnabled (true, true, this, 1200);
    k->slider.setTooltip (d.name);
    k->slider.getProperties().set ("capMember", (int) (cap == &Theme::capLow ? 0 : cap == &Theme::capMid ? 1 : cap == &Theme::capHigh ? 2 : cap == &Theme::capFx ? 3 : 4));
    if (bipolar) k->slider.getProperties().set ("bipolar", true);
    if (d.kind == mm::Kind::Choice) k->slider.getProperties().set ("steps", countChoices (d.choices));
    addAndMakeVisible (k->slider);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, k->slider);
    if (auto* prm = proc.apvts.getParameter (d.id))
        k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    knobs.push_back (std::move (k));
    return *knobs.back();
}

MutinyMixerContent::Box& MutinyMixerContent::addBox (int param, const String& label)
{
    auto b = std::make_unique<Box>();
    const auto& d = mm::paramDefs()[param];
    b->param = param;
    b->label = label;
    b->box.addItemList (StringArray::fromTokens (d.choices, "|", ""), 1);
    b->box.setJustificationType (Justification::centred);
    addAndMakeVisible (b->box);
    b->attach = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, d.id, b->box);
    boxes.push_back (std::move (b));
    return *boxes.back();
}

PadButton& MutinyMixerContent::addPad (int param, const String& label, Colour Theme::* lit)
{
    pads.push_back (std::make_unique<PadButton> (proc, param, label, lit));
    addAndMakeVisible (*pads.back());
    return *pads.back();
}

void MutinyMixerContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    const auto& t = themes()[(size_t) index];
    lnf.setTheme (t);
    const Colour caps[5] = { t.capLow, t.capMid, t.capHigh, t.capFx, t.capGlobal };
    for (auto& k : knobs) k->slider.getProperties().set ("cap", caps[(int) k->slider.getProperties()["capMember"]].toString());
    sendLookAndFeelChange();
    repaint();
}

// ---------------------------------------------------------------- layout
void MutinyMixerContent::resized()
{
    // header
    const int hy = 17, bh = 30;
    prevButton.setBounds (400, hy, 28, bh);
    presetButton.setBounds (432, hy, 300, bh);
    nextButton.setBounds (736, hy, 28, bh);
    saveButton.setBounds (770, hy, 58, bh);
    modeButton.setBounds (900, hy, 130, bh);
    themeBox.setBounds (W - kMargin - 150, hy + 2, 150, bh - 4);

    // sections across the strip
    sections.clear();
    const int y = kTop, h = H - kTop - 12;
    int x = kMargin;
    auto add = [&] (const char* title, int w, Colour Theme::* stripe) { sections.push_back ({ title, { x, y, w, h }, stripe }); x += w + kGap; return sections.back().bounds.withTrimmedTop (kTitleH).reduced (8, 6); };
    auto place = [] (Knob* k, Rectangle<int> cell, int size) { k->slider.setBounds (cell.withTrimmedBottom (20).withSizeKeepingCentre (size, size)); };

    // INPUT
    {
        auto b = add ("INPUT", 136, &Theme::capGlobal);
        place (inK, b.removeFromTop (120), 76);
        b.removeFromTop (16);
        subPad->setBounds (b.removeFromTop (74).withSizeKeepingCentre (112, 74));
        b.removeFromTop (10);
        place (subK, b.removeFromTop (110), 64);
    }
    // ISOLATOR
    {
        auto b = add ("ISOLATOR", 430, &Theme::capMid);
        auto bottom = b.removeFromBottom (104);
        const int cw = b.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
        {
            auto col = b.removeFromLeft (cw).reduced (4, 0);
            auto top = col.removeFromTop (150);
            meterArea[i] = top.removeFromRight (16).reduced (0, 14).translated (-4, -6);
            place (bandK[i], top, 92);
            col.removeFromTop (8);
            killPad[i]->setBounds (col.removeFromTop (92).withSizeKeepingCentre (118, 88));
        }
        const int bw = bottom.getWidth() / 3;
        place (lowXK, bottom.removeFromLeft (bw), 58);
        place (highXK, bottom.removeFromLeft (bw), 58);
        place (killTimeK, bottom, 58);
    }
    // FILTER
    {
        auto b = add ("FILTER", 180, &Theme::capFx);
        b.removeFromTop (20);
        place (sweepK, b.removeFromTop (190), 140);
        b.removeFromTop (30);
        place (resK, b.removeFromTop (120), 72);
    }
    // STUTTER
    {
        auto b = add ("STUTTER", 200, &Theme::capFx);
        stutPad->setBounds (b.removeFromTop (84).withSizeKeepingCentre (164, 80));
        gateArea = b.removeFromTop (18).reduced (14, 5);
        auto grid = b.removeFromTop (b.getHeight());
        const int cw = grid.getWidth() / 2, ch = grid.getHeight() / 2;
        place (rateK, { grid.getX(), grid.getY(), cw, ch }, 70);
        place (depthK, { grid.getX() + cw, grid.getY(), cw, ch }, 70);
        place (dutyK, { grid.getX(), grid.getY() + ch, cw, ch }, 70);
        place (smoothK, { grid.getX() + cw, grid.getY() + ch, cw, ch }, 70);
    }
    // DROP
    {
        auto b = add ("DROP", 214, &Theme::drop);
        dropPad->setBounds (b.removeFromTop (124).withSizeKeepingCentre (182, 118));
        b.removeFromTop (4);
        auto knobsRow = b.removeFromTop (118);
        place (fadeK, knobsRow.removeFromLeft (knobsRow.getWidth() / 2), 68);
        place (syncK, knobsRow, 68);
        b.removeFromTop (16);
        targetBox->box.setBounds (b.removeFromTop (28).reduced (24, 0).withTrimmedLeft (54));
        b.removeFromTop (12);
        quantBox->box.setBounds (b.removeFromTop (28).reduced (24, 0).withTrimmedLeft (54));
    }
    // OUTPUT
    {
        auto b = add ("OUTPUT", W - kMargin - x, &Theme::capGlobal);
        place (outK, b.removeFromTop (120), 76);
        outMeterArea = b.reduced (b.getWidth() / 2 - 12, 18);
    }
}

// ---------------------------------------------------------------- painting
void MutinyMixerContent::drawBackdrop (Graphics& g)
{
    const auto& t = lnf.theme();
    g.fillAll (t.bg);
    Random rnd (7);
    switch (t.backdrop)
    {
        case Theme::Backdrop::Tolex:   // pebbled vinyl covering
            for (int i = 0; i < 9000; ++i)
            {
                g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.05f));
                g.fillRect (rnd.nextFloat() * W, rnd.nextFloat() * H, 2.0f, 2.0f);
            }
            break;
        case Theme::Backdrop::Brushed:
            g.setGradientFill (ColourGradient (t.bg.brighter (0.06f), 0, 0, t.bg.darker (0.12f), 0, (float) H, false));
            g.fillAll();
            for (int i = 0; i < 180; ++i)
            {
                g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f));
                g.drawHorizontalLine ((int) (rnd.nextFloat() * H), 0.0f, (float) W);
            }
            break;
        case Theme::Backdrop::Grooves:   // concentric grooves of a record, centred off the right edge
        {
            const Point<float> c ((float) W * 0.82f, (float) H * 0.55f);
            for (float r = 30; r < (float) W; r += 3.0f)
            {
                g.setColour (Colours::white.withAlpha (std::fmod (r, 9.0f) < 3.0f ? 0.035f : 0.015f));
                g.drawEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c), 1.0f);
            }
            break;
        }
        case Theme::Backdrop::Grid:   // perspective grid floor
        {
            g.setGradientFill (ColourGradient (t.bg.brighter (0.15f), 0, 0, t.bg, 0, (float) H, false));
            g.fillAll();
            g.setColour (t.panelEdge.withAlpha (0.35f));
            const float horizon = (float) H * 0.25f;
            for (int i = -20; i <= 20; ++i) g.drawLine ((float) W * 0.5f + i * 18.0f, horizon, (float) W * 0.5f + i * 140.0f, (float) H, 1.0f);
            for (float k = 0.02f; k < 1.0f; k *= 1.45f) g.drawHorizontalLine ((int) (horizon + k * ((float) H - horizon)), 0.0f, (float) W);
            break;
        }
        case Theme::Backdrop::Paper:   // photocopy speckle
        default:
            for (int i = 0; i < 2500; ++i)
            {
                g.setColour (t.text.withAlpha (0.06f));
                g.fillRect (rnd.nextFloat() * W, rnd.nextFloat() * H, 1.0f, 1.0f);
            }
            break;
    }
}

void MutinyMixerContent::drawSection (Graphics& g, const Section& s)
{
    const auto& t = lnf.theme();
    const auto r = s.bounds.toFloat();
    switch (t.backdrop)
    {
        case Theme::Backdrop::Paper:
            g.setColour (t.text); g.fillRect (r.translated (4, 4));
            g.setColour (t.panel); g.fillRect (r);
            g.setColour (t.text); g.drawRect (r, 2.0f);
            g.fillRect (r.withHeight ((float) kTitleH - 6));
            g.setColour (t.panel);
            break;
        case Theme::Backdrop::Grid:
            g.setColour (t.panel.withAlpha (0.85f)); g.fillRoundedRectangle (r, 8.0f);
            g.setColour ((t.*(s.stripe)).withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.5f);
            g.setColour (t.*(s.stripe));
            break;
        case Theme::Backdrop::Grooves:
            g.setColour (t.panel.withAlpha (0.92f)); g.fillRoundedRectangle (r, 10.0f);
            g.setColour (t.panelEdge); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
            g.setColour (t.accent.withAlpha (0.8f)); g.fillRoundedRectangle (r.withHeight (4).reduced (24, 0), 2.0f);
            g.setColour (t.text);
            break;
        default:   // raised metal or tolex panel with a coloured stripe
            g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (0, 3), 4.0f);
            g.setGradientFill (ColourGradient (t.panel.brighter (0.05f), 0, r.getY(), t.panel.darker (0.08f), 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (t.panelEdge); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
            g.setColour (t.*(s.stripe)); g.fillRect (r.getX() + 1, r.getY() + 1, r.getWidth() - 2, 3.0f);
            g.setColour (t.text);
            break;
    }
    g.setFont (titleFont (13.0f));
    g.drawText (s.title, s.bounds.withHeight (kTitleH - 4).reduced (10, 0), Justification::centred);
}

void MutinyMixerContent::drawMeter (Graphics& g, Rectangle<float> r, float db, Colour c)
{
    const auto& t = lnf.theme();
    g.setColour (t.meterOff); g.fillRoundedRectangle (r, 2.0f);
    const int segs = 16;
    const float sh = r.getHeight() / segs;
    const float lvl = jlimit (0.0f, 1.0f, (db + 48.0f) / 54.0f);
    for (int i = 0; i < segs; ++i)
    {
        const float frac = (float) (i + 1) / segs;
        auto seg = Rectangle<float> (r.getX() + 2, r.getBottom() - (i + 1) * sh + 1, r.getWidth() - 4, sh - 2);
        const auto col = frac > 0.9f ? t.meterHigh : frac > 0.7f ? t.meterMid : c;
        g.setColour (frac <= lvl ? col : col.withAlpha (0.12f));
        g.fillRect (seg);
    }
}

void MutinyMixerContent::drawKnobLabel (Graphics& g, const Knob& k)
{
    const auto& t = lnf.theme();
    const auto b = k.slider.getBounds();
    g.setColour (t.text);
    g.setFont (titleFont (10.5f));
    g.drawText (k.label, b.getX() - 30, b.getBottom() + 2, b.getWidth() + 60, 14, Justification::centred);
    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (10.5f)));
    g.drawText (const_cast<Slider&> (k.slider).getTextFromValue (k.slider.getValue()), b.getX() - 30, b.getBottom() + 15, b.getWidth() + 60, 13, Justification::centred);
}

void MutinyMixerContent::paint (Graphics& g)
{
    const auto& t = lnf.theme();
    drawBackdrop (g);

    // name plate
    g.setColour (t.text);
    g.setFont (titleFont (28.0f));
    g.drawText ("MUTINY MIXER", kMargin + 4, 10, 300, 32, Justification::centredLeft);
    g.setColour (t.textDim);
    g.setFont (titleFont (9.5f));
    g.drawText ("DUB PERFORMANCE CHANNEL STRIP", kMargin + 6, 42, 300, 12, Justification::centredLeft);
    modeButton.setButtonText (proc.momentary ? "PADS: MOMENTARY" : "PADS: LATCH");

    for (const auto& s : sections) drawSection (g, s);
    for (const auto& k : knobs) drawKnobLabel (g, *k);

    // box labels
    g.setColour (t.textDim);
    g.setFont (titleFont (10.0f));
    for (const auto& b : boxes)
        g.drawText (b->label, b->box.getX() - 62, b->box.getY(), 58, b->box.getHeight(), Justification::centredRight);

    // sweep direction legend
    {
        const auto r = sweepK->slider.getBounds();
        g.setColour (t.textDim);
        g.drawText ("LP", r.getX() - 6, r.getBottom() - 16, 24, 12, Justification::centred);
        g.drawText ("HP", r.getRight() - 18, r.getBottom() - 16, 24, 12, Justification::centred);
    }

    // band meters, gate light, output meter
    const Colour bandCol[3] = { t.meterLow, t.meterLow, t.meterLow };
    for (int i = 0; i < 3; ++i) drawMeter (g, meterArea[i].toFloat(), bandDb[i], bandCol[i]);
    drawMeter (g, outMeterArea.toFloat(), outDb, t.meterLow);
    if (outHold > -47.0f)
    {
        const auto r = outMeterArea.toFloat();
        const float y = r.getBottom() - jlimit (0.0f, 1.0f, (outHold + 48.0f) / 54.0f) * r.getHeight();
        g.setColour (t.meterHigh); g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    }
    {
        const auto r = gateArea.toFloat();
        g.setColour (t.meterOff); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (t.stutter.withAlpha (stutPad->isOn() ? 0.2f + 0.8f * gateShown : 0.15f));
        g.fillRoundedRectangle (r.reduced (2).withWidth ((r.getWidth() - 4) * (stutPad->isOn() ? gateShown : 1.0f)), 2.0f);
    }
}

// ---------------------------------------------------------------- presets
void MutinyMixerContent::showPresetMenu()
{
    PopupMenu menu;
    const auto& ps = mm::factoryPresets();
    for (const auto& bank : mm::presetBanks())
    {
        PopupMenu sub;
        for (int i = 0; i < (int) ps.size(); ++i)
            if (ps[(size_t) i].bank == bank) sub.addItem (i + 1, ps[(size_t) i].name, true, proc.getCurrentProgram() == i && proc.getPresetName() == String (ps[(size_t) i].name));
        menu.addSubMenu (bank, sub);
    }
    const auto users = proc.userPresets();
    PopupMenu user;
    for (int i = 0; i < users.size(); ++i) user.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    if (users.isEmpty()) user.addItem (-1, "(none saved yet)", false);
    menu.addSubMenu ("User", user);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetButton).withParentComponent (this),
                        [this, users] (int r)
                        {
                            if (r >= 1000) proc.loadUserPreset (users[r - 1000]);
                            else if (r > 0) proc.loadFactoryPreset (r - 1);
                        });
}

void MutinyMixerContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name for this preset:", MessageBoxIconType::NoIcon, this);
    saveWindow->setLookAndFeel (&lnf);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int result)
    {
        if (result == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

// ---------------------------------------------------------------- meters and live state
void MutinyMixerContent::setMeterPreview (float low, float mid, float high, float out, float drop, bool pending)
{
    frozen = true;
    bandDb[0] = low; bandDb[1] = mid; bandDb[2] = high;
    outDb = outHold = out;
    gateShown = 0.35f;
    dropPad->progress = drop;
    dropPad->blink = pending;
    timerCallback();
    repaint();
}

void MutinyMixerContent::timerCallback()
{
    auto& e = proc.getEngine();
    if (! frozen)
    {
        for (int b = 0; b < 3; ++b)
        {
            const float v = (float) Decibels::gainToDecibels (e.bandPeak[b].exchange (0.0f), -60.0f);
            bandDb[b] = v > bandDb[b] ? v : bandDb[b] - 1.5f;
        }
        const float out = (float) Decibels::gainToDecibels (e.outPeak.exchange (0.0f), -60.0f);
        outDb = out > outDb ? out : outDb - 1.5f;
        if (out >= outHold) { outHold = out; holdFrames = 45; }
        else if (--holdFrames < 0) outHold = jmax (-60.0f, outHold - 1.5f);
        gateShown = e.gate.load();
        const float d = e.drop.load();
        const bool pend = e.pending.load();
        const bool blinkNow = pend && (Time::getMillisecondCounter() / 250) % 2 == 0;
        if (std::abs (d - dropPad->progress) > 0.001f || blinkNow != dropPad->blink)
        {
            dropPad->progress = d;
            dropPad->blink = blinkNow;
            dropPad->repaint();
        }
    }

    if (shownPreset != proc.getPresetName())
    {
        shownPreset = proc.getPresetName();
        const int idx = proc.getCurrentProgram();
        const auto& ps = mm::factoryPresets();
        String bank = "User";
        if (isPositiveAndBelow (idx, (int) ps.size()) && String (ps[(size_t) idx].name) == shownPreset) bank = ps[(size_t) idx].bank;
        presetButton.setButtonText (shownPreset + "   /   " + bank);
    }

    // controls that do nothing in the current state are dimmed
    const bool stutOn = stutPad->isOn();
    for (auto* k : { rateK, depthK, dutyK, smoothK }) k->slider.setAlpha (stutOn ? 1.0f : 0.55f);
    subK->slider.setAlpha (subPad->isOn() ? 1.0f : 0.55f);
    fadeK->slider.setAlpha (syncK->slider.getValue() < 0.5 ? 1.0f : 0.55f);
    for (int b = 0; b < 3; ++b) bandK[b]->slider.setAlpha (killPad[b]->isOn() ? 0.55f : 1.0f);
    repaint();
}

// ============================================================================ editor
MutinyMixerEditor::MutinyMixerEditor (MutinyMixerProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    const double ratio = (double) MutinyMixerContent::W / MutinyMixerContent::H;
    setResizable (true, true);
    setResizeLimits ((int) (MutinyMixerContent::W * 0.5), (int) (MutinyMixerContent::H * 0.5), MutinyMixerContent::W * 2, MutinyMixerContent::H * 2);
    getConstrainer()->setFixedAspectRatio (ratio);
    const float s = jlimit (0.5f, 2.0f, proc.uiScale);
    setSize (roundToInt (MutinyMixerContent::W * s), roundToInt (MutinyMixerContent::H * s));
}

void MutinyMixerEditor::resized()
{
    // fit inside the editor even when a host ignores the aspect ratio
    const float s = jmin ((float) getWidth() / (float) MutinyMixerContent::W, (float) getHeight() / (float) MutinyMixerContent::H);
    content.setTransform (AffineTransform::scale (s).translated ((getWidth() - MutinyMixerContent::W * s) * 0.5f, 0.0f));
    content.setBounds (0, 0, MutinyMixerContent::W, MutinyMixerContent::H);
    proc.uiScale = s;
}
