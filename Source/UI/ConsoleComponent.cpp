#include "ConsoleComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace P = NeoOrganParams;

ConsoleComponent::ConsoleComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse), tuningButton(processorToUse.getSynth().getTuning(), "Tuning: Standard")
{
    mode = &addList(P::manualMode, "KEYBOARDS");
    split = &addKnob(P::splitPoint, "SPLIT AT");
    pedalSplit = &addKnob(P::pedalSplit, "PEDALS TO");
    lowerChannel = &addKnob(P::lowerChannel, "LOWER CH");
    pedalChannel = &addKnob(P::pedalChannel, "PEDAL CH");
    lowerOctave = &addKnob(P::lowerOctave, "LOWER OCT");
    pedalOctave = &addKnob(P::pedalOctave, "PEDAL OCT");

    tune = &addKnob(P::masterTune, "TUNE");
    transpose = &addKnob(P::transpose, "TRANSPOSE");
    bend = &addKnob(P::pitchBendRange, "WHEEL BEND");

    lowerModel = &addList(P::lowerModel, "LOWER MANUAL");
    pedalModel = &addList(P::pedalModel, "PEDALS");
    for (auto* list : { lowerModel, pedalModel }) // short names: there is little room
    {
        const int chosen = list->getSelectedId();
        list->clear(juce::dontSendNotification);
        list->addItemList({ "As upper", "Hammond", "Vox", "Farfisa", "Barrel", "Spectral" }, 1);
        list->setSelectedId(chosen, juce::dontSendNotification);
    }
    lowerLevel = &addKnob(P::lowerLevel, "LEVEL");
    pedalLevel = &addKnob(P::pedalLevel, "LEVEL");
    lowerVibrato = &addSwitch(P::lowerVibrato, "VIBRATO");
    for (size_t d = 0; d < lowerBars.size(); ++d)
    {
        const int h = P::getDrawbarHarmonics()[d];
        const bool brown = d < 2, black = d == 4 || d == 6 || d == 7;
        lowerBars[d] = &addDrawbar(P::getLowerDrawbarIDs()[d], P::getHarmonicFootages()[static_cast<size_t>(h)],
                                   brown ? NeoOrganLookAndFeel::getDrawbarBrown() : (black ? NeoOrganLookAndFeel::getDrawbarBlack() : NeoOrganLookAndFeel::getDrawbarWhite()));
    }
    pedalBars[0] = &addDrawbar(P::pedal16, "16'", NeoOrganLookAndFeel::getDrawbarBrown());
    pedalBars[1] = &addDrawbar(P::pedal8, "8'", NeoOrganLookAndFeel::getDrawbarWhite());

    cabinet = &addList(P::cabinet, "CABINET BEFORE THE ROTARY");
    rotary[0] = &addKnob(P::rotaryDistance, "MIC DIST");
    rotary[1] = &addKnob(P::rotaryWidth, "MIC ANGLE");
    rotary[2] = &addKnob(P::rotaryBalance, "HORN/DRUM");
    rotary[3] = &addKnob(P::rotaryHornRamp, "HORN RAMP");
    rotary[4] = &addKnob(P::rotaryDrumRamp, "DRUM RAMP");
    rotary[5] = &addKnob(P::rotarySpeedRate, "SPEED");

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
    storeButton.setColour(juce::TextButton::buttonOnColourId, NeoOrganLookAndFeel::getTabBassRed().withAlpha(0.6f));
    storeButton.setTooltip("Then click a registration to keep the current drawbars of all manuals in it");
    addAndMakeVisible(storeButton);
    presetKeys = &addSwitch(P::presetKeys, "KEYS");
    presetKeyBase = &addKnob(P::presetKeyBase, "FIRST KEY");
    mpe = &addSwitch(P::mpe, "MPE");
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

ParamSlider& ConsoleComponent::addKnob(const juce::String& id, const juce::String& title)
{
    auto slider = std::make_unique<ParamSlider>(processor.getAPVTS(), processor.getMidiLearn(), id, title);
    slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
    auto label = std::make_unique<juce::Label>("", title);
    NeoOrganLookAndFeel::styleLabel(*label, title);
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
    s.getProperties().set("bar", true);
    controls.back().label->setFont(juce::FontOptions(10.0f).withStyle("Bold"));
    s.setSliderStyle(juce::Slider::LinearBarVertical);
    s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    s.setColour(juce::Slider::trackColourId, colour);
    return s;
}

ParamComboBox& ConsoleComponent::addList(const juce::String& id, const juce::String& title)
{
    auto box = std::make_unique<ParamComboBox>(processor.getAPVTS(), processor.getMidiLearn(), id, title);
    if (const auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processor.getAPVTS().getParameter(id)))
        box->addItemList(choice->choices, 1);
    addAndMakeVisible(*box);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.getAPVTS(), id, *box));
    auto& result = *box;
    controls.push_back({ std::move(box), nullptr });
    return result;
}

