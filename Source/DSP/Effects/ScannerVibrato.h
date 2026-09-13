#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include "../../Common/AudioBufferUtils.h"

namespace NeoOrganDSP
{
    class ScannerVibrato
    {
    public:
        ScannerVibrato();
        ~ScannerVibrato() = default;

        void prepare(double sampleRate, int maxBlockSize);
        void reset();

        // 0: Off, 1: V-1, 2: C-1, 3: V-2, 4: C-2, 5: V-3, 6: C-3
        void setMode(int mode);

        void process(const float* inputL, const float* inputR, float* outputL, float* outputR, int numSamples);

    private:
        double currentSampleRate = 44100.0;
        int currentMode = 0;

        static constexpr int NUM_TAPS = 9;
        static constexpr int DELAY_LINE_SIZE = 1024;
        std::vector<float> delayBufferL;
        std::vector<float> delayBufferR;
        int writePos = 0;

        float scannerPhase = 0.0f;
        float scannerRateHz = 6.85f; // Standard Hammond scanner speed

        // Delay amounts per tap in samples
        float tapDelays[NUM_TAPS];

        float readInterpolated(const std::vector<float>& buffer, float delaySamples) const noexcept;
    };
}
