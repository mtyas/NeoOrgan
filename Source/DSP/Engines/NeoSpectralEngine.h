#pragma once

#include <cmath>

#include "OrganEngine.h"
#include <array>
#include <vector>

namespace NeoOrganDSP
{
    class NeoSpectralEngine : public OrganEngine
    {
    public:
        /** Where the filter's LFO is, -1 to 1, for the window */
        float getLfoValue() const noexcept { return std::sin(lfoPhase); }
        NeoSpectralEngine();
        ~NeoSpectralEngine() override = default;

        void prepare(double sampleRate, int maxBlockSize) override;
        void reset() override;

        void noteOn(int midiNote, float velocity) override;
        void noteOff(int midiNote) override;
        void allNotesOff() override;

        void renderNextBlock(float* outputL, float* outputR, int numSamples,
                             const NeoOrganParams::RawParams& params) override;

        void setHarmonicGainsOverride(const float* gains) override { externalHarmonicGains = gains; }
        void setHostBpm(double bpm) override { hostBpm = bpm; }

        bool isNoteActive(int midiNote) const override;
        int getActiveNoteCount() const override { return activeNoteCount; }

    private:
        double currentSampleRate = 44100.0;
        double hostBpm = 120.0;
        const float* externalHarmonicGains = nullptr;
        std::array<float, 16> currentHarmonicGains {};

        struct NeoVoice
        {
            bool isDown = false;
            float velocity = 1.0f;
            float currentGain = 0.0f;
            float targetGain = 0.0f;

            // Envelope follower for dynamic filter modulation
            float envValue = 0.0f;

            // 16 harmonic phases
            std::array<float, 16> harmonicPhases;

            StateVariableFilter filterL;
            StateVariableFilter filterR;
        };

        std::array<NeoVoice, 128> voices;
        int activeNoteCount = 0;

        // LFO
        float lfoPhase = 0.0f;

        // Waveform shape calculator based on spectral morph index (0 to 4)
        static float computeMorphedHarmonic(float phase, float morph, int harmonicIdx);
    };
}
