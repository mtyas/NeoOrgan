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

    void resized() override;
    static constexpr int WIDTH = 1260, HEIGHT = 780;

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void setActiveUpperPage(int pageIndex);

private:
    NeoOrganAudioProcessor& processor;
    NeoOrganLookAndFeel customLookAndFeel;

    /** Everything sits on this, at one size; the window scales it */
    struct Canvas : juce::Component
    {
        void paint(juce::Graphics&) override;
    } canvas;

    HeaderComponent header;
    HarmonicCanvasComponent harmonicCanvas;
    HarmonicLfoMatrixComponent harmonicLfoMatrix;
    ConsoleComponent console;
    ModelControlsComponent modelControls;
    FxSectionComponent fxSection;
    KeyboardComponent keyboard;

    // Center Console Page Switching
    juce::TextButton drawPageButton { "Drawbars" };
    juce::TextButton lfoPageButton  { "Drawbar LFOs" };
    juce::TextButton consolePageButton { "Manuals & Cabinet" };
    juce::TooltipWindow tooltips { &canvas, 600 };
    int activeUpperPage = 0;
    void layOut();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NeoOrganEditor)
};
