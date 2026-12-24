#include "HeaderComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

HeaderComponent::HeaderComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse), abBtn(processorToUse.getABCompare())
{
    // 1. Model Selector Buttons
    const juce::StringArray modelNames = { "HAMMOND B3", "VOX CONT.", "FARFISA", "BARREL ORGAN", "NEO SPECTRAL" };
    for (int i = 0; i < modelNames.size(); ++i)
    {
        auto btn = std::make_unique<juce::TextButton>(modelNames[i]);
        btn->setClickingTogglesState(false);
        btn->onClick = [this, i]() { selectModel(i); };
        addAndMakeVisible(*btn);
        modelButtons.push_back(std::move(btn));
    }

    // 2. Preset Selector
    presetComboBox.setTextWhenNothingSelected("Select Preset...");
    presetComboBox.onChange = [this]() {
        int id = presetComboBox.getSelectedId();
        if (id > 0)
        {
            processor.getPresetManager().loadPreset(id - 1);
        }
    };
    addAndMakeVisible(presetComboBox);

    prevPresetBtn.onClick = [this]() {
        processor.getPresetManager().selectPreviousPreset();
        updatePresetList();
    };
    addAndMakeVisible(prevPresetBtn);

    nextPresetBtn.onClick = [this]() {
        processor.getPresetManager().selectNextPreset();
        updatePresetList();
    };
    addAndMakeVisible(nextPresetBtn);

    presetMenuBtn.onClick = [this]() { showPresetMenu(); };
    addAndMakeVisible(presetMenuBtn);

    // 3. Undo / Redo
    undoBtn.onClick = [this]() {
        processor.getUndoHistory().undo(processor.getAPVTS());
        updateUndoRedoButtons();
    };
    addAndMakeVisible(undoBtn);
    addAndMakeVisible(abBtn);

    redoBtn.onClick = [this]() {
        processor.getUndoHistory().redo(processor.getAPVTS());
        updateUndoRedoButtons();
    };
    addAndMakeVisible(redoBtn);

    // 4. MIDI Learn Toggle
    midiLearnBtn.setClickingTogglesState(true);
    midiLearnBtn.onClick = [this]() {
        if (midiLearnBtn.getToggleState())
        {
            // Activate global MIDI learn: waiting for user to select any knob, or for right-click learn
            processor.getMidiLearn().startLearning("");
        }
        else
        {
            processor.getMidiLearn().cancelLearning();
        }
        repaint();
    };
    addAndMakeVisible(midiLearnBtn);

    // Callbacks
    processor.getPresetManager().onPresetsChanged = [this]() { updatePresetList(); };
    processor.getUndoHistory().onHistoryChanged   = [this]() { updateUndoRedoButtons(); };
    processor.getMidiLearn().onMappingsChanged   = [this]() {
        midiLearnBtn.setToggleState(processor.getMidiLearn().isLearning(), juce::dontSendNotification);
        repaint();
    };

    updatePresetList();
    updateUndoRedoButtons();
}

HeaderComponent::~HeaderComponent()
{
    // The processor outlives this editor: don't leave it calling into a deleted component
    processor.getPresetManager().onPresetsChanged = nullptr;
    processor.getUndoHistory().onHistoryChanged = nullptr;
    processor.getMidiLearn().onMappingsChanged = nullptr;
}

void HeaderComponent::selectModel(int modelIndex)
{
    if (auto* param = processor.getAPVTS().getParameter(NeoOrganParams::model))
    {
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modelIndex)));
    }
    repaint();
}

void HeaderComponent::updateUndoRedoButtons()
{
    undoBtn.setEnabled(processor.getUndoHistory().canUndo());
    redoBtn.setEnabled(processor.getUndoHistory().canRedo());
}

void HeaderComponent::updatePresetList()
{
    presetComboBox.clear(juce::dontSendNotification);
    auto& pm = processor.getPresetManager();

    juce::String currentCategory = "";
    int itemId = 1;

    for (int i = 0; i < pm.getNumPresets(); ++i)
    {
        const auto& p = pm.getPreset(i);
        if (p.category != currentCategory)
        {
            currentCategory = p.category;
            presetComboBox.addSectionHeading(currentCategory);
        }
        presetComboBox.addItem(p.name, itemId++);
    }

    int currentIdx = pm.getCurrentPresetIndex();
    if (currentIdx >= 0 && currentIdx < pm.getNumPresets())
    {
        presetComboBox.setSelectedId(currentIdx + 1, juce::dontSendNotification);
    }
}

