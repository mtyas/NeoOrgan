#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class NeoOrganLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeoOrganLookAndFeel();
    ~NeoOrganLookAndFeel() override = default;

    // Custom Vintage Fluted Skirted Knob
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    // Custom Linear Slider
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override;

    // Custom Button
    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    // Custom Vintage Rocker Switch Tab
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    // Custom ComboBox
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;

    // Color Palette
    static juce::Colour getDarkBackground()     { return juce::Colour(0xff121418); }
    static juce::Colour getPanelBackground()    { return juce::Colour(0xff1a1d24); }
    static juce::Colour getCardBackground()     { return juce::Colour(0xff232731); }
    static juce::Colour getBezelBackground()    { return juce::Colour(0xff2d323e); }
    static juce::Colour getAccentGold()         { return juce::Colour(0xfff59e0b); }
    static juce::Colour getAccentGoldGlow()     { return juce::Colour(0xfffbbf24); }
    static juce::Colour getAccentCyan()         { return juce::Colour(0xff38bdf8); }
    static juce::Colour getTextPrimary()        { return juce::Colour(0xfff8fafc); }
    static juce::Colour getTextSecondary()      { return juce::Colour(0xff94a3b8); }
    static juce::Colour getTextMuted()          { return juce::Colour(0xff64748b); }
    static juce::Colour getBorderColour()       { return juce::Colour(0xff374151); }

    // Authentic Hammond Drawbar Handle Colors
    static juce::Colour getDrawbarBrown()       { return juce::Colour(0xff7c2d12); } // 16', 5 1/3'
    static juce::Colour getDrawbarWhite()       { return juce::Colour(0xfff1f5f9); } // 8', 4', 2', 1'
    static juce::Colour getDrawbarBlack()       { return juce::Colour(0xff18181b); } // 2 2/3', 1 3/5', 1 1/3'

    // Farfisa Voice Tab Colors
    static juce::Colour getTabBassRed()         { return juce::Colour(0xffdc2626); }
    static juce::Colour getTabStringsGreen()    { return juce::Colour(0xff16a34a); }
    static juce::Colour getTabFluteWhite()      { return juce::Colour(0xffe2e8f0); }
    static juce::Colour getTabReedYellow()      { return juce::Colour(0xffeab308); }
    static juce::Colour getTabClarionOrange()   { return juce::Colour(0xffea580c); }
};
