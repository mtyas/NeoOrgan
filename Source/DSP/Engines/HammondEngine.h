#pragma once

#include "OrganEngine.h"
#include "../Wander.h"
#include <array>
#include <vector>
#include <random>

namespace NeoOrganDSP
{
    class HammondEngine : public OrganEngine
    {
    public:
        HammondEngine();
        ~HammondEngine() override = default;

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

        // Convert drawbar / harmonic value (0..8) to amplitude
        static float drawbarValueToGain(float val);
        static int getTonewheelForHarmonic(int midiNote, int harmonicIndex);

    private:
        double currentSampleRate = 44100.0;
        const float* externalHarmonicGains = nullptr;

        // 91 Hammond Tonewheels (indices 0 to 90 correspond to frequencies ~32.7 Hz to ~5920 Hz)
        static constexpr int NUM_TONEWHEELS = 91;
        std::array<float, NUM_TONEWHEELS> wheelPhases;
        std::array<float, NUM_TONEWHEELS> wheelPhaseIncs;

        // Key state across 128 MIDI notes
        struct KeyState
        {
            bool isDown = false;
            float velocity = 1.0f;
            float targetGain = 0.0f;
            float currentGain = 0.0f;
            // Key click transient
            float clickSamplesRemaining = 0.0f;
            float clickAmp = 0.0f;
            // Release click
            float releaseClickSamples = 0.0f;
            bool bent = false; // plays on its own oscillators while it is bent away from the wheels
        };
        std::array<KeyState, 128> keyStates;
        int activeNoteCount = 0;

        // Monophonic legato percussion circuit
        bool percussionArmed = true; // Armed when zero keys are held
        float percussionEnv = 0.0f;
        float percussionDecayCoeff = 0.999f;
        int lastPercussionNote = 60;

        // Random noise generator for multi-contact key click
        std::mt19937 rng { 1337 };
        std::uniform_real_distribution<float> clickDist { -1.0f, 1.0f };

        // A tonewheel can't bend for one key alone, so in MPE a bent key gets sixteen wheels of its own
        struct BentKey
        {
            std::array<float, 16> phases {}, gains {};
            bool sounding = false;
        };
        std::array<BentKey, 128> bentKeys;
        void updateWheelSpeeds(bool gears);
        void renderBentKeys(float* outputL, float* outputR, int numSamples, const float* harmonicGains, float velSens);

        // How each wheel of a well-used organ differs from new, from -1 to 1
        std::array<float, NUM_TONEWHEELS> wheelWear;
        std::array<float, NUM_TONEWHEELS> wearPhases {}; // where each worn wheel is in its turn
        float ageNow = 0.0f;
        Wander motor { 1954u };

        // Continuous tonewheel gains for zero-click smooth block interpolation
        std::array<float, NUM_TONEWHEELS> wheelCurrentGains;
    };
}
