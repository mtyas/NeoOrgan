#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace NeoOrganDSP
{
    /** A second-order filter for two channels */
    struct StereoBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        std::array<std::array<float, 2>, 2> z {};

        void reset() noexcept { z = {}; }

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
}
