#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/ParameterIDs.h"
#include "DSP/NeoOrganSynth.h"
#include "Engine/MidiLearnManager.h"
#include "Engine/UndoHistoryManager.h"
#include "Engine/PresetManager.h"
#include "Engine/RollPlayer.h"
#include "UI/ABCompare.h"

class NeoOrganAudioProcessor : public juce::AudioProcessor,
                               private juce::AudioProcessorListener,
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
    ABCompare& getABCompare() { return abCompare; }
    PresetManager& getPresetManager() { return presetManager; }
    RollPlayer& getRoll() { return roll; }

    float takeOutputPeak(size_t channel) noexcept { return outputPeaks[channel].exchange(0.0f); } // since last asked
    std::atomic<int> editorWidth { 1260 }; // saved with the project

    /** From the keyboard on screen. Velocity 0 lets the key go. */
    void playKey(int note, float velocity);
    void projectChanged() { updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); }

private:
    // For undo. One listener for the whole plugin: JUCE's per-parameter lists allocate when a parameter
    // first changes, which may be on the audio thread.
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override;
    void audioProcessorChanged(juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}

    void timerCallback() override;

    juce::AudioProcessorValueTreeState apvts;
    NeoOrganDSP::NeoOrganSynth synth;
    MidiLearnManager midiLearn;
    UndoHistoryManager undoHistory;
    ABCompare abCompare { *this, { "MidiMappings" } };
    PresetManager presetManager;
    RollPlayer roll;
    juce::MidiBuffer blockMidi;
    std::array<std::atomic<float>, 2> outputPeaks {};

    juce::AbstractFifo screenKeys { 64 };
    std::array<std::pair<int, float>, 64> screenKeyData;

    std::atomic<bool> parametersChangedSinceLastSnapshot { false };
    std::atomic<juce::uint32> lastParamChangeTime { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NeoOrganAudioProcessor)
};
