#include "HeaderComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

HeaderComponent::HeaderComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse), abBtn(processorToUse.getABCompare())
{
    // 1. Model Selector Buttons
    const juce::StringArray modelNames = { "Hammond B3", "Vox", "Farfisa", "Barrel", "Spectral" };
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
    auto& manager = processor.getPresetManager();
    presetComboBox.isOwn = [&manager](int id) { return id > 0 && id <= manager.getNumPresets() && !manager.getPreset(id - 1).isFactory(); };
    presetComboBox.describe = [&manager](int id) { return id > 0 && id <= manager.getNumPresets() ? manager.getPreset(id - 1).description : juce::String(); };
    presetComboBox.rename = [&manager](int id, const juce::String& name) { manager.renamePreset(id - 1, name); };
    presetComboBox.remove = [&manager](int id) { manager.removePreset(id - 1); };
    addAndMakeVisible(presetComboBox);

    prevPresetBtn.onClick = [this]() {
        presetComboBox.step(-1);
        updatePresetList();
    };
    addAndMakeVisible(prevPresetBtn);

    nextPresetBtn.onClick = [this]() {
        presetComboBox.step(1);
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

    prevPresetBtn.setTooltip("Previous preset");
    nextPresetBtn.setTooltip("Next preset");
    presetMenuBtn.setTooltip("Save this sound as a preset, or find your presets on disk");
    midiLearnBtn.setTooltip("Click this, then a control, then move a knob or slider on your MIDI controller");
    updatePresetList();
    updateUndoRedoButtons();
    startTimerHz(5);
}

// The preset can change without this window: a project is loaded, or the host picks a program
void HeaderComponent::timerCallback()
{
    const auto& pm = processor.getPresetManager();
    if (pm.getCurrentPresetIndex() != shownPreset) updatePresetList();
    const bool edited = pm.isEdited();
    if (std::exchange(shownEdited, edited) != edited)
    {
        presetComboBox.getProperties().set("edited", edited);
        presetComboBox.setTooltip(edited ? "This preset has been changed since it was loaded" : "");
        presetComboBox.resized();
        presetComboBox.repaint();
    }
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
    shownPreset = currentIdx;
    if (currentIdx >= 0 && currentIdx < pm.getNumPresets())
    {
        presetComboBox.setSelectedId(currentIdx + 1, juce::dontSendNotification);
    }
}

void HeaderComponent::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.addItem(juce::PopupMenu::Item("Save New Preset...").setAction([this]() { showSavePresetDialog(); }));
    const auto& manager = processor.getPresetManager();
    const int current = manager.getCurrentPresetIndex();
    const bool isOwn = current >= 0 && current < manager.getNumPresets() && !manager.getPreset(current).isFactory();
    menu.addItem(juce::PopupMenu::Item(isOwn ? "Save Changes to \"" + manager.getCurrentPresetName() + "\"" : juce::String("Save Changes")).setEnabled(isOwn && manager.isEdited()).setAction([this]
    {
        processor.getPresetManager().overwriteCurrentPreset();
    }));
    menu.addItem(juce::PopupMenu::Item("Random Preset").setAction([this] { presetComboBox.loadRandom(); updatePresetList(); }));
    menu.addSeparator();
    menu.addItem(juce::PopupMenu::Item("Open Presets Folder...").setAction([this]() {
        processor.getPresetManager().openPresetsFolderInExplorer();
    }));

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetMenuBtn));
}

void HeaderComponent::showSavePresetDialog()
{
    auto& manager = processor.getPresetManager();
    juce::StringArray categories;
    const int current = manager.getCurrentPresetIndex();
    for (int i = 0; i < manager.getNumPresets(); ++i)
        if (!manager.getPreset(i).isFactory()) categories.addIfNotAlreadyThere(manager.getPreset(i).category);
    categories.addIfNotAlreadyThere("My Presets");
    const bool isOwn = current >= 0 && current < manager.getNumPresets() && !manager.getPreset(current).isFactory();
    PresetBox::askToSave(*this, manager.getCurrentPresetName() + (isOwn ? "" : " 2"), categories, isOwn ? manager.getPreset(current).category : categories[0],
                         [&manager](const juce::String& name, const juce::String& category) { return manager.exists(name, category); },
                         [this, &manager](const juce::String& name, const juce::String& category)
                         {
                             manager.saveCurrentPreset(name, category);
                             updatePresetList();
                         });
}

void HeaderComponent::resized()
{
    auto area = getLocalBounds().reduced(6, 4);

    area.removeFromLeft(104); // the name
    const auto next = [&area](juce::Component& c, int width) { c.setBounds(area.removeFromLeft(width).reduced(2, 5)); };
    next(undoBtn, 48);
    next(redoBtn, 48);
    next(abBtn, 44);
    area.removeFromLeft(8);
    next(prevPresetBtn, 28);
    next(presetComboBox, 236);
    next(nextPresetBtn, 28);
    next(presetMenuBtn, 74);
    area.removeFromLeft(8);
    midiLearnBtn.setBounds(area.removeFromRight(88).reduced(2, 5));
    area.removeFromRight(8);
    const int width = area.getWidth() / static_cast<int>(modelButtons.size());
    for (auto& b : modelButtons) next(*b, width);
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
    g.drawText("NEO ORGAN", 12, 5, 110, 18, juce::Justification::centredLeft, false);

    g.setColour(NeoOrganLookAndFeel::getTextMuted());
    g.setFont(juce::FontOptions(10.5f));
    g.drawText("by mtyas", 13, 22, 110, 13, juce::Justification::centredLeft, false);

    // Highlight active model button
    int currentModel = static_cast<int>(processor.getAPVTS().getRawParameterValue(NeoOrganParams::model)->load());
    for (int i = 0; i < static_cast<int>(modelButtons.size()); ++i)
    {
        bool isActive = (i == currentModel);
        modelButtons[i]->setColour(juce::TextButton::buttonColourId,
            isActive ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.2f) : NeoOrganLookAndFeel::getCardBackground());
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
