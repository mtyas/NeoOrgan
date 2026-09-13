#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Engine/MidiLearnManager.h"

class ParamSlider : public juce::Slider,
                    public juce::Timer
{
public:
    ParamSlider();
    ParamSlider(juce::AudioProcessorValueTreeState& apvtsToUse,
                MidiLearnManager& midiLearnToUse,
                const juce::String& parameterId = {},
                const juce::String& displayName = {});
    ~ParamSlider() override;

    void init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse);
    void setParamInfo(const juce::String& parameterId, const juce::String& displayName);
    const juce::String& getParamID() const { return paramId; }
    const juce::String& getDisplayName() const { return paramTitle; }

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamSlider)
};
