#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class NeoOrganLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeoOrganLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float position, float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height, float position, float minPosition, float maxPosition,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont(juce::TextButton&, int height) override;
    /** A small switch with its name beside it; tall ones are drawn as a Farfisa-style tab with the name inside */
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool down, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText, const juce::Drawable*, const juce::Colour*) override;

    /** A section of the window with its name */
    static void drawPanel(juce::Graphics&, juce::Rectangle<int> area, const juce::String& title);
    static juce::Font titleFont() { return juce::Font(juce::FontOptions(11.0f).withStyle("Bold")).withExtraKerningFactor(0.06f); }
    static void styleLabel(juce::Label&, const juce::String& text);

    // Greys, one warm accent, and blue for whatever modulation or MIDI moves
    static juce::Colour getDarkBackground()     { return juce::Colour(0xff131416); }
    static juce::Colour getWell()               { return juce::Colour(0xff0e0f11); }
    static juce::Colour getPanelBackground()    { return juce::Colour(0xff1c1e21); }
    static juce::Colour getCardBackground()     { return juce::Colour(0xff26292d); }
    static juce::Colour getAccentGold()         { return juce::Colour(0xffd6a55c); }
    static juce::Colour getAccentCyan()         { return juce::Colour(0xff82b3d0); }
    static juce::Colour getTextPrimary()        { return juce::Colour(0xffe9e7e2); }
    static juce::Colour getTextSecondary()      { return juce::Colour(0xffaeb0b3); }
    static juce::Colour getTextMuted()          { return juce::Colour(0xff80848a); }
    static juce::Colour getBorderColour()       { return juce::Colour(0xff36393e); }

    // Hammond drawbar caps
    static juce::Colour getDrawbarBrown()       { return juce::Colour(0xff8f5a3c); } // 16', 5 1/3'
    static juce::Colour getDrawbarWhite()       { return juce::Colour(0xffe4e0d6); } // 8', 4', 2', 1'
    static juce::Colour getDrawbarBlack()       { return juce::Colour(0xff6d7177); } // 2 2/3', 1 3/5', 1 1/3'

    // Farfisa tabs
    static juce::Colour getTabBassRed()         { return juce::Colour(0xffb0574f); }
    static juce::Colour getTabStringsGreen()    { return juce::Colour(0xff6f9a72); }
    static juce::Colour getTabFluteWhite()      { return juce::Colour(0xffd9d7d0); }
    static juce::Colour getTabReedYellow()      { return juce::Colour(0xffd3b25f); }
    static juce::Colour getTabClarionOrange()   { return juce::Colour(0xffc98350); }
};
