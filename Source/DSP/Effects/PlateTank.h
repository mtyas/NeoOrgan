#pragma once

#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include "../../Common/AudioBufferUtils.h"

namespace NeoOrganDSP
{
    /**
     * A big steel plate. Sixteen delays of unrelated lengths feed all of each other, each through an allpass, so a stroke
     * is spread into a dense wash at once and no length can be heard as an echo. The highs run ahead of the lows, as they
     * do in steel. The delays drift slowly, each at its own pace.
     */
    class PlateTank
    {
    public:
        void prepare(float sampleRate)
        {
            rate = sampleRate;
            for (size_t i = 0; i < LINES; ++i)
            {
                lines[i].assign(static_cast<size_t>(rate * lineMs[i] * 0.001f * 1.4f) + 32, 0.0f);
                spread[i].assign(static_cast<size_t>(rate * spreadMs[i] * 0.001f), 0.0f);
            }
            for (size_t i = 0; i < 4; ++i)
                for (size_t c = 0; c < 2; ++c)
                    entry[c][i].assign(static_cast<size_t>(rate * entryMs[c][i] * 0.001f), 0.0f);
            lowCut = 1.0f - std::exp(-TWO_PI * 90.0f / rate);
            reset();
        }

        void reset()
        {
            for (auto& b : lines) std::fill(b.begin(), b.end(), 0.0f);
            for (auto& b : spread) std::fill(b.begin(), b.end(), 0.0f);
            for (auto& c : entry) for (auto& b : c) std::fill(b.begin(), b.end(), 0.0f);
            linePos.fill(0);
            spreadPos.fill(0);
            for (auto& c : entryPos) c.fill(0);
            for (auto& c : steel) c.fill(0.0f);
            damped.fill(0.0f);
            lows.fill(0.0f);
            gain.fill(0.0f);
            for (size_t i = 0; i < LINES; ++i) drift[i] = static_cast<float>(i) * 0.37f;
        }

        /** Two sizes, for the crossfade from one to the other */
        void setSizes(float before, float after) noexcept
        {
            for (size_t i = 0; i < LINES; ++i)
            {
                const float samples = rate * lineMs[i] * 0.001f;
                delay[i] = samples * scale(before);
                nextDelay[i] = samples * scale(after);
            }
        }

        /** How long the plate takes to fall by 60 dB */
        void setDecay(float seconds, float size) noexcept
        {
            for (size_t i = 0; i < LINES; ++i)
                wantedGain[i] = std::exp(-6.9078f * (lineMs[i] * scale(size) + spreadMs[i]) * 0.001f / seconds);
        }

        void process(float inL, float inR, float& outL, float& outR, float fade, float damping) noexcept
        {
            std::array<float, 2> in { inL, inR };
            for (size_t c = 0; c < 2; ++c)
            {
                lows[c] += (in[c] - lows[c]) * lowCut;
                float x = in[c] - lows[c];
                for (auto& z : steel[c])
                {
                    const float y = z - 0.62f * x;
                    z = x + 0.62f * y;
                    x = y;
                }
                for (size_t i = 0; i < 4; ++i) x = allpass(x, entry[c][i], entryPos[c][i], 0.62f);
                in[c] = x;
            }

            std::array<float, LINES> out;
            float sum = 0.0f;
            for (size_t i = 0; i < LINES; ++i)
            {
                drift[i] += driftHz[i] / rate;
                if (drift[i] >= 1.0f) drift[i] -= 1.0f;
                // A parabola in place of a sine: as smooth to the ear at this pace
                const float p = drift[i] * 2.0f - 1.0f, wander = 4.0f * p * (1.0f - std::abs(p)) * rate * 0.00010f;
                float x = read(i, nextDelay[i] + wander);
                if (fade < 1.0f) x = x * fade + read(i, delay[i] + wander) * (1.0f - fade);
                x = allpass(x, spread[i], spreadPos[i], 0.55f);
                damped[i] += (x - damped[i]) * (1.0f - damping);
                if (std::abs(damped[i]) < 1.0e-15f) damped[i] = 0.0f;
                gain[i] += (wantedGain[i] - gain[i]) * 0.05f;
                out[i] = damped[i] * gain[i];
                sum += out[i];
            }
            sum *= 2.0f / static_cast<float>(LINES);
            for (size_t i = 0; i < LINES; ++i)
            {
                lines[i][linePos[i]] = in[i & 1] * ((i & 2) != 0 ? -0.5f : 0.5f) + out[i] - sum;
                if (++linePos[i] >= lines[i].size()) linePos[i] = 0;
            }
            // What leaves the first spreading is heard at once, as on a real plate
            float left = 0.45f * in[0], right = 0.45f * in[1];
            for (size_t i = 0; i < LINES; ++i)
            {
                left += (i & 2) != 0 ? -out[i] : out[i];
                right += (((i + 1) >> 2) & 1) != 0 ? -out[i] : out[i];
            }
            outL = level * left;
            outR = level * right;
        }

    private:
        static constexpr size_t LINES = 16;
        static constexpr float level = 0.30f;
        // No two of these are in a simple ratio
        static constexpr std::array<float, LINES> lineMs { 11.31f, 13.57f, 16.19f, 18.83f, 21.47f, 24.61f, 27.89f, 30.97f,
                                                             34.33f, 37.91f, 41.77f, 45.31f, 49.63f, 53.87f, 58.43f, 63.19f };
        static constexpr std::array<float, LINES> spreadMs { 5.83f, 7.61f, 4.57f, 9.29f, 6.71f, 8.43f, 10.37f, 5.21f,
                                                               3.91f, 8.89f, 6.13f, 11.03f, 7.19f, 4.99f, 9.71f, 6.37f };
        static constexpr std::array<float, LINES> driftHz { 0.31f, 0.47f, 0.23f, 0.61f, 0.37f, 0.53f, 0.29f, 0.43f,
                                                              0.41f, 0.19f, 0.59f, 0.34f, 0.26f, 0.49f, 0.22f, 0.38f };
        static constexpr float entryMs[2][4] = { { 1.37f, 2.41f, 4.19f, 7.33f }, { 1.59f, 2.17f, 4.67f, 6.79f } };

        static float scale(float size) noexcept { return 0.65f + 0.70f * size; }

        float read(size_t i, float samples) const noexcept
        {
            const auto& b = lines[i];
            const int whole = static_cast<int>(samples), length = static_cast<int>(b.size());
            const float part = samples - static_cast<float>(whole);
            int at = static_cast<int>(linePos[i]) - whole;
            if (at < 0) at += length;
            const int before = at == 0 ? length - 1 : at - 1;
            return b[static_cast<size_t>(at)] + part * (b[static_cast<size_t>(before)] - b[static_cast<size_t>(at)]);
        }

        static float allpass(float x, std::vector<float>& b, size_t& at, float g) noexcept
        {
            const float held = b[at], v = x + g * held;
            b[at] = v;
            if (++at >= b.size()) at = 0;
            return held - g * v;
        }

        float rate = 44100.0f, lowCut = 0.01f;
        std::array<std::vector<float>, LINES> lines, spread;
        std::array<size_t, LINES> linePos {}, spreadPos {};
        std::array<float, LINES> damped {}, gain {}, wantedGain {}, drift {}, delay {}, nextDelay {};
        std::array<std::array<std::vector<float>, 4>, 2> entry;
        std::array<std::array<size_t, 4>, 2> entryPos {};
        std::array<std::array<float, 14>, 2> steel {};
        std::array<float, 2> lows {};
    };
}
