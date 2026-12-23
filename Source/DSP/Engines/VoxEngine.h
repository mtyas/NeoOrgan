#pragma once

#include "OrganEngine.h"
#include <array>
#include <vector>

namespace NeoOrganDSP
{
    class VoxEngine : public OrganEngine
    {
    public:
        VoxEngine();
        ~VoxEngine() override = default;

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

        struct KeyVoice
        {
            bool isDown = false;
            float velocity = 1.0f;
            float currentGain = 0.0f;
            float targetGain = 0.0f;

            // 16 Harmonic divider phases
            std::array<float, 16> harmonicPhases;

            // One-pole smoothing filters for sine/flute rank
            OnePoleLPF fluteFilter;
        };

        std::array<KeyVoice, 128> voices;
        int activeNoteCount = 0;
        std::array<float, 128> noteFreqs {};

        // Vibrato oscillator
        float vibratoPhase = 0.0f;

        // Pulse wave helper: bandlimited/anti-aliased or soft-clipped pulse
        static inline float pulseWave(float phase) noexcept
        {
            // Square wave with mild soft saturation to prevent aliasing harshness
            float s = (phase < PI) ? 1.0f : -1.0f;
            return s;
        }
    };
}
