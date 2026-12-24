#include "LookAndFeel.h"

using L = NeoOrganLookAndFeel;

NeoOrganLookAndFeel::NeoOrganLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, getDarkBackground());
    setColour(juce::ComboBox::backgroundColourId, getCardBackground());
    setColour(juce::ComboBox::textColourId, getTextPrimary());
    setColour(juce::ComboBox::outlineColourId, getBorderColour());
    setColour(juce::PopupMenu::backgroundColourId, getPanelBackground());
    setColour(juce::PopupMenu::textColourId, getTextPrimary());
    setColour(juce::PopupMenu::headerTextColourId, getAccentGold());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, getAccentGold().withAlpha(0.25f));
    setColour(juce::PopupMenu::highlightedTextColourId, getTextPrimary());
    setColour(juce::TextButton::buttonColourId, getCardBackground());
    setColour(juce::TextButton::buttonOnColourId, getAccentGold().withAlpha(0.35f));
    setColour(juce::TextButton::textColourOffId, getTextSecondary());
    setColour(juce::TextButton::textColourOnId, getTextPrimary());
    setColour(juce::Slider::textBoxTextColourId, getTextSecondary());
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxHighlightColourId, getAccentGold().withAlpha(0.4f));
    setColour(juce::TextEditor::backgroundColourId, getWell());
    setColour(juce::TextEditor::textColourId, getTextPrimary());
    setColour(juce::TextEditor::highlightColourId, getAccentGold().withAlpha(0.4f));
    setColour(juce::TextEditor::focusedOutlineColourId, getAccentGold());
    setColour(juce::TextEditor::outlineColourId, getBorderColour());
    setColour(juce::CaretComponent::caretColourId, getAccentGold());
    setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xff26292d));
    setColour(juce::TooltipWindow::outlineColourId, juce::Colour(0xff4a4e54));
    setColour(juce::TooltipWindow::textColourId, getTextPrimary());
    setColour(juce::AlertWindow::backgroundColourId, getPanelBackground());
    setColour(juce::AlertWindow::textColourId, getTextPrimary());
    setColour(juce::AlertWindow::outlineColourId, getBorderColour());
}

void NeoOrganLookAndFeel::drawPanel(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title)
{
    const auto r = area.toFloat().reduced(0.5f);
    g.setColour(getPanelBackground());
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(getBorderColour());
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
    g.setColour(getAccentGold());
    g.setFont(titleFont());
    g.drawText(title, area.reduced(10, 5).removeFromTop(14), juce::Justification::centredLeft, false);
}

void NeoOrganLookAndFeel::styleLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.5f).withStyle("Bold"));
    label.setMinimumHorizontalScale(0.85f);
    label.setBorderSize({});
    label.setInterceptsMouseClicks(false, false);
    label.setColour(juce::Label::textColourId, getTextPrimary().withAlpha(0.88f));
}

void NeoOrganLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float startAngle, float endAngle, juce::Slider& slider)
{
    // Knobs keep one size, however much room their section has
    const auto centre = juce::Rectangle<int>(x, y, width, height).toFloat().getCentre();
    const float radius = juce::jmin(static_cast<float>(width), static_cast<float>(height), 56.0f) * 0.5f - 1.5f;
    const float angle = startAngle + position * (endAngle - startAngle);
    const bool over = slider.isMouseOverOrDragging() && slider.isEnabled();
    const auto arc = [&](float from, float to, juce::Colour colour)
    {
        juce::Path p;
        p.addCentredArc(centre.x, centre.y, radius - 1.5f, radius - 1.5f, 0.0f, from, to, true);
        g.setColour(colour);
        g.strokePath(p, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    arc(startAngle, endAngle, getWell());
    // Values with a minus side fill from their zero
    const bool twoSided = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0 && slider.getMinimum() > -50.0;
    const float origin = twoSided ? startAngle + static_cast<float>(slider.valueToProportionOfLength(0.0)) * (endAngle - startAngle) : startAngle;
    if (std::abs(angle - origin) > 0.02f)
        arc(juce::jmin(origin, angle), juce::jmax(origin, angle), over ? getAccentGold().brighter(0.15f) : getAccentGold());

    const auto cap = juce::Rectangle<float>(2.0f, 2.0f).withSizeKeepingCentre((radius - 6.0f) * 2.0f, (radius - 6.0f) * 2.0f).withCentre(centre);
    g.setGradientFill({ juce::Colour(over ? 0xff474b51 : 0xff3c4045), cap.getX(), cap.getY(), juce::Colour(0xff25282c), cap.getX(), cap.getBottom(), false });
    g.fillEllipse(cap);
    g.setColour(juce::Colour(0xff4d5157));
    g.drawEllipse(cap.reduced(0.5f), 1.0f);

    juce::Path pointer;
    const float reach = cap.getWidth() * 0.5f;
    pointer.addRoundedRectangle(-1.2f, -reach + 3.0f, 2.4f, reach * 0.52f, 1.2f);
    g.setColour(getTextPrimary());
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

void NeoOrganLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float position, float, float,
                                           juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int>(x, y, width, height).toFloat();
    const bool over = slider.isMouseOverOrDragging() && slider.isEnabled();
    if (style == juce::Slider::LinearBarVertical)
    {
        // A drawbar: the further up, the louder, with its number on the cap
        const float share = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
        const float w = juce::jmin(area.getWidth() - 2.0f, 24.0f), capH = 18.0f;
        const float capY = area.getBottom() - capH - share * (area.getHeight() - capH);
        const auto slot = area.withSizeKeepingCentre(w * 0.5f, area.getHeight());
        const auto colour = slider.findColour(juce::Slider::trackColourId);
        g.setColour(getWell());
        g.fillRoundedRectangle(slot, 3.0f);
        g.setColour(colour.withAlpha(0.35f));
        g.fillRoundedRectangle(slot.withTop(capY + capH * 0.5f), 3.0f);
        const auto cap = juce::Rectangle<float>(area.getCentreX() - w * 0.5f, capY, w, capH);
        g.setColour(over ? colour.brighter(0.2f) : colour);
        g.fillRoundedRectangle(cap, 3.0f);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawRoundedRectangle(cap.reduced(0.5f), 3.0f, 1.0f);
        g.setColour(colour.getPerceivedBrightness() > 0.6f ? juce::Colour(0xff1b1c1e) : juce::Colours::white);
        g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
        g.drawText(juce::String(juce::roundToInt(slider.getValue())), cap, juce::Justification::centred, false);
        return;
    }
    const bool vertical = slider.isVertical();
    const auto track = vertical ? area.withSizeKeepingCentre(4.0f, area.getHeight()) : area.withSizeKeepingCentre(area.getWidth(), 4.0f);
    g.setColour(getWell());
    g.fillRoundedRectangle(track, 2.0f);
    g.setColour(over ? getAccentGold().brighter(0.15f) : getAccentGold());
    g.fillRoundedRectangle(vertical ? track.withTop(position) : track.withRight(position), 2.0f);
    const auto thumb = juce::Rectangle<float>(14.0f, 14.0f).withCentre(vertical ? juce::Point<float>(area.getCentreX(), position) : juce::Point<float>(position, area.getCentreY()));
    g.setColour(juce::Colour(over ? 0xff4d5157 : 0xff3c4045));
    g.fillEllipse(thumb);
    g.setColour(getTextPrimary());
    g.drawEllipse(thumb.reduced(0.7f), 1.4f);
}

juce::Label* NeoOrganLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(juce::FontOptions(11.5f));
    label->setMinimumHorizontalScale(0.85f);
    label->setBorderSize({});
    label->setMouseCursor(juce::MouseCursor::IBeamCursor);
    return label;
}

void NeoOrganLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& colour, bool highlighted, bool down)
{
    const auto r = button.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(down ? colour.brighter(0.2f) : (highlighted ? colour.brighter(0.1f) : colour));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(highlighted ? getAccentGold().withAlpha(0.7f) : getBorderColour());
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
}

juce::Font NeoOrganLookAndFeel::getTextButtonFont(juce::TextButton&, int height)
{
    return juce::Font(juce::FontOptions(juce::jmin(12.0f, static_cast<float>(height) * 0.6f)));
}

void NeoOrganLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    const bool on = button.getToggleState();
    const auto area = button.getLocalBounds().toFloat();
    const float dim = button.isEnabled() ? 1.0f : 0.45f;
    if (area.getHeight() >= 44.0f)
    {
        const auto colour = button.isColourSpecified(juce::ToggleButton::tickColourId) ? button.findColour(juce::ToggleButton::tickColourId) : getAccentGold();
        const auto tab = area.withSizeKeepingCentre(juce::jmin(area.getWidth() - 4.0f, 96.0f), juce::jmin(area.getHeight() - 2.0f, 62.0f));
        g.setColour(on ? colour.withAlpha(0.22f) : getCardBackground());
        g.fillRoundedRectangle(tab, 5.0f);
        g.setColour(on ? colour : (highlighted ? getTextMuted() : getBorderColour()));
        g.drawRoundedRectangle(tab.reduced(0.5f), 5.0f, on ? 1.4f : 1.0f);
        g.setColour(colour.withAlpha(on ? 1.0f : 0.35f));
        g.fillRoundedRectangle(tab.reduced(10.0f, 0.0f).withY(tab.getY() + 10.0f).withHeight(5.0f), 2.5f);
        g.setColour(on ? getTextPrimary() : getTextSecondary());
        g.setFont(juce::FontOptions(11.5f).withStyle("Bold"));
        g.drawFittedText(button.getButtonText(), tab.withTrimmedTop(17.0f).reduced(4.0f, 2.0f).toNearestInt(), juce::Justification::centred, 2, 0.85f);
        return;
    }
    const auto pill = juce::Rectangle<float>(area.getX() + 1.0f, area.getCentreY() - 7.0f, 26.0f, 14.0f);
    g.setColour((on ? getAccentGold() : getWell()).withMultipliedAlpha(dim));
    g.fillRoundedRectangle(pill, 7.0f);
    g.setColour((highlighted ? getAccentGold() : juce::Colour(0xff4d5157)).withMultipliedAlpha(dim));
    g.drawRoundedRectangle(pill.reduced(0.5f), 6.5f, 1.0f);
    g.setColour((on ? getDarkBackground() : getTextMuted()).withMultipliedAlpha(dim));
    g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre({ on ? pill.getRight() - 7.0f : pill.getX() + 7.0f, pill.getCentreY() }));
    g.setColour((on ? getTextPrimary() : getTextSecondary()).withMultipliedAlpha(dim));
    g.setFont(juce::FontOptions(11.0f).withStyle("Bold"));
    g.drawFittedText(button.getButtonText(), area.withTrimmedLeft(32.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
}

void NeoOrganLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int>(width, height).toFloat().reduced(0.5f);
    g.setColour(getCardBackground().brighter(box.isMouseOver(true) ? 0.08f : 0.0f));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(box.isMouseOver(true) || box.isPopupActive() ? getAccentGold().withAlpha(0.7f) : getBorderColour());
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    juce::Path chevron;
    const float cx = r.getRight() - 10.0f, cy = r.getCentreY() - 1.5f;
    chevron.startNewSubPath(cx - 3.5f, cy);
    chevron.lineTo(cx, cy + 3.5f);
    chevron.lineTo(cx + 3.5f, cy);
    g.setColour(getTextSecondary());
    g.strokePath(chevron, juce::PathStrokeType(1.5f));
    if (box.getProperties()["edited"]) // the preset has been changed since it was loaded
    {
        g.setColour(getAccentGold());
        g.fillEllipse(juce::Rectangle<float>(6.0f, 6.0f).withCentre({ r.getX() + 9.0f, r.getCentreY() }));
    }
}

void NeoOrganLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(juce::Rectangle<int>(box.getWidth(), box.getHeight()).withTrimmedRight(17).withTrimmedLeft(box.getProperties()["edited"] ? 14 : 5));
    label.setBorderSize({});
    label.setMinimumHorizontalScale(0.85f);
    label.setFont(getComboBoxFont(box));
}

juce::Font NeoOrganLookAndFeel::getComboBoxFont(juce::ComboBox&) { return juce::Font(juce::FontOptions(12.0f)); }
juce::Font NeoOrganLookAndFeel::getPopupMenuFont() { return juce::Font(juce::FontOptions(13.5f)); }

void NeoOrganLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(getPanelBackground());
    g.setColour(juce::Colour(0xff4a4e54));
    g.drawRect(0, 0, width, height);
}

void NeoOrganLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                            bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour(getBorderColour());
        g.fillRect(area.reduced(8, 0).withSizeKeepingCentre(area.getWidth() - 16, 1));
        return;
    }
    if (isHighlighted && isActive)
    {
        g.setColour(getAccentGold().withAlpha(0.2f));
        g.fillRoundedRectangle(area.toFloat().reduced(3.0f, 1.0f), 4.0f);
    }
    const auto mid = static_cast<float>(area.getCentreY());
    if (isTicked)
    {
        g.setColour(getAccentGold());
        g.fillEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre({ static_cast<float>(area.getX()) + 9.0f, mid }));
    }
    g.setFont(getPopupMenuFont());
    g.setColour(isActive ? (isTicked ? getAccentGold() : getTextPrimary()) : getTextMuted());
    g.drawFittedText(text, area.withTrimmedLeft(17).withTrimmedRight(14), juce::Justification::centredLeft, 1);
    g.setColour(getTextMuted());
    if (shortcutKeyText.isNotEmpty()) g.drawFittedText(shortcutKeyText, area.withTrimmedRight(10), juce::Justification::centredRight, 1);
    if (hasSubMenu)
    {
        juce::Path arrow;
        const float ax = static_cast<float>(area.getRight()) - 11.0f;
        arrow.addTriangle(ax, mid - 3.5f, ax, mid + 3.5f, ax + 4.0f, mid);
        g.fillPath(arrow);
    }
}
