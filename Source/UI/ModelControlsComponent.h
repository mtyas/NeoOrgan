#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <memory>
#include "../Common/ParameterIDs.h"
#include "FilterView.h"

class NeoOrganAudioProcessor;

class ModelControlsComponent : public juce::Component, private juce::Timer
{
public:
    ModelControlsComponent(NeoOrganAudioProcessor& processorToUse);
    ~ModelControlsComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void updateActiveModel(int modelIndex);

private:
    NeoOrganAudioProcessor& processor;
    int currentModel = 0;

    struct ControlItem
    {
        std::unique_ptr<juce::Component> comp;
        std::unique_ptr<juce::Label> label;
        juce::String id;
    };
    std::vector<ControlItem> items;
    std::unique_ptr<FilterView> filterView; // Neo Spectral only
    void timerCallback() override;

    // Attachments
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;

    void clearControls();
    void buildControlsForHammond();
    void buildControlsForVox();
    void buildControlsForFarfisa();
    void buildControlsForBarrel();
    void buildControlsForNeoSpectral();

    void addRotaryKnob(const juce::String& paramId, const juce::String& title);
    void addRockerTab(const juce::String& paramId, const juce::String& title, const juce::Colour& tabCol = juce::Colour());
    void addCombo(const juce::String& paramId, const juce::String& title, const juce::StringArray& options);
    void addRollButton();
    std::unique_ptr<juce::FileChooser> rollChooser;
    void addLinearSlider(const juce::String& paramId, const juce::String& title);
};
