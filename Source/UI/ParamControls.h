#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Engine/MidiLearnManager.h"

class ParamComboBox : public juce::ComboBox,
                      public juce::Timer
{
public:
    ParamComboBox();
    ParamComboBox(juce::AudioProcessorValueTreeState& apvtsToUse,
                  MidiLearnManager& midiLearnToUse,
                  const juce::String& parameterId = {},
                  const juce::String& displayName = {});
    ~ParamComboBox() override;

    void init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse);
    void setParamInfo(const juce::String& parameterId, const juce::String& displayName);
    const juce::String& getParamID() const { return paramId; }

    void mouseDown(const juce::MouseEvent& e) override;
    void paintOverChildren(juce::Graphics& g) override;
    void timerCallback() override;

    void showContextMenu();

private:
    juce::AudioProcessorValueTreeState* apvts = nullptr;
    MidiLearnManager* midiLearn = nullptr;
    juce::String paramId;
    juce::String paramTitle;

    float pulsePhase = 0.0f;
    bool wasLearning = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamComboBox)
};

class ParamToggleButton : public juce::ToggleButton,
                          public juce::Timer
{
public:
    ParamToggleButton();
    ParamToggleButton(juce::AudioProcessorValueTreeState& apvtsToUse,
                      MidiLearnManager& midiLearnToUse,
                      const juce::String& buttonText = {},
                      const juce::String& parameterId = {});
    ~ParamToggleButton() override;

    void init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse);
    void setParamInfo(const juce::String& parameterId, const juce::String& displayName);
    const juce::String& getParamID() const { return paramId; }

    void mouseDown(const juce::MouseEvent& e) override;
    void paintOverChildren(juce::Graphics& g) override;
    void timerCallback() override;

    void showContextMenu();

private:
    juce::AudioProcessorValueTreeState* apvts = nullptr;
    MidiLearnManager* midiLearn = nullptr;
    juce::String paramId;
    juce::String paramTitle;

    float pulsePhase = 0.0f;
    bool wasLearning = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamToggleButton)
};
