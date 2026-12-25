#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include <memory>
#include "../Common/ParameterIDs.h"
#include "ParamControls.h"

class NeoOrganAudioProcessor;

class HarmonicLfoMatrixComponent : public juce::Component,
                                   public juce::Timer
{
public:
    HarmonicLfoMatrixComponent(NeoOrganAudioProcessor& processorToUse);
    ~HarmonicLfoMatrixComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    NeoOrganAudioProcessor& processor;

    struct ChannelStrip
    {
        juce::String footage;
        juce::String harmonicName;
        juce::Colour colorTag;

        std::unique_ptr<ParamComboBox> waveCombo;
        std::unique_ptr<ParamSlider> depthSlider;
        std::unique_ptr<ParamToggleButton> syncToggle;
        std::unique_ptr<ParamSlider> rateSlider;
        std::unique_ptr<ParamComboBox> divCombo;

        std::unique_ptr<juce::Component> wave;
        std::array<juce::Label, 2> labels;
        juce::Rectangle<int> columnArea;
        float drawn = -1.0f;
    };

    std::array<ChannelStrip, 16> strips;

    // Macro Toolbar
    juce::TextButton spreadButton { juce::CharPointer_UTF8("Phases: 90\xc2\xb0") };
    juce::TextButton alignButton { "Phases: together" };
    juce::TextButton fullSpreadButton { juce::CharPointer_UTF8("Phases: 360\xc2\xb0") };
    juce::TextButton syncAllButton { "Sync all" };
    juce::TextButton freeAllButton { "Free all" };
    juce::TextButton zeroDepthsButton { "Depths to 0" };
    juce::TextButton sineAllButton { "All sine" };
    juce::TextButton randomAllButton { "All random" };

    // Attachments
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    void updateSyncVisibility(int channelIndex);
    void applyWaveformToAll(int waveIndex);
    void setAllSync(bool syncState);
    void resetAllDepths();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicLfoMatrixComponent)
};
