#pragma once

#include "ParamControls.h"
#include <complex>

/** The Neo Spectral filter: drag the point for cutoff and resonance. The blue line is where the LFO has it now. */
class FilterView : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit FilterView(juce::AudioProcessorValueTreeState& s, std::function<float()> lfoNow) : state(s), lfo(std::move(lfoNow))
    {
        setTooltip("Drag the point: sideways for Cutoff, up and down for Resonance. Hold Shift for small steps, double-click to reset. Blue shows how far the LFO and envelope move it.");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        startTimerHz(30);
    }

    void paint(juce::Graphics& g) override
    {
        const auto area = plot();
        g.setColour(NeoOrganLookAndFeel::getWell());
        g.fillRoundedRectangle(area, 4.0f);
        g.setFont(juce::FontOptions(9.0f));
        for (const auto [hz, name] : { std::pair { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } })
        {
            g.setColour(NeoOrganLookAndFeel::getBorderColour().withAlpha(0.6f));
            g.drawVerticalLine(juce::roundToInt(x(hz)), area.getY(), area.getBottom());
            g.setColour(NeoOrganLookAndFeel::getTextMuted());
            g.drawText(name, juce::Rectangle<float>(x(hz) + 3.0f, area.getBottom() - 12.0f, 24.0f, 11.0f), juce::Justification::left, false);
        }
        const float cutoff = value(NeoOrganParams::neoFilterCutoff), q = value(NeoOrganParams::neoFilterReso);
        const int target = juce::roundToInt(value(NeoOrganParams::neoLfoTarget));
        const float amount = value(NeoOrganParams::neoLfoDepth), depth = target == NeoOrganParams::LfoToMorph ? 0.0f : amount * 1.5f, env = value(NeoOrganParams::neoFilterEnv) * 3.0f;
        const float low = x(cutoff * std::exp2(-depth + juce::jmin(env, 0.0f))), high = x(cutoff * std::exp2(depth + juce::jmax(env, 0.0f)));
        const auto blue = NeoOrganLookAndFeel::getAccentCyan(), gold = NeoOrganLookAndFeel::getAccentGold();
        if (high - low > 1.0f)
        {
            g.setColour(blue.withAlpha(0.12f));
            g.fillRect(juce::Rectangle<float>::leftTopRightBottom(low, area.getY(), high, area.getBottom()));
        }
        juce::Path curve;
        for (float px = area.getX(); px <= area.getRight(); px += 1.5f)
        {
            const float y = yFor(response(hzAt(px), cutoff, q));
            px == area.getX() ? curve.startNewSubPath(px, y) : curve.lineTo(px, y);
        }
        auto fill = curve;
        fill.lineTo(area.getRight(), area.getBottom());
        fill.lineTo(area.getX(), area.getBottom());
        g.saveState();
        g.reduceClipRegion(area.toNearestInt());
        g.setColour(gold.withAlpha(0.10f));
        g.fillPath(fill);
        g.setColour(gold);
        g.strokePath(curve, juce::PathStrokeType(1.8f));
        if (depth > 0.001f)
        {
            g.setColour(blue);
            g.drawVerticalLine(juce::roundToInt(x(cutoff * std::exp2(depth * lfo()))), area.getY(), area.getBottom());
        }
        if (target != NeoOrganParams::LfoToCutoff && amount > 0.001f)
        {
            // Where the LFO has the morph now
            const auto strip = area.reduced(14.0f, 0.0f).removeFromTop(20.0f);
            g.setColour(NeoOrganLookAndFeel::getWell().withAlpha(0.85f));
            g.fillRect(area.withHeight(20.0f));
            const auto at = [&](float morph) { return strip.getX() + strip.getWidth() * juce::jlimit(0.0f, 4.0f, morph) / 4.0f; };
            const char* const names[] = { "sine", "pipe", "saw", "bell", "vowel" };
            g.setColour(NeoOrganLookAndFeel::getTextSecondary());
            for (int i = 0; i < 5; ++i)
                g.drawText(names[i], juce::Rectangle<float>(30.0f, 11.0f).withCentre({ at(static_cast<float>(i)), area.getY() + 7.0f }), juce::Justification::centred, false);
            const float morph = value(NeoOrganParams::neoSpectralMorph), y = area.getY() + 16.0f;
            g.setColour(blue.withAlpha(0.35f));
            g.fillRect(juce::Rectangle<float>::leftTopRightBottom(at(morph - 2.0f * amount), y - 1.0f, at(morph + 2.0f * amount), y + 1.0f));
            g.setColour(blue);
            g.fillEllipse(juce::Rectangle<float>(6.0f, 6.0f).withCentre({ at(morph + 2.0f * amount * lfo()), y }));
        }
        g.restoreState();
        const auto point = handle();
        g.setColour(gold.withAlpha(isMouseOverOrDragging() ? 0.35f : 0.0f));
        g.fillEllipse(juce::Rectangle<float>(16.0f, 16.0f).withCentre(point));
        g.setColour(gold);
        g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre(point));
        g.setColour(NeoOrganLookAndFeel::getBorderColour());
        g.drawRoundedRectangle(area, 4.0f, 1.0f);
    }

    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        last = e.position;
        at = handle();
        for (const auto& id : ids()) state.getParameter(id)->beginChangeGesture();
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        at += (e.position - last) * (e.mods.isShiftDown() ? 0.2f : 1.0f);
        last = e.position;
        const auto area = plot().reduced(0.0f, 8.0f);
        set(NeoOrganParams::neoFilterCutoff, hzAt(at.x));
        set(NeoOrganParams::neoFilterReso, 0.1f * std::pow(100.0f, juce::jlimit(0.0f, 1.0f, (area.getBottom() - at.y) / area.getHeight())));
    }
    void mouseUp(const juce::MouseEvent&) override { for (const auto& id : ids()) state.getParameter(id)->endChangeGesture(); }
    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        for (const auto& id : ids()) state.getParameter(id)->setValueNotifyingHost(state.getParameter(id)->getDefaultValue());
    }

    /** How loud the filter lets a frequency through: the same sum as StateVariableFilter */
    static float gain(int mode, float hz, float cutoff, float q)
    {
        const std::complex<float> s { 0.0f, hz / cutoff }, one { 1.0f, 0.0f };
        const auto below = s * s + s * 2.0f / juce::jmax(q, 0.1f) + one;
        switch (mode)
        {
            case 1:  return std::abs(s / below);
            case 2:  return std::abs(s * s / below);
            case 3:  return std::abs((s * s + one) / below);
            default: return std::abs(one / below);
        }
    }

