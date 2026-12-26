#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include "../../Common/AudioBufferUtils.h"

namespace NeoOrganDSP
{
    class RotarySpeaker
    {
    public:
        RotarySpeaker();
        ~RotarySpeaker() = default;

        void prepare(double sampleRate, int maxBlockSize);
        void reset();

        // 0 = Brake, 1 = Chorale (Slow), 2 = Tremolo (Fast)
        void setSpeedMode(int mode);
        void setSpeedMultiplier(float mult);
        float getSpeedMultiplier() const noexcept { return speedMultiplier; }
        int getSpeedMode() const noexcept { return speedMode; }

        void setDrive(float drive);
        void setBalance(float hornDrumBalance); // 0 = all drum, 1 = all horn
        void setStereoWidth(float width);
        void setMix(float mix);
        void setMicDistance(float metres); // 0.5 is the classic close pair
        void setRampTimes(float hornSeconds, float drumSeconds); // to get from slow to fast

        void process(const float* inputL, const float* inputR, float* outputL, float* outputR, int numSamples);

        // Accessors for UI visualizer
        float getHornAngle() const noexcept { return hornAngle; }
        float getDrumAngle() const noexcept { return drumAngle; }
        float getHornSpeed() const noexcept { return currentHornSpeed; }
        float getDrumSpeed() const noexcept { return currentDrumSpeed; }

    private:
        double currentSampleRate = 44100.0;
        float speedMultiplier = 1.0f;

        // Speed targets in Hz
        static constexpr float HORN_SLOW_HZ = 0.68f;  // ~40 RPM
        static constexpr float HORN_FAST_HZ = 6.80f;  // ~408 RPM
        static constexpr float DRUM_SLOW_HZ = 0.58f;  // ~35 RPM
        static constexpr float DRUM_FAST_HZ = 5.70f;  // ~342 RPM

        // How long the rotors take to change speed: a light horn, and a heavy drum on a slipping belt
        float hornRampSeconds = 1.0f;
        float drumRampSeconds = 4.5f;

        // What the microphones hear, for their distance: the swing in level, and the room
        float targetSwing = 1.0f, swing = 1.0f;
        float targetRoom = 0.0f, room = 0.0f;
        OnePoleLPF roomToneL, roomToneR;

        int speedMode = 1; // 1 = Slow
        float targetHornSpeed = HORN_SLOW_HZ;
        float targetDrumSpeed = DRUM_SLOW_HZ;
        float currentHornSpeed = HORN_SLOW_HZ;
        float currentDrumSpeed = DRUM_SLOW_HZ;

        float hornAngle = 0.0f;
        float drumAngle = 0.0f;

        // Where the knobs are, and where the sound is on its way there
        float targetDrive = 0.2f, drive = 0.2f;
        float targetBalance = 0.5f, balance = 0.5f;
        float targetWidth = 0.85f, stereoWidth = 0.85f;
        float targetMix = 0.8f, mix = 0.8f;
        bool isFresh = true;

        // Crossover filter (~800 Hz)
        OnePoleLPF crossoverLPF;

        // Delay lines for horn Doppler modulation
        static constexpr int DELAY_BUFFER_SIZE = 4096;
        std::vector<float> hornDelayBuffer;
        int delayWritePos = 0;
        float hornDopplerDepthSamples = 22.0f; // Max excursion ~0.5ms

        float readDelayInterpolated(float delaySamples) const noexcept;
    };
}
