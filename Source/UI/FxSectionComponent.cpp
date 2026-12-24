#include "FxSectionComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

FxSectionComponent::FxSectionComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse),
      rotaryVisualizer(processorToUse),
      rotarySpeedCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::rotarySpeed, "ROTARY SPEED"),
      rotaryDriveSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::rotaryDrive, "ROTARY DRIVE"),
      rotaryMixSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::rotaryMix, "ROTARY MIX"),
      scannerModeCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::scannerMode, "SCANNER MODE"),
      tubeDriveSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::tubeDrive, "TUBE DRIVE"),
      tubeMixSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::tubeMix, "TUBE MIX"),
      ampCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::ampModel, "AMPLIFIER"),
      springCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::springTank, "SPRING TANK"),
      delayModeCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delayMode, "DELAY MODE"),
      delaySyncToggle(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), "SYNC", NeoOrganParams::delaySync),
      delaySyncDivCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delaySyncDiv, "DELAY SYNC DIV"),
      delayTimeSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delayTimeMs, "DELAY TIME"),
      delayFeedbackSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delayFeedback, "DELAY FEEDBACK"),
      delayToneSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delayTone, "DELAY TONE"),
      delayMixSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::delayMix, "DELAY MIX"),
      reverbModeCombo(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::reverbMode, "REVERB MODE"),
      reverbDecaySlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::reverbDecay, "REVERB DECAY"),
      reverbDampingSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::reverbDamping, "REVERB DAMPING"),
      reverbSizeSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::reverbSize, "REVERB SIZE"),
      reverbMixSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::reverbMix, "REVERB MIX"),
      swellSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::swellPedal, "SWELL PEDAL"),
      masterVolumeSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::masterVolume, "MASTER VOLUME"),
      velocitySensSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::velocitySens, "VELOCITY SENS")
{
    addAndMakeVisible(rotaryVisualizer);

    // 1. Rotary Controls
    rotarySpeedCombo.addItem("Brake (Off)", 1);
    rotarySpeedCombo.addItem("Chorale (Slow)", 2);
    rotarySpeedCombo.addItem("Tremolo (Fast)", 3);
    rotarySpeedCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(rotarySpeedCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::rotarySpeed, rotarySpeedCombo));

    setupKnobWithLabel(rotaryDriveSlider, rotaryDriveLabel, NeoOrganParams::rotaryDrive, "DRIVE");
    setupKnobWithLabel(rotaryMixSlider, rotaryMixLabel, NeoOrganParams::rotaryMix, "MIX");

    // 2. Scanner Vibrato & Tube Saturation
    scannerModeCombo.addItem("Scanner Off", 1);
    scannerModeCombo.addItem("V-1 (Light Vib)", 2);
    scannerModeCombo.addItem("C-1 (Light Cho)", 3);
    scannerModeCombo.addItem("V-2 (Med Vib)", 4);
    scannerModeCombo.addItem("C-2 (Med Cho)", 5);
    scannerModeCombo.addItem("V-3 (Deep Vib)", 6);
    scannerModeCombo.addItem("C-3 (Deep Cho)", 7);
    scannerModeCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(scannerModeCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::scannerMode, scannerModeCombo));

    setupKnobWithLabel(tubeDriveSlider, tubeDriveLabel, NeoOrganParams::tubeDrive, "TUBE DRIVE");
    setupKnobWithLabel(tubeMixSlider, tubeMixLabel, NeoOrganParams::tubeMix, "TUBE MIX");
    ampCombo.addItemList(NeoOrganParams::getAmpNames(), 1);
    ampCombo.setJustificationType(juce::Justification::centred);
    ampCombo.setTooltip("The amplifier that DRIVE and MIX belong to. Turn MIX up to hear it. A loudspeaker for it is on the Manuals & Cabinet page.");
    addAndMakeVisible(ampCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::ampModel, ampCombo));

    // 3. Stereo Delay (Dedicated Module with 4 Modes)
    const auto& delayModes = NeoOrganParams::getDelayModeNames();
    for (int m = 0; m < delayModes.size(); ++m)
        delayModeCombo.addItem(delayModes[m], m + 1);
    delayModeCombo.setJustificationType(juce::Justification::centred);
    delayModeCombo.setTooltip("Delay algorithm mode");
    addAndMakeVisible(delayModeCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::delayMode, delayModeCombo));

    delaySyncToggle.setButtonText("SYNC");
    delaySyncToggle.setTooltip("Sync delay rate to DAW tempo");
    delaySyncToggle.onClick = [this]() { updateDelaySyncVisibility(); };
    addAndMakeVisible(delaySyncToggle);
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), NeoOrganParams::delaySync, delaySyncToggle));

    const auto& syncDivNames = NeoOrganParams::getSyncDivisionNames();
    for (int d = 0; d < syncDivNames.size(); ++d)
        delaySyncDivCombo.addItem(syncDivNames[d], d + 1);
    delaySyncDivCombo.setJustificationType(juce::Justification::centred);
    delaySyncDivCombo.setTooltip("Tempo-synced delay division");
    addChildComponent(delaySyncDivCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::delaySyncDiv, delaySyncDivCombo));

    setupKnobWithLabel(delayTimeSlider, delayTimeLabel, NeoOrganParams::delayTimeMs, "TIME");
    updateDelaySyncVisibility();

    setupKnobWithLabel(delayFeedbackSlider, delayFeedbackLabel, NeoOrganParams::delayFeedback, "FEEDBACK");
    setupKnobWithLabel(delayToneSlider, delayToneLabel, NeoOrganParams::delayTone, "TONE");
    setupKnobWithLabel(delayMixSlider, delayMixLabel, NeoOrganParams::delayMix, "DLY MIX");

    // 4. Reverb (Dedicated Module with 4 Modes)
    const auto& reverbModes = NeoOrganParams::getReverbModeNames();
    for (int r = 0; r < reverbModes.size(); ++r)
        reverbModeCombo.addItem(reverbModes[r], r + 1);
    reverbModeCombo.setJustificationType(juce::Justification::centred);
    reverbModeCombo.setTooltip("Reverb acoustic environment mode");
    addAndMakeVisible(reverbModeCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::reverbMode, reverbModeCombo));
    springCombo.addItemList(NeoOrganParams::getSpringNames(), 1);
    springCombo.setJustificationType(juce::Justification::centred);
    springCombo.setTooltip("Which set of springs is in the tank");
    addChildComponent(springCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::springTank, springCombo));
    reverbModeCombo.onChange = [this] { updateSpringList(); };
    updateSpringList();

    setupKnobWithLabel(reverbDecaySlider, reverbDecayLabel, NeoOrganParams::reverbDecay, "DECAY");
    setupKnobWithLabel(reverbDampingSlider, reverbDampingLabel, NeoOrganParams::reverbDamping, "DAMP");
    setupKnobWithLabel(reverbSizeSlider, reverbSizeLabel, NeoOrganParams::reverbSize, "ROOM");
    setupKnobWithLabel(reverbMixSlider, reverbMixLabel, NeoOrganParams::reverbMix, "REV MIX");

    // 5. Master Section (Clear prominent labels: SWELL, VOLUME, VEL SENS)
    setupKnobWithLabel(swellSlider, swellLabel, NeoOrganParams::swellPedal, "SWELL");
    setupKnobWithLabel(masterVolumeSlider, masterVolumeLabel, NeoOrganParams::masterVolume, "VOLUME");
    setupKnobWithLabel(velocitySensSlider, velocitySensLabel, NeoOrganParams::velocitySens, "VEL SENS");
}

