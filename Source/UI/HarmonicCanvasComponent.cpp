#include "HarmonicCanvasComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

HarmonicCanvasComponent::HarmonicCanvasComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse), apvts(processorToUse.getAPVTS())
{
    const auto& ids = NeoOrganParams::getHarmonicParamIDs();
    const auto& footages = NeoOrganParams::getHarmonicFootages();
    const auto& ratios = NeoOrganParams::getHarmonicRatios();

    static const juce::String ratioTexts[16] = {
        "0.5x", "0.75x", "1.5x", "1.0x",
        "2.0x", "2.5x", "3.0x", "4.0x",
        "5.0x", "6.0x", "7.0x", "8.0x",
        "9.0x", "10x", "12x", "16x"
    };

    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        harmonics[i].paramId = ids[i];
        harmonics[i].depthParamId = NeoOrganParams::getLfoDepthId(i);
        harmonics[i].footage = footages[i];
        harmonics[i].ratio = ratios[i];
        harmonics[i].ratioText = ratioTexts[i];
        harmonics[i].value = 0.0f;
        harmonics[i].lfoDepth = 0.0f;
    }

    // Setup Quick Contour Shape Buttons (using clean ASCII typography)
    contourButtons.push_back({ "Sine (8')", {}, [this]() { applyContourSine(); } });
    contourButtons.push_back({ "Classic 888", {}, [this]() { applyContourClassic888(); } });
    contourButtons.push_back({ "Full Plenum", {}, [this]() { applyContourPlenum(); } });
    contourButtons.push_back({ "Odd / Hollow", {}, [this]() { applyContourOddHollow(); } });
    contourButtons.push_back({ "Bell Shimmer", {}, [this]() { applyContourBellShimmer(); } });
    contourButtons.push_back({ "Saw Slope", {}, [this]() { applyContourSlope(); } });
    contourButtons.push_back({ "Smooth", {}, [this]() { applySmoothCurve(); } });
    contourButtons.push_back({ "Random", {}, [this]() { applyRandomContour(); } });
    contourButtons.push_back({ "Clear All", {}, [this]() { applyContourClear(); } });

    updateValuesFromAPVTS();

    setTooltip("Draw the drawbars, or drag one. Click a number to type a level. Shift-drag, or the blue handle, sets how far the drawbar's LFO moves it. Double-click to reset, right-click for more.");

    // 40 Hz GUI animation and MIDI controller synchronization timer
    startTimerHz(40);
}

HarmonicCanvasComponent::~HarmonicCanvasComponent()
{
    stopTimer();
}

void HarmonicCanvasComponent::timerCallback()
{
    if (!isShowing()) return;
    bool needRepaint = false;
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        // 1. Sync drawbar changes from MIDI Learn or DAW automation
        if (auto* val = apvts.getRawParameterValue(harmonics[i].paramId))
        {
            float v = val->load();
            if (activeDragColumn != i && std::abs(v - harmonics[i].value) > 0.005f)
            {
                harmonics[i].value = v;
                needRepaint = true;
            }
        }

        // 2. Sync LFO depth changes
        if (auto* dVal = apvts.getRawParameterValue(harmonics[i].depthParamId))
        {
            float d = dVal->load();
            if (!isDraggingDepth || depthDragHarmonic != i)
            {
                if (std::abs(d - harmonics[i].lfoDepth) > 0.005f)
                {
                    harmonics[i].lfoDepth = d;
                    needRepaint = true;
                }
            }
        }
    }

    // Continually animate live LFO cues if any LFO depth is active
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        if (harmonics[i].lfoDepth > 0.005f)
        {
            needRepaint = true;
            break;
        }
    }

    if (needRepaint)
        repaint();
}

void HarmonicCanvasComponent::updateValuesFromAPVTS()
{
    for (auto& h : harmonics)
    {
        if (auto* val = apvts.getRawParameterValue(h.paramId))
            h.value = val->load();
        if (auto* dVal = apvts.getRawParameterValue(h.depthParamId))
            h.lfoDepth = dVal->load();
    }
}

void HarmonicCanvasComponent::setHarmonicValue(int index, float val, bool notifyHost)
{
    if (index < 0 || index >= NUM_HARMONICS) return;

    val = std::clamp(val, 0.0f, 8.0f);
    harmonics[index].value = val;

    if (notifyHost)
    {
        if (auto* param = apvts.getParameter(harmonics[index].paramId))
        {
            param->setValueNotifyingHost(param->convertTo0to1(val));
        }
    }
}

