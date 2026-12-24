#pragma once

#include "OrganEngine.h"
#include <array>
#include <vector>
#include <random>

namespace NeoOrganDSP
{
    class BarrelEngine : public OrganEngine
    {
    public:
        BarrelEngine();
        ~BarrelEngine() override = default;

        void prepare(double sampleRate, int maxBlockSize) override;
        void reset() override;

        void noteOn(int midiNote, float velocity) override;
        void noteOff(int midiNote) override;
        void allNotesOff() override;

        void renderNextBlock(float* outputL, float* outputR, int numSamples,
                             const NeoOrganParams::RawParams& params) override;

        void setHarmonicGainsOverride(const float* gains) override { externalHarmonicGains = gains; }

        bool isNoteActive(int midiNote) const override;
        int getActiveNoteCount() const override { return activeNoteCount; }

    private:
        double currentSampleRate = 44100.0;
        const float* externalHarmonicGains = nullptr;
        std::array<float, 16> currentHarmonicGains {};

        struct PipeVoice
        {
            bool isDown = false;
            float velocity = 1.0f;
            float currentGain = 0.0f;
            float targetGain = 0.0f;

            // 16 Harmonic pipe phases
            std::array<float, 16> harmonicPhases;
            std::array<float, 16> secondPhases {}; // the harmonium's second, slightly sharp reed

            // Chiff & mechanical transient envelopes
            float chiffSamples = 0.0f;
            float palletKnockSamples = 0.0f;
            float releaseKnockSamples = 0.0f;

            // Formant filters for pipe body resonance
            OnePoleLPF woodBodyLPF;
            OnePoleLPF breathFilter;
            StateVariableFilter reedResonator;
        };

        std::array<PipeVoice, 128> pipes;
        int activeNoteCount = 0;

        // Bellows & crank cycle
        float crankPhase = 0.0f;
        float bellowsPressure = 1.0f;
        float tremulantPhase = 0.0f;

        int character = NeoOrganParams::StreetOrgan;
        void setCharacter(int newCharacter);

        // Wooden mechanical tracker noise filter
        OnePoleLPF trackerKnockLPF;

        // Random generator for organic breath turbulence
        std::mt19937 rng { 4242 };
        std::uniform_real_distribution<float> noiseDist { -1.0f, 1.0f };
    };
}
