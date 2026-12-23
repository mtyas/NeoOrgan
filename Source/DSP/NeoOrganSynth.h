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
        const LfoMatrix& getLfoMatrix() const { return lfoMatrix; }

        bool isNoteActive(int midiNote) const;
        int getActiveModelIndex() const { return currentModel; }

    private:
        static constexpr int CONTROL_STEP = 64;

        struct Key
        {
            int soundingNote = -1; // after transpose; -1 = not sounding
            float velocity = 0.0f;
            bool heldByPedal = false;
        };

        OrganEngine& activeEngine() noexcept;
        void releaseAll() noexcept;
        void releaseKey(int key) noexcept;
        void updateModel();
        void renderStep(int startSample, int numSamples);

        NeoOrganParams::RawParams params;
        PlayheadInfo blockPlayhead;
        int rendered = 0;

        double currentSampleRate = 44100.0;
        int currentModel = 0;

        // Sound engines
        HammondEngine hammond;
        VoxEngine vox;
        FarfisaEngine farfisa;
        BarrelEngine barrel;
        NeoSpectralEngine neoSpectral;

        // FX Chain
        ScannerVibrato scannerVibrato;
        TubeDrive tubeDrive;
        RotarySpeaker rotarySpeaker;
        DelayEffect delayEffect;
        ReverbEffect reverbEffect;

        // Temporary processing buffers
        std::vector<float> engineBufferL;
        std::vector<float> engineBufferR;

        // Keyboard and performance controls
        std::array<Key, 128> keys {};
        bool sustainPedal = false;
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
