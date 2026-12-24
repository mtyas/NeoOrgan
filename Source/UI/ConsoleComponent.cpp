#include "ConsoleComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace P = NeoOrganParams;

ConsoleComponent::ConsoleComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse), tuningButton(processorToUse.getSynth().getTuning(), "Tuning: Standard")
{
    mode = &addList(P::manualMode, "KEYBOARDS", "One manual, one keyboard split into three, or a keyboard for each manual on its own MIDI channel");
    split = &addKnob(P::splitPoint, "SPLIT AT", "Keys below this play the lower manual");
    pedalSplit = &addKnob(P::pedalSplit, "PEDALS TO", "Keys below this play the pedals");
    lowerChannel = &addKnob(P::lowerChannel, "LOWER CH", "MIDI channel of the lower manual. Channels you don't give away play the upper manual.");
    pedalChannel = &addKnob(P::pedalChannel, "PEDAL CH", "MIDI channel of the pedals");
    lowerOctave = &addKnob(P::lowerOctave, "LOWER OCT", "Moves the lower manual by octaves");
    pedalOctave = &addKnob(P::pedalOctave, "PEDAL OCT", "Moves the pedals by octaves");

    lowerModel = &addList(P::lowerModel, "LOWER MANUAL", "The lower manual can be a different organ from the upper");
    pedalModel = &addList(P::pedalModel, "PEDALS");
    lowerLevel = &addKnob(P::lowerLevel, "LEVEL");
    pedalLevel = &addKnob(P::pedalLevel, "LEVEL");
    lowerVibrato = &addSwitch(P::lowerVibrato, "VIBRATO", "Sends the lower manual and pedals through the vibrato scanner too");
    for (size_t d = 0; d < lowerBars.size(); ++d)
    {
        const int h = P::getDrawbarHarmonics()[d];
        const bool brown = d < 2, black = d == 4 || d == 6 || d == 7;
        lowerBars[d] = &addDrawbar(P::getLowerDrawbarIDs()[d], P::getHarmonicFootages()[static_cast<size_t>(h)],
                                   brown ? juce::Colour(0xff9a5b32) : (black ? juce::Colour(0xff6b7280) : juce::Colour(0xffe8e4d8)));
    }
    pedalBars[0] = &addDrawbar(P::pedal16, "16'", juce::Colour(0xff9a5b32));
    pedalBars[1] = &addDrawbar(P::pedal8, "8'", juce::Colour(0xffe8e4d8));

    cabinet = &addList(P::cabinet, "CABINET BEFORE THE ROTARY", "A loudspeaker between the preamp and the rotary speaker. Turn the rotary mix down to hear it alone.");
    rotary[0] = &addKnob(P::rotaryDistance, "MIC DIST", "Close microphones hear each turn of the horn; distant ones hear more of the room");
    rotary[1] = &addKnob(P::rotaryWidth, "MIC ANGLE", "How far apart the two microphones stand around the cabinet");
    rotary[2] = &addKnob(P::rotaryBalance, "HORN/DRUM", "Right is more horn, left is more drum");
    rotary[3] = &addKnob(P::rotaryHornRamp, "HORN RAMP", "How long the horn takes to change speed");
    rotary[4] = &addKnob(P::rotaryDrumRamp, "DRUM RAMP", "How long the bass drum takes to change speed");
    rotary[5] = &addKnob(P::rotarySpeedRate, "SPEED", "Speed of both rotors");

    for (int i = 0; i < NeoOrganDSP::Registrations::COUNT; ++i)
    {
        auto& b = registrationButtons[static_cast<size_t>(i)];
        b.onClick = [this, i]
        {
            auto& r = processor.getSynth().getRegistrations();
            if (storeButton.getToggleState())
            {
                r.store(i, processor.getAPVTS());
                storeButton.setToggleState(false, juce::dontSendNotification);
                processor.projectChanged();
            }
            else
                r.recall(i);
            updateRegistrations();
        };
        addAndMakeVisible(b);
    }
    storeButton.setClickingTogglesState(true);
    storeButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffb91c1c));
    storeButton.setTooltip("Then click a registration to keep the current drawbars of all manuals in it");
    addAndMakeVisible(storeButton);
    presetKeys = &addSwitch(P::presetKeys, "KEYS PICK", "The twelve keys from here up pick registrations instead of playing");
    presetKeyBase = &addKnob(P::presetKeyBase, "FROM KEY");
    mpe = &addSwitch(P::mpe, "MPE", "For MPE keyboards: each key bends on its own, and pressure makes it louder");
    mpeBend = &addKnob(P::mpeBend, "MPE BEND");

    drawbarButton.setTooltip("Connect the drawbars or sliders of your MIDI controller");
    drawbarButton.onClick = [this] { showDrawbarMenu(); };
    addAndMakeVisible(drawbarButton);
    tuningButton.onTuningChanged = [this] { processor.projectChanged(); };
    addAndMakeVisible(tuningButton);
    learnHint.setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getAccentCyan());
    learnHint.setFont(juce::FontOptions(11.5f).withStyle("Bold"));
    learnHint.setJustificationType(juce::Justification::centred);
    learnHint.setInterceptsMouseClicks(false, false);
    addChildComponent(learnHint);

    updateRegistrations();
    timerCallback();
    startTimerHz(10);
}

