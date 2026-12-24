#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "ParamSlider.h"
#include "ParamControls.h"
#include "../DSP/Registrations.h"
#include "../Tuning/TuningButton.h"

class NeoOrganAudioProcessor;

/** The third page: manuals and splits, the lower and pedal drawbars, the rotary cabinet, and registrations */
class ConsoleComponent : public juce::Component,
                         private juce::Timer
{
public:
    explicit ConsoleComponent(NeoOrganAudioProcessor& processorToUse);
    ~ConsoleComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Control
    {
        std::unique_ptr<juce::Component> component;
        std::unique_ptr<juce::Label> label;
    };

    ParamSlider& addKnob(const juce::String& id, const juce::String& title, const juce::String& tip = {});
    ParamSlider& addDrawbar(const juce::String& id, const juce::String& footage, juce::Colour colour);
    ParamComboBox& addList(const juce::String& id, const juce::String& title, const juce::String& tip = {});
    ParamToggleButton& addSwitch(const juce::String& id, const juce::String& title, const juce::String& tip = {});
    void place(juce::Component& c, juce::Rectangle<int> area);
    void timerCallback() override;
    void showDrawbarMenu();
    void updateRegistrations();

    NeoOrganAudioProcessor& processor;
    std::vector<Control> controls;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;

    ParamComboBox *mode = nullptr, *lowerModel = nullptr, *pedalModel = nullptr, *cabinet = nullptr;
    ParamSlider *split = nullptr, *pedalSplit = nullptr, *lowerChannel = nullptr, *pedalChannel = nullptr, *lowerOctave = nullptr, *pedalOctave = nullptr;
    ParamSlider *lowerLevel = nullptr, *pedalLevel = nullptr;
    ParamToggleButton *lowerVibrato = nullptr, *presetKeys = nullptr, *mpe = nullptr;
    std::array<ParamSlider*, 9> lowerBars {};
    std::array<ParamSlider*, 2> pedalBars {};
    std::array<ParamSlider*, 6> rotary {};
    ParamSlider *presetKeyBase = nullptr, *mpeBend = nullptr;

    std::array<juce::TextButton, NeoOrganDSP::Registrations::COUNT> registrationButtons;
    juce::TextButton storeButton { "STORE" }, drawbarButton { "HARDWARE DRAWBARS..." };
    TuningButton tuningButton;
    juce::Label learnHint;

    std::array<juce::Rectangle<int>, 4> panels;
    int shownRegistration = -2;
    juce::String shownRegistrationText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConsoleComponent)
};
