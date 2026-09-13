#include "DrawbarComponent.h"
#include "LookAndFeel.h"

DrawbarComponent::DrawbarComponent(juce::AudioProcessorValueTreeState& apvtsToUse, MidiLearnManager& midiLearnToUse)
    : apvts(apvtsToUse), midiLearn(midiLearnToUse)
{
    // Clean ASCII footages and standard Hammond color groupings
    drawbars[0] = { NeoOrganParams::drawbar16,  "16'",     "Sub-Octave", NeoOrganLookAndFeel::getDrawbarBrown() };
    drawbars[1] = { NeoOrganParams::drawbar513, "5 1/3'",  "Quint",      NeoOrganLookAndFeel::getDrawbarBrown() };
    drawbars[2] = { NeoOrganParams::drawbar8,   "8'",      "Principal",  NeoOrganLookAndFeel::getDrawbarWhite() };
    drawbars[3] = { NeoOrganParams::drawbar4,   "4'",      "Octave",     NeoOrganLookAndFeel::getDrawbarWhite() };
    drawbars[4] = { NeoOrganParams::drawbar223, "2 2/3'",  "Nazard",     NeoOrganLookAndFeel::getDrawbarBlack() };
    drawbars[5] = { NeoOrganParams::drawbar2,   "2'",      "Blockflote", NeoOrganLookAndFeel::getDrawbarWhite() };
    drawbars[6] = { NeoOrganParams::drawbar135, "1 3/5'",  "Tierce",     NeoOrganLookAndFeel::getDrawbarBlack() };
    drawbars[7] = { NeoOrganParams::drawbar113, "1 1/3'",  "Larigot",    NeoOrganLookAndFeel::getDrawbarBlack() };
    drawbars[8] = { NeoOrganParams::drawbar1,   "1'",      "Sifflote",   NeoOrganLookAndFeel::getDrawbarWhite() };

    updateDrawbarValuesFromAPVTS();
}

void DrawbarComponent::updateDrawbarValuesFromAPVTS()
{
    for (auto& d : drawbars)
    {
        if (auto* val = apvts.getRawParameterValue(d.paramId))
        {
            d.value = val->load();
        }
    }
}

void DrawbarComponent::resized()
{
    auto area = getLocalBounds().toFloat().reduced(8.0f, 4.0f);
    float headerH = 24.0f;
    float footerH = 26.0f;
    auto trackArea = area.withTrimmedTop(headerH).withTrimmedBottom(footerH);

    float drawbarW = trackArea.getWidth() / 9.0f;

    for (int i = 0; i < 9; ++i)
    {
        drawbars[i].bounds = juce::Rectangle<float>(
            trackArea.getX() + i * drawbarW + 2.0f,
            trackArea.getY(),
            drawbarW - 4.0f,
            trackArea.getHeight()
        );
    }
}