ConsoleComponent::~ConsoleComponent()
{
    stopTimer();
}

ParamSlider& ConsoleComponent::addKnob(const juce::String& id, const juce::String& title, const juce::String& tip)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), id, title);
    slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 13);
    slider->setTooltip(tip);
    auto label = std::make_unique<juce::Label>("", title);
    label->setJustificationType(juce::Justification::centred);
    label->setFont(juce::FontOptions(10.0f).withStyle("Bold"));
    label->setMinimumHorizontalScale(0.7f);
    label->setBorderSize({});
    label->setColour(juce::Label::textColourId, NeoOrganLookAndFeel::getTextPrimary());
    addAndMakeVisible(*slider);
    addAndMakeVisible(*label);
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.getAPVTS(), id, *slider));
    auto& result = *slider;
    controls.push_back({ std::move(slider), std::move(label) });
    return result;
}

ParamSlider& ConsoleComponent::addDrawbar(const juce::String& id, const juce::String& footage, juce::Colour colour)
{
    auto& s = addKnob(id, footage);
    s.setSliderStyle(juce::Slider::LinearBarVertical);
    s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    s.setColour(juce::Slider::trackColourId, colour);
    s.setPopupDisplayEnabled(true, true, this);
    return s;
}

ParamComboBox& ConsoleComponent::addList(const juce::String& id, const juce::String& title, const juce::String& tip)
{
    auto box = std::make_unique<ParamComboBox>(processor.getAPVTS(), processor.getMidiLearn(), id, title);
    if (const auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processor.getAPVTS().getParameter(id)))
        box->addItemList(choice->choices, 1);
    box->setTooltip(tip);
    addAndMakeVisible(*box);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.getAPVTS(), id, *box));
    auto& result = *box;
    controls.push_back({ std::move(box), nullptr });
    return result;
}

ParamToggleButton& ConsoleComponent::addSwitch(const juce::String& id, const juce::String& title, const juce::String& tip)
{
    auto button = std::make_unique<ParamToggleButton>(processor.getAPVTS(), processor.getMidiLearn(), title, id);
    button->setTooltip(tip);
    addAndMakeVisible(*button);
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.getAPVTS(), id, *button));
    auto& result = *button;
    controls.push_back({ std::move(button), nullptr });
    return result;
}

void ConsoleComponent::place(juce::Component& c, juce::Rectangle<int> area)
{
    for (auto& item : controls)
        if (item.component.get() == &c && item.label != nullptr)
            item.label->setBounds(area.removeFromTop(13));
    c.setBounds(area);
}

