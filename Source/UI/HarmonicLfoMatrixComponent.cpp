#include "HarmonicLfoMatrixComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

namespace
{
    /** One LFO's shape, as tall as its depth, with a dot where it is now. Up and down sets the depth, sideways the speed. */
    class WaveView : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        WaveView(NeoOrganAudioProcessor& p, int channel) : processor(p), state(p.getAPVTS()), index(channel)
        {
            setTooltip("Drag up for depth, sideways for speed. Hold Shift for small steps, double-click to reset. The dot shows where the LFO is now.");
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(0.5f);
            const float depth = value(NeoOrganParams::getLfoDepthId(index)), mid = r.getCentreY(), height = r.getHeight() * 0.5f - 5.0f;
            const int shape = juce::roundToInt(value(NeoOrganParams::getLfoWaveId(index)));
            const auto blue = NeoOrganLookAndFeel::getAccentCyan();
            const auto& lfo = processor.getSynth().getLfoMatrix();
            g.setColour(NeoOrganLookAndFeel::getWell());
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(isMouseOverOrDragging() ? blue.withAlpha(0.7f) : NeoOrganLookAndFeel::getBorderColour());
            g.drawRoundedRectangle(r, 4.0f, 1.0f);
            const auto path = [&](float size)
            {
                juce::Path p;
                const auto area = r.reduced(4.0f, 0.0f);
                for (int i = 0; i <= 60; ++i)
                {
                    const float t = static_cast<float>(i) / 60.0f, y = mid - at(shape, t) * size * height;
                    i == 0 ? p.startNewSubPath(area.getX(), y) : p.lineTo(area.getX() + t * area.getWidth(), y);
                }
                return p;
            };
            g.setColour(NeoOrganLookAndFeel::getTextMuted().withAlpha(0.35f));
            g.strokePath(path(1.0f), juce::PathStrokeType(1.0f)); // the shape at full depth
            if (depth > 0.005f)
            {
                g.setColour(blue);
                g.strokePath(path(depth), juce::PathStrokeType(1.6f));
                const float x = r.getX() + 4.0f + lfo.getShownPhase(index) * (r.getWidth() - 8.0f);
                g.fillEllipse(juce::Rectangle<float>(7.0f, 7.0f).withCentre({ x, mid - lfo.getOutput(index) * depth * height }));
            }
        }
        void mouseEnter(const juce::MouseEvent&) override { repaint(); }
        void mouseExit(const juce::MouseEvent&) override { repaint(); }
        void mouseDown(const juce::MouseEvent& e) override
        {
            last = e.position;
            depthAt = value(NeoOrganParams::getLfoDepthId(index));
            rateAt = state.getParameter(rateId())->getValue();
            state.getParameter(NeoOrganParams::getLfoDepthId(index))->beginChangeGesture();
            state.getParameter(rateId())->beginChangeGesture();
            dragged = rateId();
        }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            const auto move = (e.position - last) * (e.mods.isShiftDown() ? 0.2f : 1.0f);
            last = e.position;
            depthAt -= move.y / static_cast<float>(getHeight());
            rateAt += move.x / 200.0f;
            state.getParameter(NeoOrganParams::getLfoDepthId(index))->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, depthAt));
            if (std::abs(e.getDistanceFromDragStartX()) > 4) // a drag straight up leaves the speed alone
                state.getParameter(dragged)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, rateAt));
        }
        void mouseUp(const juce::MouseEvent&) override
        {
            state.getParameter(NeoOrganParams::getLfoDepthId(index))->endChangeGesture();
            state.getParameter(dragged)->endChangeGesture();
        }
        void mouseDoubleClick(const juce::MouseEvent&) override
        {
            for (const auto& id : { NeoOrganParams::getLfoDepthId(index), rateId() })
                state.getParameter(id)->setValueNotifyingHost(state.getParameter(id)->getDefaultValue());
        }

    private:
        float value(const juce::String& id) const { return state.getRawParameterValue(id)->load(); }
        juce::String rateId() const { return value(NeoOrganParams::getLfoSyncId(index)) > 0.5f ? NeoOrganParams::getLfoDivId(index) : NeoOrganParams::getLfoRateId(index); }
        static float at(int shape, float t)
        {
            static const float steps[] = { 0.3f, -0.7f, 0.9f, -0.2f, 0.6f, -1.0f, 0.1f };
            switch (shape)
            {
                case 1:  return 1.0f - 4.0f * std::abs(t - 0.5f);
                case 2:  return 2.0f * t - 1.0f;
                case 3:  return 1.0f - 2.0f * t;
                case 4:  return t < 0.5f ? 1.0f : -1.0f;
                case 5:  return steps[juce::jlimit(0, 6, static_cast<int>(t * 7.0f))];
                default: return std::sin(t * juce::MathConstants<float>::twoPi);
            }
        }
        NeoOrganAudioProcessor& processor;
        juce::AudioProcessorValueTreeState& state;
        const int index;
        juce::Point<float> last;
        juce::String dragged;
        float depthAt = 0.0f, rateAt = 0.0f;
    };
}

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
        NeoOrganLookAndFeel::getTextSecondary(),  // 9th
        NeoOrganLookAndFeel::getTextSecondary(),  // 10th
        NeoOrganLookAndFeel::getTextSecondary(),  // 12th
        NeoOrganLookAndFeel::getTextSecondary()   // 16th
    };

    for (int i = 0; i < 16; ++i)
    {
        auto& s = strips[i];
        s.footage = footages[i];
        s.harmonicName = "H" + juce::String(i + 1);
        s.colorTag = colTags[i];
        s.wave = std::make_unique<WaveView>(processor, i);
        addAndMakeVisible(*s.wave);
        for (size_t l = 0; l < 2; ++l)
        {
            NeoOrganLookAndFeel::styleLabel(s.labels[l], l == 0 ? "DEPTH" : "RATE");
            addAndMakeVisible(s.labels[l]);
        }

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
        s.depthSlider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
        addAndMakeVisible(*s.depthSlider);
        sliderAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, NeoOrganParams::getLfoDepthId(i), *s.depthSlider));

        // 3. Sync Toggle Button
        s.syncToggle = std::make_unique<ParamToggleButton>(apvts, processor.getMidiLearn(), "SYNC", NeoOrganParams::getLfoSyncId(i));
        addAndMakeVisible(*s.syncToggle);
        buttonAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, NeoOrganParams::getLfoSyncId(i), *s.syncToggle));

        // 4. Rate Slider (Free Hz)
        s.rateSlider = std::make_unique<ParamSlider>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoRateId(i), "LFO Rate " + s.harmonicName);
        s.rateSlider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.rateSlider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
        addAndMakeVisible(*s.rateSlider);
        sliderAttachments.push_back(
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, NeoOrganParams::getLfoRateId(i), *s.rateSlider));

        // 5. Sync Division ComboBox (DAW Synced)
        s.divCombo = std::make_unique<ParamComboBox>(apvts, processor.getMidiLearn(), NeoOrganParams::getLfoDivId(i), "LFO Div " + s.harmonicName);
        s.divCombo->setJustificationType(juce::Justification::centred);
        for (int d = 0; d < syncDivNames.size(); ++d)
            s.divCombo->addItem(syncDivNames[d], d + 1);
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
        btn.setTooltip(tip);
        addAndMakeVisible(btn);
    };

    setupMacroBtn(alignButton, "All LFOs start their cycle together");
    alignButton.onClick = [this]() { processor.getSynth().getLfoMatrix().resetPhaseSpread(); };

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

    if (!isShowing()) return;
    auto& state = processor.getAPVTS();
    for (int i = 0; i < 16; ++i)
    {
        auto& s = strips[static_cast<size_t>(i)];
        const float depth = state.getRawParameterValue(NeoOrganParams::getLfoDepthId(i))->load();
        const float shape = state.getRawParameterValue(NeoOrganParams::getLfoWaveId(i))->load();
        const float now = depth > 0.005f ? processor.getSynth().getLfoMatrix().getShownPhase(i) : 0.0f;
        const float key = depth * 100.0f + shape * 1000.0f + now;
        if (std::exchange(s.drawn, key) != key) s.wave->repaint();
        // LFOs without depth do nothing yet
        const float alpha = depth > 0.005f ? 1.0f : 0.55f;
        if (s.rateSlider->getAlpha() != alpha)
            for (auto* c : std::initializer_list<juce::Component*> { s.rateSlider.get(), s.divCombo.get(), s.syncToggle.get(), s.waveCombo.get(), &s.labels[1] })
                c->setAlpha(alpha);
    }
}

