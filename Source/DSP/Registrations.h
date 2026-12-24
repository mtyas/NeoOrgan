#pragma once

#include "../Common/ParameterIDs.h"
#include <array>
#include <atomic>

namespace NeoOrganDSP
{
    /** Twelve stored drawbar settings for all three manuals, picked by buttons or by the lowest keys. Lock-free. */
    class Registrations
    {
    public:
        static constexpr int COUNT = 12;
        static constexpr int LEVELS = 16 + 9 + 2; // upper harmonics, lower drawbars, pedals

        Registrations() { restoreFactory(); }

        static const juce::StringArray& getLevelIDs()
        {
            static const juce::StringArray ids = []
            {
                juce::StringArray all;
                for (const auto& id : NeoOrganParams::getHarmonicParamIDs()) all.add(id);
                for (const auto& id : NeoOrganParams::getLowerDrawbarIDs()) all.add(id);
                all.add(NeoOrganParams::pedal16);
                all.add(NeoOrganParams::pedal8);
                return all;
            }();
            return ids;
        }

        void restoreFactory()
        {
            // Upper, lower and pedal settings the way organists write them
            static const char* const factory[COUNT] = {
                "888000000 008400000 60", "888800000 008800000 64", "888888888 008888000 88", "800000888 848000000 80",
                "808000008 008400000 60", "886400000 006500000 50", "006876540 006543211 64", "003800460 005544332 54",
                "008080000 005300000 40", "838000000 004400000 60", "800008888 808000000 80", "568886544 007654000 65"
            };
            for (int r = 0; r < COUNT; ++r)
            {
                const juce::String text(factory[r]);
                const auto digit = [&](int i) { return static_cast<float>(text[i] - '0'); };
                for (int l = 0; l < LEVELS; ++l) set(r, l, 0.0f);
                for (int d = 0; d < 9; ++d)
                {
                    set(r, NeoOrganParams::getDrawbarHarmonics()[static_cast<size_t>(d)], digit(d));
                    set(r, 16 + d, digit(10 + d));
                }
                set(r, 25, digit(20));
                set(r, 26, digit(21));
            }
            active.store(-1);
        }

        void store(int index, juce::AudioProcessorValueTreeState& apvts)
        {
            if (index < 0 || index >= COUNT) return;
            for (int l = 0; l < LEVELS; ++l)
                set(index, l, apvts.getRawParameterValue(getLevelIDs()[l])->load());
            active.store(index);
        }

        /** Finds the parameters once, so that recalling never searches or allocates */
        void attach(juce::AudioProcessorValueTreeState& apvts)
        {
            if (source == &apvts) return;
            source = &apvts;
            for (int l = 0; l < LEVELS; ++l)
                params[static_cast<size_t>(l)] = apvts.getParameter(getLevelIDs()[l]);
        }

        void recall(int index)
        {
            if (source == nullptr || index < 0 || index >= COUNT) return;
            for (size_t l = 0; l < params.size(); ++l)
            {
                const float value = params[l]->convertTo0to1(levels[static_cast<size_t>(index)][l].load());
                if (std::abs(params[l]->getValue() - value) > 1.0e-6f)
                    params[l]->setValueNotifyingHost(value);
            }
            active.store(index);
        }

        int getActive() const noexcept { return active.load(); }

        /** Such as 88 8000 000 */
        juce::String describe(int index) const
        {
            juce::String text;
            for (int d = 0; d < 9; ++d)
                text << (d == 2 || d == 6 ? " " : "")
                     << juce::roundToInt(levels[static_cast<size_t>(index)][static_cast<size_t>(NeoOrganParams::getDrawbarHarmonics()[static_cast<size_t>(d)])].load());
            return text;
        }

        juce::String toText() const
        {
            juce::StringArray numbers;
            for (const auto& r : levels)
                for (const auto& l : r)
                    numbers.add(juce::String(l.load(), 2));
            return numbers.joinIntoString(" ");
        }

        void fromText(const juce::String& text)
        {
            const auto numbers = juce::StringArray::fromTokens(text, " ", {});
            if (numbers.size() != COUNT * LEVELS) { restoreFactory(); return; }
            for (int i = 0; i < numbers.size(); ++i)
                set(i / LEVELS, i % LEVELS, numbers[i].getFloatValue());
            active.store(-1);
        }

    private:
        void set(int r, int l, float v) { levels[static_cast<size_t>(r)][static_cast<size_t>(l)].store(std::clamp(v, 0.0f, 8.0f)); }

        std::array<std::array<std::atomic<float>, LEVELS>, COUNT> levels {};
        std::atomic<int> active { -1 };
        juce::AudioProcessorValueTreeState* source = nullptr;
        std::array<juce::RangedAudioParameter*, LEVELS> params {};
    };
}
