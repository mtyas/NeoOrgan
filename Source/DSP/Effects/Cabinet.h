#pragma once

#include <array>
#include <cmath>
#include <algorithm>

namespace NeoOrganDSP
{
    /** A loudspeaker box between the preamp and the rotary speaker: a few filters shaped like a real speaker's response. */
    class Cabinet
    {
    public:
        void prepare(double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            current = -1;
            reset();
        }

        void reset() noexcept
        {
            for (auto& s : stages) s.z = {};
            wet = target;
        }

        /** 0 is no cabinet */
        void setType(int type) noexcept
        {
            if (type == current) return;
            const bool wasOff = current <= 0;
            current = type;
            target = type > 0 ? 1.0f : 0.0f;
            if (type <= 0) return; // keeps its filters while it fades out
            if (wasOff && wet < 0.001f)
                for (auto& s : stages) s.z = {};

            struct Shape { double low, lowQ, bump, bumpQ, bumpDb, presence, presenceQ, presenceDb, high, highQ, gain; };
            static constexpr Shape shapes[] = {
                { 85.0, 0.9, 130.0, 0.9, 3.0, 2700.0, 1.1, 5.0, 5200.0, 0.8, 0.80 },   // Combo 1x12, open back
                { 70.0, 1.1, 115.0, 1.0, 5.0, 2300.0, 0.9, 4.0, 4300.0, 0.9, 0.75 },   // Stack 4x12, closed back
                { 210.0, 0.8, 700.0, 0.8, 3.0, 3000.0, 1.4, 6.0, 7000.0, 0.7, 0.75 },  // Church PA
                { 420.0, 1.2, 1100.0, 1.2, 6.0, 2500.0, 2.0, 5.0, 3600.0, 1.1, 0.70 }, // Pocket radio
            };
            const auto& c = shapes[std::clamp(type - 1, 0, 3)];
            stages[0].pass(c.low, c.lowQ, sampleRate, true);
            stages[1].peak(c.bump, c.bumpQ, c.bumpDb, sampleRate);
            stages[2].peak(c.presence, c.presenceQ, c.presenceDb, sampleRate);
            stages[3].pass(c.high, c.highQ, sampleRate, false);
            stages[4].pass(c.high * 1.25, 0.7, sampleRate, false);
            gain = static_cast<float>(c.gain);
        }

        void process(float* left, float* right, int numSamples) noexcept
        {
            if (target == 0.0f && wet < 0.0001f) { wet = 0.0f; return; }
            const float step = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.01));
            for (int i = 0; i < numSamples; ++i)
            {
                wet += (target - wet) * step;
                float l = left[i], r = right[i];
                for (auto& s : stages) { l = s.process(l, 0); r = s.process(r, 1); }
                left[i] += wet * (l * gain - left[i]);
                right[i] += wet * (r * gain - right[i]);
            }
        }

    private:
        struct Biquad
        {
            float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
            std::array<std::array<float, 2>, 2> z {};

            float process(float x, int ch) noexcept
            {
                auto& s = z[static_cast<size_t>(ch)];
                const float y = b0 * x + s[0];
                s[0] = b1 * x - a1 * y + s[1];
                s[1] = b2 * x - a2 * y;
                return y;
            }
            void set(double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
            {
                b0 = static_cast<float>(nb0 / a0); b1 = static_cast<float>(nb1 / a0); b2 = static_cast<float>(nb2 / a0);
                a1 = static_cast<float>(na1 / a0); a2 = static_cast<float>(na2 / a0);
            }
            void pass(double hz, double q, double rate, bool high) noexcept
            {
                const double w = 6.283185307179586 * std::min(hz, rate * 0.45) / rate, c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
                const double edge = high ? (1.0 + c) * 0.5 : (1.0 - c) * 0.5;
                set(edge, high ? -(1.0 + c) : 1.0 - c, edge, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
            }
            void peak(double hz, double q, double db, double rate) noexcept
            {
                const double w = 6.283185307179586 * std::min(hz, rate * 0.45) / rate, c = std::cos(w), alpha = std::sin(w) / (2.0 * q), a = std::pow(10.0, db / 40.0);
                set(1.0 + alpha * a, -2.0 * c, 1.0 - alpha * a, 1.0 + alpha / a, -2.0 * c, 1.0 - alpha / a);
            }
        };

        std::array<Biquad, 5> stages;
        double sampleRate = 44100.0;
        int current = -1;
        float gain = 1.0f, target = 0.0f, wet = 0.0f;
    };
}
