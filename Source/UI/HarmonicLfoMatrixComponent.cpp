#include "HarmonicLfoMatrixComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

HarmonicLfoMatrixComponent::HarmonicLfoMatrixComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse)
{
    auto& apvts = processor.getAPVTS();
    const auto& footages = NeoOrganParams::getHarmonicFootages();
    const auto& waveNames = NeoOrganParams::getLfoWaveformNames();
    const auto& syncDivNames = NeoOrganParams::getSyncDivisionNames();

    // Color accents matching organ drawbars / pipe ranks
    static const juce::Colour colTags[16] = {
        NeoOrganLookAndFeel::getDrawbarBrown(), // 16'
        NeoOrganLookAndFeel::getDrawbarBrown(), // 10 2/3'
        NeoOrganLookAndFeel::getDrawbarBrown(), // 5 1/3'
        NeoOrganLookAndFeel::getDrawbarWhite(), // 8'
        NeoOrganLookAndFeel::getDrawbarWhite(), // 4'
        NeoOrganLookAndFeel::getDrawbarBlack(), // 3 1/5'
        NeoOrganLookAndFeel::getDrawbarBlack(), // 2 2/3'
        NeoOrganLookAndFeel::getDrawbarWhite(), // 2'
        NeoOrganLookAndFeel::getDrawbarBlack(), // 1 3/5'
        NeoOrganLookAndFeel::getDrawbarBlack(), // 1 1/3'
        NeoOrganLookAndFeel::getDrawbarBlack(), // 1 1/7'
        NeoOrganLookAndFeel::getDrawbarWhite(), // 1'
        NeoOrganLookAndFeel::getAccentCyan(),  // 9th
        NeoOrganLookAndFeel::getAccentCyan(),  // 10th
        NeoOrganLookAndFeel::getAccentCyan(),  // 12th
        NeoOrganLookAndFeel::getAccentGold()   // 16th
    };

    for (int i = 0; i < 16; ++i)
    {
        auto& s = strips[i];
        s.footage = footages[i];
        s.harmonicName = "H" + juce::String(i + 1);
        s.colorTag = colTags[i];

        // 1. Waveform ComboBox
        s.waveCombo = std::make_unique<ParamComboBox>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoWaveId(i), "LFO Wave " + s.harmonicName);
        s.waveCombo->setJustificationType(juce::Justification::centred);
        for (int w = 0; w < waveNames.size(); ++w)
            s.waveCombo->addItem(waveNames[w], w + 1);
        addAndMakeVisible(*s.waveCombo);
        comboAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, NeoOrganParams::getLfoWaveId(i), *s.waveCombo));

        // 2. Depth Rotary Slider
        s.depthSlider = std::make_unique<ParamSlider>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoDepthId(i), "LFO Depth " + s.harmonicName);
        s.depthSlider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.depthSlider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 13);
        s.depthSlider->setTooltip("Modulation Depth for Harmonic " + s.harmonicName);
        addAndMakeVisible(*s.depthSlider);
        sliderAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, NeoOrganParams::getLfoDepthId(i), *s.depthSlider));

        // 3. Sync Toggle Button
        s.syncToggle = std::make_unique<ParamToggleButton>(apvts, processor.getMidiLearn(), "SYNC", NeoOrganParams::getLfoSyncId(i));
        s.syncToggle->setTooltip("Sync LFO rate to DAW tempo");
        addAndMakeVisible(*s.syncToggle);
        buttonAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, NeoOrganParams::getLfoSyncId(i), *s.syncToggle));

        // 4. Rate Slider (Free Hz)
        s.rateSlider = std::make_unique<ParamSlider>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoRateId(i), "LFO Rate " + s.harmonicName);
        s.rateSlider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.rateSlider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 13);
        s.rateSlider->setTextValueSuffix(" Hz");
        s.rateSlider->setTooltip("LFO Frequency in Hz");
        addAndMakeVisible(*s.rateSlider);
        sliderAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, NeoOrganParams::getLfoRateId(i), *s.rateSlider));

        // 5. Sync Division ComboBox (DAW Synced)
        s.divCombo = std::make_unique<ParamComboBox>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoDivId(i), "LFO Div " + s.harmonicName);
        s.divCombo->setJustificationType(juce::Justification::centred);
        for (int d = 0; d < syncDivNames.size(); ++d)
            s.divCombo->addItem(syncDivNames[d], d + 1);
        s.divCombo->setTooltip("Tempo-synced note division");
        addChildComponent(*s.divCombo); // initially hidden or shown via updateSyncVisibility
        comboAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
                apvts, NeoOrganParams::getLfoDivId(i), *s.divCombo));

        // Only now: an attachment clicks its button as soon as it is made, and this needs both rate controls
        s.syncToggle->onClick = [this, i]() { updateSyncVisibility(i); };
        updateSyncVisibility(i);
    }

    // Macro Toolbar Buttons
    auto setupMacroBtn = [this](juce::TextButton& btn, const juce::String& tip) {
        btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff222734));
        btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffcbd5e1));
        btn.setTooltip(tip);
        addAndMakeVisible(btn);
    };

    setupMacroBtn(spreadButton, "Spread LFO phases 90 degrees across harmonics");
    spreadButton.onClick = [this]() {
        processor.getSynth().getLfoMatrix().setPhaseSpread(0.25f);
    };

    setupMacroBtn(fullSpreadButton, "Full 360 degree rotational phase spread across all 16 harmonics");
    fullSpreadButton.onClick = [this]() {
        processor.getSynth().getLfoMatrix().setPhaseSpread(1.0f);
    };

    setupMacroBtn(syncAllButton, "Lock all 16 harmonic LFOs to DAW tempo");
    syncAllButton.onClick = [this]() { setAllSync(true); };

    setupMacroBtn(freeAllButton, "Switch all 16 harmonic LFOs to free Hz mode");
    freeAllButton.onClick = [this]() { setAllSync(false); };

    setupMacroBtn(zeroDepthsButton, "Reset all modulation depths to 0");
    zeroDepthsButton.onClick = [this]() { resetAllDepths(); };

    setupMacroBtn(sineAllButton, "Set all 16 LFOs to Sine wave");
    sineAllButton.onClick = [this]() { applyWaveformToAll(0); };

    setupMacroBtn(randomAllButton, "Set all 16 LFOs to Random Sample & Hold");
    randomAllButton.onClick = [this]() { applyWaveformToAll(5); };

    // Start 30 FPS animation timer for modulation meters & phase indicators
    startTimerHz(30);
}

