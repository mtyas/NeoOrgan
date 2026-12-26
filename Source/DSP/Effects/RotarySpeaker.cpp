#include "RotarySpeaker.h"
#include <cmath>

namespace NeoOrganDSP
{
    RotarySpeaker::RotarySpeaker()
    {
        hornDelayBuffer.resize(DELAY_BUFFER_SIZE, 0.0f);
    }

    void RotarySpeaker::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        crossoverLPF.setCutoff(800.0f, static_cast<float>(currentSampleRate));
        roomToneL.setCutoff(3200.0f, static_cast<float>(currentSampleRate));
        roomToneR.setCutoff(3200.0f, static_cast<float>(currentSampleRate));
        reset();
    }

    void RotarySpeaker::reset()
    {
        std::fill(hornDelayBuffer.begin(), hornDelayBuffer.end(), 0.0f);
        delayWritePos = 0;
        crossoverLPF.reset();
        roomToneL.reset();
        roomToneR.reset();
        swing = targetSwing;
        room = targetRoom;
        hornAngle = 0.0f;
        drumAngle = 0.0f;
        isFresh = true;
        currentHornSpeed = targetHornSpeed;
        currentDrumSpeed = targetDrumSpeed;
    }

    void RotarySpeaker::setSpeedMode(int mode)
    {
        speedMode = std::clamp(mode, 0, 2);
        switch (speedMode)
        {
            case 0: // Brake
                targetHornSpeed = 0.0f;
                targetDrumSpeed = 0.0f;
                break;
            case 1: // Chorale (Slow)
                targetHornSpeed = HORN_SLOW_HZ * speedMultiplier;
                targetDrumSpeed = DRUM_SLOW_HZ * speedMultiplier;
                break;
            case 2: // Tremolo (Fast)
                targetHornSpeed = HORN_FAST_HZ * speedMultiplier;
                targetDrumSpeed = DRUM_FAST_HZ * speedMultiplier;
                break;
        }
    }

    void RotarySpeaker::setSpeedMultiplier(float mult)
    {
        speedMultiplier = std::clamp(mult, 0.25f, 2.5f);
        setSpeedMode(speedMode);
    }

    void RotarySpeaker::setDrive(float newDrive)
    {
        targetDrive = std::clamp(newDrive, 0.0f, 1.0f);
    }

    void RotarySpeaker::setBalance(float hornDrumBalance)
    {
        targetBalance = std::clamp(hornDrumBalance, 0.0f, 1.0f);
    }

    void RotarySpeaker::setStereoWidth(float width)
    {
        targetWidth = std::clamp(width, 0.0f, 1.0f);
    }

    void RotarySpeaker::setMicDistance(float metres)
    {
        const float d = std::clamp(metres, 0.1f, 3.0f);
        // Close up, the horn's mouth sweeps past the microphone; from afar it hardly gets nearer or further
        targetSwing = std::clamp(std::pow(0.5f / d, 0.55f), 0.0f, 1.45f);
        targetRoom = std::clamp((d - 0.5f) / 2.5f, 0.0f, 1.0f) * 0.55f;
    }

    void RotarySpeaker::setRampTimes(float hornSeconds, float drumSeconds)
    {
        hornRampSeconds = std::clamp(hornSeconds, 0.01f, 30.0f);
        drumRampSeconds = std::clamp(drumSeconds, 0.01f, 30.0f);
    }

    void RotarySpeaker::setMix(float newMix)
    {
        targetMix = std::clamp(newMix, 0.0f, 1.0f);
    }

    float RotarySpeaker::readDelayInterpolated(float delaySamples) const noexcept
    {
        float readPos = static_cast<float>(delayWritePos) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float>(DELAY_BUFFER_SIZE);
        while (readPos >= static_cast<float>(DELAY_BUFFER_SIZE))
            readPos -= static_cast<float>(DELAY_BUFFER_SIZE);

        int idx0 = static_cast<int>(readPos);
        int idx1 = (idx0 + 1) % DELAY_BUFFER_SIZE;
        float frac = readPos - static_cast<float>(idx0);

        return hornDelayBuffer[idx0] + frac * (hornDelayBuffer[idx1] - hornDelayBuffer[idx0]);
    }

    void RotarySpeaker::process(const float* inputL, const float* inputR, float* outputL, float* outputR, int numSamples)
    {
        if (numSamples <= 0) return;

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);

        // Inertia per sample
        // Ramp times are to 95% of the way (three time constants). Coasting down takes a third longer.
        const auto coefficient = [invSampleRate](float seconds, bool slowingDown)
        {
            return 1.0f - std::exp(-3.0f * invSampleRate / (seconds * (slowingDown ? 1.33f : 1.0f)));
        };
        const float hornCoeff = coefficient(hornRampSeconds, targetHornSpeed < currentHornSpeed);
        const float drumCoeff = coefficient(drumRampSeconds, targetDrumSpeed < currentDrumSpeed);
        const float micCoeff = 1.0f - std::exp(-invSampleRate / 0.03f);

        if (isFresh)
        {
            isFresh = false;
            drive = targetDrive;
            balance = targetBalance;
            stereoWidth = targetWidth;
            mix = targetMix;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            drive += (targetDrive - drive) * micCoeff;
            balance += (targetBalance - balance) * micCoeff;
            stereoWidth += (targetWidth - stereoWidth) * micCoeff;
            mix += (targetMix - mix) * micCoeff;

            // Update speeds with physical inertia
            currentHornSpeed += (targetHornSpeed - currentHornSpeed) * hornCoeff;
            currentDrumSpeed += (targetDrumSpeed - currentDrumSpeed) * drumCoeff;

            // Increment rotor angles
            hornAngle += TWO_PI * currentHornSpeed * invSampleRate;
            if (hornAngle >= TWO_PI) hornAngle -= TWO_PI;

            drumAngle += TWO_PI * currentDrumSpeed * invSampleRate;
            if (drumAngle >= TWO_PI) drumAngle -= TWO_PI;

            // Mono sum input with auto-gain compensated saturation
            float inMono = 0.5f * (inputL[i] + inputR[i]);
            float drivenMono = inMono;
            if (drive > 0.0005f)
            {
                float dGain = 1.0f + drive * 3.0f;
                float compGain = 1.0f / (1.0f + drive * 1.5f);
                drivenMono = fastTanh(inMono * dGain) * compGain;
            }

            // Split into Bass (Drum) and Treble (Horn) via crossover filter
            float drumIn = crossoverLPF.process(drivenMono);
            float hornIn = drivenMono - drumIn;

            // Write horn signal to delay buffer
            hornDelayBuffer[delayWritePos] = hornIn;

            // Horn mic angles (stereo left and right virtual microphones)
            // Left mic at angle 0, right mic at angle PI * stereoWidth
            float micAngleOffset = HALF_PI * stereoWidth;
            float angleHornL = hornAngle + micAngleOffset;
            float angleHornR = hornAngle - micAngleOffset;

            // Horn Doppler pitch modulation via delay excursion
            float nominalDelay = 40.0f;
            float delayL = nominalDelay + hornDopplerDepthSamples * std::sin(angleHornL);
            float delayR = nominalDelay + hornDopplerDepthSamples * std::sin(angleHornR);

            float hornDelayedL = readDelayInterpolated(delayL);
            float hornDelayedR = readDelayInterpolated(delayR);

            // Horn Amplitude Modulation (cardioid horn directionality)
            float hornAmL = 0.5f * (1.0f + std::cos(angleHornL));
            float hornAmR = 0.5f * (1.0f + std::cos(angleHornR));
            // Horn directional high-end presence
            swing += (targetSwing - swing) * micCoeff;
            room += (targetRoom - room) * micCoeff;
            // The level swings around the same average at any distance
            float hornOutL = hornDelayedL * std::max(0.0f, 0.675f + swing * (0.65f * hornAmL - 0.325f));
            float hornOutR = hornDelayedR * std::max(0.0f, 0.675f + swing * (0.65f * hornAmR - 0.325f));
            if (room > 0.0005f)
            {
                // Walls answer with what the horn threw at them while it pointed the other way
                const float t = static_cast<float>(currentSampleRate) * 0.001f;
                const float back = std::sin(hornAngle + PI), side = std::cos(hornAngle);
                const float wallL = readDelayInterpolated(t * 6.1f + hornDopplerDepthSamples * back) * (1.0f - 0.8f * hornAmL)
                                  + readDelayInterpolated(t * 13.7f - hornDopplerDepthSamples * side) * 0.7f;
                const float wallR = readDelayInterpolated(t * 7.9f - hornDopplerDepthSamples * back) * (1.0f - 0.8f * hornAmR)
                                  + readDelayInterpolated(t * 11.3f + hornDopplerDepthSamples * side) * 0.7f;
                hornOutL = hornOutL * (1.0f - 0.35f * room) + room * roomToneL.process(wallL);
                hornOutR = hornOutR * (1.0f - 0.35f * room) + room * roomToneR.process(wallR);
            }

            // Drum Amplitude Modulation & bass dispersion
            float angleDrumL = drumAngle + micAngleOffset;
            float angleDrumR = drumAngle - micAngleOffset;
            float drumAmL = 0.65f + std::min(1.0f, swing) * 0.35f * std::cos(angleDrumL);
            float drumAmR = 0.65f + std::min(1.0f, swing) * 0.35f * std::cos(angleDrumR);
            float drumOutL = drumIn * drumAmL;
            float drumOutR = drumIn * drumAmR;

            // Balance between Horn and Drum
            float hornGain = balance * 2.0f;
            float drumGain = (1.0f - balance) * 2.0f;

            float rotaryOutL = hornOutL * hornGain + drumOutL * drumGain;
            float rotaryOutR = hornOutR * hornGain + drumOutR * drumGain;

            // Mix dry and wet
            outputL[i] = inputL[i] * (1.0f - mix) + rotaryOutL * mix;
            outputR[i] = inputR[i] * (1.0f - mix) + rotaryOutR * mix;

            delayWritePos = (delayWritePos + 1) % DELAY_BUFFER_SIZE;
        }
    }
}
