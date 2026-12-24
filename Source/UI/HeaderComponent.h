#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ABCompare.h"
#include "PresetBox.h"

class NeoOrganAudioProcessor;

class HeaderComponent : public juce::Component
{
public:
    HeaderComponent(NeoOrganAudioProcessor& processorToUse);
    ~HeaderComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void updatePresetList();
    void updateUndoRedoButtons();

private:
    NeoOrganAudioProcessor& processor;

    // Organ Model Buttons
    std::vector<std::unique_ptr<juce::TextButton>> modelButtons;

    // Preset Controls
    PresetBox presetComboBox { "NeoOrgan" };
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton presetMenuBtn { "Options" };

    // Undo / Redo
    juce::TextButton undoBtn { "Undo" };
    ABButton abBtn;
    juce::TextButton redoBtn { "Redo" };

    // MIDI Learn
    juce::TextButton midiLearnBtn { "MIDI Learn" };

    void selectModel(int modelIndex);
    void showPresetMenu();
    void showSavePresetDialog();
};