HarmonicLfoMatrixComponent::~HarmonicLfoMatrixComponent()
{
    stopTimer();
}

void HarmonicLfoMatrixComponent::updateSyncVisibility(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= 16) return;
    bool isSynced = strips[channelIndex].syncToggle->getToggleState();
    strips[channelIndex].rateSlider->setVisible(!isSynced);
    strips[channelIndex].divCombo->setVisible(isSynced);
}

void HarmonicLfoMatrixComponent::applyWaveformToAll(int waveIndex)
{
    auto& apvts = processor.getAPVTS();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* p = apvts.getParameter(NeoOrganParams::getLfoWaveId(i)))
        {
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(waveIndex)));
        }
    }
}

void HarmonicLfoMatrixComponent::setAllSync(bool syncState)
{
    auto& apvts = processor.getAPVTS();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* p = apvts.getParameter(NeoOrganParams::getLfoSyncId(i)))
        {
            p->setValueNotifyingHost(syncState ? 1.0f : 0.0f);
        }
        updateSyncVisibility(i);
    }
}

void HarmonicLfoMatrixComponent::resetAllDepths()
{
    auto& apvts = processor.getAPVTS();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(i)))
        {
            p->setValueNotifyingHost(0.0f);
        }
    }
}

void HarmonicLfoMatrixComponent::timerCallback()
{
    // Check if sync states changed externally or via preset load
    for (int i = 0; i < 16; ++i)
    {
        if (strips[i].syncToggle && strips[i].rateSlider)
        {
            bool synced = strips[i].syncToggle->getToggleState();
            if (strips[i].rateSlider->isVisible() == synced)
            {
                updateSyncVisibility(i);
            }
        }
    }

    repaint();
}

void HarmonicLfoMatrixComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Dark chassis background
    juce::Colour panelBg(0xff161920);
    g.setColour(panelBg);
    g.fillRoundedRectangle(bounds, 6.0f);

    g.setColour(juce::Colour(0xff2d3748));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Header toolbar bar
    auto headerArea = bounds.removeFromTop(32.0f);
    g.setColour(juce::Colour(0xff1f242d));
    g.fillRoundedRectangle(headerArea.getX(), headerArea.getY(), headerArea.getWidth(), headerArea.getHeight(), 4.0f);

    // Header Title
    g.setColour(NeoOrganLookAndFeel::getAccentGold());
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText("16-TONEWHEEL LFO MATRIX", static_cast<int>(headerArea.getX() + 10), static_cast<int>(headerArea.getY()), 200, 32, juce::Justification::centredLeft);

    const auto& lfoMatrix = processor.getSynth().getLfoMatrix();

    // Paint column backgrounds and meters
    for (int i = 0; i < 16; ++i)
    {
        const auto& s = strips[i];
        if (s.columnArea.isEmpty()) continue;

        auto colR = s.columnArea.toFloat();

        // Alternating subtle column tint
        if (i % 2 == 1)
        {
            g.setColour(juce::Colour(0xff1a1e27).withAlpha(0.45f));
            g.fillRect(colR);
        }

        // Column separator line
        g.setColour(juce::Colour(0xff242b38));
        g.drawVerticalLine(static_cast<int>(colR.getRight()), colR.getY(), colR.getBottom());

        // Footage Badge at top of column
        auto badgeRect = juce::Rectangle<float>(colR.getX() + 4.0f, colR.getY() + 4.0f, colR.getWidth() - 8.0f, 20.0f);
        g.setColour(s.colorTag.withAlpha(0.2f));
        g.fillRoundedRectangle(badgeRect, 3.0f);
        g.setColour(s.colorTag);
        g.drawRoundedRectangle(badgeRect, 3.0f, 1.0f);

        g.setColour(s.colorTag.isTransparent() ? juce::Colours::white : s.colorTag.brighter(0.3f));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(s.footage, badgeRect, juce::Justification::centred);

        // Harmonic ID (H1..H16)
        g.setColour(juce::Colour(0xff64748b));
        g.setFont(juce::FontOptions(8.5f));
        g.drawText(s.harmonicName, static_cast<int>(colR.getX()), static_cast<int>(badgeRect.getBottom() + 1), static_cast<int>(colR.getWidth()), 12, juce::Justification::centred);

        // "DEPTH" text
        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::FontOptions(9.0f));
        int depthY = s.depthSlider ? s.depthSlider->getY() - 11 : static_cast<int>(colR.getY() + 45);
        g.drawText("DEPTH", static_cast<int>(colR.getX()), depthY, static_cast<int>(colR.getWidth()), 11, juce::Justification::centred);

        // Live Modulation Meter & Phase Glowing Indicator at bottom
        float modVal = lfoMatrix.getOutput(i); // -1.0 to 1.0
        float phase = lfoMatrix.getPhase(i);   // 0.0 to 1.0
        float depth = s.depthSlider ? static_cast<float>(s.depthSlider->getValue()) : 0.0f;

        auto meterArea = juce::Rectangle<float>(colR.getX() + 6.0f, colR.getBottom() - 24.0f, colR.getWidth() - 12.0f, 18.0f);

        // Meter background trough
        g.setColour(juce::Colour(0xff11141a));
        g.fillRoundedRectangle(meterArea, 3.0f);
        g.setColour(juce::Colour(0xff2d3748));
        g.drawRoundedRectangle(meterArea, 3.0f, 1.0f);

        // Center line
        float midX = meterArea.getCentreX();
        g.setColour(juce::Colour(0xff3f4a5c));
        g.drawVerticalLine(static_cast<int>(midX), meterArea.getY(), meterArea.getBottom());

        // Bipolar modulation bar
        if (depth > 0.01f)
        {
            float maxBarHalfWidth = (meterArea.getWidth() - 4.0f) * 0.5f;
            float barLen = modVal * depth * maxBarHalfWidth;

            juce::Colour barCol = (modVal >= 0.0f)
                ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.6f + 0.4f * depth)
                : NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.6f + 0.4f * depth);

            g.setColour(barCol);
            if (barLen >= 0.0f)
            {
                g.fillRoundedRectangle(midX, meterArea.getY() + 2.0f, barLen, meterArea.getHeight() - 4.0f, 2.0f);
            }
            else
            {
                g.fillRoundedRectangle(midX + barLen, meterArea.getY() + 2.0f, -barLen, meterArea.getHeight() - 4.0f, 2.0f);
            }

            // Phase tracking blip on the meter
            float blipX = meterArea.getX() + 2.0f + phase * (meterArea.getWidth() - 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.85f));
            g.fillEllipse(blipX - 2.0f, meterArea.getCentreY() - 2.0f, 4.0f, 4.0f);
        }
    }
}

