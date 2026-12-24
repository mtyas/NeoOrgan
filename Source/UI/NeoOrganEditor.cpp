#include "NeoOrganEditor.h"
#include "../PluginProcessor.h"

NeoOrganEditor::NeoOrganEditor(NeoOrganAudioProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse),
      processor(processorToUse),
      header(processorToUse),
      harmonicCanvas(processorToUse),
      harmonicLfoMatrix(processorToUse),
      console(processorToUse),
      modelControls(processorToUse),
      fxSection(processorToUse),
      keyboard(processorToUse)
{
    addAndMakeVisible(canvas);
    for (auto* c : std::initializer_list<juce::Component*> { &header, &drawPageButton, &lfoPageButton, &consolePageButton, &harmonicCanvas, &modelControls, &fxSection, &keyboard })
        canvas.addAndMakeVisible(c);
    canvas.addChildComponent(harmonicLfoMatrix);
    canvas.addChildComponent(console);

    drawPageButton.onClick = [this]() { setActiveUpperPage(0); };
    lfoPageButton.onClick  = [this]() { setActiveUpperPage(1); };
    consolePageButton.onClick = [this]() { setActiveUpperPage(2); };
    setActiveUpperPage(0);

    processor.getAPVTS().addParameterListener(NeoOrganParams::model, this);

    int initialModel = static_cast<int>(processor.getAPVTS().getRawParameterValue(NeoOrganParams::model)->load());
    modelControls.updateActiveModel(initialModel);

    setLookAndFeel(&customLookAndFeel); // after the controls are in place, so that all of them hear of it
    canvas.setSize(WIDTH, HEIGHT);
    layOut();
    const int width = processor.editorWidth; // setting the limits resizes the window
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(WIDTH) / HEIGHT);
    setResizeLimits(WIDTH * 6 / 10, HEIGHT * 6 / 10, WIDTH * 5 / 2, HEIGHT * 5 / 2);
    setSize(width, juce::roundToInt(static_cast<double>(width) * HEIGHT / WIDTH));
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
    harmonicCanvas.setVisible(pageIndex == 0);
    harmonicLfoMatrix.setVisible(pageIndex == 1);
    console.setVisible(pageIndex == 2);

    const auto highlight = [pageIndex](juce::TextButton& button, int page, juce::Colour accent)
    {
        const bool active = page == pageIndex;
        button.setColour(juce::TextButton::buttonColourId, active ? accent.withAlpha(0.2f) : NeoOrganLookAndFeel::getPanelBackground());
        button.setColour(juce::TextButton::textColourOffId, active ? accent : NeoOrganLookAndFeel::getTextSecondary());
    };
    highlight(drawPageButton, 0, NeoOrganLookAndFeel::getAccentGold());
    highlight(lfoPageButton, 1, NeoOrganLookAndFeel::getAccentCyan());
    highlight(consolePageButton, 2, NeoOrganLookAndFeel::getAccentGold());
}

void NeoOrganEditor::Canvas::paint(juce::Graphics& g)
{
    g.fillAll(NeoOrganLookAndFeel::getDarkBackground());
    g.setColour(juce::Colour(0xff3a2a20)); // wooden cheeks
    g.fillRect(getLocalBounds().removeFromLeft(5));
    g.fillRect(getLocalBounds().removeFromRight(5));
}

void NeoOrganEditor::resized()
{
    canvas.setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / static_cast<float>(WIDTH)));
    processor.editorWidth = getWidth();
}

void NeoOrganEditor::layOut()
{
    auto area = canvas.getLocalBounds().reduced(10, 6);
    header.setBounds(area.removeFromTop(42));
    area.removeFromTop(4);
    keyboard.setBounds(area.removeFromBottom(74));
    area.removeFromBottom(4);
    fxSection.setBounds(area.removeFromBottom(142));
    area.removeFromBottom(4);
    modelControls.setBounds(area.removeFromBottom(112));
    area.removeFromBottom(4);
    auto tabs = area.removeFromTop(26);
    for (auto* b : { &drawPageButton, &lfoPageButton, &consolePageButton })
    {
        b->setBounds(tabs.removeFromLeft(160));
        tabs.removeFromLeft(4);
    }
    area.removeFromTop(4);
    for (auto* page : std::initializer_list<juce::Component*> { &harmonicCanvas, &harmonicLfoMatrix, &console })
        page->setBounds(area);
}
