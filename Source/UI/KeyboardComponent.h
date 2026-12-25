#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "../DSP/NeoOrganSynth.h"

class NeoOrganAudioProcessor;

class KeyboardComponent : public juce::Component,
                          private juce::Timer
{
public:
    KeyboardComponent(NeoOrganAudioProcessor& processorToUse);
    ~KeyboardComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    NeoOrganAudioProcessor& processor;
    static constexpr int START_NOTE = 36; // C2
    static constexpr int NUM_KEYS = 61;   // 5 octaves C2 to C7

    int mouseHeldNote = -1;
    std::array<int, NUM_KEYS + 3> drawn {}; // keys down, and the split

    int getNoteAtPosition(juce::Point<float> pos) const;
    void timerCallback() override;
};