void HarmonicLfoMatrixComponent::resized()
{
    auto area = getLocalBounds();

    // 1. Toolbar at top
    auto toolbar = area.removeFromTop(32).reduced(4, 3);
    auto toolRight = toolbar.removeFromRight(630);

    spreadButton.setBounds(toolRight.removeFromLeft(98).reduced(2, 1));
    fullSpreadButton.setBounds(toolRight.removeFromLeft(108).reduced(2, 1));
    syncAllButton.setBounds(toolRight.removeFromLeft(76).reduced(2, 1));
    freeAllButton.setBounds(toolRight.removeFromLeft(76).reduced(2, 1));
    sineAllButton.setBounds(toolRight.removeFromLeft(74).reduced(2, 1));
    randomAllButton.setBounds(toolRight.removeFromLeft(86).reduced(2, 1));
    zeroDepthsButton.setBounds(toolRight.removeFromLeft(98).reduced(2, 1));

    // 2. 16 Harmonic Columns
    auto matrixArea = area.reduced(4, 2);
    float colW = static_cast<float>(matrixArea.getWidth()) / 16.0f;

    for (int i = 0; i < 16; ++i)
    {
        int x0 = matrixArea.getX() + static_cast<int>(std::round(i * colW));
        int x1 = matrixArea.getX() + static_cast<int>(std::round((i + 1) * colW));
        auto colR = juce::Rectangle<int>(x0, matrixArea.getY(), x1 - x0, matrixArea.getHeight());
        strips[i].columnArea = colR;

        // Inside column:
        // Top 36px for Badge and Harmonic Name
        auto colContent = colR.reduced(3, 2);
        colContent.removeFromTop(36);

        // Waveform selector
        if (strips[i].waveCombo)
            strips[i].waveCombo->setBounds(colContent.removeFromTop(20).reduced(1, 0));
        colContent.removeFromTop(14); // Space for "DEPTH" label

        // Depth Knob
        if (strips[i].depthSlider)
            strips[i].depthSlider->setBounds(colContent.removeFromTop(66).reduced(2, 0));
        colContent.removeFromTop(4);

        // Sync Button
        if (strips[i].syncToggle)
            strips[i].syncToggle->setBounds(colContent.removeFromTop(18).reduced(4, 0));
        colContent.removeFromTop(4);

        // Rate Slider or Div ComboBox (share identical bounds)
        auto rateDivArea = colContent.removeFromTop(54).reduced(1, 0);
        if (strips[i].rateSlider)
            strips[i].rateSlider->setBounds(rateDivArea);
        // Position div combo nicely centered inside rateDivArea
        if (strips[i].divCombo)
            strips[i].divCombo->setBounds(rateDivArea.getX(), rateDivArea.getY() + 14, rateDivArea.getWidth(), 22);

        // Remaining space at bottom holds the modulation meter drawn in paint()
    }
}
