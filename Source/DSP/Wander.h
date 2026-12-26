#pragma once

#include <cmath>
#include <cstdint>

namespace NeoOrganDSP
{
    /** A slow, smooth, random movement between -1 and 1 that never repeats: for hands, motors and wind */
    class Wander
    {
    public:
        explicit Wander(uint32_t seed) noexcept : state(seed) {}

        /** seconds: how far to move on; pace: about how long each new direction lasts */
        float step(float seconds, float pace) noexcept
        {
            clock -= seconds;
            if (clock <= 0.0f)
            {
                clock = pace * (0.6f + 0.8f * std::abs(random()));
                target = random();
            }
            const float k = 1.0f - std::exp(-seconds * 3.0f / pace);
            middle += (target - middle) * k;
            now += (middle - now) * k;
            return now;
        }
        float get() const noexcept { return now; }
        float random() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return static_cast<float>(state & 0xFFFFFFu) / 8388607.5f - 1.0f;
        }

    private:
        uint32_t state;
        float clock = 0.0f, target = 0.0f, middle = 0.0f, now = 0.0f;
    };
}