private:
    static std::array<juce::String, 2> ids() { return { NeoOrganParams::neoFilterCutoff, NeoOrganParams::neoFilterReso }; }
    float value(const juce::String& id) const { return state.getRawParameterValue(id)->load(); }
    void set(const juce::String& id, float v)
    {
        auto* p = state.getParameter(id);
        p->setValueNotifyingHost(p->convertTo0to1(p->getNormalisableRange().snapToLegalValue(v)));
        repaint();
    }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(0.5f); }
    float x(float hz) const { return plot().getX() + plot().getWidth() * std::log(juce::jlimit(20.0f, 20000.0f, hz) / 20.0f) / std::log(1000.0f); }
    float hzAt(float px) const { return 20.0f * std::pow(1000.0f, juce::jlimit(0.0f, 1.0f, (px - plot().getX()) / plot().getWidth())); }
    float yFor(float gain) const { return juce::jmap(juce::jlimit(-40.0f, 24.0f, 20.0f * std::log10(juce::jmax(gain, 1.0e-4f))), -40.0f, 24.0f, plot().getBottom(), plot().getY() + 3.0f); }
    juce::Point<float> handle() const
    {
        const auto area = plot().reduced(0.0f, 8.0f);
        return { x(value(NeoOrganParams::neoFilterCutoff)), area.getBottom() - area.getHeight() * std::log(value(NeoOrganParams::neoFilterReso) / 0.1f) / std::log(100.0f) };
    }
    float response(float hz, float cutoff, float q) const { return gain(juce::roundToInt(value(NeoOrganParams::neoFilterMode)), hz, cutoff, q); }
    void timerCallback() override
    {
        if (!isShowing()) return;
        float now = value(NeoOrganParams::neoLfoDepth) > 0.0f ? lfo() : 0.0f;
        for (const auto& id : { NeoOrganParams::neoFilterCutoff, NeoOrganParams::neoFilterReso, NeoOrganParams::neoFilterMode, NeoOrganParams::neoFilterEnv, NeoOrganParams::neoLfoDepth, NeoOrganParams::neoLfoTarget, NeoOrganParams::neoSpectralMorph })
            now = now * 31.0f + value(id);
        if (std::exchange(drawn, now) != now) repaint();
    }

    juce::AudioProcessorValueTreeState& state;
    std::function<float()> lfo;
    juce::Point<float> last, at;
    float drawn = -1.0f;
};
