#include "LookAndFeel.h"

NeoOrganLookAndFeel::NeoOrganLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, getDarkBackground());
    setColour(juce::ComboBox::backgroundColourId, getCardBackground());
    setColour(juce::ComboBox::textColourId, getTextPrimary());
    setColour(juce::ComboBox::outlineColourId, getBorderColour());
    setColour(juce::PopupMenu::backgroundColourId, getCardBackground());
    setColour(juce::PopupMenu::textColourId, getTextPrimary());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, getAccentGold().withAlpha(0.25f));
    setColour(juce::PopupMenu::highlightedTextColourId, getTextPrimary());
}

void NeoOrganLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(3.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto center = bounds.getCentre();
    auto toAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Outer track background arc
    float trackRadius = radius - 3.0f;
    juce::Path bgArc;
    bgArc.addCentredArc(center.x, center.y, trackRadius, trackRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff1f242d));
    g.strokePath(bgArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 2. Active illuminated value arc
    if (sliderPosProportional > 0.005f)
    {
        juce::Path activeArc;
        activeArc.addCentredArc(center.x, center.y, trackRadius, trackRadius, 0.0f, rotaryStartAngle, toAngle, true);
        g.setColour(getAccentGold());
        g.strokePath(activeArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Vintage Bakelite Fluted Skirt (Outer Ring)
    float skirtRadius = radius - 7.0f;
    g.setColour(juce::Colour(0xff0d0e12));
    g.fillEllipse(center.x - skirtRadius, center.y - skirtRadius, skirtRadius * 2.0f, skirtRadius * 2.0f);
    g.setColour(juce::Colour(0xff333a48));
    g.drawEllipse(center.x - skirtRadius, center.y - skirtRadius, skirtRadius * 2.0f, skirtRadius * 2.0f, 1.2f);

    // 4. Knob Cap Body (Brushed Nickel / Slate Metallic)
    float capRadius = skirtRadius - 4.5f;
    juce::ColourGradient capGrad(juce::Colour(0xff3a404d), center.x - capRadius * 0.5f, center.y - capRadius * 0.5f,
                                juce::Colour(0xff181a20), center.x + capRadius, center.y + capRadius, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(center.x - capRadius, center.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // Aluminum center inlay disc
    float inlayRadius = capRadius * 0.55f;
    juce::ColourGradient inlayGrad(juce::Colour(0xff64748b), center.x, center.y - inlayRadius,
                                  juce::Colour(0xff334155), center.x, center.y + inlayRadius, false);
    g.setGradientFill(inlayGrad);
    g.fillEllipse(center.x - inlayRadius, center.y - inlayRadius, inlayRadius * 2.0f, inlayRadius * 2.0f);
    g.setColour(juce::Colour(0xff94a3b8).withAlpha(0.6f));
    g.drawEllipse(center.x - inlayRadius, center.y - inlayRadius, inlayRadius * 2.0f, inlayRadius * 2.0f, 0.8f);

    // 5. Crisp Indicator Pointer Line
    juce::Path pointer;
    float pW = 2.5f;
    float pLen = capRadius - 2.0f;
    pointer.addRoundedRectangle(-pW * 0.5f, -capRadius + 1.5f, pW, pLen, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(toAngle).translated(center.x, center.y));
    g.setColour(getTextPrimary());
    g.fillPath(pointer);
}

void NeoOrganLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float minSliderPos, float maxSliderPos,
                                           const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos, style);

    if (slider.isVertical())
    {
        auto trackX = x + width * 0.5f - 2.5f;
        auto trackW = 5.0f;
        auto trackH = height - 12.0f;
        auto trackY = y + 6.0f;

        // Recessed slot track
        g.setColour(juce::Colour(0xff0b0d10));
        g.fillRoundedRectangle(trackX, trackY, trackW, trackH, 2.5f);
        g.setColour(getBorderColour().withAlpha(0.8f));
        g.drawRoundedRectangle(trackX, trackY, trackW, trackH, 2.5f, 1.0f);

        // Fader Thumb
        float thumbW = width - 8.0f;
        float thumbH = 20.0f;
        float thumbX = x + 4.0f;
        float thumbY = sliderPos - thumbH * 0.5f;

        // Thumb shadow
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(thumbX, thumbY + 2.0f, thumbW, thumbH, 3.0f);

        // Thumb bevel
        juce::ColourGradient thumbGrad(juce::Colour(0xff3d4352), thumbX, thumbY,
                                      juce::Colour(0xff1e222b), thumbX, thumbY + thumbH, false);
        g.setGradientFill(thumbGrad);
        g.fillRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f);
        g.setColour(getAccentGold().withAlpha(0.8f));
        g.drawRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f, 1.2f);

        // Center indicator groove
        g.setColour(getAccentGold());
        g.drawLine(thumbX + 4.0f, thumbY + thumbH * 0.5f, thumbX + thumbW - 4.0f, thumbY + thumbH * 0.5f, 2.0f);
    }
    else
    {
        auto trackY = y + height * 0.5f - 2.5f;
        auto trackW = width - 12.0f;
        auto trackX = x + 6.0f;
        auto trackH = 5.0f;

        g.setColour(juce::Colour(0xff0b0d10));
        g.fillRoundedRectangle(trackX, trackY, trackW, trackH, 2.5f);
        g.setColour(getBorderColour().withAlpha(0.8f));
        g.drawRoundedRectangle(trackX, trackY, trackW, trackH, 2.5f, 1.0f);

        float thumbW = 18.0f;
        float thumbH = height - 8.0f;
        float thumbX = sliderPos - thumbW * 0.5f;
        float thumbY = y + 4.0f;

        juce::ColourGradient thumbGrad(juce::Colour(0xff3d4352), thumbX, thumbY,
                                      juce::Colour(0xff1e222b), thumbX, thumbY + thumbH, false);
        g.setGradientFill(thumbGrad);
        g.fillRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f);
        g.setColour(getAccentGold());
        g.drawRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f, 1.2f);
    }
}

void NeoOrganLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto col = backgroundColour;

    if (shouldDrawButtonAsDown)
        col = col.brighter(0.25f);
    else if (shouldDrawButtonAsHighlighted)
        col = col.brighter(0.12f);

    juce::ColourGradient bgGrad(col.brighter(0.15f), bounds.getX(), bounds.getY(),
                               col.darker(0.3f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(shouldDrawButtonAsHighlighted ? getAccentGold() : getBorderColour());
    g.drawRoundedRectangle(bounds, 4.0f, 1.2f);
}

void NeoOrganLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsDown);
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    bool isOn = button.getToggleState();

    // Authentic Vintage Rocker Switch Tab Design (like classic Farfisa / Hammond tabs)
    float tabW = 28.0f;
    float tabH = bounds.getHeight() - 4.0f;
    float tabX = bounds.getX() + 2.0f;
    float tabY = bounds.getY() + 2.0f;

    // Outer bezel frame
    juce::Rectangle<float> bezel(tabX - 2.0f, tabY - 2.0f, tabW + 4.0f, tabH + 4.0f);
    g.setColour(juce::Colour(0xff0f1115));
    g.fillRoundedRectangle(bezel, 3.0f);
    g.setColour(getBorderColour());
    g.drawRoundedRectangle(bezel, 3.0f, 1.0f);

    // Two-tone rocker tab: Top Half vs Bottom Half
    float topH = tabH * 0.5f;
    float botH = tabH - topH;

    juce::Rectangle<float> topHalf(tabX, tabY, tabW, topH);
    juce::Rectangle<float> botHalf(tabX, tabY + topH, tabW, botH);

    // Colors:
    // When OFF: tab tilts up at bottom, down at top (top is shaded, bottom is flat)
    // When ON: tab tilts down at bottom (engaged), bottom is shaded and lit
    juce::Colour topCol = isOn ? juce::Colour(0xff2d3340) : juce::Colour(0xfff1f5f9);
    juce::Colour botCol = isOn ? getAccentGold() : juce::Colour(0xff475569);

    g.setColour(topCol);
    g.fillRoundedRectangle(topHalf, 2.0f);

    g.setColour(botCol);
    g.fillRoundedRectangle(botHalf, 2.0f);

    // Center pivot line
    g.setColour(juce::Colour(0xff1e293b));
    g.drawLine(tabX, tabY + topH, tabX + tabW, tabY + topH, 1.5f);

    // Active illuminated LED jewel in bottom half when ON
    if (isOn)
    {
        float jewelD = 5.0f;
        float jX = tabX + tabW * 0.5f - jewelD * 0.5f;
        float jY = tabY + topH + botH * 0.5f - jewelD * 0.5f;
        g.setColour(juce::Colours::white);
        g.fillEllipse(jX, jY, jewelD, jewelD);
    }

    // Highlight border if hovered
    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour(getAccentGold().withAlpha(0.6f));
        g.drawRoundedRectangle(bezel, 3.0f, 1.5f);
    }

    // Label Text beside the rocker tab
    auto textBounds = bounds.withTrimmedLeft(tabW + 8.0f);
    g.setColour(isOn ? getTextPrimary() : getTextSecondary());
    g.setFont(juce::FontOptions(11.5f).withStyle(isOn ? "Bold" : "Regular"));
    g.drawFittedText(button.getButtonText(), textBounds.toNearestInt(), juce::Justification::centredLeft, 1);
}

void NeoOrganLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH);
    auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(1.0f);

    juce::ColourGradient bgGrad(getCardBackground().brighter(0.12f), bounds.getX(), bounds.getY(),
                               getCardBackground().darker(0.2f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(box.hasKeyboardFocus(true) ? getAccentGold() : getBorderColour());
    g.drawRoundedRectangle(bounds, 4.0f, 1.2f);

    // Custom vector down-chevron icon (clean vector graphics, NO unicode font dependency!)
    juce::Path chevron;
    float cx = width - 16.0f;
    float cy = height * 0.5f - 2.0f;
    chevron.startNewSubPath(cx - 4.0f, cy);
    chevron.lineTo(cx, cy + 4.0f);
    chevron.lineTo(cx + 4.0f, cy);

    g.setColour(getAccentGold());
    g.strokePath(chevron, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void NeoOrganLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(1.0f);
    g.setColour(getCardBackground().darker(0.1f));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(getBorderColour().brighter(0.2f));
    g.drawRoundedRectangle(bounds, 6.0f, 1.5f);
}

void NeoOrganLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                            bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                            bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                                            const juce::Drawable* icon, const juce::Colour* textColour)
{
    juce::ignoreUnused(isTicked, hasSubMenu, icon, textColour);

    if (isSeparator)
    {
        auto r = area.reduced(5, 0);
        g.setColour(getBorderColour().withAlpha(0.6f));
        g.drawLine(static_cast<float>(r.getX()), static_cast<float>(r.getCentreY()),
                   static_cast<float>(r.getRight()), static_cast<float>(r.getCentreY()), 1.0f);
        return;
    }

    auto itemArea = area.toFloat().reduced(2.0f, 1.0f);

    if (isHighlighted && isActive)
    {
        g.setColour(getAccentGold().withAlpha(0.22f));
        g.fillRoundedRectangle(itemArea, 4.0f);
        g.setColour(getAccentGold());
        g.drawRoundedRectangle(itemArea, 4.0f, 1.0f);
    }

    g.setFont(juce::FontOptions(13.0f));
    g.setColour(isActive ? (isHighlighted ? getAccentGold() : getTextPrimary()) : getTextMuted());
    g.drawFittedText(text, area.reduced(10, 0), juce::Justification::centredLeft, 1);

    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour(getTextSecondary());
        g.drawFittedText(shortcutKeyText, area.reduced(10, 0), juce::Justification::centredRight, 1);
    }
}
