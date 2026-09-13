#include "ParamControls.h"
#include "LookAndFeel.h"
#include <cmath>

// ==========================================
// ParamComboBox
// ==========================================
ParamComboBox::ParamComboBox()
{
    startTimerHz(30);
}

ParamComboBox::ParamComboBox(juce::AudioProcessorValueTreeState& apvtsToUse,
                             MidiLearnManager& midiLearnToUse,
                             const juce::String& parameterId,
                             const juce::String& displayName)
    : apvts(&apvtsToUse), midiLearn(&midiLearnToUse)
{
    setParamInfo(parameterId, displayName);
    startTimerHz(30);
}

ParamComboBox::~ParamComboBox()
{
    stopTimer();
}

void ParamComboBox::init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse)
{
    apvts = &apvtsToUse;
    midiLearn = &midiLearnToUse;
    setParamInfo(paramId, paramTitle);
}

void ParamComboBox::setParamInfo(const juce::String& parameterId, const juce::String& displayName)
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

void ParamComboBox::timerCallback()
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

void ParamComboBox::mouseDown(const juce::MouseEvent& e)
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

    juce::ComboBox::mouseDown(e);
}

void ParamComboBox::showContextMenu()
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

void ParamComboBox::paintOverChildren(juce::Graphics& g)
{
    if (paramId.isEmpty() || midiLearn == nullptr) return;

    auto bounds = getLocalBounds().toFloat().reduced(1.5f);
    bool isLearningThis = midiLearn->isLearningParam(paramId);
    bool isGlobalLearning = midiLearn->isLearning();

    int cc = 0, ch = 0;
    bool isMapped = midiLearn->getMappingForParam(paramId, cc, ch);

    if (isLearningThis)
    {
        float glowAlpha = 0.5f + 0.5f * std::sin(pulsePhase);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(glowAlpha));
        g.drawRoundedRectangle(bounds, 4.0f, 2.0f);
    }
    else if (isGlobalLearning)
    {
        float dashAlpha = 0.35f + 0.3f * std::sin(pulsePhase * 0.7f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(dashAlpha));
        g.drawRoundedRectangle(bounds, 4.0f, 1.2f);
    }

    if (isMapped && !isLearningThis)
    {
        juce::String ccText = "CC" + juce::String(cc);
        auto badgeBounds = juce::Rectangle<float>(bounds.getRight() - 28.0f, bounds.getY() + 1.0f, 26.0f, 10.0f);
        g.setColour(juce::Colour(0xff111827).withAlpha(0.85f));
        g.fillRoundedRectangle(badgeBounds, 2.0f);
        g.setColour(NeoOrganLookAndFeel::getAccentGoldGlow());
        g.setFont(juce::FontOptions(7.5f).withStyle("Bold"));
        g.drawText(ccText, badgeBounds, juce::Justification::centred);
    }
}

// ==========================================
// ParamToggleButton
// ==========================================
ParamToggleButton::ParamToggleButton()
{
    startTimerHz(30);
}

ParamToggleButton::ParamToggleButton(juce::AudioProcessorValueTreeState& apvtsToUse,
                                     MidiLearnManager& midiLearnToUse,
                                     const juce::String& buttonText,
                                     const juce::String& parameterId)
    : juce::ToggleButton(buttonText), apvts(&apvtsToUse), midiLearn(&midiLearnToUse)
{
    setParamInfo(parameterId, buttonText);
    startTimerHz(30);
}

ParamToggleButton::~ParamToggleButton()
{
    stopTimer();
}

void ParamToggleButton::init(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse)
{
    apvts = &apvtsToUse;
    midiLearn = &midiLearnToUse;
    setParamInfo(paramId, paramTitle);
}

void ParamToggleButton::setParamInfo(const juce::String& parameterId, const juce::String& displayName)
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

void ParamToggleButton::timerCallback()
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

void ParamToggleButton::mouseDown(const juce::MouseEvent& e)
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

    juce::ToggleButton::mouseDown(e);
}

void ParamToggleButton::showContextMenu()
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

void ParamToggleButton::paintOverChildren(juce::Graphics& g)
{
    if (paramId.isEmpty() || midiLearn == nullptr) return;

    auto bounds = getLocalBounds().toFloat().reduced(1.5f);
    bool isLearningThis = midiLearn->isLearningParam(paramId);
    bool isGlobalLearning = midiLearn->isLearning();

    int cc = 0, ch = 0;
    bool isMapped = midiLearn->getMappingForParam(paramId, cc, ch);

    if (isLearningThis)
    {
        float glowAlpha = 0.5f + 0.5f * std::sin(pulsePhase);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(glowAlpha));
        g.drawRoundedRectangle(bounds, 4.0f, 2.0f);
    }
    else if (isGlobalLearning)
    {
        float dashAlpha = 0.35f + 0.3f * std::sin(pulsePhase * 0.7f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(dashAlpha));
        g.drawRoundedRectangle(bounds, 4.0f, 1.2f);
    }

    if (isMapped && !isLearningThis)
    {
        juce::String ccText = "CC" + juce::String(cc);
        auto badgeBounds = juce::Rectangle<float>(bounds.getRight() - 28.0f, bounds.getY() + 1.0f, 26.0f, 10.0f);
        g.setColour(juce::Colour(0xff111827).withAlpha(0.85f));
        g.fillRoundedRectangle(badgeBounds, 2.0f);
        g.setColour(NeoOrganLookAndFeel::getAccentGoldGlow());
        g.setFont(juce::FontOptions(7.5f).withStyle("Bold"));
        g.drawText(ccText, badgeBounds, juce::Justification::centred);
    }
}
