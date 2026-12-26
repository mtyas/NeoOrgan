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
            filled = 0;
            mixNow = 0.0f;
            delayTimeSamples = targetDelaySamples;
            flutterPhase = flutterPhase2 = 0.0f;
            lpfL.reset();
            lpfR.reset();
        }

        void setMode(int modeIndex)
        {
            currentMode = std::clamp(modeIndex, 0, 3);
        }

        void setParameters(float timeMs, float feedbackNorm, float toneNorm, float mixNorm)
        {
            targetDelaySamples = std::clamp((timeMs * 0.001f) * static_cast<float>(currentSampleRate),
                                            10.0f, static_cast<float>(MAX_DELAY_SAMPLES) * 0.95f);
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
            const float wantedMix = mix <= 0.001f ? 0.0f : mix;
            if (wantedMix == 0.0f && mixNow == 0.0f)
            {
                delayTimeSamples = targetDelaySamples;
                feedbackNow = feedback;
                lpfL.reset();
                lpfR.reset();
                filled = 0; // what is on the tape now must not come back when the delay is turned up again
                if (inL != outL) std::copy(inL, inL + numSamples, outL);
                if (inR != outR) std::copy(inR, inR + numSamples, outR);
                return;
            }
            const float mixStep = (wantedMix - mixNow) / static_cast<float>(numSamples);
            const float feedbackStep = (feedback - feedbackNow) / static_cast<float>(numSamples);

            // Glide to a new delay time (~60 ms) like a tape machine instead of jumping and clicking
            const float glide = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.06f));

            const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
            const float flutterInc = 2.0f * PI * 1.8f * invSampleRate; // ~1.8 Hz wow/flutter

            for (int i = 0; i < numSamples; ++i)
            {
                mixNow += mixStep;
                feedbackNow += feedbackStep;
                delayTimeSamples += (targetDelaySamples - delayTimeSamples) * glide;
                if (std::abs(targetDelaySamples - delayTimeSamples) < 0.01f) delayTimeSamples = targetDelaySamples;

                float timeL = delayTimeSamples;
                float timeR = delayTimeSamples;

                if (currentMode == TapeEcho)
                {
                    // Subtle pitch wow & flutter modulation
                    flutterPhase += flutterInc;
                    if (flutterPhase >= 2.0f * PI) flutterPhase -= 2.0f * PI;
                    flutterPhase2 += flutterInc * 2.7f; // not a multiple of the first, which would jump at each turn
                    if (flutterPhase2 >= 2.0f * PI) flutterPhase2 -= 2.0f * PI;
                    float flutter = (std::sin(flutterPhase) + 0.4f * std::sin(flutterPhase2)) * (currentSampleRate * 0.0006f);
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
                    bufferL[writePos] = inL[i] + filteredR * (feedbackNow * 0.95f);
                    bufferR[writePos] = inR[i] + filteredL * (feedbackNow * 0.95f);
                }
                else if (currentMode == PingPong)
                {
                    // True alternating cross-ping-pong: L delay feeds R feedback, R feeds L
                    bufferL[writePos] = inL[i] + filteredR * feedbackNow;
                    bufferR[writePos] = filteredL * feedbackNow; // R delayed by cross-feed
                }
                else if (currentMode == AnalogBBD)
                {
                    // Warm analog saturation
                    filteredL = fastTanh(filteredL * 1.35f);
                    filteredR = fastTanh(filteredR * 1.35f);
                    bufferL[writePos] = inL[i] + filteredL * feedbackNow;
                    bufferR[writePos] = inR[i] + filteredR * feedbackNow;
                }
                else // DigitalStereo
                {
                    bufferL[writePos] = inL[i] + filteredL * feedbackNow;
                    bufferR[writePos] = inR[i] + filteredR * feedbackNow;
                }

                outL[i] = inL[i] * (1.0f - mixNow) + filteredL * mixNow;
                outR[i] = inR[i] * (1.0f - mixNow) + filteredR * mixNow;

                writePos = (writePos + 1) % MAX_DELAY_SAMPLES;
                filled = std::min(filled + 1, MAX_DELAY_SAMPLES);
            }
            mixNow = wantedMix;
            feedbackNow = feedback;
        }

    private:
        static constexpr int MAX_DELAY_SAMPLES = 384000; // ~8 seconds at 48kHz, ~4s at 96kHz
        double currentSampleRate = 44100.0;
        int currentMode = DigitalStereo;

        std::vector<float> bufferL;
        std::vector<float> bufferR;
        int writePos = 0;

        float delayTimeSamples = 14112.0f; // ~320 ms
        float targetDelaySamples = 14112.0f;
        float feedback = 0.35f;
        float tone = 0.7f;
        float mix = 0.0f, mixNow = 0.0f, feedbackNow = 0.35f;
        int filled = 0;
        float flutterPhase = 0.0f, flutterPhase2 = 0.0f;

        OnePoleLPF lpfL;
        OnePoleLPF lpfR;

        float readInterpolated(const std::vector<float>& buf, float delay) const noexcept
        {
            // Split the delay itself into whole and fractional samples: a float buffer position this
            // large has only a few bits left for the fraction, which adds audible grit
            delay = std::max(delay, 1.0f);
            const int whole = static_cast<int>(delay);
            if (whole + 1 >= filled) return 0.0f;
            const float frac = delay - static_cast<float>(whole);
            int idx0 = writePos - whole;
            if (idx0 < 0) idx0 += MAX_DELAY_SAMPLES;
            const int idx1 = (idx0 == 0) ? MAX_DELAY_SAMPLES - 1 : idx0 - 1;
            return buf[idx0] + frac * (buf[idx1] - buf[idx0]);
        }
    };
}
