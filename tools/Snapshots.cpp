// Renders the editor in every theme to PNG files (for the docs), plus a themes.png overview.
// Build with -DMUTINYMIXER_BUILD_SNAPSHOTS=ON; on Linux run under a display (e.g. xvfb-run).
// Usage: mutinymixer_snapshots <out-dir>
// Also a smoke test: runs the processor with a transport-less playhead and checks the output.
#include "../Source/plugin/PluginProcessor.h"
#include "../Source/plugin/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory());
    dir.createDirectory();
    MutinyMixerProcessor proc;
    proc.setCurrentProgram (2);   // Riddim Desk
    proc.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    float peak = 0;
    bool finite = true;
    for (int b = 0; b < 100; ++b)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i) buf.setSample (c, i, 0.5f * std::sin ((float) (b * 512 + i) * 0.02f));
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i) { const float v = buf.getSample (c, i); finite = finite && std::isfinite (v); peak = std::max (peak, std::abs (v)); }
    }
    std::printf ("smoke test: output peak %.3f, finite %d\n", peak, (int) finite);
    if (! finite || peak < 0.3f || peak > 0.7f) return 1;

    // a busy-looking state for the pictures
    auto set = [&] (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("mid_kill", 1); set ("low_gain", 2.5f); set ("high_gain", -4); set ("sweep", -0.35f); set ("resonance", 0.55f);
    set ("stut_on", 1); set ("drop_target", 1);

    auto write = [&] (const juce::Image& img, const juce::String& name)
    {
        juce::FileOutputStream out (dir.getChildFile (name));
        out.setPosition (0); out.truncate();
        juce::PNGImageFormat().writeImageToStream (img, out);
    };

    std::vector<juce::Image> shots;
    for (int t = 0; t < (int) themes().size(); ++t)
    {
        proc.themeIndex = t;
        proc.uiScale = 1.0f;
        std::unique_ptr<MutinyMixerEditor> ed (dynamic_cast<MutinyMixerEditor*> (proc.createEditor()));
        ed->setSize (MutinyMixerContent::W, MutinyMixerContent::H);
        ed->getContent().setMeterPreview (-8.0f, -60.0f, -16.0f, -4.5f, 0.45f, t % 2 == 1);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        write (img, juce::String (t) + "_" + juce::String (themes()[(size_t) t].name).removeCharacters (" ") + ".png");
        shots.push_back (img);
    }

    // overview: two columns at half size
    const int w = MutinyMixerContent::W / 2, h = MutinyMixerContent::H / 2, gap = 8;
    const int rows = ((int) shots.size() + 1) / 2;
    juce::Image all (juce::Image::RGB, 2 * w + 3 * gap, rows * h + (rows + 1) * gap, true);
    juce::Graphics g (all);
    g.fillAll (juce::Colour (0xff101010));
    for (size_t i = 0; i < shots.size(); ++i)
        g.drawImage (shots[i], juce::Rectangle<float> ((float) (gap + (int) (i % 2) * (w + gap)), (float) (gap + (int) (i / 2) * (h + gap)), (float) w, (float) h));
    write (all, "themes.png");
    return 0;
}
