#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/ParameterIDs.h"
#include "DSP/NeoOrganSynth.h"
#include "Engine/MidiLearnManager.h"
#include "Engine/UndoHistoryManager.h"
#include "Engine/PresetManager.h"

class NeoOrganAudioProcessor : public juce::AudioProcessor,
                               public juce::AudioProcessorValueTreeState::Listener,
                               private juce::Timer
{
public:
    NeoOrganAudioProcessor();
    ~NeoOrganAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Subsystems
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    NeoOrganDSP::NeoOrganSynth& getSynth() { return synth; }
    MidiLearnManager& getMidiLearn() { return midiLearn; }
    UndoHistoryManager& getUndoHistory() { return undoHistory; }
    PresetManager& getPresetManager() { return presetManager; }

    void parameterChanged(const juce::String& parameterID, float newValue) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState apvts;
    NeoOrganDSP::NeoOrganSynth synth;
    MidiLearnManager midiLearn;
    UndoHistoryManager undoHistory;
    PresetManager presetManager;

    std::atomic<bool> parametersChangedSinceLastSnapshot { false };
    std::atomic<juce::uint32> lastParamChangeTime { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NeoOrganAudioProcessor)
};
