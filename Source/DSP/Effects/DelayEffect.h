#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>
#include "../../Common/AudioBufferUtils.h"

namespace NeoOrganDSP
{
    class DelayEffect
    {
    public:
        enum Mode
        {
            DigitalStereo = 0,
            TapeEcho,
            PingPong,
            AnalogBBD
        };

        DelayEffect()
        {
            bufferL.resize(MAX_DELAY_SAMPLES, 0.0f);
            bufferR.resize(MAX_DELAY_SAMPLES, 0.0f);
        }

        void prepare(double sampleRate, int maxBlockSize)
        {
            juce::ignoreUnused(maxBlockSize);
            currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
            lpfL.setCutoff(4000.0f, static_cast<float>(currentSampleRate));
            lpfR.setCutoff(4000.0f, static_cast<float>(currentSampleRate));
            reset();
        }

        void reset()
        {
            std::fill(bufferL.begin(), bufferL.end(), 0.0f);
            std::fill(bufferR.begin(), bufferR.end(), 0.0f);
            writePos = 0;
            flutterPhase = 0.0f;
            lpfL.reset();
            lpfR.reset();
        }

        void setMode(int modeIndex)
        {
            currentMode = std::clamp(modeIndex, 0, 3);
        }

        void setParameters(float timeMs, float feedbackNorm, float toneNorm, float mixNorm)
        {
            delayTimeSamples = std::clamp((timeMs * 0.001f) * static_cast<float>(currentSampleRate),
                                          10.0f, static_cast<float>(MAX_DELAY_SAMPLES - 200));
            feedback = std::clamp(feedbackNorm, 0.0f, 0.95f);
            mix = std::clamp(mixNorm, 0.0f, 1.0f);
            tone = std::clamp(toneNorm, 0.0f, 1.0f);

            float cutoff = 800.0f + tone * 14000.0f;
            if (currentMode == AnalogBBD)
                cutoff = std::min(cutoff, 3600.0f); // Dark BBD analog ceiling
            else if (currentMode == TapeEcho)
                cutoff = std::min(cutoff, 7500.0f); // Vintage tape head roll-off

            lpfL.setCutoff(cutoff, static_cast<float>(currentSampleRate));
            lpfR.setCutoff(cutoff, static_cast<float>(currentSampleRate));
        }

        void process(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (mix <= 0.001f && inL == outL && inR == outR)
                return;

            const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
            const float flutterInc = 2.0f * PI * 1.8f * invSampleRate; // ~1.8 Hz wow/flutter

            for (int i = 0; i < numSamples; ++i)
            {
                float timeL = delayTimeSamples;
                float timeR = delayTimeSamples;

                if (currentMode == TapeEcho)
                {
                    // Subtle pitch wow & flutter modulation
                    flutterPhase += flutterInc;
                    if (flutterPhase >= 2.0f * PI) flutterPhase -= 2.0f * PI;
                    float flutter = (std::sin(flutterPhase) + 0.4f * std::sin(flutterPhase * 2.7f)) * (currentSampleRate * 0.0006f);
                    timeL += flutter;
                    timeR += flutter * 1.15f;
                }
                else if (currentMode == DigitalStereo)
                {
                    timeR = delayTimeSamples * 1.04f; // Clean psychoacoustic stereo width
                }
                else if (currentMode == PingPong)
                {
                    timeR = delayTimeSamples; // Symmetrical ping pong
                }
                else if (currentMode == AnalogBBD)
                {
                    timeR = delayTimeSamples * 1.02f;
                }

                float readL = readInterpolated(bufferL, timeL);
                float readR = readInterpolated(bufferR, timeR);

                float filteredL = lpfL.process(readL);
                float filteredR = lpfR.process(readR);

                // Mode-specific coloration and feedback routing
                if (currentMode == TapeEcho)
                {
                    filteredL = softLimit(filteredL * 1.25f);
                    filteredR = softLimit(filteredR * 1.25f);
                    bufferL[writePos] = inL[i] + filteredR * (feedback * 0.95f);
                    bufferR[writePos] = inR[i] + filteredL * (feedback * 0.95f);
                }
                else if (currentMode == PingPong)
                {
                    // True alternating cross-ping-pong: L delay feeds R feedback, R feeds L
                    bufferL[writePos] = inL[i] + filteredR * feedback;
                    bufferR[writePos] = filteredL * feedback; // R delayed by cross-feed
                }
                else if (currentMode == AnalogBBD)
                {
                    // Warm analog saturation
                    filteredL = fastTanh(filteredL * 1.35f);
                    filteredR = fastTanh(filteredR * 1.35f);
                    bufferL[writePos] = inL[i] + filteredL * feedback;
                    bufferR[writePos] = inR[i] + filteredR * feedback;
                }
                else // DigitalStereo
                {
                    bufferL[writePos] = inL[i] + filteredL * feedback;
                    bufferR[writePos] = inR[i] + filteredR * feedback;
                }

                outL[i] = inL[i] * (1.0f - mix) + filteredL * mix;
                outR[i] = inR[i] * (1.0f - mix) + filteredR * mix;

                writePos = (writePos + 1) % MAX_DELAY_SAMPLES;
            }
        }

    private:
        static constexpr int MAX_DELAY_SAMPLES = 384000; // ~8 seconds at 48kHz, ~4s at 96kHz
        double currentSampleRate = 44100.0;
        int currentMode = DigitalStereo;

        std::vector<float> bufferL;
        std::vector<float> bufferR;
        int writePos = 0;

        float delayTimeSamples = 14112.0f; // ~320 ms
        float feedback = 0.35f;
        float tone = 0.7f;
        float mix = 0.0f;
        float flutterPhase = 0.0f;

        OnePoleLPF lpfL;
        OnePoleLPF lpfR;

        float readInterpolated(const std::vector<float>& buf, float delay) const noexcept
        {
            float rPos = static_cast<float>(writePos) - delay;
            while (rPos < 0.0f) rPos += static_cast<float>(MAX_DELAY_SAMPLES);
            while (rPos >= static_cast<float>(MAX_DELAY_SAMPLES)) rPos -= static_cast<float>(MAX_DELAY_SAMPLES);

            int idx0 = static_cast<int>(rPos);
            int idx1 = (idx0 + 1) % MAX_DELAY_SAMPLES;
            float frac = rPos - static_cast<float>(idx0);
            return buf[idx0] + frac * (buf[idx1] - buf[idx0]);
        }
    };
}