void ConsoleComponent::showDrawbarMenu()
{
    auto& learn = processor.getMidiLearn();
    juce::StringArray upper, lower;
    for (const int h : P::getDrawbarHarmonics()) upper.add(P::getHarmonicParamIDs()[static_cast<size_t>(h)]);
    for (const auto& id : P::getLowerDrawbarIDs()) lower.add(id);
    const juce::StringArray pedals { P::pedal16, P::pedal8 };

    juce::PopupMenu menu;
    menu.addSectionHeader("Learn: then move them one by one, 16' first");
    const auto addLearn = [&](const juce::String& name, const juce::StringArray& ids)
    {
        juce::PopupMenu direction;
        direction.addItem("Pulled out sends high values", [&learn, ids] { learn.startLearningSequence(ids, false); });
        direction.addItem("Pulled out sends low values", [&learn, ids] { learn.startLearningSequence(ids, true); });
        menu.addSubMenu(name, direction);
    };
    addLearn("Upper manual (9)", upper);
    addLearn("Lower manual (9)", lower);
    addLearn("Pedals (2)", pedals);
    menu.addSeparator();

    const auto useMap = [&learn, upper, lower, pedals](bool reversed)
    {
        // The numbers Native Instruments' B4 used, which many drawbar controllers still send
        learn.cancelLearning();
        for (int i = 0; i < 9; ++i)
        {
            learn.setMapping(upper[i], 12 + i, 0, reversed);
            learn.setMapping(lower[i], 21 + i, 0, reversed);
        }
        learn.setMapping(pedals[0], 33, 0, reversed);
        learn.setMapping(pedals[1], 35, 0, reversed);
    };
    juce::PopupMenu b4;
    b4.addItem("Pulled out sends high values", [useMap] { useMap(false); });
    b4.addItem("Pulled out sends low values", [useMap] { useMap(true); });
    menu.addSubMenu("Use the B4 controller map (CC 12-20, 21-29, 33, 35)", b4);
    menu.addItem("Disconnect all drawbars", [&learn, upper, lower, pedals]
    {
        for (const auto* ids : { &upper, &lower, &pedals })
            for (const auto& id : *ids)
                learn.removeMappingForParam(id);
    });
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&drawbarButton));
}

void ConsoleComponent::updateRegistrations()
{
    const auto& r = processor.getSynth().getRegistrations();
    shownRegistration = r.getActive();
    shownRegistrationText = r.toText();
    static const char* const names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int base = juce::roundToInt(processor.getAPVTS().getRawParameterValue(P::presetKeyBase)->load());
    for (int i = 0; i < NeoOrganDSP::Registrations::COUNT; ++i)
    {
        auto& b = registrationButtons[static_cast<size_t>(i)];
        b.setButtonText(r.describe(i));
        b.setTooltip("Registration key " + juce::String(names[(base + i) % 12]));
        b.setColour(juce::TextButton::buttonColourId, i == shownRegistration ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.35f) : NeoOrganLookAndFeel::getCardBackground());
        b.setColour(juce::TextButton::textColourOffId, i == shownRegistration ? NeoOrganLookAndFeel::getAccentGold() : NeoOrganLookAndFeel::getTextSecondary());
    }
}

void ConsoleComponent::timerCallback()
{
    const auto value = [this](const juce::String& id) { return processor.getAPVTS().getRawParameterValue(id)->load(); };
    const int manuals = juce::roundToInt(value(P::manualMode));
    for (auto* c : { split, pedalSplit }) c->setEnabled(manuals == P::SplitKeyboard);
    for (auto* c : { lowerChannel, pedalChannel }) c->setEnabled(manuals == P::MidiChannels && value(P::mpe) < 0.5f);
    for (auto* c : { lowerOctave, pedalOctave }) c->setEnabled(manuals != P::OneManual);
    for (auto* c : { split, pedalSplit, lowerChannel, pedalChannel, lowerOctave, pedalOctave }) c->setAlpha(c->isEnabled() ? 1.0f : 0.4f);

    const auto& tuning = processor.getSynth().getTuning();
    tuningButton.setButtonText(tuning.isMtsConnected() ? juce::String("Tuning: MTS-ESP") : "Tuning: " + tuning.getName());

    const auto& r = processor.getSynth().getRegistrations();
    if (r.getActive() != shownRegistration || r.toText() != shownRegistrationText)
        updateRegistrations();

    const int position = processor.getMidiLearn().getSequencePosition();
    learnHint.setVisible(position >= 0);
    if (position >= 0)
    {
        const auto id = processor.getMidiLearn().getLearningParamID();
        const auto* param = processor.getAPVTS().getParameter(id);
        learnHint.setText("Move drawbar " + juce::String(position + 1) + (param != nullptr ? ": " + param->getName(40) : juce::String()), juce::dontSendNotification);
    }
}

void ConsoleComponent::paint(juce::Graphics& g)
{
    static const char* const titles[] = { "MANUALS", "LOWER & PEDAL DRAWBARS", "ROTARY CABINET", "REGISTRATIONS & SETUP" };
    for (size_t i = 0; i < panels.size(); ++i)
    {
        const auto area = panels[i].toFloat();
        g.setGradientFill({ juce::Colour(0xff22252e), 0.0f, area.getY(), juce::Colour(0xff171920), 0.0f, area.getBottom(), false });
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xff374151));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);
        g.setColour(NeoOrganLookAndFeel::getAccentGold());
        g.setFont(juce::FontOptions(10.5f).withStyle("Bold"));
        g.drawText(titles[i], panels[i].reduced(8, 3).removeFromTop(16), juce::Justification::centredLeft, false);
    }
}

