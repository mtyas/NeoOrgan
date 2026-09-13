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
        reset();
    }

    void RotarySpeaker::reset()
    {
        std::fill(hornDelayBuffer.begin(), hornDelayBuffer.end(), 0.0f);
        delayWritePos = 0;
        crossoverLPF.reset();
        hornAngle = 0.0f;
        drumAngle = 0.0f;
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
        drive = std::clamp(newDrive, 0.0f, 1.0f);
    }

    void RotarySpeaker::setBalance(float hornDrumBalance)
    {
        balance = std::clamp(hornDrumBalance, 0.0f, 1.0f);
    }

    void RotarySpeaker::setStereoWidth(float width)
    {
        stereoWidth = std::clamp(width, 0.0f, 1.0f);
    }

    void RotarySpeaker::setMix(float newMix)
    {
        mix = std::clamp(newMix, 0.0f, 1.0f);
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
        const float driveGain = 1.0f + drive * 3.5f;

        // Inertia per sample
        const float hornCoeff = (targetHornSpeed > currentHornSpeed) ? (hornAccelRate * 44100.0f * invSampleRate)
                                                                     : (hornDecelRate * 44100.0f * invSampleRate);
        const float drumCoeff = (targetDrumSpeed > currentDrumSpeed) ? (drumAccelRate * 44100.0f * invSampleRate)
                                                                     : (drumDecelRate * 44100.0f * invSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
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
            if (drive > 0.01f)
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
            float hornOutL = hornDelayedL * (0.35f + 0.65f * hornAmL);
            float hornOutR = hornDelayedR * (0.35f + 0.65f * hornAmR);

            // Drum Amplitude Modulation & bass dispersion
            float angleDrumL = drumAngle + micAngleOffset;
            float angleDrumR = drumAngle - micAngleOffset;
            float drumAmL = 0.65f + 0.35f * std::cos(angleDrumL);
            float drumAmR = 0.65f + 0.35f * std::cos(angleDrumR);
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