void HarmonicLfoMatrixComponent::paint(juce::Graphics& g)
{
    NeoOrganLookAndFeel::drawPanel(g, getLocalBounds(), "ONE LFO FOR EACH DRAWBAR");
    for (size_t i = 0; i < 16; ++i)
    {
        const auto& s = strips[i];
        const auto column = s.columnArea.toFloat();
        if (i % 2 == 1)
        {
            g.setColour(juce::Colours::white.withAlpha(0.025f));
            g.fillRoundedRectangle(column, 4.0f);
        }
        const auto badge = column.withHeight(20.0f).reduced(3.0f, 0.0f);
        g.setColour(s.colorTag.withAlpha(0.16f));
        g.fillRoundedRectangle(badge, 3.0f);
        g.setColour(s.colorTag.withAlpha(0.8f));
        g.fillRoundedRectangle(badge.withTop(badge.getBottom() - 2.0f), 1.0f);
        g.setColour(NeoOrganLookAndFeel::getTextPrimary());
        g.setFont(juce::FontOptions(11.5f).withStyle("Bold"));
        g.drawText(s.footage, badge, juce::Justification::centred, false);
    }
}

void HarmonicLfoMatrixComponent::resized()
{
    auto area = getLocalBounds().reduced(8, 5);
    auto toolbar = area.removeFromTop(22);
    for (auto* b : { &zeroDepthsButton, &randomAllButton, &sineAllButton, &freeAllButton, &syncAllButton, &fullSpreadButton, &spreadButton, &alignButton })
    {
        b->setBounds(toolbar.removeFromRight(b == &alignButton ? 112 : 88));
        toolbar.removeFromRight(4);
    }
    area.removeFromTop(6);
    const float colW = static_cast<float>(area.getWidth()) / 16.0f;
    for (int i = 0; i < 16; ++i)
    {
        auto& s = strips[static_cast<size_t>(i)];
        const int x0 = area.getX() + juce::roundToInt(static_cast<float>(i) * colW), x1 = area.getX() + juce::roundToInt(static_cast<float>(i + 1) * colW);
        s.columnArea = { x0, area.getY(), x1 - x0, area.getHeight() };
        auto c = s.columnArea.reduced(4, 0).withTrimmedTop(25);
        c.removeFromBottom(2);
        auto rate = c.removeFromBottom(76);
        s.labels[1].setBounds(rate.removeFromTop(14));
        s.rateSlider->setBounds(rate);
        s.divCombo->setBounds(rate.withSizeKeepingCentre(rate.getWidth(), 22).translated(0, -6));
        s.syncToggle->setBounds(c.removeFromBottom(22));
        auto depth = c.removeFromBottom(76);
        s.labels[0].setBounds(depth.removeFromTop(14));
        s.depthSlider->setBounds(depth);
        c.removeFromBottom(4);
        s.waveCombo->setBounds(c.removeFromBottom(22));
        c.removeFromBottom(4);
        s.wave->setBounds(c);
    }
}