void HarmonicCanvasComponent::applyContourSine()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
        setHarmonicValue(i, (i == 3) ? 8.0f : 0.0f);
    repaint();
}

void HarmonicCanvasComponent::applyContourClassic888()
{
    // Authentic 88 8000 000 jazz blues setting
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        if (i == 0 || i == 2 || i == 3)
            setHarmonicValue(i, 8.0f);
        else
            setHarmonicValue(i, 0.0f);
    }
    repaint();
}

void HarmonicCanvasComponent::applyContourPlenum()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
        setHarmonicValue(i, 8.0f);
    repaint();
}

void HarmonicCanvasComponent::applyContourOddHollow()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        if (i % 2 == 0)
            setHarmonicValue(i, std::max(0.0f, 8.0f - (i * 0.4f)));
        else
            setHarmonicValue(i, 0.0f);
    }
    repaint();
}

void HarmonicCanvasComponent::applyContourBellShimmer()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        float val = 2.0f;
        if (i == 3) val = 7.0f; // 8'
        if (i == 6) val = 6.0f; // 2 2/3'
        if (i == 8) val = 5.5f; // 1 3/5'
        if (i == 11) val = 7.0f; // 1'
        if (i >= 12) val = 6.5f; // Upper shimmer
        setHarmonicValue(i, val);
    }
    repaint();
}

void HarmonicCanvasComponent::applyContourSlope()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        float val = 8.0f / (1.0f + i * 0.45f);
        setHarmonicValue(i, std::round(val * 10.0f) / 10.0f);
    }
    repaint();
}

void HarmonicCanvasComponent::applyContourClear()
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
        setHarmonicValue(i, 0.0f);
    repaint();
}

void HarmonicCanvasComponent::applySmoothCurve()
{
    std::array<float, NUM_HARMONICS> smoothed;
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        float prev = (i > 0) ? harmonics[i - 1].value : harmonics[i].value;
        float curr = harmonics[i].value;
        float next = (i < NUM_HARMONICS - 1) ? harmonics[i + 1].value : harmonics[i].value;
        smoothed[i] = (prev + 2.0f * curr + next) / 4.0f;
    }
    for (int i = 0; i < NUM_HARMONICS; ++i)
        setHarmonicValue(i, std::round(smoothed[i] * 10.0f) / 10.0f);
    repaint();
}

void HarmonicCanvasComponent::applyRandomContour()
{
    auto& r = juce::Random::getSystemRandom();
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        float val = std::round(r.nextFloat() * 8.0f * 2.0f) / 2.0f;
        setHarmonicValue(i, val);
    }
    repaint();
}

void HarmonicCanvasComponent::resized()
{
    auto area = getLocalBounds().toFloat();

    // 1. Preset shape button bar at top (26px)
    auto topBar = area.reduced(8.0f, 0.0f).withTrimmedTop(6.0f).removeFromTop(22.0f);
    int numBtns = static_cast<int>(contourButtons.size());
    float btnW = topBar.getWidth() / static_cast<float>(numBtns);

    for (int b = 0; b < numBtns; ++b)
    {
        contourButtons[b].bounds = juce::Rectangle<float>(
            topBar.getX() + b * btnW + 1.0f,
            topBar.getY(),
            btnW - 2.0f,
            topBar.getHeight()
        );
    }

    // 2. Footer labels below
    area.removeFromTop(32.0f);
    area.removeFromBottom(48.0f);

    // 3. Central Drawing Canvas area: split into 16 harmonic columns
    auto canvasArea = area.reduced(8.0f, 0.0f);
    float colW = canvasArea.getWidth() / static_cast<float>(NUM_HARMONICS);

    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        harmonics[i].columnBounds = juce::Rectangle<float>(
            canvasArea.getX() + i * colW,
            canvasArea.getY(),
            colW,
            canvasArea.getHeight()
        );
    }
}

void HarmonicCanvasComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(NeoOrganLookAndFeel::getPanelBackground());
    g.fillRoundedRectangle(bounds.reduced(0.5f), 6.0f);
    g.setColour(NeoOrganLookAndFeel::getBorderColour());
    g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);

    // 1. Draw Preset Toolbar
    for (int b = 0; b < static_cast<int>(contourButtons.size()); ++b)
    {
        const auto& btn = contourButtons[b];
        bool isHov = (b == hoveredButtonIndex);

        juce::Colour btnCol = isHov ? NeoOrganLookAndFeel::getCardBackground().brighter(0.1f) : NeoOrganLookAndFeel::getCardBackground();
        g.setColour(btnCol);
        g.fillRoundedRectangle(btn.bounds, 3.0f);

        g.setColour(isHov ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.7f) : NeoOrganLookAndFeel::getBorderColour());
        g.drawRoundedRectangle(btn.bounds, 3.0f, 1.0f);

        g.setColour(isHov ? NeoOrganLookAndFeel::getTextPrimary() : NeoOrganLookAndFeel::getTextSecondary());
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(btn.label, btn.bounds, juce::Justification::centred, false);
    }

    // 2. Canvas Background & Grid
    if (harmonics[0].columnBounds.isEmpty())
        return;

    auto canvasRect = juce::Rectangle<float>(
        harmonics[0].columnBounds.getX(),
        harmonics[0].columnBounds.getY(),
        harmonics[NUM_HARMONICS - 1].columnBounds.getRight() - harmonics[0].columnBounds.getX(),
        harmonics[0].columnBounds.getHeight()
    );

    g.setColour(NeoOrganLookAndFeel::getWell());
    g.fillRect(canvasRect);

    // Grid Guidelines (Levels 8, 6, 4, 2, 0)
    for (int step = 0; step <= 8; step += 2)
    {
        float normY = 1.0f - static_cast<float>(step) / 8.0f;
        float y = canvasRect.getY() + normY * (canvasRect.getHeight() - 16.0f) + 8.0f;

        g.setColour(juce::Colour(0xff212326));
        g.drawHorizontalLine(static_cast<int>(y), canvasRect.getX(), canvasRect.getRight());

        g.setColour(NeoOrganLookAndFeel::getTextMuted());
        g.setFont(juce::FontOptions(9.5f));
        g.drawText(juce::String(step), static_cast<int>(canvasRect.getX() + 4), static_cast<int>(y - 8), 18, 16, juce::Justification::centredLeft, false);
    }

    float colTopY = canvasRect.getY() + 8.0f;
    float colBottomY = canvasRect.getBottom() - 8.0f;
    float colSpanH = colBottomY - colTopY;

    // Calculate node coordinates for all 16 harmonics
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        auto& h = harmonics[i];
        float normVal = std::clamp(h.value / 8.0f, 0.0f, 1.0f);
        float nodeX = h.columnBounds.getCentreX();
        float nodeY = colBottomY - normVal * colSpanH;
        h.nodePos = juce::Point<float>(nodeX, nodeY);
    }

    const auto& lfoMatrix = processor.getSynth().getLfoMatrix();

    // Draw Column Track Lines and Filled Level Bars
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        const auto& h = harmonics[i];
        bool isHov = (i == hoveredIndex);
        float barW = h.columnBounds.getWidth() * 0.65f;
        float barX = h.columnBounds.getCentreX() - barW * 0.5f;

        if (isHov)
        {
            g.setColour(juce::Colours::white.withAlpha(0.04f));
            g.fillRect(h.columnBounds);
        }

        // Slot track line
        g.setColour(juce::Colour(0xff1c1e21));
        g.drawLine(h.columnBounds.getCentreX(), colTopY, h.columnBounds.getCentreX(), colBottomY, 1.5f);

        // Filled level bar up to current drawn node height
        if (h.value > 0.05f)
        {
            float fillH = colBottomY - h.nodePos.y;
            juce::Rectangle<float> barRect(barX, h.nodePos.y, barW, fillH);

            juce::Colour botColor = NeoOrganLookAndFeel::getAccentGold().withAlpha(0.12f);
            juce::Colour topColor = NeoOrganLookAndFeel::getAccentGold().withAlpha(0.42f);

            juce::ColourGradient barGrad(topColor, barX, h.nodePos.y, botColor, barX, colBottomY, false);
            g.setGradientFill(barGrad);
            g.fillRoundedRectangle(barRect, 3.0f);

            g.setColour(NeoOrganLookAndFeel::getAccentGold().withAlpha(0.35f));
            g.drawRoundedRectangle(barRect, 3.0f, 0.8f);
        }
    }

    // Radiant Spline Fill & Stroke across the 16 Drawn Nodes
    juce::Path curvePath;
    curvePath.startNewSubPath(harmonics[0].nodePos);

    for (int i = 0; i < NUM_HARMONICS - 1; ++i)
    {
        auto p0 = harmonics[i].nodePos;
        auto p1 = harmonics[i + 1].nodePos;
        float dx = (p1.x - p0.x) * 0.5f;
        curvePath.cubicTo(p0.x + dx, p0.y, p1.x - dx, p1.y, p1.x, p1.y);
    }

    juce::Path fillPath = curvePath;
    fillPath.lineTo(harmonics[NUM_HARMONICS - 1].nodePos.x, colBottomY);
    fillPath.lineTo(harmonics[0].nodePos.x, colBottomY);
    fillPath.closeSubPath();

    juce::ColourGradient areaGrad(NeoOrganLookAndFeel::getAccentGold().withAlpha(0.10f), 0.0f, colTopY,
                                 NeoOrganLookAndFeel::getAccentGold().withAlpha(0.02f), 0.0f, colBottomY, false);
    g.setGradientFill(areaGrad);
    g.fillPath(fillPath);

    g.setColour(NeoOrganLookAndFeel::getAccentGold());
    g.strokePath(curvePath, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Draw LFO Visual Cues, Depth Range Brackets, and Live Oscillating Markers
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        auto& h = harmonics[i];
        float depth = h.lfoDepth;
        float mod = lfoMatrix.getOutput(i); // -1.0 to +1.0

        float nodeX = h.nodePos.x;
        float nodeY = h.nodePos.y;

        if (depth > 0.005f)
        {
            // Calculate modulation extent in pixels: full depth (1.0) spans up to full column height
            float deltaY = depth * colSpanH;
            float topBracketY = std::max(colTopY, nodeY - deltaY);
            float botBracketY = std::min(colBottomY, nodeY + deltaY);

            // Shaded vertical depth excursion zone
            juce::Rectangle<float> depthZone(nodeX - 7.0f, topBracketY, 14.0f, botBracketY - topBracketY);
            g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.18f));
            g.fillRoundedRectangle(depthZone, 2.0f);

            // Depth limit brackets (Upper & Lower)
            g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.85f));
            g.drawHorizontalLine(static_cast<int>(topBracketY), nodeX - 9.0f, nodeX + 9.0f);
            g.drawHorizontalLine(static_cast<int>(botBracketY), nodeX - 9.0f, nodeX + 9.0f);

            // Interactive Draggable Depth Wing Handle (at upper limit)
            h.depthHandleBounds = juce::Rectangle<float>(nodeX - 9.0f, topBracketY - 4.0f, 18.0f, 8.0f);
            g.setColour(NeoOrganLookAndFeel::getAccentCyan());
            g.fillRoundedRectangle(h.depthHandleBounds, 2.0f);
            

            // Live Oscillating LFO Modulation Orb: exact match with DSP drawbar modulation
            // Stays at 0.0 as long as mod <= 0 when drawbar is at 0; stays at 8.0 as long as mod >= 0 when drawbar is at 8
            float liveVal = std::clamp(h.value + mod * depth * 8.0f, 0.0f, 8.0f);
            float liveY = colBottomY - (liveVal / 8.0f) * colSpanH;
            h.liveCuePos = juce::Point<float>(nodeX, liveY);

            // Connector beam from drawn node to live orb
            if (std::abs(liveY - nodeY) > 1.0f)
            {
                g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.45f));
                g.drawLine(nodeX, nodeY, nodeX, liveY, 1.2f);
            }

            // Pulsing live orb halo
            g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.65f));
            g.fillEllipse(nodeX - 6.5f, liveY - 6.5f, 13.0f, 13.0f);

            // Bright core
            g.setColour(juce::Colours::white);
            g.fillEllipse(nodeX - 3.0f, liveY - 3.0f, 6.0f, 6.0f);
        }
        else
        {
            // Subtle ghost handle when hovering so user can drag to add LFO depth
            h.depthHandleBounds = juce::Rectangle<float>(nodeX - 15.0f, nodeY - 21.0f, 30.0f, 12.0f);
            if (i == hoveredIndex)
            {
                g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.4f));
                g.drawRoundedRectangle(h.depthHandleBounds, 2.0f, 1.0f);
                g.setColour(NeoOrganLookAndFeel::getAccentCyan().withAlpha(0.7f));
                g.setFont(juce::FontOptions(9.0f));
                g.drawText("+LFO", h.depthHandleBounds, juce::Justification::centred, false);
            }
        }
    }

    // Draw Drawn Base Control Nodes (Gold Discs)
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        const auto& h = harmonics[i];
        bool isHov = (i == hoveredIndex);
        float radius = isHov ? 6.5f : 5.0f;

        // Outer glow halo
        g.setColour(NeoOrganLookAndFeel::getAccentGold().withAlpha(isHov ? 0.6f : 0.35f));
        g.fillEllipse(h.nodePos.x - radius - 2.5f, h.nodePos.y - radius - 2.5f, (radius + 2.5f) * 2.0f, (radius + 2.5f) * 2.0f);

        // Node disc
        juce::ColourGradient nodeGrad(NeoOrganLookAndFeel::getTextPrimary(), h.nodePos.x - 1.0f, h.nodePos.y - 1.0f,
                                      NeoOrganLookAndFeel::getAccentGold(), h.nodePos.x + radius, h.nodePos.y + radius, true);
        g.setGradientFill(nodeGrad);
        g.fillEllipse(h.nodePos.x - radius, h.nodePos.y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(NeoOrganLookAndFeel::getDarkBackground());
        g.drawEllipse(h.nodePos.x - radius, h.nodePos.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

        if (processor.getMidiLearn().isLearningParam(h.paramId))
        {
            g.setColour(NeoOrganLookAndFeel::getAccentCyan());
            g.drawEllipse(h.nodePos.x - radius - 4.0f, h.nodePos.y - radius - 4.0f, (radius + 4.0f) * 2.0f, (radius + 4.0f) * 2.0f, 2.0f);
        }
    }

    // Below each column: footage, how many times the note's frequency it sounds, and the level (blue: LFO depth)
    const int footerY = juce::roundToInt(canvasRect.getBottom()) + 4;
    footerTop = canvasRect.getBottom();
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        const auto& h = harmonics[static_cast<size_t>(i)];
        const auto cell = h.columnBounds.toNearestInt().withY(footerY);
        g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
        g.setColour(i == hoveredIndex ? NeoOrganLookAndFeel::getAccentGold() : NeoOrganLookAndFeel::getTextPrimary());
        g.drawText(h.footage, cell.withHeight(14), juce::Justification::centred, false);
        g.setFont(juce::FontOptions(10.0f));
        g.setColour(NeoOrganLookAndFeel::getTextMuted());
        g.drawText(h.ratioText, cell.withHeight(12).translated(0, 14), juce::Justification::centred, false);
        const auto last = cell.withHeight(14).translated(0, 26);
        const bool moving = h.lfoDepth > 0.005f;
        g.setFont(juce::FontOptions(11.5f).withStyle("Bold"));
        g.setColour(h.value > 0.05f ? NeoOrganLookAndFeel::getAccentGold() : NeoOrganLookAndFeel::getTextMuted());
        g.drawText(juce::String(h.value, 1), moving ? last.withWidth(last.getWidth() / 2 - 3) : last, moving ? juce::Justification::centredRight : juce::Justification::centred, false);
        if (moving)
        {
            g.setColour(NeoOrganLookAndFeel::getAccentCyan());
            g.setFont(juce::FontOptions(10.5f));
            g.drawText(juce::String(juce::roundToInt(h.lfoDepth * 100.0f)) + "%", last.withTrimmedLeft(last.getWidth() / 2 + 3), juce::Justification::centredLeft, false);
        }
    }

    // Dynamic Floating Tooltip while dragging LFO depth
    if (isDraggingDepth && depthTooltipText.isNotEmpty())
    {
        auto tipRect = juce::Rectangle<float>(depthTooltipPos.x - 65.0f, depthTooltipPos.y - 32.0f, 130.0f, 22.0f);
        g.setColour(NeoOrganLookAndFeel::getDarkBackground().withAlpha(0.95f));
        g.fillRoundedRectangle(tipRect, 4.0f);
        g.setColour(NeoOrganLookAndFeel::getAccentCyan());
        g.drawRoundedRectangle(tipRect, 4.0f, 1.2f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
        g.drawText(depthTooltipText, tipRect, juce::Justification::centred, false);
    }
}

