#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include "../Engine/MidiLearnManager.h"
#include "Help.h"
#include "LookAndFeel.h"

/** One timer for all controls, for the blinking while a MIDI controller is learnt */
class LearnClock : private juce::Timer
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void learnTick() = 0;
    };

    LearnClock() { startTimerHz(20); }
    void add(Listener* l) { listeners.add(l); }
    void remove(Listener* l) { listeners.remove(l); }
    float phase = 0.0f;

private:
    void timerCallback() override
    {
        phase = std::fmod(phase + 0.22f, juce::MathConstants<float>::twoPi);
        listeners.call([](Listener& l) { l.learnTick(); });
    }
    juce::ListenerList<Listener> listeners;
};

/** What every knob, list and switch does: help, the right-click menu, and learning a MIDI controller */
template <class Base>
class ParamControl : public Base, private LearnClock::Listener
{
public:
    ParamControl(juce::AudioProcessorValueTreeState& state, MidiLearnManager& learnManager, const juce::String& parameterId, const juce::String& displayName)
        : apvts(state), midiLearn(learnManager)
    {
        setParamInfo(parameterId, displayName);
        clock->add(this);
    }
    ~ParamControl() override { clock->remove(this); }

    void setParamInfo(const juce::String& parameterId, const juce::String& displayName)
    {
        paramId = parameterId;
        paramTitle = displayName.isNotEmpty() ? displayName : parameterId;
        this->setTitle(paramTitle);
    }
    const juce::String& getParamID() const { return paramId; }

    juce::String getTooltip() override
    {
        juce::String text = helpFor(paramId);
        if (const auto* p = apvts.getParameter(paramId))
            text = p->getName(60) + ": " + p->getCurrentValueAsText() + (text.isEmpty() ? "" : "\n" + text);
        if (const int cc = mappedController(); cc >= 0)
            text << "\nMoved by MIDI CC " << cc << ".";
        return text;
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        ignoring = false;
        if (e.mods.isPopupMenu())
        {
            ignoring = true;
            showContextMenu();
        }
        else if (midiLearn.isLearning())
        {
            ignoring = true;
            midiLearn.startLearning(paramId);
            this->repaint();
        }
        else
            Base::mouseDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (!ignoring) Base::mouseDrag(e); }
    void mouseUp(const juce::MouseEvent& e) override { if (!ignoring) Base::mouseUp(e); }

    void paintOverChildren(juce::Graphics& g) override
    {
        Base::paintOverChildren(g);
        const auto bounds = this->getLocalBounds().toFloat().reduced(1.5f);
        const auto blue = NeoOrganLookAndFeel::getAccentCyan();
        if (midiLearn.isLearning())
        {
            const bool mine = midiLearn.isLearningParam(paramId);
            g.setColour(blue.withAlpha(mine ? 0.65f + 0.35f * std::sin(clock->phase) : 0.35f));
            g.drawRoundedRectangle(bounds, 5.0f, mine ? 2.0f : 1.0f);
        }
        else if (const int cc = mappedController(); cc >= 0)
        {
            const auto badge = juce::Rectangle<float>(bounds.getRight() - 28.0f, bounds.getY(), 28.0f, 12.0f);
            g.setColour(NeoOrganLookAndFeel::getDarkBackground().withAlpha(0.9f));
            g.fillRoundedRectangle(badge, 3.0f);
            g.setColour(blue);
            g.setFont(juce::FontOptions(9.0f).withStyle("Bold"));
            g.drawText("CC" + juce::String(cc), badge, juce::Justification::centred, false);
        }
    }

protected:
    virtual void addMenuItems(juce::PopupMenu&) {}

    juce::AudioProcessorValueTreeState& apvts;
    MidiLearnManager& midiLearn;
    juce::String paramId, paramTitle;

private:
    int mappedController() const
    {
        int cc = 0, channel = 0;
        return midiLearn.getMappingForParam(paramId, cc, channel) ? cc : -1;
    }

    void learnTick() override
    {
        const bool learning = midiLearn.isLearning();
        if (learning || wasLearning) this->repaint();
        wasLearning = learning;
    }

    void showContextMenu()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader(paramTitle);
        addMenuItems(menu);
        const auto act = [safe = juce::Component::SafePointer<ParamControl>(this)](auto action)
        {
            return [safe, action] { if (safe != nullptr) { action(*safe); safe->repaint(); } };
        };
        menu.addItem("Reset to Default", act([](ParamControl& c)
        {
            if (auto* p = c.apvts.getParameter(c.paramId))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->getDefaultValue());
                p->endChangeGesture();
            }
        }));
        menu.addSeparator();
        if (midiLearn.isLearningParam(paramId))
            menu.addItem("Cancel MIDI Learn", act([](ParamControl& c) { c.midiLearn.cancelLearning(); }));
        else
            menu.addItem("Learn MIDI CC...", act([](ParamControl& c) { c.midiLearn.startLearning(c.paramId); }));
        if (const int cc = mappedController(); cc >= 0)
            menu.addItem("Forget MIDI CC " + juce::String(cc), act([](ParamControl& c) { c.midiLearn.removeMappingForParam(c.paramId); }));
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition());
    }

    juce::SharedResourcePointer<LearnClock> clock;
    bool wasLearning = false, ignoring = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamControl)
};

/** Shift: small steps. Double-click: default. Click the value: type. */
class ParamSlider : public ParamControl<juce::Slider>
{
public:
    ParamSlider(juce::AudioProcessorValueTreeState& state, MidiLearnManager& learnManager, const juce::String& id, const juce::String& name)
        : ParamControl(state, learnManager, id, name)
    {
        setVelocityModeParameters(0.35, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        setScrollWheelEnabled(true);
    }

private:
    void addMenuItems(juce::PopupMenu& menu) override
    {
        if (getTextBoxPosition() != NoTextBox)
            menu.addItem("Type a Value...", [safe = juce::Component::SafePointer<ParamSlider>(this)] { if (safe != nullptr) safe->showTextBox(); });
    }
};

using ParamComboBox = ParamControl<juce::ComboBox>;

class ParamToggleButton : public ParamControl<juce::ToggleButton>
{
public:
    ParamToggleButton(juce::AudioProcessorValueTreeState& state, MidiLearnManager& learnManager, const juce::String& text, const juce::String& id)
        : ParamControl(state, learnManager, id, text)
    {
        setButtonText(text);
    }
};
