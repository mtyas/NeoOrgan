#pragma once

#include "OrganEngine.h"
#include <array>
#include <vector>

namespace NeoOrganDSP
{
    class FarfisaEngine : public OrganEngine
    {
    public:
        FarfisaEngine();
        ~FarfisaEngine() override = default;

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

        struct FarfisaVoice
        {
            bool isDown = false;
            float velocity = 1.0f;
            float currentGain = 0.0f;
            float targetGain = 0.0f;

            // 16 Harmonic divider phases
            std::array<float, 16> harmonicPhases;

            // Voice-specific filters
            OnePoleLPF oboeBandpass;
        };

        std::array<FarfisaVoice, 128> voices;
        int activeNoteCount = 0;
        std::array<float, 128> noteFreqs {};

        // Repeat percussion LFO
        float repeatPhase = 0.0f;

        // Multi-tone booster filter (resonant shelf/peak)
        StateVariableFilter boosterFilterL;
        StateVariableFilter boosterFilterR;
    };
}
