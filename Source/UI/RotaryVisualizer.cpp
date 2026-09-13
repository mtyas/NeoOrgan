#include "RotaryVisualizer.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

RotaryVisualizer::RotaryVisualizer(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse)
{
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    startTimerHz(30);
}

RotaryVisualizer::~RotaryVisualizer()
{
    stopTimer();
}

void RotaryVisualizer::timerCallback()
{
    repaint();
}

void RotaryVisualizer::resized()
{
}

void RotaryVisualizer::mouseEnter(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    isHovered = true;
    repaint();
}

void RotaryVisualizer::mouseExit(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    isHovered = false;
    repaint();
}

void RotaryVisualizer::mouseDown(const juce::MouseEvent& e)
{
    dragStartPos = e.position;
    isDragging = false;

    auto& apvts = processor.getAPVTS();
    if (auto* sVal = apvts.getRawParameterValue(NeoOrganParams::rotarySpeed))
        dragStartMode = static_cast<int>(sVal->load());
    else
        dragStartMode = 1;

    if (auto* rVal = apvts.getRawParameterValue(NeoOrganParams::rotarySpeedRate))
        dragStartRate = rVal->load();
    else
        dragStartRate = 1.0f;

    repaint();
}

void RotaryVisualizer::mouseDrag(const juce::MouseEvent& e)
{
    float dy = dragStartPos.y - e.position.y;
    float dx = e.position.x - dragStartPos.x;

    if (!isDragging && std::hypot(dx, dy) > 3.0f)
    {
        isDragging = true;
    }

    if (isDragging)
    {
        updateSpeedFromDrag(dy, e.mods.isShiftDown());
        repaint();
    }
}

void RotaryVisualizer::mouseUp(const juce::MouseEvent& e)
{
    if (!isDragging)
    {
        if (e.mods.isPopupMenu())
        {
            // Right-click toggles Brake
            auto& apvts = processor.getAPVTS();
            if (auto* speedParam = apvts.getParameter(NeoOrganParams::rotarySpeed))
            {
                int cur = dragStartMode;
                int next = (cur == 0) ? 1 : 0;
                speedParam->setValueNotifyingHost(speedParam->convertTo0to1(static_cast<float>(next)));
            }
        }
        else
        {
            // Left-click cycles: Brake -> Chorale -> Tremolo -> Brake
            cycleSpeedMode();
        }
    }

    isDragging = false;
    repaint();
}

void RotaryVisualizer::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    juce::ignoreUnused(e);
    auto& apvts = processor.getAPVTS();
    auto* speedParam = apvts.getParameter(NeoOrganParams::rotarySpeed);
    auto* rateParam = apvts.getParameter(NeoOrganParams::rotarySpeedRate);
    if (!speedParam) return;

    int curMode = static_cast<int>(std::round(speedParam->convertFrom0to1(speedParam->getValue())));
    float curRate = rateParam ? rateParam->convertFrom0to1(rateParam->getValue()) : 1.0f;

    if (wheel.deltaY > 0.05f) // Scroll up = accelerate
    {
        if (curMode == 0)
        {
            speedParam->setValueNotifyingHost(speedParam->convertTo0to1(1.0f));
        }
        else if (curMode == 1)
        {
            speedParam->setValueNotifyingHost(speedParam->convertTo0to1(2.0f));
        }
        else if (curMode == 2 && rateParam != nullptr)
        {
            float nextRate = std::clamp(curRate + 0.1f, 0.5f, 2.5f);
            rateParam->setValueNotifyingHost(rateParam->convertTo0to1(nextRate));
        }
    }
    else if (wheel.deltaY < -0.05f) // Scroll down = decelerate
    {
        if (curMode == 2)
        {
            if (curRate > 1.1f && rateParam != nullptr)
            {
                float nextRate = std::clamp(curRate - 0.1f, 0.5f, 2.5f);
                rateParam->setValueNotifyingHost(rateParam->convertTo0to1(nextRate));
            }
            else
            {
                speedParam->setValueNotifyingHost(speedParam->convertTo0to1(1.0f));
            }
        }
        else if (curMode == 1)
        {
            speedParam->setValueNotifyingHost(speedParam->convertTo0to1(0.0f));
        }
    }
    repaint();
}