void DrawbarComponent::paint(juce::Graphics& g)
{
    updateDrawbarValuesFromAPVTS();

    auto area = getLocalBounds().toFloat();

    // 1. Console Housing (Brushed Dark Slate Chassis with recessed drawbar tray)
    juce::ColourGradient chassisGrad(juce::Colour(0xff222630), 0.0f, 0.0f,
                                     juce::Colour(0xff161920), 0.0f, area.getHeight(), false);
    g.setGradientFill(chassisGrad);
    g.fillRoundedRectangle(area, 6.0f);

    // Bezel border
    g.setColour(juce::Colour(0xff3f4656));
    g.drawRoundedRectangle(area, 6.0f, 1.5f);

    float headerH = 24.0f;
    float footerH = 26.0f;

    for (int i = 0; i < 9; ++i)
    {
        const auto& d = drawbars[i];
        auto b = d.bounds;

        // 2. Recessed Drawbar Slot Track
        float slotW = 12.0f;
        float slotX = b.getCentreX() - slotW * 0.5f;
        juce::Rectangle<float> slotRect(slotX, b.getY(), slotW, b.getHeight());

        // Inner shadow in slot
        g.setColour(juce::Colour(0xff090a0d));
        g.fillRoundedRectangle(slotRect, 4.0f);
        g.setColour(juce::Colour(0xff2c3240));
        g.drawRoundedRectangle(slotRect, 4.0f, 1.0f);

        // Engraved tick marks (steps 0 to 8)
        for (int step = 0; step <= 8; ++step)
        {
            float normY = static_cast<float>(step) / 8.0f;
            float tickY = b.getY() + normY * (b.getHeight() - 36.0f) + 18.0f;

            // Tick lines on both sides of slot
            g.setColour(juce::Colour(0xff4b5563));
            g.drawLine(slotX - 5.0f, tickY, slotX - 1.0f, tickY, 1.2f);
            g.drawLine(slotX + slotW + 1.0f, tickY, slotX + slotW + 5.0f, tickY, 1.2f);
        }

        // Drawbar handle geometry:
        // Value 0 = pushed all the way in (top)
        // Value 8 = pulled all the way out (bottom)
        float normVal = std::clamp(d.value / 8.0f, 0.0f, 1.0f);
        float handleH = 38.0f;
        float handleW = b.getWidth() - 4.0f;
        float handleX = b.getCentreX() - handleW * 0.5f;
        float handleY = b.getY() + normVal * (b.getHeight() - handleH);

        // 3. Chrome Shaft (Extends from top down to the handle)
        if (handleY > b.getY() + 2.0f)
        {
            float shaftW = 7.0f;
            float shaftX = b.getCentreX() - shaftW * 0.5f;
            float shaftH = handleY - b.getY();

            // Chrome gradient
            juce::ColourGradient chromeGrad(juce::Colour(0xff94a3b8), shaftX, 0.0f,
                                            juce::Colour(0xfff8fafc), shaftX + shaftW * 0.4f, 0.0f, false);
            g.setGradientFill(chromeGrad);
            g.fillRect(shaftX, b.getY(), shaftW, shaftH);

            // Shaft engraved number notches
            g.setColour(juce::Colour(0xff334155));
            for (int s = 1; s <= 8; ++s)
            {
                float sY = b.getY() + (static_cast<float>(s) / 8.0f) * (b.getHeight() - handleH);
                if (sY < handleY - 4.0f)
                {
                    g.drawLine(shaftX, sY, shaftX + shaftW, sY, 1.0f);
                }
            }
        }

        // 4. 3D Sculpted Drawbar Handle
        juce::Rectangle<float> handleRect(handleX, handleY, handleW, handleH);

        // Drop shadow below handle
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(handleRect.translated(0.0f, 3.0f), 5.0f);

        // Handle Base Body (Heavy ebony collar)
        juce::ColourGradient bodyGrad(juce::Colour(0xff2d3139), handleX, handleY,
                                     juce::Colour(0xff111317), handleX, handleY + handleH, false);
        g.setGradientFill(bodyGrad);
        g.fillRoundedRectangle(handleRect, 4.0f);

        // Colored Handle Tip (Top 42% of the handle)
        auto tipRect = handleRect.removeFromTop(handleH * 0.42f);
        juce::ColourGradient tipGrad(d.handleColor.brighter(0.2f), tipRect.getX(), tipRect.getY(),
                                     d.handleColor.darker(0.25f), tipRect.getX(), tipRect.getBottom(), false);
        g.setGradientFill(tipGrad);
        g.fillRoundedRectangle(tipRect, 3.5f);

        // Glossy highlight reflection on top edge of tip
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.drawLine(tipRect.getX() + 3.0f, tipRect.getY() + 1.0f, tipRect.getRight() - 3.0f, tipRect.getY() + 1.0f, 1.2f);

        // Handle rim bevel
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.drawRoundedRectangle(handleRect, 4.0f, 1.0f);

        // Value numeral stamped inside the tip (0 to 8)
        bool isLight = (d.handleColor == NeoOrganLookAndFeel::getDrawbarWhite());
        g.setColour(isLight ? juce::Colour(0xff0f172a) : juce::Colour(0xfff8fafc));
        g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
        int intVal = static_cast<int>(std::round(d.value));
        g.drawText(juce::String(intVal), tipRect.toNearestInt(), juce::Justification::centred, false);

        // Highlight border if MIDI learning this parameter
        if (midiLearn.isLearningParam(d.paramId))
        {
            g.setColour(NeoOrganLookAndFeel::getAccentCyan());
            g.drawRoundedRectangle(handleRect.expanded(2.0f), 5.0f, 2.0f);
        }

        // 5. Footage Label (Top Header) - Clean, high-legibility bold typography
        g.setColour(NeoOrganLookAndFeel::getAccentGold());
        g.setFont(juce::FontOptions(13.0f).withStyle("Bold"));
        juce::Rectangle<int> topLabel(static_cast<int>(b.getX()), 4, static_cast<int>(b.getWidth()), static_cast<int>(headerH));
        g.drawText(d.footage, topLabel, juce::Justification::centred, false);

        // 6. Harmonic Description (Bottom Footer)
        g.setColour(NeoOrganLookAndFeel::getTextSecondary());
        g.setFont(juce::FontOptions(10.0f));
        juce::Rectangle<int> botLabel(static_cast<int>(b.getX()), static_cast<int>(getHeight() - footerH),
                                      static_cast<int>(b.getWidth()), static_cast<int>(footerH));
        g.drawFittedText(d.harmonic, botLabel, juce::Justification::centredTop, 1);
    }
}