void FxSectionComponent::updateDelaySyncVisibility()
{
    bool synced = delaySyncToggle.getToggleState();
    delayTimeSlider.setVisible(!synced);
    delaySyncDivCombo.setVisible(synced);
}

// The list of tanks shares the row with the reverb's own list
void FxSectionComponent::updateSpringList()
{
    springCombo.setVisible(reverbModeCombo.getSelectedItemIndex() == 1);
    resized();
}

void FxSectionComponent::setupKnobWithLabel(ParamSlider& slider, juce::Label& label,
                                            const juce::String& paramId, const juce::String& text)
{
    slider.setParamInfo(paramId, text);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 13);
    addAndMakeVisible(slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, slider));

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
    label.setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(label);
}

void FxSectionComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    // Chassis card
    juce::ColourGradient cardGrad(juce::Colour(0xff22252e), 0.0f, 0.0f,
                                  juce::Colour(0xff171920), 0.0f, area.getHeight(), false);
    g.setGradientFill(cardGrad);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(juce::Colour(0xff374151));
    g.drawRoundedRectangle(area, 6.0f, 1.2f);

    float w = area.getWidth();
    float p1 = w * 0.20f; // Rotary
    float p2 = w * 0.34f; // Vibrato & Tube
    float p3 = w * 0.57f; // Stereo Delay
    float p4 = w * 0.81f; // Reverb
    // p5 = Master

    // Sub-panel dividing borders
    g.setColour(juce::Colour(0xff2f3542));
    g.drawLine(p1, 6.0f, p1, area.getHeight() - 6.0f, 1.5f);
    g.drawLine(p2, 6.0f, p2, area.getHeight() - 6.0f, 1.5f);
    g.drawLine(p3, 6.0f, p3, area.getHeight() - 6.0f, 1.5f);
    g.drawLine(p4, 6.0f, p4, area.getHeight() - 6.0f, 1.5f);

    // Section Titles (Gold foiled typography)
    g.setColour(NeoOrganLookAndFeel::getAccentGold());
    g.setFont(juce::FontOptions(10.5f).withStyle("Bold"));
    g.drawText("ROTARY SPEAKER", 10, 4, static_cast<int>(p1 - 18), 16, juce::Justification::centredLeft, false);
    g.drawText("VIBRATO & DRIVE", static_cast<int>(p1 + 8), 4, static_cast<int>(p2 - p1 - 16), 16, juce::Justification::centredLeft, false);
    g.drawText("STEREO DELAY", static_cast<int>(p2 + 8), 4, static_cast<int>(p3 - p2 - 16), 16, juce::Justification::centredLeft, false);
    g.drawText("ALGORITHMIC REVERB", static_cast<int>(p3 + 8), 4, static_cast<int>(p4 - p3 - 16), 16, juce::Justification::centredLeft, false);
    g.drawText("MASTER SECTION", static_cast<int>(p4 + 8), 4, static_cast<int>(w - p4 - 16), 16, juce::Justification::centredLeft, false);
}