int HarmonicCanvasComponent::columnAt(juce::Point<float> pos) const
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
        if (const auto& c = harmonics[static_cast<size_t>(i)].columnBounds; pos.x >= c.getX() && pos.x < c.getRight() && pos.y >= c.getY()) return i;
    return -1;
}

void HarmonicCanvasComponent::startTyping(int i)
{
    typing = std::make_unique<juce::TextEditor>();
    typingIndex = i;
    typing->setFont(juce::FontOptions(12.0f));
    typing->setJustification(juce::Justification::centred);
    typing->setBounds(harmonics[static_cast<size_t>(i)].columnBounds.toNearestInt().withY(juce::roundToInt(footerTop) + 27).withHeight(19).withSizeKeepingCentre(52, 19));
    typing->setText(juce::String(harmonics[static_cast<size_t>(i)].value, 1), false);
    typing->onReturnKey = [this] { finishTyping(true); };
    typing->onFocusLost = [this] { finishTyping(true); };
    typing->onEscapeKey = [this] { finishTyping(false); };
    addAndMakeVisible(*typing);
    typing->grabKeyboardFocus();
    typing->selectAll();
}

void HarmonicCanvasComponent::finishTyping(bool keep)
{
    if (typing == nullptr) return;
    const auto text = typing->getText().trim();
    std::shared_ptr<juce::TextEditor> old(std::move(typing)); // it is still calling us
    old->setVisible(false);
    juce::MessageManager::callAsync([old] {});
    if (keep && text.containsAnyOf("0123456789"))
        setHarmonicValue(typingIndex, text.replaceCharacter(',', '.').getFloatValue());
    repaint();
}

void HarmonicCanvasComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    const int i = columnAt(e.position);
    if (i < 0 || e.position.y > footerTop || e.mods.isPopupMenu()) return;
    const auto& h = harmonics[static_cast<size_t>(i)];
    for (const auto& id : { h.paramId, h.depthParamId })
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->getDefaultValue());
}

void HarmonicCanvasComponent::handleDrawAtPoint(juce::Point<float> pos, juce::Point<float> prevPos)
{
    if (harmonics[0].columnBounds.isEmpty())
        return;

    float colTopY = harmonics[0].columnBounds.getY() + 8.0f;
    float colBottomY = harmonics[0].columnBounds.getBottom() - 8.0f;
    float colSpanH = colBottomY - colTopY;
    if (colSpanH <= 0.0f) return;

    float canvasLeft = harmonics[0].columnBounds.getX();
    float canvasRight = harmonics[NUM_HARMONICS - 1].columnBounds.getRight();
    float colW = harmonics[0].columnBounds.getWidth();

    float x1 = std::clamp(prevPos.x, canvasLeft, canvasRight - 1.0f);
    float x2 = std::clamp(pos.x, canvasLeft, canvasRight - 1.0f);

    int col1 = static_cast<int>((x1 - canvasLeft) / colW);
    int col2 = static_cast<int>((x2 - canvasLeft) / colW);
    col1 = std::clamp(col1, 0, NUM_HARMONICS - 1);
    col2 = std::clamp(col2, 0, NUM_HARMONICS - 1);

    int minCol = std::min(col1, col2);
    int maxCol = std::max(col1, col2);

    for (int c = minCol; c <= maxCol; ++c)
    {
        float t = (minCol == maxCol) ? 1.0f : static_cast<float>(c - minCol) / static_cast<float>(maxCol - minCol);
        float curY = (col1 <= col2) ? (prevPos.y + t * (pos.y - prevPos.y)) : (pos.y + t * (prevPos.y - pos.y));

        float normVal = 1.0f - std::clamp((curY - colTopY) / colSpanH, 0.0f, 1.0f);
        float newVal = std::round(normVal * 8.0f * 10.0f) / 10.0f;

        setHarmonicValue(c, newVal);
    }
    repaint();
}

