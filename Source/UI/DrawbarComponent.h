#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include "../Common/ParameterIDs.h"
#include "../Engine/MidiLearnManager.h"

class DrawbarComponent : public juce::Component
{
public:
    DrawbarComponent(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse);
    ~DrawbarComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    juce::AudioProcessorValueTreeState& apvts;
    MidiLearnManager& midiLearn;

    struct Drawbar
    {
        juce::String paramId;
        juce::String footage;    // Clean ASCII: "16'", "5 1/3'", "8'", etc.
        juce::String harmonic;   // "Sub-Oct", "Quint", "Principal", etc.
        juce::Colour handleColor;
        float value = 8.0f;      // 0.0 to 8.0
        juce::Rectangle<float> bounds;
    };

    std::array<Drawbar, 9> drawbars;
    int activeDragIndex = -1;

    void updateDrawbarValuesFromAPVTS();
    void showContextMenu(int drawbarIndex);
};