void DrawbarComponent::mouseDown(const juce::MouseEvent& e)
{
    activeDragIndex = -1;
    for (int i = 0; i < 9; ++i)
    {
        if (drawbars[i].bounds.contains(e.position))
        {
            activeDragIndex = i;
            if (e.mods.isRightButtonDown())
            {
                showContextMenu(i);
                return;
            }
            break;
        }
    }
    mouseDrag(e);
}

void DrawbarComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (activeDragIndex < 0 || activeDragIndex >= 9)
        return;

    auto& d = drawbars[activeDragIndex];
    float handleH = 38.0f;
    float trackH = d.bounds.getHeight() - handleH;
    if (trackH <= 0.0f) return;

    float relY = e.position.y - d.bounds.getY() - handleH * 0.5f;
    float norm = std::clamp(relY / trackH, 0.0f, 1.0f);
    float newVal = norm * 8.0f;

    if (auto* param = apvts.getParameter(d.paramId))
    {
        param->setValueNotifyingHost(param->convertTo0to1(newVal));
        d.value = newVal;
        repaint();
    }
}

void DrawbarComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    activeDragIndex = -1;
}

void DrawbarComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    for (int i = 0; i < 9; ++i)
    {
        if (drawbars[i].bounds.contains(e.position))
        {
            auto& d = drawbars[i];
            float delta = (wheel.deltaY > 0.0f) ? 1.0f : -1.0f; // Scroll up = pull out (louder)
            float newVal = std::clamp(d.value + delta, 0.0f, 8.0f);
            if (auto* param = apvts.getParameter(d.paramId))
            {
                param->setValueNotifyingHost(param->convertTo0to1(newVal));
                d.value = newVal;
                repaint();
            }
            break;
        }
    }
}

void DrawbarComponent::showContextMenu(int drawbarIndex)
{
    if (drawbarIndex < 0 || drawbarIndex >= 9) return;
    const auto& d = drawbars[drawbarIndex];

    juce::PopupMenu menu;
    menu.addSectionHeader(d.footage + " Drawbar (" + d.harmonic + ")");

    int cc = 0, ch = 0;
    bool hasMap = midiLearn.getMappingForParam(d.paramId, cc, ch);

    if (midiLearn.isLearningParam(d.paramId))
    {
        menu.addItem(juce::PopupMenu::Item("Cancel MIDI Learn").setAction([this]() {
            midiLearn.cancelLearning();
            repaint();
        }));
    }
    else
    {
        menu.addItem(juce::PopupMenu::Item("Learn MIDI CC").setAction([this, id = d.paramId]() {
            midiLearn.startLearning(id);
            repaint();
        }));
    }

    if (hasMap)
    {
        menu.addItem(juce::PopupMenu::Item("Unmap CC " + juce::String(cc)).setAction([this, id = d.paramId]() {
            midiLearn.removeMappingForParam(id);
            repaint();
        }));
    }

    menu.addSeparator();
    menu.addItem(juce::PopupMenu::Item("Set to 8 (Full)").setAction([this, id = d.paramId]() {
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(1.0f);
        repaint();
    }));
    menu.addItem(juce::PopupMenu::Item("Set to 0 (Silent)").setAction([this, id = d.paramId]() {
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(0.0f);
        repaint();
    }));

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this));
}
