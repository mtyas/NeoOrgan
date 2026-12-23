#include "NeoOrganEditor.h"
#include "../PluginProcessor.h"

NeoOrganEditor::NeoOrganEditor(NeoOrganAudioProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse),
      processor(processorToUse),
      header(processorToUse),
      harmonicCanvas(processorToUse),
      harmonicLfoMatrix(processorToUse),
      modelControls(processorToUse),
      fxSection(processorToUse),
      keyboard(processorToUse)
{
    setLookAndFeel(&customLookAndFeel);

    addAndMakeVisible(header);
    addAndMakeVisible(drawPageButton);
    addAndMakeVisible(lfoPageButton);
    addAndMakeVisible(harmonicCanvas);
    addChildComponent(harmonicLfoMatrix);
    addAndMakeVisible(modelControls);
    addAndMakeVisible(fxSection);
    addAndMakeVisible(keyboard);

    drawPageButton.onClick = [this]() { setActiveUpperPage(0); };
    lfoPageButton.onClick  = [this]() { setActiveUpperPage(1); };
    setActiveUpperPage(0);

    processor.getAPVTS().addParameterListener(NeoOrganParams::model, this);

    int initialModel = static_cast<int>(processor.getAPVTS().getRawParameterValue(NeoOrganParams::model)->load());
    modelControls.updateActiveModel(initialModel);

    setResizable(true, true);
    setResizeLimits(1100, 680, 1920, 1200);
    setSize(1260, 780);
}

NeoOrganEditor::~NeoOrganEditor()
{
    processor.getAPVTS().removeParameterListener(NeoOrganParams::model, this);
    setLookAndFeel(nullptr);
}

void NeoOrganEditor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == NeoOrganParams::model)
    {
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<NeoOrganEditor>(this), m = static_cast<int>(newValue)]() {
            if (safe == nullptr) return; // the window was closed in the meantime
            safe->modelControls.updateActiveModel(m);
            safe->header.repaint();
        });
    }
}

void NeoOrganEditor::setActiveUpperPage(int pageIndex)
{
    activeUpperPage = pageIndex;
    if (activeUpperPage == 0)
    {
        harmonicCanvas.setVisible(true);
        harmonicLfoMatrix.setVisible(false);

        drawPageButton.setColour(juce::TextButton::buttonColourId, NeoOrganLookAndFeel::getAccentGold().withAlpha(0.22f));
        drawPageButton.setColour(juce::TextButton::textColourOffId, NeoOrganLookAndFeel::getAccentGold());
        lfoPageButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1e27));
        lfoPageButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff94a3b8));
    }
    else
    {
        harmonicCanvas.setVisible(false);
        harmonicLfoMatrix.setVisible(true);

        lfoPageButton.setColour(juce::TextButton::buttonColourId, NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.22f));
        lfoPageButton.setColour(juce::TextButton::textColourOffId, NeoOrganLookAndFeel::getAccentCyan());
        drawPageButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1e27));
        drawPageButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff94a3b8));
    }
}

void NeoOrganEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Deep rich dark walnut chassis gradient
    juce::ColourGradient bg(NeoOrganLookAndFeel::getDarkBackground().brighter(0.04f), 0.0f, 0.0f,
                            NeoOrganLookAndFeel::getDarkBackground().darker(0.15f), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bg);
    g.fillRect(bounds);

    // Warm wood-grain end-cheeks accent on far left and right edges (vintage console feel)
    auto leftCheek = bounds.removeFromLeft(6.0f);
    auto rightCheek = bounds.removeFromRight(6.0f);
    juce::Colour woodCol(0xff451a03);
    g.setColour(woodCol);
    g.fillRect(leftCheek);
    g.fillRect(rightCheek);
}

void NeoOrganEditor::resized()
{
    auto area = getLocalBounds().reduced(10, 8);

    // 1. Header (Model selector, presets, undo/redo, MIDI learn)
    header.setBounds(area.removeFromTop(44).reduced(0, 2));

    // 2. Virtual Keyboard at bottom
    keyboard.setBounds(area.removeFromBottom(74).reduced(0, 2));

    // 3. FX Section right above keyboard (165px for spacious knob layouts)
    fxSection.setBounds(area.removeFromBottom(165).reduced(0, 2));

    // 4. Model Controls (145px for large knobs & rocker tabs)
    modelControls.setBounds(area.removeFromBottom(145).reduced(0, 2));

    // 5. Upper Console Page Switcher Bar (28px)
    auto pageBar = area.removeFromTop(28).reduced(0, 1);
    auto pageButtons = pageBar.removeFromLeft(410);
    drawPageButton.setBounds(pageButtons.removeFromLeft(200).reduced(2, 0));
    lfoPageButton.setBounds(pageButtons.removeFromLeft(200).reduced(2, 0));

    // 6. Upper Console Centerpiece: Harmonic Drawing Canvas or 16-LFO Matrix
    auto centerContent = area.reduced(0, 2);
    harmonicCanvas.setBounds(centerContent);
    harmonicLfoMatrix.setBounds(centerContent);
}
