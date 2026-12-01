#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

class MutinyMixerProcessor : public juce::AudioProcessor
{
public:
    MutinyMixerProcessor();
    ~MutinyMixerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return juce::jmax (0, currentProgram); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- presets (factory + user files)
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::String& name);
    juce::Array<juce::File> userPresets() const;
    static juce::File userPresetFolder();
    juce::String getPresetName() const { return presetName; }
    void stepPreset (int delta);   // walks factory presets, then user presets

    // ---- UI state saved with the session
    int themeIndex = 0;
    float uiScale = 0.8f;
    bool momentary = false;   // kill / drop / stutter pads act while held instead of latching

    // set a parameter from the UI (pads), with host gesture notifications
    void setParamFromUi (int index, float value);

    mm::Engine& getEngine() { return engine; }
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void applyValues (const std::array<float, mm::NumParams>&);

    mm::Engine engine;
    std::array<std::atomic<float>*, mm::NumParams> raw {};
    std::vector<float> scratchL, scratchR;
    double freeBpm = 120.0;
    int currentProgram = 0;
    juce::String presetName { "Clean Strip" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutinyMixerProcessor)
};