ParamToggleButton& ConsoleComponent::addSwitch(const juce::String& id, const juce::String& title)
{
    auto button = std::make_unique<ParamToggleButton>(processor.getAPVTS(), processor.getMidiLearn(), title, id);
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
        {
            if (dynamic_cast<ParamSlider*>(&c) != nullptr && !c.getProperties()["bar"])
                area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(area.getHeight(), 14 + 74)); // a knob keeps its name and value close
            item.label->setBounds(area.removeFromTop(14));
        }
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
        b.setColour(juce::TextButton::buttonColourId, i == shownRegistration ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.2f) : NeoOrganLookAndFeel::getCardBackground());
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
    // The lower manual and pedals can be set up before they are switched on, but are drawn faint
    const float lowerAlpha = manuals == P::OneManual ? 0.45f : 1.0f;
    for (auto* c : lowerBars) c->setAlpha(lowerAlpha);
    for (auto* c : pedalBars) c->setAlpha(lowerAlpha);
    for (auto* c : std::initializer_list<juce::Component*> { lowerLevel, pedalLevel, lowerModel, pedalModel, lowerVibrato }) c->setAlpha(lowerAlpha);
    presetKeyBase->setAlpha(value(P::presetKeys) > 0.5f ? 1.0f : 0.45f);
    mpeBend->setAlpha(value(P::mpe) > 0.5f ? 1.0f : 0.45f);
    if (std::exchange(oneManual, manuals == P::OneManual) != oneManual) repaint();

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
    static const char* const titles[] = { "MANUALS", "LOWER MANUAL & PEDALS", "ROTARY CABINET", "REGISTRATIONS", "TUNING & MPE" };
    for (size_t i = 0; i < panels.size(); ++i)
        NeoOrganLookAndFeel::drawPanel(g, panels[i], titles[i]);
    if (oneManual)
    {
        g.setColour(NeoOrganLookAndFeel::getTextMuted());
        g.setFont(juce::FontOptions(11.0f));
        g.drawText("Choose a split keyboard or MIDI channels to play them", panels[1].reduced(10, 5).removeFromTop(14), juce::Justification::centredRight, true);
    }
}

void ConsoleComponent::resized()
{
    auto area = getLocalBounds();
    const int w = area.getWidth();
    const int widths[] = { w * 155 / 1000, w * 385 / 1000, w * 155 / 1000 };
    for (size_t i = 0; i < 3; ++i)
    {
        panels[i] = area.removeFromLeft(widths[i]);
        area.removeFromLeft(4);
    }
    panels[4] = area.removeFromBottom(area.getHeight() * 45 / 100);
    area.removeFromBottom(4);
    panels[3] = area;
    const auto inside = [this](size_t i) { return panels[i].reduced(10, 8).withTrimmedTop(16); };

    const auto grid = [this](juce::Rectangle<int> box, std::initializer_list<juce::Component*> items, int columns)
    {
        const int rows = (static_cast<int>(items.size()) + columns - 1) / columns;
        const int cw = box.getWidth() / columns, ch = box.getHeight() / rows;
        int i = 0;
        for (auto* c : items)
        {
            place(*c, juce::Rectangle<int>(box.getX() + (i % columns) * cw, box.getY() + (i / columns) * ch, cw, ch));
            ++i;
        }
    };

    auto a = inside(0);
    mode->setBounds(a.removeFromTop(24));
    grid(a, { split, pedalSplit, lowerChannel, pedalChannel, lowerOctave, pedalOctave }, 2);

    auto b = inside(1);
    auto pedals = b.removeFromRight(118);
    b.removeFromRight(16);
    auto top = b.removeFromTop(24);
    lowerVibrato->setBounds(top.removeFromRight(88));
    lowerModel->setBounds(top.withTrimmedRight(10));
    b.removeFromTop(8);
    place(*lowerLevel, b.removeFromRight(62));
    const int bw = b.getWidth() / 9;
    for (auto* s : lowerBars) place(*s, b.removeFromLeft(bw));
    pedalModel->setBounds(pedals.removeFromTop(24));
    pedals.removeFromTop(8);
    place(*pedalLevel, pedals.removeFromRight(62));
    const int pw = pedals.getWidth() / 2;
    for (auto* s : pedalBars) place(*s, pedals.removeFromLeft(pw));

    auto c = inside(2);
    cabinet->setBounds(c.removeFromTop(24));
    grid(c, { rotary[0], rotary[1], rotary[2], rotary[5], rotary[3], rotary[4] }, 2);

    auto d = inside(3);
    learnHint.setBounds(panels[3].reduced(10, 3).removeFromTop(18).withTrimmedLeft(120));
    auto side = d.removeFromRight(108).withTrimmedLeft(12);
    storeButton.setBounds(side.removeFromTop(24));
    side.removeFromTop(4);
    presetKeys->setBounds(side.removeFromTop(20));
    place(*presetKeyBase, side);
    const int rw = d.getWidth() / 4, rh = d.getHeight() / 3;
    for (int i = 0; i < NeoOrganDSP::Registrations::COUNT; ++i)
        registrationButtons[static_cast<size_t>(i)].setBounds(juce::Rectangle<int>(d.getX() + (i % 4) * rw, d.getY() + (i / 4) * rh, rw, rh).reduced(2));

    auto e = inside(4);
    auto row = e.removeFromTop(24);
    drawbarButton.setBounds(row.removeFromLeft(row.getWidth() / 2 - 3));
    tuningButton.setBounds(row.withTrimmedLeft(6));
    e.removeFromTop(4);
    const int cw = e.getWidth() / 5;
    place(*tune, e.removeFromLeft(cw));
    place(*transpose, e.removeFromLeft(cw));
    place(*bend, e.removeFromLeft(cw));
    mpe->setBounds(e.removeFromLeft(cw).withSizeKeepingCentre(64, 22));
    place(*mpeBend, e);
}
