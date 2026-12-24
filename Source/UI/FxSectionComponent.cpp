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
      tubeToneSlider(processorToUse.getAPVTS(), processorToUse.getMidiLearn(), NeoOrganParams::tubeTone, "TONE"),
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

    setupKnobWithLabel(tubeDriveSlider, tubeDriveLabel, NeoOrganParams::tubeDrive, "DRIVE");
    setupKnobWithLabel(tubeToneSlider, tubeToneLabel, NeoOrganParams::tubeTone, "TONE");
    setupKnobWithLabel(tubeMixSlider, tubeMixLabel, NeoOrganParams::tubeMix, "MIX");
    ampCombo.addItemList(NeoOrganParams::getAmpNames(), 1);
    ampCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(ampCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::ampModel, ampCombo));

    // 3. Stereo Delay (Dedicated Module with 4 Modes)
    const auto& delayModes = NeoOrganParams::getDelayModeNames();
    for (int m = 0; m < delayModes.size(); ++m)
        delayModeCombo.addItem(delayModes[m], m + 1);
    delayModeCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(delayModeCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::delayMode, delayModeCombo));

    delaySyncToggle.setButtonText("SYNC");
    delaySyncToggle.onClick = [this]() { updateDelaySyncVisibility(); };
    addAndMakeVisible(delaySyncToggle);
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), NeoOrganParams::delaySync, delaySyncToggle));

    const auto& syncDivNames = NeoOrganParams::getSyncDivisionNames();
    for (int d = 0; d < syncDivNames.size(); ++d)
        delaySyncDivCombo.addItem(syncDivNames[d], d + 1);
    delaySyncDivCombo.setJustificationType(juce::Justification::centred);
    addChildComponent(delaySyncDivCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::delaySyncDiv, delaySyncDivCombo));

    setupKnobWithLabel(delayTimeSlider, delayTimeLabel, NeoOrganParams::delayTimeMs, "TIME");
    updateDelaySyncVisibility();

    setupKnobWithLabel(delayFeedbackSlider, delayFeedbackLabel, NeoOrganParams::delayFeedback, "FEEDBACK");
    setupKnobWithLabel(delayToneSlider, delayToneLabel, NeoOrganParams::delayTone, "TONE");
    setupKnobWithLabel(delayMixSlider, delayMixLabel, NeoOrganParams::delayMix, "MIX");

    // 4. Reverb (Dedicated Module with 4 Modes)
    const auto& reverbModes = NeoOrganParams::getReverbModeNames();
    for (int r = 0; r < reverbModes.size(); ++r)
        reverbModeCombo.addItem(reverbModes[r], r + 1);
    reverbModeCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(reverbModeCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::reverbMode, reverbModeCombo));
    springCombo.addItemList(NeoOrganParams::getSpringNames(), 1);
    springCombo.setJustificationType(juce::Justification::centred);
    addChildComponent(springCombo);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.getAPVTS(), NeoOrganParams::springTank, springCombo));
    reverbModeCombo.onChange = [this] { updateSpringList(); };
    updateSpringList();

    setupKnobWithLabel(reverbDecaySlider, reverbDecayLabel, NeoOrganParams::reverbDecay, "DECAY");
    setupKnobWithLabel(reverbDampingSlider, reverbDampingLabel, NeoOrganParams::reverbDamping, "DAMP");
    setupKnobWithLabel(reverbSizeSlider, reverbSizeLabel, NeoOrganParams::reverbSize, "ROOM");
    setupKnobWithLabel(reverbMixSlider, reverbMixLabel, NeoOrganParams::reverbMix, "MIX");

    // 5. Master Section (Clear prominent labels: SWELL, VOLUME, VEL SENS)
    setupKnobWithLabel(swellSlider, swellLabel, NeoOrganParams::swellPedal, "SWELL");
    setupKnobWithLabel(masterVolumeSlider, masterVolumeLabel, NeoOrganParams::masterVolume, "VOLUME");
    setupKnobWithLabel(velocitySensSlider, velocitySensLabel, NeoOrganParams::velocitySens, "VELOCITY");
    startTimerHz(30);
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
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
    addAndMakeVisible(slider);

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, slider));

    NeoOrganLookAndFeel::styleLabel(label, text);
    addAndMakeVisible(label);
}

// Knobs of an effect that isn't mixed in are drawn faint, and the meter falls slowly
void FxSectionComponent::timerCallback()
{
    const auto dim = [](juce::Slider& mix, std::initializer_list<juce::Component*> others)
    {
        const float alpha = mix.getValue() > 0.0 ? 1.0f : 0.5f;
        for (auto* c : others) if (c->getAlpha() != alpha) c->setAlpha(alpha);
    };
    dim(rotaryMixSlider, { &rotaryDriveSlider, &rotaryDriveLabel });
    dim(tubeMixSlider, { &tubeDriveSlider, &tubeDriveLabel, &tubeToneSlider, &tubeToneLabel });
    dim(delayMixSlider, { &delayTimeSlider, &delayTimeLabel, &delaySyncDivCombo, &delayFeedbackSlider, &delayFeedbackLabel, &delayToneSlider, &delayToneLabel });
    dim(reverbMixSlider, { &reverbDecaySlider, &reverbDecayLabel, &reverbDampingSlider, &reverbDampingLabel, &reverbSizeSlider, &reverbSizeLabel });
    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float peak = processor.takeOutputPeak(ch);
        level[ch] = juce::jmax(juce::jlimit(0.0f, 1.0f, juce::Decibels::gainToDecibels(peak, -60.0f) / 60.0f + 1.0f), level[ch] - 0.02f);
    }
    if (std::abs(level[0] - drawnLevel[0]) + std::abs(level[1] - drawnLevel[1]) > 0.004f)
    {
        drawnLevel = level;
        repaint(meter);
    }
}

