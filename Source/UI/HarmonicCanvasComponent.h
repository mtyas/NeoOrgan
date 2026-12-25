#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include "../Common/ParameterIDs.h"

class NeoOrganAudioProcessor;

class HarmonicCanvasComponent : public juce::Component,
                                public juce::SettableTooltipClient,
                                public juce::Timer
{
public:
    HarmonicCanvasComponent(NeoOrganAudioProcessor& processorToUse);
    ~HarmonicCanvasComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    // Preset contour application
    void applyContourSine();
    void applyContourClassic888();
    void applyContourPlenum();
    void applyContourOddHollow();
    void applyContourBellShimmer();
    void applyContourSlope();
    void applyContourClear();
    void applySmoothCurve();
    void applyRandomContour();

private:
    NeoOrganAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    struct HarmonicSlot
    {
        juce::String paramId;
        juce::String depthParamId;
        juce::String footage;
        juce::String ratioText;
        float ratio = 1.0f;
        float value = 8.0f; // 0.0 to 8.0
        float lfoDepth = 0.0f;
        float lfoLiveMod = 0.0f;

        juce::Rectangle<float> columnBounds;
        juce::Point<float> nodePos;
        juce::Point<float> liveCuePos;
        juce::Rectangle<float> depthHandleBounds;
    };

    static constexpr int NUM_HARMONICS = 16;
    std::array<HarmonicSlot, NUM_HARMONICS> harmonics;

    int hoveredIndex = -1;
    int activeDragColumn = -1;
    juce::Point<float> lastMousePos;

    // LFO Depth Dragging State
    bool isDraggingDepth = false;
    int depthDragHarmonic = -1;
    float dragStartDepth = 0.0f;
    float dragStartY = 0.0f;
    juce::String depthTooltipText;
    juce::Point<float> depthTooltipPos;

    // Preset buttons
    struct ContourButton
    {
        juce::String label;
        juce::Rectangle<float> bounds;
        std::function<void()> action;
    };
    std::vector<ContourButton> contourButtons;
    int hoveredButtonIndex = -1;

    void updateValuesFromAPVTS();
    void setHarmonicValue(int index, float val, bool notifyHost = true);
    void handleDrawAtPoint(juce::Point<float> pos, juce::Point<float> prevPos);
    void showContextMenu(int harmonicIndex);
    void startTyping(int harmonicIndex);
    void finishTyping(bool keep);
    int columnAt(juce::Point<float> pos) const;
    std::unique_ptr<juce::TextEditor> typing;
    int typingIndex = -1, typingAt = -1;
    bool pressedTool = false;
    float footerTop = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicCanvasComponent)
};