void RotaryVisualizer::updateSpeedFromDrag(float deltaY, bool isShift)
{
    auto& apvts = processor.getAPVTS();
    auto* speedParam = apvts.getParameter(NeoOrganParams::rotarySpeed);
    auto* rateParam = apvts.getParameter(NeoOrganParams::rotarySpeedRate);

    if (isShift)
    {
        // Shift + Drag: Fine adjust rate multiplier
        float newRate = std::clamp(dragStartRate + deltaY * 0.01f, 0.25f, 2.5f);
        if (rateParam != nullptr)
        {
            rateParam->setValueNotifyingHost(rateParam->convertTo0to1(newRate));
        }
        return;
    }

    // Standard Drag: Accelerate upwards, decelerate downwards
    int newMode = dragStartMode;
    float newRate = dragStartRate;

    if (dragStartMode == 0) // Started in Brake (Stop)
    {
        if (deltaY <= 6.0f)
        {
            newMode = 0;
            newRate = 1.0f;
        }
        else if (deltaY <= 45.0f)
        {
            newMode = 1; // Chorale
            newRate = std::clamp(1.0f + (deltaY - 25.0f) * 0.015f, 0.6f, 1.6f);
        }
        else
        {
            newMode = 2; // Tremolo
            newRate = std::clamp(1.0f + (deltaY - 55.0f) * 0.015f, 0.75f, 2.2f);
        }
    }
    else if (dragStartMode == 1) // Started in Chorale (Slow)
    {
        if (deltaY < -24.0f)
        {
            newMode = 0; // Brake
        }
        else if (deltaY <= 30.0f)
        {
            newMode = 1; // Chorale
            newRate = std::clamp(dragStartRate + deltaY * 0.015f, 0.5f, 1.8f);
        }
        else
        {
            newMode = 2; // Tremolo
            newRate = std::clamp(1.0f + (deltaY - 35.0f) * 0.015f, 0.75f, 2.2f);
        }
    }
    else // Started in Tremolo (Fast)
    {
        if (deltaY >= -24.0f)
        {
            newMode = 2; // Tremolo
            newRate = std::clamp(dragStartRate + deltaY * 0.015f, 0.75f, 2.5f);
        }
        else if (deltaY >= -55.0f)
        {
            newMode = 1; // Chorale
            newRate = 1.0f;
        }
        else
        {
            newMode = 0; // Brake
        }
    }

    if (speedParam != nullptr)
    {
        float normVal = speedParam->convertTo0to1(static_cast<float>(newMode));
        if (std::abs(speedParam->getValue() - normVal) > 0.01f)
            speedParam->setValueNotifyingHost(normVal);
    }
    if (rateParam != nullptr)
    {
        float normRate = rateParam->convertTo0to1(newRate);
        if (std::abs(rateParam->getValue() - normRate) > 0.005f)
            rateParam->setValueNotifyingHost(normRate);
    }
}

void RotaryVisualizer::cycleSpeedMode()
{
    auto& apvts = processor.getAPVTS();
    if (auto* speedParam = apvts.getParameter(NeoOrganParams::rotarySpeed))
    {
        int cur = dragStartMode;
        int next = (cur + 1) % 3; // 0 (Brake) -> 1 (Chorale) -> 2 (Tremolo) -> 0 (Brake)
        speedParam->beginChangeGesture();
        speedParam->setValueNotifyingHost(speedParam->convertTo0to1(static_cast<float>(next)));
        speedParam->endChangeGesture();
    }
}

