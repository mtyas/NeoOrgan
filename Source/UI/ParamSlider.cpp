#include "ParamSlider.h"
#include "LookAndFeel.h"
#include <cmath>

ParamSlider::ParamSlider()
{
    startTimerHz(30);
}

ParamSlider::ParamSlider(juce::AudioProcessorValueTreeState& apvtsToUse,
                         MidiLearnManager& midiLearnToUse,
                         const juce::String& parameterId,
                         const juce::String& displayName)
    : apvts(&apvtsToUse), midiLearn(&midiLearnToUse)
{
    setParamInfo(parameterId, displayName);
    startTimerHz(30);
}

ParamSlider::~ParamSlider()
{
    stopTimer();
}

void ParamSlider::init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse)
{
    apvts = &apvtsToUse;
    midiLearn = &midiLearnToUse;
    setParamInfo(paramId, paramTitle);
}

void ParamSlider::setParamInfo(const juce::String& parameterId, const juce::String& displayName)
{
    paramId = parameterId;
    paramTitle = displayName.isNotEmpty() ? displayName : parameterId;

    int cc = 0, ch = 0;
    if (paramId.isNotEmpty() && midiLearn != nullptr && midiLearn->getMappingForParam(paramId, cc, ch))
    {
        setTooltip(paramTitle + " [MIDI CC " + juce::String(cc) + "]");
    }
    else
    {
        setTooltip(paramTitle);
    }
}

void ParamSlider::timerCallback()
{
    if (midiLearn == nullptr) return;

    bool isLearningThis = midiLearn->isLearningParam(paramId);
    bool isGlobalLearning = midiLearn->isLearning();

    if (isLearningThis || isGlobalLearning)
    {
        pulsePhase += 0.15f;
        if (pulsePhase > juce::MathConstants<float>::twoPi)
            pulsePhase -= juce::MathConstants<float>::twoPi;
        repaint();
    }
    else if (wasLearning)
    {
        repaint();
    }

    wasLearning = (isLearningThis || isGlobalLearning);
}

void ParamSlider::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        showContextMenu();
        return;
    }

    if (midiLearn != nullptr && midiLearn->isLearning())
    {
        if (paramId.isNotEmpty())
        {
            midiLearn->startLearning(paramId);
            repaint();
        }
        return;
    }

    juce::Slider::mouseDown(e);
}

void ParamSlider::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mods.isPopupMenu() && (midiLearn == nullptr || !midiLearn->isLearning()))
    {
        juce::Slider::mouseUp(e);
    }
}

void ParamSlider::showContextMenu()
{
    if (paramId.isEmpty() || midiLearn == nullptr) return;

    juce::PopupMenu menu;
    menu.addSectionHeader(paramTitle.isNotEmpty() ? paramTitle : paramId);

    int cc = 0, ch = 0;
    bool isMapped = midiLearn->getMappingForParam(paramId, cc, ch);
    bool isLearningThis = midiLearn->isLearningParam(paramId);

    if (isLearningThis)
    {
        menu.addItem(juce::PopupMenu::Item("Cancel MIDI Learn").setAction([this]() {
            if (midiLearn) midiLearn->cancelLearning();
            repaint();
        }));
    }
    else
    {
        menu.addItem(juce::PopupMenu::Item("Learn MIDI CC...").setAction([this]() {
            if (midiLearn) midiLearn->startLearning(paramId);
            repaint();
        }));
    }

    if (isMapped)
    {
        menu.addItem(juce::PopupMenu::Item("Unmap MIDI CC " + juce::String(cc)).setAction([this]() {
            if (midiLearn) midiLearn->removeMappingForParam(paramId);
            setParamInfo(paramId, paramTitle);
            repaint();
        }));
    }

    menu.addSeparator();

    if (apvts != nullptr)
    {
        if (auto* param = apvts->getParameter(paramId))
        {
            menu.addItem(juce::PopupMenu::Item("Reset to Default").setAction([this, param]() {
                param->setValueNotifyingHost(param->getDefaultValue());
                repaint();
            }));
        }
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this));
}

void ParamSlider::paintOverChildren(juce::Graphics& g)
{
    if (paramId.isEmpty() || midiLearn == nullptr) return;

    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    bool isLearningThis = midiLearn->isLearningParam(paramId);
    bool isGlobalLearning = midiLearn->isLearning();

    int cc = 0, ch = 0;
    bool isMapped = midiLearn->getMappingForParam(paramId, cc, ch);

    if (isLearningThis)
    {
        // Actively awaiting MIDI CC: Bright pulsing cyan glow aura
        float glowAlpha = 0.5f + 0.5f * std::sin(pulsePhase);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(glowAlpha));
        g.drawRoundedRectangle(bounds, 6.0f, 2.5f);

        // Pulsing "LEARN" tag
        auto tagBounds = juce::Rectangle<float>(bounds.getX() + 4.0f, bounds.getY() + 2.0f, 46.0f, 13.0f);
        g.setColour(juce::Colour(0xff0e1726).withAlpha(0.9f));
        g.fillRoundedRectangle(tagBounds, 3.0f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan());
        g.drawRoundedRectangle(tagBounds, 3.0f, 1.0f);
        g.setFont(juce::FontOptions(8.5f).withStyle("Bold"));
        g.drawText("LEARN", tagBounds, juce::Justification::centred);
    }
    else if (isGlobalLearning)
    {
        // Global Learn mode active: Dashed subtle cyan indicator
        float dashAlpha = 0.35f + 0.3f * std::sin(pulsePhase * 0.7f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(dashAlpha));
        g.drawRoundedRectangle(bounds, 6.0f, 1.2f);
    }

    if (isMapped && !isLearningThis)
    {
        // Small elegant MIDI CC pill badge in corner
        juce::String ccText = "CC" + juce::String(cc);
        float badgeW = ccText.length() > 4 ? 32.0f : 26.0f;
        auto badgeBounds = juce::Rectangle<float>(bounds.getRight() - badgeW - 1.0f, bounds.getY() + 1.0f, badgeW, 11.0f);

        g.setColour(juce::Colour(0xff111827).withAlpha(0.85f));
        g.fillRoundedRectangle(badgeBounds, 2.5f);
        g.setColour(NeoOrganLookAndFeel::getAccentGold().withAlpha(0.7f));
        g.drawRoundedRectangle(badgeBounds, 2.5f, 0.8f);

        g.setColour(NeoOrganLookAndFeel::getAccentGoldGlow());
        g.setFont(juce::FontOptions(8.0f).withStyle("Bold"));
        g.drawText(ccText, badgeBounds, juce::Justification::centred);
    }
}
