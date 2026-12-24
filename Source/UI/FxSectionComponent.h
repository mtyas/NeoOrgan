#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include <memory>
#include "../Common/ParameterIDs.h"
#include "RotaryVisualizer.h"
#include "ParamControls.h"

class NeoOrganAudioProcessor;

class FxSectionComponent : public juce::Component, private juce::Timer
{
public:
    FxSectionComponent(NeoOrganAudioProcessor& processorToUse);
    ~FxSectionComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    NeoOrganAudioProcessor& processor;

    // Rotary Visualizer
    RotaryVisualizer rotaryVisualizer;

    // Rotary Controls
    ParamComboBox rotarySpeedCombo;
    juce::Label rotarySpeedLabel { {}, "SPEED" };
    ParamSlider rotaryDriveSlider;
    juce::Label rotaryDriveLabel { {}, "DRIVE" };
    ParamSlider rotaryMixSlider;
    juce::Label rotaryMixLabel { {}, "MIX" };

    // Scanner & Tube Controls
    ParamComboBox scannerModeCombo;
    juce::Label scannerModeLabel { {}, "VIBRATO / CHORUS" };
    ParamSlider tubeDriveSlider;
    juce::Label tubeDriveLabel { {}, "TUBE DRIVE" };
    ParamSlider tubeToneSlider;
    juce::Label tubeToneLabel { {}, "TONE" };
    ParamSlider tubeMixSlider;
    juce::Label tubeMixLabel { {}, "TUBE MIX" };
    ParamComboBox ampCombo, springCombo;

    // Delay Controls
    ParamComboBox delayModeCombo;
    ParamToggleButton delaySyncToggle;
    ParamComboBox delaySyncDivCombo;
    ParamSlider delayTimeSlider;
    juce::Label delayTimeLabel { {}, "TIME" };
    ParamSlider delayFeedbackSlider;
    juce::Label delayFeedbackLabel { {}, "FEEDBACK" };
    ParamSlider delayToneSlider;
    juce::Label delayToneLabel { {}, "TONE" };
    ParamSlider delayMixSlider;
    juce::Label delayMixLabel { {}, "DLY MIX" };

    // Reverb Controls
    ParamComboBox reverbModeCombo;
    ParamSlider reverbDecaySlider;
    juce::Label reverbDecayLabel { {}, "DECAY" };
    ParamSlider reverbDampingSlider;
    juce::Label reverbDampingLabel { {}, "DAMP" };
    ParamSlider reverbSizeSlider;
    juce::Label reverbSizeLabel { {}, "ROOM" };
    ParamSlider reverbMixSlider;
    juce::Label reverbMixLabel { {}, "REV MIX" };

    // Master Controls
    ParamSlider swellSlider;
    juce::Label swellLabel { {}, "SWELL" };
    ParamSlider masterVolumeSlider;
    juce::Label masterVolumeLabel { {}, "VOLUME" };
    ParamSlider velocitySensSlider;
    juce::Label velocitySensLabel { {}, "VEL SENS" };

    // APVTS Attachments
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    void setupKnobWithLabel(ParamSlider& slider, juce::Label& label, const juce::String& paramId, const juce::String& text);
    void updateDelaySyncVisibility();
    void updateSpringList();
    void timerCallback() override;

    std::array<juce::Rectangle<int>, 5> panels;
    juce::Rectangle<int> meter;
    std::array<float, 2> level {}, drawnLevel {};
};
