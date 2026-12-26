#include "ModelControlsComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

ModelControlsComponent::ModelControlsComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse)
{
    updateActiveModel(0);
    startTimerHz(10);
}

// Controls that change nothing at the moment are drawn faint
void ModelControlsComponent::timerCallback()
{
    using namespace NeoOrganParams;
    const auto on = [this](const juce::String& id) { return processor.getAPVTS().getRawParameterValue(id)->load() > 0.5f; };
    const std::map<juce::String, bool> useful {
        { hammondPercHarmonic, on(hammondPercEnable) }, { hammondPercDecay, on(hammondPercEnable) }, { hammondPercVolume, on(hammondPercEnable) },
        { farfisaBoostAmount, on(farfisaBooster) }, { farfisaRepeatSync, on(farfisaRepeatEnable) },
        { farfisaRepeatRate, on(farfisaRepeatEnable) && !on(farfisaRepeatSync) }, { farfisaRepeatDiv, on(farfisaRepeatEnable) && on(farfisaRepeatSync) },
        { neoLfoRate, !on(neoLfoSync) }, { neoLfoDiv, on(neoLfoSync) }, { rollLoop, processor.getRoll().isLoaded() }, { rollPlay, processor.getRoll().isLoaded() } };
    for (auto& item : items)
    {
        const auto it = useful.find(item.id);
        const float alpha = it == useful.end() || it->second ? 1.0f : 0.45f;
        if (item.comp->getAlpha() != alpha)
        {
            item.comp->setAlpha(alpha);
            if (item.label != nullptr) item.label->setAlpha(alpha);
        }
    }
}

void ModelControlsComponent::clearControls()
{
    sliderAttachments.clear();
    buttonAttachments.clear();
    comboAttachments.clear();
    items.clear();
    filterView.reset();
    removeAllChildren();
}

void ModelControlsComponent::addRotaryKnob(const juce::String& paramId, const juce::String& title)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), paramId, title);
    slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 15);
    addAndMakeVisible(*slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, *slider));

    auto label = std::make_unique<juce::Label>("", title);
    NeoOrganLookAndFeel::styleLabel(*label, label->getText());
    addAndMakeVisible(*label);

    items.push_back({ std::move(slider), std::move(label), paramId });
}

void ModelControlsComponent::addRockerTab(const juce::String& paramId, const juce::String& title, const juce::Colour& tabCol)
{
    auto toggle = std::make_unique<ParamToggleButton>(processor.getAPVTS(), processor.getMidiLearn(), title, paramId);
    if (!tabCol.isTransparent())
    {
        toggle->setColour(juce::ToggleButton::tickColourId, tabCol);
    }
    addAndMakeVisible(*toggle);

    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), paramId, *toggle));

    items.push_back({ std::move(toggle), nullptr, paramId });
}

void ModelControlsComponent::addCombo(const juce::String& paramId, const juce::String& title, const juce::StringArray& options)
{
    auto combo = std::make_unique<ParamComboBox>(processor.getAPVTS(), processor.getMidiLearn(), paramId, title);
    for (int i = 0; i < options.size(); ++i)
        combo->addItem(options[i], i + 1);
    addAndMakeVisible(*combo);

    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), paramId, *combo));

    auto label = std::make_unique<juce::Label>("", title);
    NeoOrganLookAndFeel::styleLabel(*label, label->getText());
    addAndMakeVisible(*label);

    items.push_back({ std::move(combo), std::move(label), paramId });
}

void ModelControlsComponent::addLinearSlider(const juce::String& paramId, const juce::String& title)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), paramId, title);
    slider->setSliderStyle(juce::Slider::LinearHorizontal);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 15);
    addAndMakeVisible(*slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, *slider));

    auto label = std::make_unique<juce::Label>("", title);
    NeoOrganLookAndFeel::styleLabel(*label, label->getText());
    addAndMakeVisible(*label);

    items.push_back({ std::move(slider), std::move(label), paramId });
}

void ModelControlsComponent::buildControlsForHammond()
{
    clearControls();
    addRotaryKnob(NeoOrganParams::hammondKeyClick, "KEY CLICK");
    addRotaryKnob(NeoOrganParams::hammondCrosstalk, "LEAKAGE");
    addRotaryKnob(NeoOrganParams::hammondAge, "AGE");
    addRockerTab(NeoOrganParams::hammondGears, "GEAR TUNING", NeoOrganLookAndFeel::getTabReedYellow());
    addRockerTab(NeoOrganParams::hammondPercEnable, "PERCUSSION", NeoOrganLookAndFeel::getTabFluteWhite());
    addCombo(NeoOrganParams::hammondPercHarmonic, "HARMONIC", { "2nd (4')", "3rd (2 2/3')" });
    addCombo(NeoOrganParams::hammondPercDecay, "DECAY", { "Slow", "Fast" });
    addCombo(NeoOrganParams::hammondPercVolume, "VOLUME", { "Soft", "Normal" });
    resized();
}