void ConsoleComponent::resized()
{
    auto area = getLocalBounds();
    const int w = area.getWidth();
    const int widths[] = { w * 17 / 100, w * 32 / 100, w * 18 / 100 };
    for (size_t i = 0; i < 3; ++i)
        panels[i] = area.removeFromLeft(widths[i]).reduced(2, 0);
    panels[3] = area.reduced(2, 0);

    const auto grid = [this](juce::Rectangle<int> box, std::initializer_list<juce::Component*> items, int columns)
    {
        const int rows = (static_cast<int>(items.size()) + columns - 1) / columns;
        const int cw = box.getWidth() / columns, ch = box.getHeight() / rows;
        int i = 0;
        for (auto* c : items)
        {
            place(*c, juce::Rectangle<int>(box.getX() + (i % columns) * cw, box.getY() + (i / columns) * ch, cw, ch).reduced(2, 1));
            ++i;
        }
    };

    auto a = panels[0].reduced(6, 4).withTrimmedTop(16);
    mode->setBounds(a.removeFromTop(24).reduced(2, 1));
    grid(a, { split, lowerChannel, lowerOctave, pedalSplit, pedalChannel, pedalOctave }, 3);

    auto b = panels[1].reduced(6, 4).withTrimmedTop(16);
    auto pedals = b.removeFromRight(b.getWidth() * 27 / 100).withTrimmedLeft(8);
    auto top = b.removeFromTop(24);
    lowerVibrato->setBounds(top.removeFromRight(88).reduced(2, 1));
    lowerModel->setBounds(top.reduced(2, 1));
    place(*lowerLevel, b.removeFromRight(60).withSizeKeepingCentre(58, juce::jmin(96, b.getHeight())));
    const int bw = b.getWidth() / 9;
    for (auto* s : lowerBars) place(*s, b.removeFromLeft(bw).reduced(2, 2));
    pedalModel->setBounds(pedals.removeFromTop(24).reduced(2, 1));
    place(*pedalLevel, pedals.removeFromRight(56).withSizeKeepingCentre(54, juce::jmin(96, pedals.getHeight())));
    const int pw = pedals.getWidth() / 2;
    for (auto* s : pedalBars) place(*s, pedals.removeFromLeft(pw).reduced(2, 2));

    auto c = panels[2].reduced(6, 4).withTrimmedTop(16);
    cabinet->setBounds(c.removeFromTop(24).reduced(2, 1));
    grid(c, { rotary[0], rotary[1], rotary[2], rotary[3], rotary[4], rotary[5] }, 3);

    auto d = panels[3].reduced(6, 4).withTrimmedTop(16);
    auto bottom = d.removeFromBottom(juce::jmin(84, d.getHeight() * 42 / 100));
    auto row = d.removeFromBottom(26);
    drawbarButton.setBounds(row.removeFromLeft(row.getWidth() / 2).reduced(2, 1));
    tuningButton.setBounds(row.reduced(2, 1));
    learnHint.setBounds(d.getX(), panels[3].getY() + 2, d.getWidth(), 18);
    const int rw = d.getWidth() / 4, rh = d.getHeight() / 3;
    for (int i = 0; i < NeoOrganDSP::Registrations::COUNT; ++i)
        registrationButtons[static_cast<size_t>(i)].setBounds(juce::Rectangle<int>(d.getX() + (i % 4) * rw, d.getY() + (i / 4) * rh, rw, rh).reduced(2, 1));
    const float cell = static_cast<float>(bottom.getWidth()) / 100.0f;
    const auto part = [cell](int percent) { return juce::roundToInt(cell * static_cast<float>(percent)); };
    storeButton.setBounds(bottom.removeFromLeft(part(17)).withSizeKeepingCentre(part(17) - 6, 28));
    presetKeys->setBounds(bottom.removeFromLeft(part(28)).withSizeKeepingCentre(part(28) - 4, 28));
    place(*presetKeyBase, bottom.removeFromLeft(part(17)).reduced(2, 0));
    mpe->setBounds(bottom.removeFromLeft(part(21)).withSizeKeepingCentre(part(21) - 4, 28));
    place(*mpeBend, bottom.reduced(2, 0));
}