void FxSectionComponent::resized()
{
    auto area = getLocalBounds().reduced(6, 22);
    float w = area.getWidth();

    // 1. Rotary Speaker Panel (~20%)
    auto rotArea = area.removeFromLeft(w * 0.20f).reduced(3, 2);
    rotaryVisualizer.setBounds(rotArea.removeFromLeft(rotArea.getWidth() * 0.45f).reduced(2));
    rotarySpeedCombo.setBounds(rotArea.removeFromTop(24).reduced(2, 1));

    auto rotKnobs = rotArea;
    int rkW = rotKnobs.getWidth() / 2;
    auto r1 = rotKnobs.removeFromLeft(rkW).reduced(2);
    rotaryDriveLabel.setBounds(r1.removeFromTop(13));
    rotaryDriveSlider.setBounds(r1);

    auto r2 = rotKnobs.reduced(2);
    rotaryMixLabel.setBounds(r2.removeFromTop(13));
    rotaryMixSlider.setBounds(r2);

    // 2. Vibrato & Tube Panel (~14%)
    auto scanArea = area.removeFromLeft(w * 0.14f).reduced(3, 2);
    scannerModeCombo.setBounds(scanArea.removeFromTop(24).reduced(2, 1));

    ampCombo.setBounds(scanArea.removeFromTop(24).reduced(2, 1));
    scanArea.setBottom(getHeight() - 5); // two lists above, so the knobs use the margin below
    auto tubeKnobs = scanArea;
    int tkW = tubeKnobs.getWidth() / 2;
    auto t1 = tubeKnobs.removeFromLeft(tkW).reduced(2);
    tubeDriveLabel.setBounds(t1.removeFromTop(13));
    tubeDriveSlider.setBounds(t1);

    auto t2 = tubeKnobs.reduced(2);
    tubeMixLabel.setBounds(t2.removeFromTop(13));
    tubeMixSlider.setBounds(t2);

    // 3. Stereo Delay Panel (~23%)
    auto delayArea = area.removeFromLeft(w * 0.23f).reduced(3, 2);
    auto delayTopRow = delayArea.removeFromTop(24);
    delaySyncToggle.setBounds(delayTopRow.removeFromRight(56).reduced(2, 1));
    delayModeCombo.setBounds(delayTopRow.reduced(2, 1));

    int dColW = delayArea.getWidth() / 4;
    auto d1 = delayArea.removeFromLeft(dColW).reduced(1);
    delayTimeLabel.setBounds(d1.removeFromTop(13));
    delayTimeSlider.setBounds(d1);
    delaySyncDivCombo.setBounds(d1.getX(), d1.getY() + 10, d1.getWidth(), 22);

    auto d2 = delayArea.removeFromLeft(dColW).reduced(1);
    delayFeedbackLabel.setBounds(d2.removeFromTop(13));
    delayFeedbackSlider.setBounds(d2);

    auto d3 = delayArea.removeFromLeft(dColW).reduced(1);
    delayToneLabel.setBounds(d3.removeFromTop(13));
    delayToneSlider.setBounds(d3);

    auto d4 = delayArea.reduced(1);
    delayMixLabel.setBounds(d4.removeFromTop(13));
    delayMixSlider.setBounds(d4);

    // 4. Reverb Panel (~24%)
    auto reverbArea = area.removeFromLeft(w * 0.24f).reduced(3, 2);
    auto reverbTopRow = reverbArea.removeFromTop(24);
    if (springCombo.isVisible())
        springCombo.setBounds(reverbTopRow.removeFromRight(reverbTopRow.getWidth() / 2).reduced(2, 1));
    reverbModeCombo.setBounds(reverbTopRow.reduced(2, 1));

    int rColW = reverbArea.getWidth() / 4;
    auto rev1 = reverbArea.removeFromLeft(rColW).reduced(1);
    reverbDecayLabel.setBounds(rev1.removeFromTop(13));
    reverbDecaySlider.setBounds(rev1);

    auto rev2 = reverbArea.removeFromLeft(rColW).reduced(1);
    reverbDampingLabel.setBounds(rev2.removeFromTop(13));
    reverbDampingSlider.setBounds(rev2);

    auto rev3 = reverbArea.removeFromLeft(rColW).reduced(1);
    reverbSizeLabel.setBounds(rev3.removeFromTop(13));
    reverbSizeSlider.setBounds(rev3);

    auto rev4 = reverbArea.reduced(1);
    reverbMixLabel.setBounds(rev4.removeFromTop(13));
    reverbMixSlider.setBounds(rev4);

    // 5. Master Section Panel (Remaining ~19%)
    auto masterArea = area.reduced(3, 2);
    int mColW = masterArea.getWidth() / 3;

    auto m1 = masterArea.removeFromLeft(mColW).reduced(2);
    swellLabel.setBounds(m1.removeFromTop(13));
    swellSlider.setBounds(m1);

    auto m2 = masterArea.removeFromLeft(mColW).reduced(2);
    masterVolumeLabel.setBounds(m2.removeFromTop(13));
    masterVolumeSlider.setBounds(m2);

    auto m3 = masterArea.reduced(2);
    velocitySensLabel.setBounds(m3.removeFromTop(13));
    velocitySensSlider.setBounds(m3);
}
