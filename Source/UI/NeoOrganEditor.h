#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "LookAndFeel.h"
#include "HeaderComponent.h"
#include "HarmonicCanvasComponent.h"
#include "HarmonicLfoMatrixComponent.h"
#include "ConsoleComponent.h"
#include "ModelControlsComponent.h"
#include "FxSectionComponent.h"
#include "KeyboardComponent.h"

class NeoOrganAudioProcessor;

class NeoOrganEditor : public juce::AudioProcessorEditor,
                       private juce::AudioProcessorValueTreeState::Listener
{
public:
    NeoOrganEditor(NeoOrganAudioProcessor& processorToUse);
    ~NeoOrganEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void setActiveUpperPage(int pageIndex);

private:
    NeoOrganAudioProcessor& processor;
    NeoOrganLookAndFeel customLookAndFeel;

    HeaderComponent header;
    HarmonicCanvasComponent harmonicCanvas;
    HarmonicLfoMatrixComponent harmonicLfoMatrix;
    ConsoleComponent console;
    ModelControlsComponent modelControls;
    FxSectionComponent fxSection;
    KeyboardComponent keyboard;

    // Center Console Page Switching
    juce::TextButton drawPageButton { "HARMONIC CONTOUR" };
    juce::TextButton lfoPageButton  { "16-LFO MATRIX" };
    juce::TextButton consolePageButton { "MANUALS & CABINET" };
    juce::TooltipWindow tooltips { this };
    int activeUpperPage = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NeoOrganEditor)
};