void ModelControlsComponent::buildControlsForVox()
{
    clearControls();
    addRotaryKnob(NeoOrganParams::voxMixtureIV, "MIXTURE IV");
    addLinearSlider(NeoOrganParams::voxWaveBlend, "FLUTE / REED");
    addRotaryKnob(NeoOrganParams::voxVibratoRate, "VIB RATE");
    addRotaryKnob(NeoOrganParams::voxVibratoDepth, "VIB DEPTH");
    addRockerTab(NeoOrganParams::voxBassBoost, "BASS BOOST", NeoOrganLookAndFeel::getTabBassRed());
    resized();
}

void ModelControlsComponent::buildControlsForFarfisa()
{
    clearControls();
    // Authentic Farfisa multi-color rocker switch tabs
    addRockerTab(NeoOrganParams::farfisaBass16, "BASS 16'", NeoOrganLookAndFeel::getTabBassRed());
    addRockerTab(NeoOrganParams::farfisaStrings16, "STRINGS 16'", NeoOrganLookAndFeel::getTabStringsGreen());
    addRockerTab(NeoOrganParams::farfisaFlute8, "FLUTE 8'", NeoOrganLookAndFeel::getTabFluteWhite());
    addRockerTab(NeoOrganParams::farfisaOboe8, "OBOE 8'", NeoOrganLookAndFeel::getTabReedYellow());
    addRockerTab(NeoOrganParams::farfisaTrumpet8, "TRUMPET 8'", NeoOrganLookAndFeel::getTabReedYellow());
    addRockerTab(NeoOrganParams::farfisaStrings8, "STRINGS 8'", NeoOrganLookAndFeel::getTabStringsGreen());
    addRockerTab(NeoOrganParams::farfisaClarion4, "CLARION 4'", NeoOrganLookAndFeel::getTabClarionOrange());
    addRockerTab(NeoOrganParams::farfisaBooster, "BOOSTER", NeoOrganLookAndFeel::getTabClarionOrange());
    addRotaryKnob(NeoOrganParams::farfisaBoostAmount, "BOOST");
    addRockerTab(NeoOrganParams::farfisaRepeatEnable, "REPEAT", NeoOrganLookAndFeel::getTabFluteWhite());
    addRotaryKnob(NeoOrganParams::farfisaRepeatRate, "RATE");
    addRockerTab(NeoOrganParams::farfisaRepeatSync, "SYNC", NeoOrganLookAndFeel::getTabBassRed());
    addCombo(NeoOrganParams::farfisaRepeatDiv, "DIVISION", NeoOrganParams::getSyncDivisionNames());
    resized();
}

void ModelControlsComponent::addRollButton()
{
    auto button = std::make_unique<juce::TextButton>("Load roll...");
    auto* b = button.get();
    const auto refresh = [this, b]
    {
        const auto& roll = processor.getRoll();
        b->setButtonText(roll.isLoaded() ? roll.getName() : juce::String("Load roll..."));
    };
    refresh();
    b->setTooltip("Plays a MIDI file like a punched paper roll. The crank sets its speed; while your DAW plays, it follows the song.");
    b->onClick = [this, b, refresh]
    {
        rollChooser = std::make_unique<juce::FileChooser>("Choose a MIDI file to play as a roll", juce::File(), "*.mid;*.midi");
        rollChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this, refresh, safe = juce::Component::SafePointer<juce::TextButton>(b)](const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult();
                juce::MemoryBlock data;
                if (file == juce::File() || safe == nullptr) return;
                const auto error = file.getSize() > 4 * 1024 * 1024 || !file.loadFileAsData(data) ? juce::String("The file couldn't be read, or is larger than 4 MB.")
                                                                                                  : processor.getRoll().load(data, file.getFileNameWithoutExtension());
                if (error.isNotEmpty())
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Can't load the roll", error);
                else
                {
                    refresh();
                    processor.projectChanged();
                    if (auto* play = processor.getAPVTS().getParameter(NeoOrganParams::rollPlay))
                        play->setValueNotifyingHost(1.0f);
                }
            });
    };
    addAndMakeVisible(*button);
    auto label = std::make_unique<juce::Label>("", "PAPER ROLL");
    NeoOrganLookAndFeel::styleLabel(*label, label->getText());
    addAndMakeVisible(*label);
    items.push_back({ std::move(button), std::move(label), {} });
}