void FxSectionComponent::paint(juce::Graphics& g)
{
    static const char* const titles[] = { "ROTARY SPEAKER", "VIBRATO & AMPLIFIER", "DELAY", "REVERB", "MASTER" };
    for (size_t i = 0; i < panels.size(); ++i)
        NeoOrganLookAndFeel::drawPanel(g, panels[i], titles[i]);
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto bar = meter.toFloat().withWidth(5.0f).translated(static_cast<float>(ch) * 7.0f, 0.0f);
        g.setColour(NeoOrganLookAndFeel::getWell());
        g.fillRoundedRectangle(bar, 2.0f);
        const float v = drawnLevel[static_cast<size_t>(ch)];
        g.setColour(v >= 0.995f ? NeoOrganLookAndFeel::getTabBassRed() : NeoOrganLookAndFeel::getAccentGold().withAlpha(0.85f));
        g.fillRoundedRectangle(bar.withTop(bar.getBottom() - v * bar.getHeight()), 2.0f);
    }
}

void FxSectionComponent::resized()
{
    auto area = getLocalBounds();
    const int w = area.getWidth();
    const int widths[] = { w * 205 / 1000, w * 215 / 1000, w * 205 / 1000, w * 205 / 1000 };
    for (size_t i = 0; i < 4; ++i)
    {
        panels[i] = area.removeFromLeft(widths[i]);
        area.removeFromLeft(4);
    }
    panels[4] = area;
    const auto inside = [this](size_t i) { return panels[i].reduced(8, 6).withTrimmedTop(16); };
    const auto knobs = [](juce::Rectangle<int> row, std::initializer_list<std::pair<juce::Component*, juce::Label*>> items)
    {
        const int cw = row.getWidth() / static_cast<int>(items.size());
        for (const auto& [knob, label] : items)
        {
            auto cell = row.removeFromLeft(cw);
            label->setBounds(cell.removeFromTop(14));
            knob->setBounds(cell);
        }
    };

    auto r = inside(0);
    rotaryVisualizer.setBounds(r.removeFromLeft(108));
    r.removeFromLeft(8);
    rotarySpeedCombo.setBounds(r.removeFromTop(23));
    r.removeFromTop(4);
    knobs(r, { { &rotaryDriveSlider, &rotaryDriveLabel }, { &rotaryMixSlider, &rotaryMixLabel } });

    auto t = inside(1);
    auto lists = t.removeFromTop(23);
    scannerModeCombo.setBounds(lists.removeFromLeft(lists.getWidth() / 2 - 3));
    ampCombo.setBounds(lists.withTrimmedLeft(6));
    t.removeFromTop(4);
    knobs(t, { { &tubeDriveSlider, &tubeDriveLabel }, { &tubeToneSlider, &tubeToneLabel }, { &tubeMixSlider, &tubeMixLabel } });

    auto d = inside(2);
    auto top = d.removeFromTop(23);
    delaySyncToggle.setBounds(top.removeFromRight(66));
    delayModeCombo.setBounds(top.withTrimmedRight(8));
    d.removeFromTop(4);
    knobs(d, { { &delayTimeSlider, &delayTimeLabel }, { &delayFeedbackSlider, &delayFeedbackLabel }, { &delayToneSlider, &delayToneLabel }, { &delayMixSlider, &delayMixLabel } });
    delaySyncDivCombo.setBounds(delayTimeSlider.getBounds().withSizeKeepingCentre(delayTimeSlider.getWidth() - 4, 23));

    auto v = inside(3);
    auto rooms = v.removeFromTop(23);
    if (springCombo.isVisible())
        springCombo.setBounds(rooms.removeFromRight(rooms.getWidth() / 2 - 3));
    reverbModeCombo.setBounds(rooms.withTrimmedRight(springCombo.isVisible() ? 6 : 0));
    v.removeFromTop(4);
    knobs(v, { { &reverbDecaySlider, &reverbDecayLabel }, { &reverbDampingSlider, &reverbDampingLabel }, { &reverbSizeSlider, &reverbSizeLabel }, { &reverbMixSlider, &reverbMixLabel } });

    auto m = inside(4);
    meter = m.removeFromRight(14).withTrimmedRight(2);
    m.removeFromRight(4);
    knobs(m.withTrimmedTop(27), { { &swellSlider, &swellLabel }, { &velocitySensSlider, &velocitySensLabel }, { &masterVolumeSlider, &masterVolumeLabel } });
}