void HarmonicCanvasComponent::mouseDown(const juce::MouseEvent& e)
{
    finishTyping(true);
    typingAt = -1;
    pressedTool = false;
    // Check preset buttons
    for (int b = 0; b < static_cast<int>(contourButtons.size()); ++b)
    {
        if (contourButtons[b].bounds.contains(e.position))
        {
            if (contourButtons[b].action)
                contourButtons[b].action();
            pressedTool = true;
            return;
        }
    }

    // Right-click context menu on harmonic columns
    if (e.mods.isPopupMenu())
    {
        for (int i = 0; i < NUM_HARMONICS; ++i)
        {
            if (harmonics[i].columnBounds.contains(e.position.x, harmonics[i].columnBounds.getY()) && e.position.y >= harmonics[i].columnBounds.getY())
            {
                showContextMenu(i);
                return;
            }
        }
        return;
    }

    // Check if global MIDI learn mode is active
    if (processor.getMidiLearn().isLearning())
    {
        for (int i = 0; i < NUM_HARMONICS; ++i)
        {
            if (harmonics[i].columnBounds.contains(e.position.x, harmonics[i].columnBounds.getY()) && e.position.y >= harmonics[i].columnBounds.getY())
            {
                bool hitHandle = harmonics[i].depthHandleBounds.expanded(4.0f, 4.0f).contains(e.position);
                bool shiftOnColumn = e.mods.isShiftDown();
                processor.getMidiLearn().startLearning((hitHandle || shiftOnColumn) ? harmonics[i].depthParamId : harmonics[i].paramId);
                repaint();
                return;
            }
        }
    }

    // Check if clicking on an LFO depth handle or holding Shift to drag LFO depth
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        bool hitHandle = harmonics[i].depthHandleBounds.expanded(4.0f, 4.0f).contains(e.position);
        bool shiftOnColumn = e.mods.isShiftDown() && harmonics[i].columnBounds.contains(e.position.x, harmonics[i].columnBounds.getY());

        if (hitHandle || shiftOnColumn)
        {
            isDraggingDepth = true;
            depthDragHarmonic = i;
            dragStartDepth = harmonics[i].lfoDepth;
            dragStartY = e.position.y;
            depthTooltipPos = e.position;
            depthTooltipText = harmonics[i].footage + " LFO Depth: " + juce::String(static_cast<int>(std::round(dragStartDepth * 100.0f))) + "%";
            repaint();
            return;
        }
    }

    if (e.position.y > footerTop)
    {
        typingAt = columnAt(e.position);
        return;
    }

    // Otherwise: normal harmonic contour drawing
    lastMousePos = e.position;
    activeDragColumn = -1;
    handleDrawAtPoint(e.position, e.position);
}

void HarmonicCanvasComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isDraggingDepth && depthDragHarmonic >= 0 && depthDragHarmonic < NUM_HARMONICS)
    {
        float deltaY = dragStartY - e.position.y;
        float newDepth = std::clamp(dragStartDepth + (deltaY / 120.0f), 0.0f, 1.0f);

        if (auto* p = apvts.getParameter(harmonics[depthDragHarmonic].depthParamId))
        {
            p->setValueNotifyingHost(newDepth);
        }
        harmonics[depthDragHarmonic].lfoDepth = newDepth;

        depthTooltipText = harmonics[depthDragHarmonic].footage + " LFO Depth: " + juce::String(static_cast<int>(std::round(newDepth * 100.0f))) + "%";
        depthTooltipPos = e.position;
        repaint();
        return;
    }

    if (typingAt >= 0 || pressedTool || e.mods.isPopupMenu() || processor.getMidiLearn().isLearning()) return;
    handleDrawAtPoint(e.position, lastMousePos);
    lastMousePos = e.position;
}

void HarmonicCanvasComponent::mouseUp(const juce::MouseEvent& e)
{
    if (typingAt >= 0 && e.getDistanceFromDragStart() < 4) startTyping(typingAt);
    typingAt = -1;
    isDraggingDepth = false;
    depthDragHarmonic = -1;
    depthTooltipText = "";
    activeDragColumn = -1;
    repaint();
}

void HarmonicCanvasComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        if (harmonics[i].columnBounds.contains(e.position.x, harmonics[i].columnBounds.getY()) && e.position.y >= harmonics[i].columnBounds.getY())
        {
            if (e.mods.isShiftDown())
            {
                // Shift + Wheel adjusts LFO depth
                float newDepth = std::clamp(harmonics[i].lfoDepth + wheel.deltaY * 0.1f, 0.0f, 1.0f);
                if (auto* p = apvts.getParameter(harmonics[i].depthParamId))
                    p->setValueNotifyingHost(newDepth);
                harmonics[i].lfoDepth = newDepth;
            }
            else
            {
                // Wheel adjusts drawbar level
                float newVal = std::clamp(harmonics[i].value + wheel.deltaY * 0.5f, 0.0f, 8.0f);
                setHarmonicValue(i, std::round(newVal * 10.0f) / 10.0f);
            }
            repaint();
            break;
        }
    }
}

void HarmonicCanvasComponent::mouseMove(const juce::MouseEvent& e)
{
    int prevHov = hoveredIndex;
    int prevBtn = hoveredButtonIndex;

    hoveredIndex = -1;
    for (int i = 0; i < NUM_HARMONICS; ++i)
    {
        if (harmonics[i].columnBounds.contains(e.position.x, harmonics[i].columnBounds.getY()) && e.position.y >= harmonics[i].columnBounds.getY())
        {
            hoveredIndex = i;
            break;
        }
    }

    hoveredButtonIndex = -1;
    for (int b = 0; b < static_cast<int>(contourButtons.size()); ++b)
    {
        if (contourButtons[b].bounds.contains(e.position))
        {
            hoveredButtonIndex = b;
            break;
        }
    }

    // Cursor cue for LFO depth handle
    bool onHandle = (hoveredIndex >= 0 && harmonics[hoveredIndex].depthHandleBounds.expanded(3.0f, 3.0f).contains(e.position));
    if (onHandle || e.mods.isShiftDown())
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }
    else
    {
        setMouseCursor(juce::MouseCursor::NormalCursor);
    }

    if (prevHov != hoveredIndex || prevBtn != hoveredButtonIndex)
        repaint();
}

