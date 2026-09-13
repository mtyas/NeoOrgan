#include "ScannerVibrato.h"
#include <cmath>

namespace NeoOrganDSP
{
    ScannerVibrato::ScannerVibrato()
    {
        delayBufferL.resize(DELAY_LINE_SIZE, 0.0f);
        delayBufferR.resize(DELAY_LINE_SIZE, 0.0f);
    }

    void ScannerVibrato::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;

        // Realistic LC line tap delay progression (~0.12 ms to ~1.0 ms)
        float maxDelayMs = 1.0f;
        for (int i = 0; i < NUM_TAPS; ++i)
        {
            float norm = static_cast<float>(i + 1) / static_cast<float>(NUM_TAPS);
            tapDelays[i] = (norm * maxDelayMs * 0.001f) * static_cast<float>(currentSampleRate);
        }

        reset();
    }

    void ScannerVibrato::reset()
    {
        std::fill(delayBufferL.begin(), delayBufferL.end(), 0.0f);
        std::fill(delayBufferR.begin(), delayBufferR.end(), 0.0f);
        writePos = 0;
        scannerPhase = 0.0f;
    }

    void ScannerVibrato::setMode(int mode)
    {
        currentMode = std::clamp(mode, 0, 6);
    }

    float ScannerVibrato::readInterpolated(const std::vector<float>& buffer, float delaySamples) const noexcept
    {
        float readPos = static_cast<float>(writePos) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float>(DELAY_LINE_SIZE);
        while (readPos >= static_cast<float>(DELAY_LINE_SIZE))
            readPos -= static_cast<float>(DELAY_LINE_SIZE);

        int idx0 = static_cast<int>(readPos);
        int idx1 = (idx0 + 1) % DELAY_LINE_SIZE;
        float frac = readPos - static_cast<float>(idx0);

        return buffer[idx0] + frac * (buffer[idx1] - buffer[idx0]);
    }

    void ScannerVibrato::process(const float* inputL, const float* inputR, float* outputL, float* outputR, int numSamples)
    {
        if (currentMode == 0) // Off: passthrough
        {
            if (inputL != outputL)
                std::copy(inputL, inputL + numSamples, outputL);
            if (inputR != outputR)
                std::copy(inputR, inputR + numSamples, outputR);
            return;
        }

        // Depth based on mode
        // 1: V-1, 2: C-1, 3: V-2, 4: C-2, 5: V-3, 6: C-3
        float depthScale = 1.0f;
        bool isChorus = false;

        switch (currentMode)
        {
            case 1: depthScale = 0.40f; isChorus = false; break;
            case 2: depthScale = 0.40f; isChorus = true;  break;
            case 3: depthScale = 0.70f; isChorus = false; break;
            case 4: depthScale = 0.70f; isChorus = true;  break;
            case 5: depthScale = 1.00f; isChorus = false; break;
            case 6: depthScale = 1.00f; isChorus = true;  break;
        }

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        const float phaseInc = TWO_PI * scannerRateHz * invSampleRate;

        for (int i = 0; i < numSamples; ++i)
        {
            delayBufferL[writePos] = inputL[i];
            delayBufferR[writePos] = inputR[i];

            // Scanner rotor sweeps back and forth across the LC taps
            scannerPhase += phaseInc;
            if (scannerPhase >= TWO_PI) scannerPhase -= TWO_PI;

            // Normalized tap position from 0 to NUM_TAPS - 1
            float scanMod = 0.5f * (1.0f + std::sin(scannerPhase));
            float tapIndexFloat = scanMod * static_cast<float>(NUM_TAPS - 1) * depthScale;

            int tap0 = static_cast<int>(tapIndexFloat);
            int tap1 = std::min(tap0 + 1, NUM_TAPS - 1);
            float tapFrac = tapIndexFloat - static_cast<float>(tap0);

            float delaySamples = tapDelays[tap0] + tapFrac * (tapDelays[tap1] - tapDelays[tap0]);

            float wetL = readInterpolated(delayBufferL, delaySamples);
            float wetR = readInterpolated(delayBufferR, delaySamples);

            if (isChorus)
            {
                // Chorus mixes 50% dry and 50% wet for lush acoustic interference
                outputL[i] = 0.5f * (inputL[i] + wetL);
                outputR[i] = 0.5f * (inputR[i] + wetR);
            }
            else
            {
                // Pure vibrato (100% pitch modulation)
                outputL[i] = wetL;
                outputR[i] = wetR;
            }

            writePos = (writePos + 1) % DELAY_LINE_SIZE;
        }
    }
}
