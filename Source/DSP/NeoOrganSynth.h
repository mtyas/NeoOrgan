#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>

#include "Engines/HammondEngine.h"
#include "Engines/VoxEngine.h"
#include "Engines/FarfisaEngine.h"
#include "Engines/BarrelEngine.h"
#include "Engines/NeoSpectralEngine.h"

#include "Effects/RotarySpeaker.h"
#include "Effects/ScannerVibrato.h"
#include "Effects/TubeDrive.h"
#include "Effects/DelayEffect.h"
#include "Effects/ReverbEffect.h"
#include "Effects/Cabinet.h"
#include "../Engine/MpeInput.h"
#include "../Tuning/NoteTuning.h"
#include "Registrations.h"
#include "LfoMatrix.h"

namespace NeoOrganDSP
{
    class NeoOrganSynth
    {
    public:
        NeoOrganSynth();
        ~NeoOrganSynth() = default;

        void prepare(double sampleRate, int maxBlockSize);
        void reset();

        void handleMidiEvent(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts);
        void renderBlock(juce::AudioBuffer<float>& buffer, juce::AudioProcessorValueTreeState& apvts,
                         const PlayheadInfo& playhead = {});

        // The same render in three stages, so MIDI events can land between samples:
        // beginBlock(), then renderKeyboard(position) before each event and once for the end of the
        // block, then finishBlock() for the effects and output.
        void beginBlock(int numSamples, juce::AudioProcessorValueTreeState& apvts, const PlayheadInfo& playhead);
        void renderKeyboard(int endSample);
        void finishBlock(juce::AudioBuffer<float>& buffer);

        // Visualizer helpers
        float getRotaryHornAngle() const { return rotarySpeaker.getHornAngle(); }
        float getRotaryDrumAngle() const { return rotarySpeaker.getDrumAngle(); }
        float getRotaryHornSpeed() const { return rotarySpeaker.getHornSpeed(); }
        float getRotaryDrumSpeed() const { return rotarySpeaker.getDrumSpeed(); }
        float getRotarySpeedMultiplier() const { return rotarySpeaker.getSpeedMultiplier(); }
        int getRotarySpeedMode() const { return rotarySpeaker.getSpeedMode(); }
        void setRotarySpeedMultiplier(float mult) { rotarySpeaker.setSpeedMultiplier(mult); }

        LfoMatrix& getLfoMatrix() { return lfoMatrix; }
        float getNeoLfo() const noexcept { return manuals[Upper].neoSpectral.getLfoValue(); }
        const LfoMatrix& getLfoMatrix() const { return lfoMatrix; }

        /** The key sounds on any manual */
        bool isNoteActive(int midiNote) const;
        int getActiveModelIndex() const { return manuals[Upper].model; }

        Registrations& getRegistrations() { return registrations; }
        NoteTuning& getTuning() { return tuning; }

    private:
        static constexpr int CONTROL_STEP = 64;

        struct Key
        {
            int soundingNote = -1; // after transpose; -1 = not sounding
            float velocity = 0.0f;
            bool heldByPedal = false;
            int channel = 1;
        };

        enum { Upper = 0, Lower, Pedal, NUM_MANUALS };

        /** One keyboard, with its own organ */
        struct Manual
        {
            HammondEngine hammond;
            VoxEngine vox;
            FarfisaEngine farfisa;
            BarrelEngine barrel;
            NeoSpectralEngine neoSpectral;

            int model = 0;
            std::array<Key, 128> keys {};
            std::array<float, 128> bend, level;        // of each sounding note, for MPE
            std::array<float, 128> targetBend, targetLevel;
            std::array<float, 16> gains {};            // drawbars, smoothed
            float volume = 1.0f;
            bool sustainPedal = false;
            int samplesSinceUsed = 1 << 30;

            Manual() { bend.fill(1.0f); level.fill(1.0f); targetBend.fill(1.0f); targetLevel.fill(1.0f); }
            OrganEngine& engine(int which) noexcept;
            OrganEngine& engine() noexcept { return engine(model); }
            template <typename Function> void forEachEngine(Function&& f) { f(hammond); f(vox); f(farfisa); f(barrel); f(neoSpectral); }
            void releaseKey(int key) noexcept;
            void releaseAll() noexcept;
            void setModel(int newModel);
        };

        int chooseManual(const juce::MidiMessage& msg) const noexcept;
        void updateModel();
        void updateExpression(int numSamples);
        void renderStep(int startSample, int numSamples);
        void renderManual(Manual& m, const float* harmonicGains, float* outL, float* outR, int numSamples, float bpm);

        NeoOrganParams::RawParams params;
        NeoOrganParams::RawParams otherParams; // for the lower manual and pedals: they have no percussion
        std::atomic<float> noPercussion { 0.0f };
        PlayheadInfo blockPlayhead;
        int rendered = 0;

        double currentSampleRate = 44100.0;
        int currentModel = 0;

        std::array<Manual, NUM_MANUALS> manuals;
        Registrations registrations;
        NoteTuning tuning;
        std::array<float, 128> noteHz;
        MpeInput mpe;

        // FX Chain
        ScannerVibrato scannerVibrato;
        TubeDrive tubeDrive;
        Cabinet cabinet;
        RotarySpeaker rotarySpeaker;
        DelayEffect delayEffect;
        ReverbEffect reverbEffect;

        // Temporary processing buffers
        std::vector<float> engineBufferL;
        std::vector<float> engineBufferR;
        std::vector<float> plainBufferL, plainBufferR; // manuals that skip the vibrato scanner
        std::vector<float> manualBufferL, manualBufferR;
        bool plainBufferUsed = false;

        // Keyboard and performance controls
        float pitchBend = 0.0f;    // wheel position, -1 to 1
        float smoothedBend = 0.0f; // semitones, including master tuning
        float smoothedMasterGain = -1.0f;

        // Harmonic LFO Matrix & Smoothers
        LfoMatrix lfoMatrix;
        std::array<float, 16> currentModulatedHarmonics {};
        std::array<float, 16> smoothedModulatedHarmonics {};
        std::array<float, 16> smoothedDepths {};
    };
}