void RotaryVisualizer::paint(juce::Graphics& g)
{
    auto& synth = processor.getSynth();
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);

    // 1. Background Card & Outer Glow
    g.setColour(NeoOrganLookAndFeel::getCardBackground());
    g.fillRoundedRectangle(bounds, 6.0f);

    if (isDragging)
    {
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.85f));
        g.drawRoundedRectangle(bounds, 6.0f, 1.5f);
    }
    else if (isHovered)
    {
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.45f));
        g.drawRoundedRectangle(bounds, 6.0f, 1.2f);
    }
    else
    {
        g.setColour(NeoOrganLookAndFeel::getBorderColour());
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
    }

    float hornAngle = synth.getRotaryHornAngle();
    float drumAngle = synth.getRotaryDrumAngle();
    float hornSpeed = synth.getRotaryHornSpeed();
    float drumSpeed = synth.getRotaryDrumSpeed();

    auto& apvts = processor.getAPVTS();
    int curSpeedMode = 1;
    if (auto* p = apvts.getRawParameterValue(NeoOrganParams::rotarySpeed))
        curSpeedMode = static_cast<int>(p->load());

    float curRate = 1.0f;
    if (auto* p = apvts.getRawParameterValue(NeoOrganParams::rotarySpeedRate))
        curRate = p->load();

    // Area setup (leaving 10px on the right for the speed level gauge)
    auto contentArea = bounds.withTrimmedRight(11.0f);
    auto gaugeArea = bounds.removeFromRight(10.0f).reduced(2.0f, 4.0f);

    auto topHalf = contentArea.removeFromTop(contentArea.getHeight() * 0.5f);
    auto bottomHalf = contentArea;

    // --- 2. Horn Visualizer (Top Chamber) ---
    auto hornCenter = topHalf.getCentre();
    float hornRadius = juce::jmin(topHalf.getWidth(), topHalf.getHeight()) * 0.36f;

    // Outer circular acoustic chamber
    g.setColour(NeoOrganLookAndFeel::getDarkBackground());
    g.fillEllipse(hornCenter.x - hornRadius, hornCenter.y - hornRadius, hornRadius * 2.0f, hornRadius * 2.0f);
    g.setColour(NeoOrganLookAndFeel::getBorderColour().withAlpha(0.6f));
    g.drawEllipse(hornCenter.x - hornRadius, hornCenter.y - hornRadius, hornRadius * 2.0f, hornRadius * 2.0f, 1.0f);

    // Motion blur trail for fast rotation
    if (hornSpeed > 2.0f)
    {
        juce::Path trailPath;
        float trailRadius = hornRadius * 0.78f;
        trailPath.addCentredArc(hornCenter.x, hornCenter.y, trailRadius, trailRadius, 0.0f,
                                hornAngle - 0.9f, hornAngle, true);
        g.setColour(NeoOrganLookAndFeel::getAccentGold().withAlpha(0.28f));
        g.strokePath(trailPath, juce::PathStrokeType(hornRadius * 0.3f));
    }

    // Rotating horn structure (opposing dual horns)
    juce::Path hornPath;
    float hornArmLen = hornRadius * 0.86f;
    float hornBellW = 8.5f;

    // Active horn with flared bell
    hornPath.startNewSubPath(0.0f, 0.0f);
    hornPath.lineTo(hornArmLen * 0.65f, -hornBellW * 0.3f);
    hornPath.lineTo(hornArmLen, -hornBellW * 0.5f);
    hornPath.lineTo(hornArmLen, hornBellW * 0.5f);
    hornPath.lineTo(hornArmLen * 0.65f, hornBellW * 0.3f);
    hornPath.closeSubPath();

    // Counterweight dummy horn
    hornPath.startNewSubPath(0.0f, 0.0f);
    hornPath.lineTo(-hornArmLen * 0.55f, -hornBellW * 0.25f);
    hornPath.lineTo(-hornArmLen * 0.55f, hornBellW * 0.25f);
    hornPath.closeSubPath();

    hornPath.applyTransform(juce::AffineTransform::rotation(hornAngle).translated(hornCenter.x, hornCenter.y));
    g.setColour(NeoOrganLookAndFeel::getAccentGold().withAlpha(0.92f));
    g.fillPath(hornPath);

    // Center pivot hub
    g.setColour(NeoOrganLookAndFeel::getTextPrimary());
    g.fillEllipse(hornCenter.x - 3.5f, hornCenter.y - 3.5f, 7.0f, 7.0f);
    g.setColour(NeoOrganLookAndFeel::getDarkBackground());
    g.fillEllipse(hornCenter.x - 1.5f, hornCenter.y - 1.5f, 3.0f, 3.0f);

    // Horn RPM text
    int hornRpm = static_cast<int>(std::round(hornSpeed * 60.0f));
    g.setFont(juce::FontOptions(9.0f));
    g.setColour(NeoOrganLookAndFeel::getTextSecondary());
    g.drawText("HORN: " + juce::String(hornRpm) + " RPM", topHalf.toNearestInt().withTrimmedTop(2), juce::Justification::centredTop, false);

    // --- 3. Drum Visualizer (Bottom Chamber) ---
    auto drumCenter = bottomHalf.getCentre();
    float drumRadius = juce::jmin(bottomHalf.getWidth(), bottomHalf.getHeight()) * 0.36f;

    g.setColour(NeoOrganLookAndFeel::getDarkBackground());
    g.fillEllipse(drumCenter.x - drumRadius, drumCenter.y - drumRadius, drumRadius * 2.0f, drumRadius * 2.0f);
    g.setColour(NeoOrganLookAndFeel::getBorderColour().withAlpha(0.6f));
    g.drawEllipse(drumCenter.x - drumRadius, drumCenter.y - drumRadius, drumRadius * 2.0f, drumRadius * 2.0f, 1.0f);

    // Drum motion blur
    if (drumSpeed > 2.0f)
    {
        juce::Path drumTrail;
        float dTrailR = drumRadius * 0.75f;
        drumTrail.addCentredArc(drumCenter.x, drumCenter.y, dTrailR, dTrailR, 0.0f,
                                drumAngle - 0.8f, drumAngle, true);
        g.setColour(juce::Colour(0xffa16207).withAlpha(0.32f));
        g.strokePath(drumTrail, juce::PathStrokeType(drumRadius * 0.4f));
    }

    // Rotating drum wooden scoop / reflector
    juce::Path drumPath;
    drumPath.addPieSegment(drumCenter.x - drumRadius + 2.0f, drumCenter.y - drumRadius + 2.0f,
                           (drumRadius - 2.0f) * 2.0f, (drumRadius - 2.0f) * 2.0f,
                           drumAngle - 0.58f, drumAngle + 0.58f, 0.38f);
    g.setColour(juce::Colour(0xffb45309).withAlpha(0.88f));
    g.fillPath(drumPath);

    // Center pivot for drum
    g.setColour(NeoOrganLookAndFeel::getTextSecondary());
    g.fillEllipse(drumCenter.x - 2.5f, drumCenter.y - 2.5f, 5.0f, 5.0f);

    // Drum RPM text
    int drumRpm = static_cast<int>(std::round(drumSpeed * 60.0f));
    g.setFont(juce::FontOptions(9.0f));
    g.setColour(NeoOrganLookAndFeel::getTextSecondary());
    g.drawText("DRUM: " + juce::String(drumRpm) + " RPM", bottomHalf.toNearestInt().withTrimmedTop(2), juce::Justification::centredTop, false);

    // --- 4. Vertical Speed Gauge on Right Edge ---
    g.setColour(NeoOrganLookAndFeel::getDarkBackground().darker(0.3f));
    g.fillRoundedRectangle(gaugeArea, 2.0f);
    g.setColour(NeoOrganLookAndFeel::getBorderColour().withAlpha(0.5f));
    g.drawRoundedRectangle(gaugeArea, 2.0f, 0.8f);

    // Speed ratio calculation (0.0 = Brake, 0.35 = Chorale 1x, 0.85 = Tremolo 1x, 1.0 = Boosted Tremolo)
    float speedRatio = 0.0f;
    if (curSpeedMode == 1) // Chorale
        speedRatio = 0.25f + (curRate - 0.5f) * 0.2f;
    else if (curSpeedMode == 2) // Tremolo
        speedRatio = 0.65f + (curRate - 0.75f) * 0.22f;
    speedRatio = std::clamp(speedRatio, 0.0f, 1.0f);

    float fillH = gaugeArea.getHeight() * speedRatio;
    auto fillArea = gaugeArea.removeFromBottom(fillH);
    juce::Colour fillColour = (curSpeedMode == 0) ? juce::Colour(0xff64748b)
                            : (curSpeedMode == 1) ? NeoOrganLookAndFeel::getAccentCyan()
                                                  : NeoOrganLookAndFeel::getAccentGold();
    g.setColour(fillColour.withAlpha(0.85f));
    g.fillRoundedRectangle(fillArea, 2.0f);

    // --- 5. Interactive HUD / Drag Overlay ---
    if (isDragging)
    {
        // Dark translucent scrim
        auto scrim = bounds.reduced(3.0f);
        g.setColour(NeoOrganLookAndFeel::getDarkBackground().withAlpha(0.88f));
        g.fillRoundedRectangle(scrim, 5.0f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.6f));
        g.drawRoundedRectangle(scrim, 5.0f, 1.0f);

        // Center HUD
        g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
        g.setColour(NeoOrganLookAndFeel::getAccentCyan());
        g.drawText(juce::String::charToString(0x25B2) + " FASTER", scrim.removeFromTop(scrim.getHeight() * 0.3f).toNearestInt(),
                   juce::Justification::centred, false);

        juce::String modeName;
        juce::Colour modeCol;
        if (curSpeedMode == 0)
        {
            modeName = "BRAKE (STOP)";
            modeCol = juce::Colour(0xfff87171);
        }
        else if (curSpeedMode == 1)
        {
            modeName = "CHORALE " + juce::String(curRate, 2) + "x";
            modeCol = NeoOrganLookAndFeel::getAccentCyan();
        }
        else
        {
            modeName = "TREMOLO " + juce::String(curRate, 2) + "x";
            modeCol = NeoOrganLookAndFeel::getAccentGold();
        }

        g.setColour(modeCol);
        g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
        g.drawText(modeName, scrim.removeFromTop(scrim.getHeight() * 0.55f).toNearestInt(),
                   juce::Justification::centred, false);

        g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
        g.setColour(NeoOrganLookAndFeel::getTextSecondary());
        g.drawText(juce::String::charToString(0x25BC) + " SLOWER", scrim.toNearestInt(),
                   juce::Justification::centred, false);
    }
    else if (isHovered)
    {
        // Subtle hint when hovering
        g.setColour(NeoOrganLookAndFeel::getDarkBackground().withAlpha(0.75f));
        auto hintArea = bounds.removeFromBottom(14.0f).reduced(2.0f, 0.0f);
        g.fillRoundedRectangle(hintArea, 3.0f);
        g.setFont(juce::FontOptions(8.5f));
        g.setColour(NeoOrganLookAndFeel::getAccentCyan());
        g.drawText("CLICK: Cycle | DRAG: Speed", hintArea.toNearestInt(), juce::Justification::centred, false);
    }
    else
    {
        // Mode badge indicator at bottom
        juce::String badge;
        juce::Colour bCol;
        if (curSpeedMode == 0)
        {
            badge = "BRAKE";
            bCol = juce::Colour(0xff94a3b8);
        }
        else if (curSpeedMode == 1)
        {
            badge = (std::abs(curRate - 1.0f) > 0.04f) ? ("CHORALE " + juce::String(curRate, 1) + "x") : "CHORALE";
            bCol = NeoOrganLookAndFeel::getAccentCyan();
        }
        else
        {
            badge = (std::abs(curRate - 1.0f) > 0.04f) ? ("TREMOLO " + juce::String(curRate, 1) + "x") : "TREMOLO";
            bCol = NeoOrganLookAndFeel::getAccentGold();
        }

        auto badgeArea = bounds.removeFromBottom(12.0f);
        g.setFont(juce::FontOptions(8.5f).withStyle("Bold"));
        g.setColour(bCol.withAlpha(0.9f));
        g.drawText("[" + badge + "]", badgeArea.toNearestInt(), juce::Justification::centred, false);
    }
}