void HarmonicCanvasComponent::mouseExit(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    hoveredIndex = -1;
    hoveredButtonIndex = -1;
    repaint();
}

void HarmonicCanvasComponent::showContextMenu(int harmonicIndex)
{
    if (harmonicIndex < 0 || harmonicIndex >= NUM_HARMONICS) return;

    auto& h = harmonics[harmonicIndex];
    auto& midiLearn = processor.getMidiLearn();
    juce::PopupMenu menu;

    menu.addSectionHeader(h.footage + " (" + h.ratioText + ")");
    menu.addItem(5, "Type a Level...");
    menu.addItem(1, "Set to 8.0 (Maximum)", true, h.value >= 7.95f);
    menu.addItem(2, "Set to 4.0 (Half)", true, std::abs(h.value - 4.0f) < 0.1f);
    menu.addItem(3, "Set to 0.0 (Silent)", true, h.value <= 0.05f);
    menu.addItem(4, "Invert Level (8.0 - current)");

    menu.addSeparator();
    juce::PopupMenu depthMenu;
    depthMenu.addItem(10, "0% (Off)", true, h.lfoDepth <= 0.01f);
    depthMenu.addItem(11, "25%", true, std::abs(h.lfoDepth - 0.25f) < 0.05f);
    depthMenu.addItem(12, "50%", true, std::abs(h.lfoDepth - 0.5f) < 0.05f);
    depthMenu.addItem(13, "75%", true, std::abs(h.lfoDepth - 0.75f) < 0.05f);
    depthMenu.addItem(14, "100%", true, h.lfoDepth >= 0.95f);

    depthMenu.addSeparator();
    int depthCC = 0, depthCh = 0;
    bool hasDepthMap = midiLearn.getMappingForParam(h.depthParamId, depthCC, depthCh);
    if (hasDepthMap)
    {
        depthMenu.addItem(30, "MIDI Learned: CC " + juce::String(depthCC));
        depthMenu.addItem(31, "Unmap Depth MIDI CC");
    }
    else
    {
        depthMenu.addItem(32, "Learn Depth MIDI CC...");
    }
    menu.addSubMenu("Set LFO Depth", depthMenu);

    menu.addSeparator();
    int cc = 0, ch = 0;
    bool hasMapping = midiLearn.getMappingForParam(h.paramId, cc, ch);

    if (hasMapping)
    {
        menu.addItem(20, "MIDI Learned: CC " + juce::String(cc));
        menu.addItem(21, "Unmap MIDI CC");
    }
    else
    {
        menu.addItem(22, "Learn MIDI CC...");
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
        [this, harmonicIndex](int result)
        {
            if (harmonicIndex < 0 || harmonicIndex >= NUM_HARMONICS) return;
            auto& slot = harmonics[harmonicIndex];

            switch (result)
            {
                case 5: startTyping(harmonicIndex); break;
                case 1: setHarmonicValue(harmonicIndex, 8.0f); break;
                case 2: setHarmonicValue(harmonicIndex, 4.0f); break;
                case 3: setHarmonicValue(harmonicIndex, 0.0f); break;
                case 4: setHarmonicValue(harmonicIndex, 8.0f - slot.value); break;

                case 10:
                    if (auto* p = apvts.getParameter(slot.depthParamId)) p->setValueNotifyingHost(0.0f);
                    break;
                case 11:
                    if (auto* p = apvts.getParameter(slot.depthParamId)) p->setValueNotifyingHost(0.25f);
                    break;
                case 12:
                    if (auto* p = apvts.getParameter(slot.depthParamId)) p->setValueNotifyingHost(0.5f);
                    break;
                case 13:
                    if (auto* p = apvts.getParameter(slot.depthParamId)) p->setValueNotifyingHost(0.75f);
                    break;
                case 14:
                    if (auto* p = apvts.getParameter(slot.depthParamId)) p->setValueNotifyingHost(1.0f);
                    break;

                case 21:
                    processor.getMidiLearn().removeMappingForParam(slot.paramId);
                    break;
                case 22:
                    processor.getMidiLearn().startLearning(slot.paramId);
                    break;

                case 31:
                    processor.getMidiLearn().removeMappingForParam(slot.depthParamId);
                    break;
                case 32:
                    processor.getMidiLearn().startLearning(slot.depthParamId);
                    break;
            }
            repaint();
        });
}
