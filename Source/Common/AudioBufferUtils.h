#pragma once

#include <cmath>
#include <algorithm>
#include <numbers>

namespace NeoOrganDSP
{
    constexpr float PI = 3.14159265358979323846f;
    constexpr float TWO_PI = 6.28318530717958647692f;
    constexpr float HALF_PI = 1.57079632679489661923f;

    inline float fastTanh(float x) noexcept
    {
        // Pade approximation of tanh for smooth, fast tube-like saturation
        if (x < -3.0f) return -1.0f;
        if (x > 3.0f) return 1.0f;
        float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float softClip(float x) noexcept
    {
        if (x <= -1.0f) return -2.0f / 3.0f;
        if (x >= 1.0f)  return 2.0f / 3.0f;
        return x - (x * x * x) / 3.0f;
    }

    inline float asymmetricTube(float x, float drive, float bias = 0.15f) noexcept
    {
        float driven = (x + bias) * drive;
        float sat = (driven > 0.0f) ? std::tanh(driven) : (driven / (1.0f + std::abs(driven)));
        return sat - std::tanh(bias * drive); // Remove DC offset
    }

    inline float softLimit(float x) noexcept
    {
        // Transparent soft knee starting at |x| = 0.7, smoothly asymptotically bounding to +-0.98
        float absX = std::abs(x);
        if (absX < 0.7f)
            return x;

        float sign = (x > 0.0f) ? 1.0f : -1.0f;
        float excess = absX - 0.7f;
        float compressed = 0.7f + 0.28f * std::tanh(excess / 0.28f);
        return sign * compressed;
    }

    inline float clampSample(float x, float minVal = -1.0f, float maxVal = 1.0f) noexcept
    {
        return softLimit(x);
    }

    inline float midiToFreq(int note, float fineTuneCents = 0.0f) noexcept
    {
        return 440.0f * std::pow(2.0f, (static_cast<float>(note) - 69.0f + (fineTuneCents * 0.01f)) / 12.0f);
    }

    // Single-pole lowpass filter for smooth parameter smoothing or basic 6dB/oct filtering
    struct OnePoleLPF
    {
        float z1 = 0.0f;
        float a0 = 1.0f;
        float b1 = 0.0f;

        void setCutoff(float cutoffHz, float sampleRate) noexcept
        {
            if (sampleRate <= 0.0f) return;
            float fc = std::clamp(cutoffHz, 10.0f, sampleRate * 0.49f);
            float costh = 2.0f - std::cos(TWO_PI * fc / sampleRate);
            b1 = std::sqrt(costh * costh - 1.0f) - costh;
            a0 = 1.0f + b1;
        }

        void reset() noexcept { z1 = 0.0f; }

        inline float process(float in) noexcept
        {
            z1 = in * a0 - z1 * b1;
            return z1;
        }
    };

    // One-pole DC Blocker
    struct DCBlocker
    {
        float x1 = 0.0f;
        float y1 = 0.0f;
        float R = 0.995f;

        void reset() noexcept
        {
            x1 = 0.0f;
            y1 = 0.0f;
        }

        inline float process(float x) noexcept
        {
            float y = x - x1 + R * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };

    // State Variable Filter (SVF) with LP, HP, BP, Notch outputs
    struct StateVariableFilter
    {
        float s1 = 0.0f;
        float s2 = 0.0f;
        float g = 0.0f;
        float R = 1.0f;

        void reset() noexcept
        {
            s1 = 0.0f;
            s2 = 0.0f;
        }

        void setParameters(float cutoffHz, float resonanceQ, float sampleRate) noexcept
        {
            float fc = std::clamp(cutoffHz, 20.0f, sampleRate * 0.45f);
            float q = std::max(0.1f, resonanceQ);
            g = std::tan(PI * fc / sampleRate);
            R = 1.0f / q;
        }

        inline void process(float in, float& lp, float& hp, float& bp, float& notch) noexcept
        {
            float hpSample = (in - (2.0f * R + g) * s1 - s2) / (1.0f + 2.0f * R * g + g * g);
            float bpSample = g * hpSample + s1;
            s1 = g * hpSample + bpSample;
            float lpSample = g * bpSample + s2;
            s2 = g * bpSample + lpSample;

            lp = lpSample;
            hp = hpSample;
            bp = bpSample;
            notch = hpSample + lpSample;
        }
    };

    struct PlayheadInfo
    {
        double bpm = 120.0;
        bool isPlaying = false;
        double ppqPosition = 0.0;
    };
}