void ModelControlsComponent::buildControlsForBarrel()
{
    clearControls();
    addCombo(NeoOrganParams::barrelCharacter, "TYPE", { "Street Organ", "Church Organ", "Harmonium" });
    addRotaryKnob(NeoOrganParams::barrelBellowsSag, "BELLOWS SAG");
    addRotaryKnob(NeoOrganParams::barrelCrankSpeed, "CRANK SPEED");
    addRotaryKnob(NeoOrganParams::barrelFlueLevel, "WOOD FLUE");
    addRotaryKnob(NeoOrganParams::barrelReedLevel, "BRASS REED");
    addRotaryKnob(NeoOrganParams::barrelValveNoise, "VALVE KNOCK");
    addRotaryKnob(NeoOrganParams::barrelTremulant, "TREMULANT");
    addRollButton();
    addRockerTab(NeoOrganParams::rollPlay, "PLAY ROLL", NeoOrganLookAndFeel::getTabReedYellow());
    addRockerTab(NeoOrganParams::rollLoop, "LOOP ROLL", NeoOrganLookAndFeel::getTabFluteWhite());
    resized();
}

void ModelControlsComponent::buildControlsForNeoSpectral()
{
    clearControls();
    addRotaryKnob(NeoOrganParams::neoSpectralMorph, "MORPH");
    addRotaryKnob(NeoOrganParams::neoHarmonicSpread, "SPREAD");
    addRotaryKnob(NeoOrganParams::neoInharmonicTilt, "STRETCH");
    addRotaryKnob(NeoOrganParams::neoFilterCutoff, "CUTOFF");
    addRotaryKnob(NeoOrganParams::neoFilterReso, "RESONANCE");
    addCombo(NeoOrganParams::neoFilterMode, "MODE", { "LP", "BP", "HP", "Notch" });
    addRotaryKnob(NeoOrganParams::neoFilterEnv, "ENVELOPE");
    filterView = std::make_unique<FilterView>(processor.getAPVTS(), [this] { return processor.getSynth().getNeoLfo(); });
    addAndMakeVisible(*filterView);
    addRotaryKnob(NeoOrganParams::neoLfoRate, "LFO RATE");
    addRockerTab(NeoOrganParams::neoLfoSync, "LFO SYNC", NeoOrganLookAndFeel::getAccentCyan());
    addCombo(NeoOrganParams::neoLfoDiv, "DIVISION", NeoOrganParams::getSyncDivisionNames());
    addRotaryKnob(NeoOrganParams::neoLfoDepth, "LFO DEPTH");
    addCombo(NeoOrganParams::neoLfoTarget, "LFO MOVES", NeoOrganParams::getNeoLfoTargetNames());
    resized();
}

void ModelControlsComponent::updateActiveModel(int modelIndex)
{
    currentModel = modelIndex;
    switch (currentModel)
    {
        case NeoOrganParams::ModelHammond:     buildControlsForHammond(); break;
        case NeoOrganParams::ModelVox:         buildControlsForVox(); break;
        case NeoOrganParams::ModelFarfisa:     buildControlsForFarfisa(); break;
        case NeoOrganParams::ModelBarrel:      buildControlsForBarrel(); break;
        case NeoOrganParams::ModelNeoSpectral: buildControlsForNeoSpectral(); break;
    }
    sendLookAndFeelChange(); // the new controls were made before they had this window's look
    timerCallback();
    repaint();
}

void ModelControlsComponent::paint(juce::Graphics& g)
{
    static const char* const titles[] = { "HAMMOND B3: TONEWHEELS & PERCUSSION", "VOX CONTINENTAL: DIVIDERS & MIXTURE", "FARFISA COMPACT: VOICE TABS, BOOSTER & REPEAT",
                                          "BARREL ORGAN: WIND, PIPES & PAPER ROLL", "NEO SPECTRAL: MORPH, FILTER & LFO" };
    NeoOrganLookAndFeel::drawPanel(g, getLocalBounds(), titles[juce::jlimit(0, 4, currentModel)]);
}

void ModelControlsComponent::resized()
{
    auto area = getLocalBounds().reduced(8, 6).withTrimmedTop(15);
    if (filterView != nullptr)
        filterView->setBounds(area.removeFromRight(250).reduced(4, 0));
    if (items.empty()) return;
    const float cell = static_cast<float>(area.getWidth()) / static_cast<float>(items.size());
    for (size_t i = 0; i < items.size(); ++i)
    {
        const int x0 = area.getX() + juce::roundToInt(cell * static_cast<float>(i)), x1 = area.getX() + juce::roundToInt(cell * static_cast<float>(i + 1));
        auto box = juce::Rectangle<int>(x0, area.getY(), x1 - x0, area.getHeight()).reduced(3, 0);
        auto* comp = items[i].comp.get();
        if (items[i].label != nullptr) items[i].label->setBounds(box.removeFromTop(14));
        if (dynamic_cast<juce::ComboBox*>(comp) != nullptr || dynamic_cast<juce::TextButton*>(comp) != nullptr)
            comp->setBounds(box.withSizeKeepingCentre(juce::jmin(box.getWidth(), 126), 24).translated(0, -7));
        else if (dynamic_cast<juce::ToggleButton*>(comp) != nullptr)
            comp->setBounds(currentModel == NeoOrganParams::ModelFarfisa ? box : box.withSizeKeepingCentre(juce::jmin(box.getWidth(), 122), 24));
        else
            comp->setBounds(box);
    }
}
