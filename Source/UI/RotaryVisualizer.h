#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class NeoOrganAudioProcessor;

class RotaryVisualizer : public juce::Component,
                         public juce::SettableTooltipClient,
                         private juce::Timer
{
public:
    RotaryVisualizer(NeoOrganAudioProcessor& processorToUse);
    ~RotaryVisualizer() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    NeoOrganAudioProcessor& processor;

    bool isHovered = false;
    bool isDragging = false;
    float drawn = -1.0f;
    juce::Point<float> dragStartPos;
    int dragStartMode = 1;
    float dragStartRate = 1.0f;

    void timerCallback() override;
    void updateSpeedFromDrag(float deltaY, bool isShift);
    void cycleSpeedMode();
};
