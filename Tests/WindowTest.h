#pragma once

#include "PluginProcessor.h"
#include "UI/NeoOrganEditor.h"
#include <functional>
#include <iostream>

/** The window: every control in its place, and the pictures, typed values and preset mark work */
inline void testWindow(const std::function<void(bool, const char*)>& check)
{
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
    {
        std::cout << "  no display here: the window is not tested" << std::endl;
        return;
    }
    namespace P = NeoOrganParams;
    NeoOrganAudioProcessor processor;
    processor.prepareToPlay(48000.0, 512);
    auto& state = processor.getAPVTS();
    const auto value = [&](const juce::String& id) { return state.getRawParameterValue(id)->load(); };
    const auto set = [&](const juce::String& id, float v) { auto* p = state.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); };
    const auto wait = [](int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); };

    processor.editorWidth = 1500;
    std::unique_ptr<juce::AudioProcessorEditor> window(processor.createEditorIfNeeded());
    auto* editor = dynamic_cast<NeoOrganEditor*>(window.get());
    check(editor != nullptr && editor->getWidth() == 1500, "The window opens at the size it was left");
    if (editor == nullptr) return;
    window->addToDesktop(0);
    window->setVisible(true);

    std::function<juce::Component*(juce::Component&, const std::function<bool(juce::Component&)>&)> find = [&](juce::Component& c, const std::function<bool(juce::Component&)>& is) -> juce::Component*
    {
        for (auto* child : c.getChildren())
        {
            if (child->isVisible() && is(*child)) return child;
            if (child->isVisible()) if (auto* found = find(*child, is)) return found;
        }
        return nullptr;
    };
    const auto event = [](juce::Component& c, juce::Point<float> at, juce::Point<float> from, int clicks, int mods = 0)
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier | mods), 0, 0, 0, 0, 0, &c, &c, now, from, now, clicks, at != from);
    };
    const auto drag = [&](juce::Component& c, juce::Point<float> from, juce::Point<float> to)
    {
        c.mouseDown(event(c, from, from, 1));
        for (int i = 1; i <= 5; ++i) c.mouseDrag(event(c, from + (to - from) * (static_cast<float>(i) / 5.0f), from, 1));
        c.mouseUp(event(c, to, from, 1));
    };

    // Every page of every organ: controls inside their section and off each other
    bool inside = true, apart = true, helped = true;
    const std::function<void(juce::Component&)> look = [&](juce::Component& parent)
    {
        juce::Array<juce::Component*> controls;
        for (auto* c : parent.getChildren())
        {
            if (!c->isVisible()) continue;
            if (dynamic_cast<juce::Slider*>(c) || dynamic_cast<juce::Button*>(c) || dynamic_cast<juce::ComboBox*>(c))
            {
                controls.add(c);
                if (!parent.getLocalBounds().contains(c->getBounds()) || c->getBounds().isEmpty()) { inside = false; std::cout << "  outside: " << c->getTitle() << std::endl; }
                if (auto* tip = dynamic_cast<juce::TooltipClient*>(c); dynamic_cast<LearnClock::Listener*>(c) != nullptr && !tip->getTooltip().contains("\n")) { helped = false; std::cout << "  no help: " << c->getTitle() << std::endl; }
            }
            else look(*c);
        }
        for (int i = 0; i < controls.size(); ++i)
            for (int j = 0; j < i; ++j)
                if (controls[i]->getBounds().intersects(controls[j]->getBounds())) { apart = false; std::cout << "  overlap: " << controls[i]->getTitle() << " / " << controls[j]->getTitle() << std::endl; }
    };
    for (int model = 0; model < 5; ++model)
    {
        set(P::model, static_cast<float>(model));
        wait(30);
        for (int page = 0; page < 3; ++page) { editor->setActiveUpperPage(page); look(*editor); }
    }
    check(inside, "Controls stay in their section");
    check(apart, "Controls don't cover each other");
    check(helped, "Every control has a help text");

    // Neo Spectral is showing: its filter picture
    auto* filter = find(*editor, [](juce::Component& c) { return dynamic_cast<FilterView*>(&c) != nullptr; });
    check(filter != nullptr, "The filter has a picture");
    if (filter != nullptr)
    {
        const float cutoff = value(P::neoFilterCutoff), q = value(P::neoFilterReso);
        drag(*filter, { 200.0f, 40.0f }, { 120.0f, 20.0f });
        check(value(P::neoFilterCutoff) < cutoff * 0.5f && value(P::neoFilterReso) > q, "Dragging it moves cutoff and resonance");
    }
    {
        float worst = 0.0f;
        for (int mode = 0; mode < 4; ++mode)
            for (float q : { 0.7f, 2.0f, 8.0f })
                for (float hz : { 300.0f, 1000.0f, 3000.0f })
                {
                    NeoOrganDSP::StateVariableFilter f;
                    f.setParameters(1000.0f, q, 48000.0f);
                    float peak = 0.0f;
                    for (int i = 0; i < 48000; ++i)
                    {
                        float out[4]; // low, high, band, notch
                        f.process(std::sin(juce::MathConstants<float>::twoPi * hz * static_cast<float>(i % 48000) / 48000.0f), out[0], out[1], out[2], out[3]);
                        if (i > 24000) peak = juce::jmax(peak, std::abs(out[mode == 1 ? 2 : (mode == 2 ? 1 : mode)]));
                    }
                    worst = juce::jmax(worst, std::abs(juce::Decibels::gainToDecibels(juce::jmax(peak, 0.01f)) - juce::Decibels::gainToDecibels(juce::jmax(0.01f, FilterView::gain(mode, hz, 1000.0f, q)))));
                }
        check(worst < 0.5f, "The filter's picture shows what the filter does");
    }
    editor->setActiveUpperPage(0);
    auto* canvas = find(*editor, [](juce::Component& c) { return dynamic_cast<HarmonicCanvasComponent*>(&c) != nullptr; });
    const float column = static_cast<float>(canvas->getWidth() - 16) / 16.0f, mid = 8.0f + column * 4.5f;
    canvas->createComponentSnapshot(canvas->getLocalBounds());
    drag(*canvas, { mid, 260.0f }, { mid, 60.0f });
    check(value(P::getHarmonicParamIDs()[4]) > 5.0f, "A drawbar can be drawn");
    const auto footer = juce::Point<float>(mid, static_cast<float>(canvas->getHeight()) - 12.0f);
    canvas->mouseDown(event(*canvas, footer, footer, 1));
    canvas->mouseUp(event(*canvas, footer, footer, 1));
    auto* typing = dynamic_cast<juce::TextEditor*>(find(*canvas, [](juce::Component& c) { return dynamic_cast<juce::TextEditor*>(&c) != nullptr; }));
    check(typing != nullptr, "Clicking a level opens it for typing");
    if (typing != nullptr)
    {
        typing->setText("3.5", false);
        typing->onReturnKey();
        check(std::abs(value(P::getHarmonicParamIDs()[4]) - 3.5f) < 0.02f, "and sets the drawbar");
    }
    editor->setActiveUpperPage(1);
    auto* wave = find(*editor, [](juce::Component& c) { return dynamic_cast<juce::SettableTooltipClient*>(&c) != nullptr && dynamic_cast<juce::Button*>(&c) == nullptr && c.getTitle().isEmpty() && c.getWidth() < 80 && c.getHeight() > 50 && dynamic_cast<juce::Slider*>(&c) == nullptr; });
    if (wave != nullptr) drag(*wave, { 30.0f, 60.0f }, { 30.0f, 20.0f });
    check(wave != nullptr && value(P::getLfoDepthId(0)) > 0.2f && std::abs(value(P::getLfoRateId(0)) - 2.0f) < 0.01f, "Dragging a wave up sets its depth and leaves the speed alone");

    // Typed values, for every number in the plugin
    bool minus = true, back = true;
    for (auto* p : processor.getParameters())
        if (juce::RangedAudioParameter* f = dynamic_cast<juce::AudioParameterFloat*>(p))
            for (int i = 0; i <= 200; ++i)
            {
                const auto text = f->getText(static_cast<float>(i) / 200.0f, 32);
                if (text.startsWith("-0 ") || text.startsWith("-0%") || text.startsWith("-0.0 ")) minus = false;
                if (f->getText(f->getValueForText(text), 32) != text) { back = false; std::cout << "  " << f->paramID << ": " << text << " -> " << f->getText(f->getValueForText(text), 32) << std::endl; break; }
            }
    check(minus, "No value reads minus zero");
    check(back, "Every value reads back as it is written");

    // The preset's name, and whether its sound was changed
    auto& presets = processor.getPresetManager();
    presets.loadPreset(2);
    check(!presets.isEdited(), "A preset that was just loaded is unchanged");
    set(P::reverbMix, 0.77f);
    check(presets.isEdited(), "Turning a knob marks it");
    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    NeoOrganAudioProcessor other;
    other.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(other.getPresetManager().getCurrentPresetName() == presets.getCurrentPresetName() && other.getPresetManager().isEdited() && other.editorWidth == 1500,
          "A project keeps the preset's name, the mark and the window's size");
    window = nullptr;
}