void HeaderComponent::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.addItem(juce::PopupMenu::Item("Save New Preset...").setAction([this]() { showSavePresetDialog(); }));
    menu.addItem(juce::PopupMenu::Item("Overwrite Current Preset").setAction([this]() {
        if (processor.getPresetManager().overwriteCurrentPreset())
        {
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon, "Preset Saved", "Preset overwritten successfully.");
        }
    }));
    menu.addSeparator();
    menu.addItem(juce::PopupMenu::Item("Open Presets Folder...").setAction([this]() {
        processor.getPresetManager().openPresetsFolderInExplorer();
    }));
    menu.addItem(juce::PopupMenu::Item("Restore Factory Presets").setAction([this]() {
        processor.getPresetManager().restoreFactoryPresets();
    }));

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetMenuBtn));
}

void HeaderComponent::showSavePresetDialog()
{
    auto* aw = new juce::AlertWindow("Save Preset", "Enter a name for your preset:", juce::AlertWindow::NoIcon);
    aw->addTextEditor("presetName", processor.getPresetManager().getCurrentPresetName() + " Copy");
    aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result) {
        if (result == 1)
        {
            auto name = aw->getTextEditorContents("presetName").trim();
            if (name.isNotEmpty())
            {
                processor.getPresetManager().saveCurrentPreset(name, "User");
                updatePresetList();
            }
        }
        delete aw;
    }));
}

void HeaderComponent::resized()
{
    auto area = getLocalBounds().reduced(6, 4);

    // Left: Logo & Title
    auto titleArea = area.removeFromLeft(140);

    // Undo / Redo buttons next to title
    undoBtn.setBounds(area.removeFromLeft(45).reduced(2, 4));
    redoBtn.setBounds(area.removeFromLeft(45).reduced(2, 4));
    abBtn.setBounds(area.removeFromLeft(42).reduced(2, 4));

    // Preset Section in middle-left
    auto presetArea = area.removeFromLeft(360).reduced(4, 2);
    prevPresetBtn.setBounds(presetArea.removeFromLeft(28).reduced(1, 2));
    nextPresetBtn.setBounds(presetArea.removeFromLeft(28).reduced(1, 2));
    presetMenuBtn.setBounds(presetArea.removeFromRight(78).reduced(1, 2));
    presetComboBox.setBounds(presetArea.reduced(2, 2));

    // Right: MIDI Learn button
    midiLearnBtn.setBounds(area.removeFromRight(92).reduced(2, 4));

    // Remaining Middle: 5 Model Selector Buttons
    int numModels = static_cast<int>(modelButtons.size());
    if (numModels > 0)
    {
        int btnW = area.getWidth() / numModels;
        for (int i = 0; i < numModels; ++i)
        {
            modelButtons[i]->setBounds(area.removeFromLeft(btnW).reduced(2, 4));
        }
    }
}

void HeaderComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    // Background bar
    g.setColour(NeoOrganLookAndFeel::getPanelBackground());
    g.fillRoundedRectangle(area, 4.0f);
    g.setColour(NeoOrganLookAndFeel::getBorderColour());
    g.drawRoundedRectangle(area, 4.0f, 1.0f);

    // Logo text: NEO ORGAN by mtyas
    g.setColour(NeoOrganLookAndFeel::getAccentGold());
    g.setFont(juce::FontOptions(15.0f).withStyle("Bold"));
    g.drawText("NEO ORGAN", 12, 4, 130, 18, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff94a3b8));
    g.setFont(juce::FontOptions(9.5f).withStyle("Italic"));
    g.drawText("by mtyas", 13, 21, 130, 14, juce::Justification::centredLeft, false);

    // Highlight active model button
    int currentModel = static_cast<int>(processor.getAPVTS().getRawParameterValue(NeoOrganParams::model)->load());
    for (int i = 0; i < static_cast<int>(modelButtons.size()); ++i)
    {
        bool isActive = (i == currentModel);
        modelButtons[i]->setColour(juce::TextButton::buttonColourId,
            isActive ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.35f) : NeoOrganLookAndFeel::getCardBackground());
        modelButtons[i]->setColour(juce::TextButton::textColourOffId,
            isActive ? NeoOrganLookAndFeel::getAccentGold() : NeoOrganLookAndFeel::getTextSecondary());
    }

    // Highlight MIDI learn button if active
    bool isLearning = processor.getMidiLearn().isLearning();
    midiLearnBtn.setColour(juce::TextButton::buttonColourId,
        isLearning ? NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.6f) : NeoOrganLookAndFeel::getCardBackground());
    midiLearnBtn.setColour(juce::TextButton::textColourOffId,
        isLearning ? juce::Colours::white : NeoOrganLookAndFeel::getTextSecondary());
}
