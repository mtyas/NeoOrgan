#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "../../Common/StereoBiquad.h"

namespace NeoOrganDSP
{
    /** A guitar-style amplifier: two tube stages with a tone circuit between them, and a power supply that sags.
        The waveshapers are averaged over each sample step (antiderivative anti-aliasing), so hard drive stays clean above the notes. */
    class AmpModel
    {
    public:
        void prepare(double newSampleRate) noexcept
        {
            sampleRate = newSampleRate;
            setModel(model);
        }

        void reset() noexcept
        {
            for (auto& s : { &low, &voice, &presence }) s->reset();
            for (auto& ch : state) ch = {};
            sag = 0.0;
        }

        /** 1 to 4; see getAmpNames() */
        void setModel(int newModel) noexcept
        {
            model = std::clamp(newModel, 1, 4);
            const auto& v = voices()[static_cast<size_t>(model - 1)];
            low.pass(v.lowCut, 0.7, sampleRate, true);
            voice.peak(v.midHz, v.midQ, v.midDb, sampleRate);
            presence.peak(v.topHz, 0.8, v.topDb, sampleRate);
            offset1 = shape(v.bias, v.hard);
            offset2 = shape(v.bias * 0.5, v.hard);
            sagStep = 1.0 - std::exp(-1.0 / (sampleRate * 0.05));
            reset();
        }

        /** Replaces the sound by the amplifier's. drive: 0 to 1 */
        void process(float& left, float& right, float drive) noexcept
        {
            const auto& v = voices()[static_cast<size_t>(model - 1)];
            const double g = v.cleanGain * std::pow(v.driveRange, static_cast<double>(drive));
            const double supply = 1.0 / (1.0 + v.sag * sag);
            double loud = 0.0;
            float* const io[] = { &left, &right };
            for (int ch = 0; ch < 2; ++ch)
            {
                auto& s = state[static_cast<size_t>(ch)];
                const double x = low.process(*io[ch], ch) * g * supply + v.bias;
                double y = average(x, s.x1, s.f1, v.hard) - offset1;
                y = voice.process(static_cast<float>(y), ch);
                y = y * v.second * supply + v.bias * 0.5;
                y = average(y, s.x2, s.f2, v.hard) - offset2;
                loud = std::max(loud, std::abs(y));
                // The bias leaves a small offset behind
                s.dc += (y - s.dc) * 0.0007;
                *io[ch] = presence.process(static_cast<float>((y - s.dc) * v.level), ch);
            }
            sag += (loud - sag) * sagStep;
        }

    private:
        struct Voicing
        {
            double lowCut, cleanGain, driveRange, bias, midHz, midQ, midDb, second, sag, topHz, topDb, level;
            bool hard;
        };
        static const std::array<Voicing, 4>& voices() noexcept
        {
            static constexpr std::array<Voicing, 4> v { {
                { 45.0, 1.6, 14.0, 0.35, 650.0, 0.6, 3.0, 1.6, 0.9, 2600.0, 2.0, 0.42, false },   // Tweed combo: warm, uneven, sags
                { 40.0, 1.5, 11.0, 0.08, 420.0, 0.7, -6.0, 1.3, 0.15, 3400.0, 4.0, 0.56, false },  // Clean combo: scooped and glassy
                { 95.0, 2.6, 30.0, 0.18, 800.0, 0.7, 5.0, 2.4, 0.35, 2900.0, 4.0, 0.30, false },  // British stack: mid-forward and loud
                { 60.0, 1.2, 16.0, 0.0, 1100.0, 0.8, 2.0, 1.1, 0.0, 4200.0, 3.0, 0.40, true },    // Transistor: clean, then suddenly not
            } };
            return v;
        }

        static double shape(double x, bool hard) noexcept { return hard ? std::clamp(x, -1.0, 1.0) : std::tanh(x); }
        static double integral(double x, bool hard) noexcept
        {
            const double a = std::abs(x);
            if (hard) return a <= 1.0 ? 0.5 * x * x : a - 0.5;
            return a + std::log1p(std::exp(-2.0 * a)) - 0.6931471805599453;
        }
        static double average(double x, double& last, double& lastIntegral, bool hard) noexcept
        {
            const double f = integral(x, hard), step = x - last;
            const double y = std::abs(step) > 1.0e-4 ? (f - lastIntegral) / step : shape(0.5 * (x + last), hard);
            last = x;
            lastIntegral = f;
            return y;
        }

        struct Channel { double x1 = 0.0, f1 = 0.0, x2 = 0.0, f2 = 0.0, dc = 0.0; };
        std::array<Channel, 2> state;
        StereoBiquad low, voice, presence;
        double sampleRate = 44100.0, sag = 0.0, sagStep = 0.001, offset1 = 0.0, offset2 = 0.0;
        int model = 1;
    };
}
