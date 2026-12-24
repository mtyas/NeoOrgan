#include "ModelControlsComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

ModelControlsComponent::ModelControlsComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse)
{
    updateActiveModel(0);
}

void ModelControlsComponent::clearControls()
{
    sliderAttachments.clear();
    buttonAttachments.clear();
    comboAttachments.clear();
    items.clear();
    removeAllChildren();
}

void ModelControlsComponent::addRotaryKnob(const juce::String& paramId, const juce::String& title)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), paramId, title);
    slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
    addAndMakeVisible(*slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, *slider));

    auto label = std::make_unique<juce::Label>("", title);
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    label->setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(*label);

    items.push_back({ std::move(slider), std::move(label) });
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

    items.push_back({ std::move(toggle), nullptr });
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
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    label->setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(*label);

    items.push_back({ std::move(combo), std::move(label) });
}

void ModelControlsComponent::addLinearSlider(const juce::String& paramId, const juce::String& title)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), paramId, title);
    slider->setSliderStyle(juce::Slider::LinearHorizontal);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
    addAndMakeVisible(*slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, *slider));

    auto label = std::make_unique<juce::Label>("", title);
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    label->setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(*label);

    items.push_back({ std::move(slider), std::move(label) });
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
    addLinearSlider(NeoOrganParams::voxWaveBlend, "FLUTE <-> REED");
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
    addRotaryKnob(NeoOrganParams::farfisaBoostAmount, "BOOST AMT");
    addRockerTab(NeoOrganParams::farfisaRepeatEnable, "REPEAT", NeoOrganLookAndFeel::getTabFluteWhite());
    addRotaryKnob(NeoOrganParams::farfisaRepeatRate, "REP RATE");
    addRockerTab(NeoOrganParams::farfisaRepeatSync, "REP SYNC", NeoOrganLookAndFeel::getTabBassRed());
    addCombo(NeoOrganParams::farfisaRepeatDiv, "REP DIV", NeoOrganParams::getSyncDivisionNames());
    resized();
}

void ModelControlsComponent::addRollButton()
{
    auto button = std::make_unique<juce::TextButton>("LOAD ROLL...");
    auto* b = button.get();
    const auto refresh = [this, b]
    {
        const auto& roll = processor.getRoll();
        b->setButtonText(roll.isLoaded() ? roll.getName() : juce::String("LOAD ROLL..."));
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
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    label->setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(*label);
    items.push_back({ std::move(button), std::move(label) });
}

void ModelControlsComponent::buildControlsForBarrel()
{
    clearControls();
    addCombo(NeoOrganParams::barrelCharacter, "TYPE", { "Street Organ", "Church Organ", "Harmonium" });
    addRotaryKnob(NeoOrganParams::barrelBellowsSag, "BELLOWS SAG");
    addRotaryKnob(NeoOrganParams::barrelCrankSpeed, "CRANK SPEED");
    addRotaryKnob(NeoOrganParams::barrelFlueLevel, "WOOD FLUE");
    addRotaryKnob(NeoOrganParams::barrelReedLevel, "BRASS REED");
    addRotaryKnob(NeoOrganParams::barrelValveNoise, "TRACKER KNOCK");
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
    addRotaryKnob(NeoOrganParams::neoInharmonicTilt, "TILT");
    addRotaryKnob(NeoOrganParams::neoFilterCutoff, "CUTOFF");
    addRotaryKnob(NeoOrganParams::neoFilterReso, "RESO");
    addCombo(NeoOrganParams::neoFilterMode, "MODE", { "LP", "BP", "HP", "Notch" });
    addRotaryKnob(NeoOrganParams::neoFilterEnv, "FILT ENV");
    addRotaryKnob(NeoOrganParams::neoLfoRate, "LFO RATE");
    addRockerTab(NeoOrganParams::neoLfoSync, "LFO SYNC", NeoOrganLookAndFeel::getAccentCyan());
    addCombo(NeoOrganParams::neoLfoDiv, "LFO DIV", NeoOrganParams::getSyncDivisionNames());
    addRotaryKnob(NeoOrganParams::neoLfoDepth, "LFO DEPTH");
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
    repaint();
}

void ModelControlsComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    juce::ColourGradient bg(juce::Colour(0xff22252e), 0.0f, 0.0f,
                            juce::Colour(0xff171920), 0.0f, area.getHeight(), false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(juce::Colour(0xff374151));
    g.drawRoundedRectangle(area, 6.0f, 1.2f);

    g.setColour(NeoOrganLookAndFeel::getAccentGold());
    g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));

    juce::String title;
    switch (currentModel)
    {
        case NeoOrganParams::ModelHammond:     title = "HAMMOND B3 TONAL CONTROLS & PERCUSSION"; break;
        case NeoOrganParams::ModelVox:         title = "VOX CONTINENTAL DIVIDER & MIXTURE CONTROLS"; break;
        case NeoOrganParams::ModelFarfisa:     title = "FARFISA COMPACT VOICE TABS & MULTI-TONE BOOSTER"; break;
        case NeoOrganParams::ModelBarrel:      title = "BARREL ORGAN PNEUMATIC CRANK & PIPE CONTROLS"; break;
        case NeoOrganParams::ModelNeoSpectral: title = "NEO SPECTRAL MORPHING, FILTER & MODULATION"; break;
    }
    g.drawText(title, 10, 4, 450, 16, juce::Justification::centredLeft, false);
}

void ModelControlsComponent::resized()
{
    auto area = getLocalBounds().reduced(8, 20);
    int num = static_cast<int>(items.size());
    if (num <= 0) return;

    int itemW = area.getWidth() / num;

    for (int i = 0; i < num; ++i)
    {
        auto box = area.removeFromLeft(itemW).reduced(2, 1);
        if (items[i].label != nullptr)
        {
            auto labelBox = box.removeFromTop(16);
            items[i].label->setBounds(labelBox);
        }

        if (items[i].comp != nullptr)
        {
            // For models with fewer items (Hammond, Vox, Barrel), center knobs with generous width
            if (num <= 8)
            {
                int maxW = std::clamp(box.getWidth() - 6, 70, 130);
                items[i].comp->setBounds(box.withSizeKeepingCentre(maxW, box.getHeight()));
            }
            else
            {
                const bool isButton = dynamic_cast<juce::TextButton*>(items[i].comp.get()) != nullptr;
                items[i].comp->setBounds(isButton ? box.withSizeKeepingCentre(box.getWidth(), 34) : box);
            }
        }
    }
}
