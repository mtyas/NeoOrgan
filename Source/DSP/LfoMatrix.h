#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>
#include "../Common/RawParams.h"

namespace NeoOrganDSP
{
    /**
     * LfoMatrix provides 16 independent LFO modulation channels,
     * one for each harmonic partial / tonewheel.
     * Supports Sine, Triangle, Saw Up, Saw Down, Square, and Random S&H,
     * with free rate (Hz) or DAW tempo-synced musical beat divisions.
     */
    class LfoMatrix
    {
    public:
        static constexpr int NUM_CHANNELS = 16;

        enum Waveform
        {
            Sine = 0,
            Triangle,
            SawUp,
            SawDown,
            Square,
            RandomSH
        };

        LfoMatrix()
        {
            reset();
        }

        void prepare(double sampleRate)
        {
            currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
            reset();
        }

        void reset()
        {
            phases.fill(0.0f);
            phaseOffsets.fill(0.0f);
            currentOutputs.fill(0.0f);
            for (int i = 0; i < NUM_CHANNELS; ++i)
            {
                rngStates[i] = 123456789u + static_cast<uint32_t>(i * 98765u);
                lastRandomVals[i] = nextRandom(i);
            }
        }

        /** Set phase spread across the 16 harmonics [0.0 = aligned, 1.0 = full 360 degree spread] */
        void setPhaseSpread(float spreadAmount)
        {
            spreadAmount = std::clamp(spreadAmount, 0.0f, 1.0f);
            for (int i = 0; i < NUM_CHANNELS; ++i)
            {
                phaseOffsets[i] = (static_cast<float>(i) / static_cast<float>(NUM_CHANNELS)) * spreadAmount;
            }
        }

        /** Reset all phase offsets to 0 */
        void resetPhaseSpread()
        {
            phaseOffsets.fill(0.0f);
        }

        /**
         * Advance the 16 LFOs for a block of audio.
         * If host transport is playing and tempo sync is enabled,
         * phase is locked to musical quarter note position.
         */
        void advance(int numSamples, double hostBpm, bool isPlaying, double ppqPosition,
                     const NeoOrganParams::RawParams& params)
        {
            const double bpm = (hostBpm > 20.0 && hostBpm < 400.0) ? hostBpm : 120.0;
            const float blockDurationSec = static_cast<float>(numSamples) / static_cast<float>(currentSampleRate);

            for (int i = 0; i < NUM_CHANNELS; ++i)
            {
                int waveType = static_cast<int>(params.lfoWave[static_cast<size_t>(i)]->load());
                bool syncOn = params.lfoSync[static_cast<size_t>(i)]->load() > 0.5f;

                float currentPhase = phases[i];

                if (syncOn)
                {
                    int divIdx = static_cast<int>(params.lfoDiv[static_cast<size_t>(i)]->load());
                    float beats = NeoOrganParams::getSyncDivisionBeats(divIdx);

                    if (isPlaying)
                    {
                        // Hard phase lock to host song position in beats
                        double cyclePos = (ppqPosition / static_cast<double>(beats)) + static_cast<double>(phaseOffsets[i]);
                        double wrapped = std::fmod(cyclePos, 1.0);
                        if (wrapped < 0.0) wrapped += 1.0;
                        currentPhase = static_cast<float>(wrapped);

                        // Detect cycle transition for Random S&H
                        int64_t cycleIndex = static_cast<int64_t>(std::floor(cyclePos));
                        if (cycleIndex != lastCycleIndices[i])
                        {
                            lastCycleIndices[i] = cycleIndex;
                            lastRandomVals[i] = nextRandom(i);
                        }
                    }
                    else
                    {
                        // Advance continuously using DAW tempo when stopped
                        float freq = static_cast<float>(bpm / (60.0 * beats));
                        float deltaPhase = freq * blockDurationSec;
                        currentPhase += deltaPhase;
                        if (currentPhase >= 1.0f)
                        {
                            currentPhase = std::fmod(currentPhase, 1.0f);
                            lastRandomVals[i] = nextRandom(i);
                        }
                    }
                }
                else
                {
                    // Free rate in Hz
                    float rateHz = params.lfoRate[static_cast<size_t>(i)]->load();
                    float deltaPhase = rateHz * blockDurationSec;
                    currentPhase += deltaPhase;
                    if (currentPhase >= 1.0f)
                    {
                        currentPhase = std::fmod(currentPhase, 1.0f);
                        lastRandomVals[i] = nextRandom(i);
                    }
                }

                phases[i] = currentPhase;

                // Evaluate waveform
                // Add static phase offset for non-transport-synced mode
                float evalPhase = currentPhase;
                if (!syncOn || !isPlaying)
                {
                    evalPhase = std::fmod(evalPhase + phaseOffsets[i], 1.0f);
                    if (evalPhase < 0.0f) evalPhase += 1.0f;
                }

                shownPhases[static_cast<size_t>(i)] = evalPhase;
                currentOutputs[i] = evaluateWave(waveType, evalPhase, lastRandomVals[i]);
            }
        }

        /** Returns current modulation value in [-1.0, 1.0] for the given harmonic index */
        float getOutput(int channel) const noexcept
        {
            if (channel < 0 || channel >= NUM_CHANNELS) return 0.0f;
            return currentOutputs[channel];
        }

        /** The phase the output was read at, with this channel's offset */
        float getShownPhase(int channel) const noexcept
        {
            if (channel < 0 || channel >= NUM_CHANNELS) return 0.0f;
            return shownPhases[static_cast<size_t>(channel)];
        }

        /** Returns current phase in [0.0, 1.0) for UI animation/monitoring */
        float getPhase(int channel) const noexcept
        {
            if (channel < 0 || channel >= NUM_CHANNELS) return 0.0f;
            return phases[channel];
        }

    private:
        double currentSampleRate = 44100.0;
        std::array<float, NUM_CHANNELS> phases;
        std::array<float, NUM_CHANNELS> phaseOffsets;
        std::array<float, NUM_CHANNELS> currentOutputs;
        std::array<float, NUM_CHANNELS> shownPhases {};
        std::array<float, NUM_CHANNELS> lastRandomVals;
        std::array<uint32_t, NUM_CHANNELS> rngStates;
        std::array<int64_t, NUM_CHANNELS> lastCycleIndices {};

        static float evaluateWave(int waveType, float phase, float randomVal) noexcept
        {
            switch (waveType)
            {
                case Sine:
                    return std::sin(phase * 6.28318530717958647692f);

                case Triangle:
                    // Continuous triangle in [-1, 1]: peaks at phase = 0.5
                    return 1.0f - 4.0f * std::abs(phase - 0.5f);

                case SawUp:
                    return 2.0f * phase - 1.0f;

                case SawDown:
                    return 1.0f - 2.0f * phase;

                case Square:
                    return (phase < 0.5f) ? 1.0f : -1.0f;

                case RandomSH:
                    return randomVal;

                default:
                    return 0.0f;
            }
        }

        float nextRandom(int channel) noexcept
        {
            uint32_t& x = rngStates[channel];
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            // Map 24 bits to [-1.0, 1.0]
            float norm = static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x007FFFFFu);
            return norm - 1.0f;
        }
    };
}
