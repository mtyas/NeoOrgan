#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include "../../Common/AudioBufferUtils.h"

namespace NeoOrganDSP
{
    class ReverbEffect
    {
    public:
        enum Mode
        {
            CathedralHall = 0,
            SpringTank,
            ChurchPlate,
            AmbientCloud
        };

        ReverbEffect() = default;
        ~ReverbEffect() = default;

        void prepare(double sampleRate, int maxBlockSize)
        {
            juce::ignoreUnused(maxBlockSize);
            currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
            float sr = static_cast<float>(currentSampleRate);
            float scale = sr / 44100.0f;

            // 1. Cathedral Buffers (Untouched)
            preDelayBufferL.assign(static_cast<size_t>(sr * 0.15f), 0.0f);
            preDelayBufferR.assign(static_cast<size_t>(sr * 0.15f), 0.0f);
            preDelayWrite = 0;

            static const float catDelayMs[8] = { 25.3f, 26.9f, 29.0f, 30.7f, 32.2f, 33.8f, 35.3f, 36.7f };
            for (int i = 0; i < 8; ++i)
            {
                int len = static_cast<int>(sr * catDelayMs[i] * 0.001f);
                catCombBuffers[i].assign(std::max(16, len), 0.0f);
                catCombIndices[i] = 0;
                catCombFilterStore[i] = 0.0f;
            }

            static const float catApMs[4] = { 5.1f, 7.7f, 10.0f, 12.6f };
            for (int i = 0; i < 4; ++i)
            {
                int len = static_cast<int>(sr * catApMs[i] * 0.001f);
                catApBuffers[i].assign(std::max(8, len), 0.0f);
                catApIndices[i] = 0;
            }

            // 2. Spring Tank Buffers (Confirmed Good by User)
            static const int springChirpDelays[3] = { 14, 27, 43 };
            for (int i = 0; i < 3; ++i)
            {
                int d = std::max(4, static_cast<int>(std::round(springChirpDelays[i] * scale)));
                springChirpBufL[i].assign(d, 0.0f);
                springChirpBufR[i].assign(d, 0.0f);
                springChirpIdxL[i] = 0;
                springChirpIdxR[i] = 0;
            }

            springTankBuf1.assign(static_cast<size_t>(sr * 0.16f), 0.0f);
            springTankBuf2.assign(static_cast<size_t>(sr * 0.16f), 0.0f);
            springTankBuf3.assign(static_cast<size_t>(sr * 0.16f), 0.0f);
            springTankBuf4.assign(static_cast<size_t>(sr * 0.16f), 0.0f);
            springWrite1 = springWrite2 = springWrite3 = springWrite4 = 0;
            springDamp1 = springDamp2 = springDamp3 = springDamp4 = 0.0f;
            springLfoPhase = 0.0f;

            springHpIn.reset();
            const int tank = springTank;
            springTank = -1; // sets the filters for this sample rate
            setSpringTank(tank);

            // 3. Church Plate Buffers (Multi-Allpass In-Loop Diffusion - Zero Repeating Delay)
            static const int plateInputDelays[4] = { 142, 107, 379, 277 };
            for (int i = 0; i < 4; ++i)
            {
                int d = std::max(4, static_cast<int>(std::round(plateInputDelays[i] * scale)));
                plateInputApBuffers[i].assign(d, 0.0f);
                plateInputApIndices[i] = 0;
            }

            int pApLenA1 = std::max(4, static_cast<int>(std::round(317 * scale)));
            int pApLenA2 = std::max(4, static_cast<int>(std::round(520 * scale)));
            plateApBufA1.assign(pApLenA1, 0.0f);
            plateApBufA2.assign(pApLenA2, 0.0f);
            plateApIdxA1 = plateApIdxA2 = 0;

            plateDelayBufA1.assign(static_cast<size_t>(sr * 0.12f), 0.0f);
            plateDelayBufA2.assign(static_cast<size_t>(sr * 0.12f), 0.0f);
            plateWriteA1 = plateWriteA2 = 0;

            int pApLenB1 = std::max(4, static_cast<int>(std::round(384 * scale)));
            int pApLenB2 = std::max(4, static_cast<int>(std::round(595 * scale)));
            plateApBufB1.assign(pApLenB1, 0.0f);
            plateApBufB2.assign(pApLenB2, 0.0f);
            plateApIdxB1 = plateApIdxB2 = 0;

            plateDelayBufB1.assign(static_cast<size_t>(sr * 0.12f), 0.0f);
            plateDelayBufB2.assign(static_cast<size_t>(sr * 0.12f), 0.0f);
            plateWriteB1 = plateWriteB2 = 0;

            plateDampStoreA = plateDampStoreB = 0.0f;
            plateHpA.reset();
            plateHpB.reset();
            plateLfoPhase = 0.0f;

            // 4. Ambient Cloud Buffers
            static const int cloudInputDelays[4] = { 211, 337, 499, 709 };
            for (int i = 0; i < 4; ++i)
            {
                int d = std::max(4, static_cast<int>(std::round(cloudInputDelays[i] * scale)));
                cloudInputApBuffers[i].assign(d, 0.0f);
                cloudInputApIndices[i] = 0;
            }

            for (int i = 0; i < 4; ++i)
            {
                cloudTankBuffers[i].assign(static_cast<size_t>(sr * 0.55f), 0.0f);
                cloudTankWrites[i] = 0;
                cloudDampStores[i] = 0.0f;
            }

            static const int cloudApDelays[4] = { 948, 1204, 1490, 1790 };
            for (int i = 0; i < 4; ++i)
            {
                int d = std::max(4, static_cast<int>(std::round(cloudApDelays[i] * scale)));
                cloudApBuffers[i].assign(d, 0.0f);
                cloudApIndices[i] = 0;
            }

            shimmerBuffer.assign(static_cast<size_t>(sr * 0.25f), 0.0f);
            shimmerWrite = 0;
            shimmerPhasor = 0.0f;

            int shimApLen = std::max(4, static_cast<int>(std::round(855 * scale)));
            shimmerApBuffer.assign(shimApLen, 0.0f);
            shimmerApIdx = 0;

            shimmerLpf.setCutoff(4200.0f, sr);
            cloudLfoPhase = 0.0f;

            reset();
        }

        void reset()
        {
            std::fill(preDelayBufferL.begin(), preDelayBufferL.end(), 0.0f);
            std::fill(preDelayBufferR.begin(), preDelayBufferR.end(), 0.0f);
            preDelayWrite = 0;

            for (auto& cb : catCombBuffers) std::fill(cb.begin(), cb.end(), 0.0f);
            std::fill(catCombIndices.begin(), catCombIndices.end(), 0);
            std::fill(catCombFilterStore.begin(), catCombFilterStore.end(), 0.0f);
            for (auto& ab : catApBuffers) std::fill(ab.begin(), ab.end(), 0.0f);
            std::fill(catApIndices.begin(), catApIndices.end(), 0);

            for (auto& b : springChirpBufL) std::fill(b.begin(), b.end(), 0.0f);
            for (auto& b : springChirpBufR) std::fill(b.begin(), b.end(), 0.0f);
            std::fill(springChirpIdxL.begin(), springChirpIdxL.end(), 0);
            std::fill(springChirpIdxR.begin(), springChirpIdxR.end(), 0);
            std::fill(springTankBuf1.begin(), springTankBuf1.end(), 0.0f);
            std::fill(springTankBuf2.begin(), springTankBuf2.end(), 0.0f);
            std::fill(springTankBuf3.begin(), springTankBuf3.end(), 0.0f);
            std::fill(springTankBuf4.begin(), springTankBuf4.end(), 0.0f);
            springWrite1 = springWrite2 = springWrite3 = springWrite4 = 0;
            springDamp1 = springDamp2 = springDamp3 = springDamp4 = 0.0f;
            springLfoPhase = 0.0f;
            springHpIn.reset();
            springLpfIn.reset();
            springCoilsL.fill({});
            springCoilsR.fill({});

            for (auto& b : plateInputApBuffers) std::fill(b.begin(), b.end(), 0.0f);
            std::fill(plateInputApIndices.begin(), plateInputApIndices.end(), 0);
            std::fill(plateApBufA1.begin(), plateApBufA1.end(), 0.0f);
            std::fill(plateApBufA2.begin(), plateApBufA2.end(), 0.0f);
            std::fill(plateApBufB1.begin(), plateApBufB1.end(), 0.0f);
            std::fill(plateApBufB2.begin(), plateApBufB2.end(), 0.0f);
            plateApIdxA1 = plateApIdxA2 = plateApIdxB1 = plateApIdxB2 = 0;
            std::fill(plateDelayBufA1.begin(), plateDelayBufA1.end(), 0.0f);
            std::fill(plateDelayBufA2.begin(), plateDelayBufA2.end(), 0.0f);
            std::fill(plateDelayBufB1.begin(), plateDelayBufB1.end(), 0.0f);
            std::fill(plateDelayBufB2.begin(), plateDelayBufB2.end(), 0.0f);
            plateWriteA1 = plateWriteA2 = plateWriteB1 = plateWriteB2 = 0;
            plateDampStoreA = plateDampStoreB = 0.0f;
            plateHpA.reset();
            plateHpB.reset();
            plateLfoPhase = 0.0f;

            for (auto& b : cloudInputApBuffers) std::fill(b.begin(), b.end(), 0.0f);
            std::fill(cloudInputApIndices.begin(), cloudInputApIndices.end(), 0);
            for (auto& b : cloudTankBuffers) std::fill(b.begin(), b.end(), 0.0f);
            std::fill(cloudTankWrites.begin(), cloudTankWrites.end(), 0);
            std::fill(cloudDampStores.begin(), cloudDampStores.end(), 0.0f);
            for (auto& b : cloudApBuffers) std::fill(b.begin(), b.end(), 0.0f);
            std::fill(cloudApIndices.begin(), cloudApIndices.end(), 0);
            std::fill(shimmerBuffer.begin(), shimmerBuffer.end(), 0.0f);
            shimmerWrite = 0;
            shimmerPhasor = 0.0f;
            std::fill(shimmerApBuffer.begin(), shimmerApBuffer.end(), 0.0f);
            shimmerApIdx = 0;
            shimmerLpf.reset();
            cloudLfoPhase = 0.0f;
        }

        void setMode(int modeIndex)
        {
            currentMode = std::clamp(modeIndex, 0, 3);
        }

        /** Which spring tank: 0 is the original; see getSpringNames() */
        void setSpringTank(int tank) noexcept
        {
            tank = std::clamp(tank, 0, 3);
            if (tank == springTank) return;
            springTank = tank;
            const float hz[] = { 2300.0f, 2900.0f, 1700.0f, 3600.0f }, top[] = { 5200.0f, 4600.0f, 4000.0f, 6500.0f };
            const auto rate = static_cast<float>(currentSampleRate);
            springLpfIn.setCutoff(top[tank], rate);
            springCoilFilterL.setParameters(hz[tank], 1.35f, rate);
            springCoilFilterR.setParameters(hz[tank], 1.35f, rate);
        }

        void setParameters(float decaySeconds, float dampingNorm, float roomSizeNorm, float mixNorm)
        {
            mix = std::clamp(mixNorm, 0.0f, 1.0f);
            decaySec = std::clamp(decaySeconds, 0.2f, 15.0f);
            damping = std::clamp(dampingNorm, 0.0f, 1.0f);
            roomSize = std::clamp(roomSizeNorm, 0.1f, 1.0f);

            float baseFeedback = 1.0f - (1.0f / (decaySec * 1.5f + 1.0f));

            switch (currentMode)
            {
                case CathedralHall:
                    catFeedback = std::clamp(0.72f + 0.26f * baseFeedback, 0.6f, 0.985f);
                    catDamping = std::clamp(0.15f + damping * 0.55f, 0.05f, 0.85f);
                    break;

                case SpringTank:
                    springFeedback = std::clamp(0.55f + 0.36f * baseFeedback, 0.45f, 0.91f);
                    springDampingCoeff = std::clamp(0.12f + damping * 0.55f, 0.08f, 0.75f);
                    break;

                case ChurchPlate:
                {
                    float loopAvgDelay = 0.052f * (0.75f + 0.60f * roomSize);
                    float targetFb = std::pow(0.001f, loopAvgDelay / std::max(0.6f, decaySec));
                    plateFeedback = std::clamp(targetFb, 0.60f, 0.945f);
                    plateDampingCoeff = std::clamp(0.08f + damping * 0.40f, 0.04f, 0.60f);
                    break;
                }

                case AmbientCloud:
                {
                    float avgDelay = 0.14f * (0.85f + 0.85f * roomSize);
                    float targetFb = std::pow(0.001f, (avgDelay / std::max(1.0f, decaySec)));
                    cloudFeedback = std::clamp(targetFb, 0.75f, 0.975f);
                    cloudDampingCoeff = std::clamp(0.04f + damping * 0.38f, 0.02f, 0.55f);
                    shimmerAmount = std::clamp(0.20f + roomSize * 0.35f, 0.15f, 0.60f);
                    break;
                }
            }
        }

        void process(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (mix <= 0.001f)
            {
                if (inL != outL) std::copy(inL, inL + numSamples, outL);
                if (inR != outR) std::copy(inR, inR + numSamples, outR);
                return;
            }

            wetBufferL.resize(numSamples);
            wetBufferR.resize(numSamples);

            switch (currentMode)
            {
                case CathedralHall: processCathedral(inL, inR, wetBufferL.data(), wetBufferR.data(), numSamples); break;
                case SpringTank:    processSpring(inL, inR, wetBufferL.data(), wetBufferR.data(), numSamples);    break;
                case ChurchPlate:   processPlate(inL, inR, wetBufferL.data(), wetBufferR.data(), numSamples);     break;
                case AmbientCloud:  processCloud(inL, inR, wetBufferL.data(), wetBufferR.data(), numSamples);     break;
            }

            for (int i = 0; i < numSamples; ++i)
            {
                outL[i] = inL[i] * (1.0f - mix) + wetBufferL[i] * mix;
                outR[i] = inR[i] * (1.0f - mix) + wetBufferR[i] * mix;
            }
        }

    private:
        double currentSampleRate = 44100.0;
        int currentMode = CathedralHall;
        float mix = 0.30f;
        float decaySec = 3.5f;
        float damping = 0.5f;
        float roomSize = 0.75f;

        // Cathedral params
        float catFeedback = 0.88f;
        float catDamping = 0.4f;

        // Spring params
        float springFeedback = 0.75f;
        float springDampingCoeff = 0.35f;
        float springLfoPhase = 0.0f;
        int springTank = 0;
        // Two samples each, whatever the sample rate: a coil passes its low notes later than its high ones
        struct Coil
        {
            float z1 = 0.0f, z2 = 0.0f;
            float process(float x, float g) noexcept
            {
                const float v = x - g * z2, y = g * v + z2;
                z2 = z1;
                z1 = v;
                return y;
            }
        };
        std::array<Coil, 12> springCoilsL {}, springCoilsR {};

        // Plate params
        float plateFeedback = 0.60f;
        float plateDampingCoeff = 0.30f;
        float plateLfoPhase = 0.0f;

        // Cloud params
        float cloudFeedback = 0.85f;
        float cloudDampingCoeff = 0.15f;
        float cloudLfoPhase = 0.0f;
        float shimmerAmount = 0.30f;

        // Buffers
        std::vector<float> preDelayBufferL;
        std::vector<float> preDelayBufferR;
        size_t preDelayWrite = 0;

        // Cathedral buffers
        std::array<std::vector<float>, 8> catCombBuffers;
        std::array<size_t, 8> catCombIndices {};
        std::array<float, 8> catCombFilterStore {};
        std::array<std::vector<float>, 4> catApBuffers;
        std::array<size_t, 4> catApIndices {};

        // Spring Tank buffers
        std::array<std::vector<float>, 3> springChirpBufL;
        std::array<std::vector<float>, 3> springChirpBufR;
        std::array<size_t, 3> springChirpIdxL {};
        std::array<size_t, 3> springChirpIdxR {};
        std::vector<float> springTankBuf1, springTankBuf2, springTankBuf3, springTankBuf4;
        size_t springWrite1 = 0, springWrite2 = 0, springWrite3 = 0, springWrite4 = 0;
        float springDamp1 = 0.0f, springDamp2 = 0.0f, springDamp3 = 0.0f, springDamp4 = 0.0f;
        DCBlocker springHpIn;
        OnePoleLPF springLpfIn;
        StateVariableFilter springCoilFilterL, springCoilFilterR;

        // Plate buffers (Multi-Allpass In-Loop Architecture)
        std::array<std::vector<float>, 4> plateInputApBuffers;
        std::array<size_t, 4> plateInputApIndices {};

        std::vector<float> plateApBufA1, plateApBufA2;
        size_t plateApIdxA1 = 0, plateApIdxA2 = 0;
        std::vector<float> plateDelayBufA1, plateDelayBufA2;
        size_t plateWriteA1 = 0, plateWriteA2 = 0;

        std::vector<float> plateApBufB1, plateApBufB2;
        size_t plateApIdxB1 = 0, plateApIdxB2 = 0;
        std::vector<float> plateDelayBufB1, plateDelayBufB2;
        size_t plateWriteB1 = 0, plateWriteB2 = 0;

        float plateDampStoreA = 0.0f, plateDampStoreB = 0.0f;
        DCBlocker plateHpA, plateHpB;

        // Ambient Cloud buffers
        std::array<std::vector<float>, 4> cloudInputApBuffers;
        std::array<size_t, 4> cloudInputApIndices {};
        std::array<std::vector<float>, 4> cloudTankBuffers;
        std::array<size_t, 4> cloudTankWrites {};
        std::array<float, 4> cloudDampStores {};
        std::array<std::vector<float>, 4> cloudApBuffers;
        std::array<size_t, 4> cloudApIndices {};
        std::vector<float> shimmerBuffer;
        size_t shimmerWrite = 0;
        float shimmerPhasor = 0.0f;
        std::vector<float> shimmerApBuffer;
        size_t shimmerApIdx = 0;
        OnePoleLPF shimmerLpf;

        std::vector<float> wetBufferL;
        std::vector<float> wetBufferR;

        // Canonical unit-gain Schroeder allpass filter: strictly unitary |H(e^jw)| == 1.0 at all frequencies
        static inline float processAllpass(float in, std::vector<float>& buf, size_t& idx, float g) noexcept
        {
            float bufOut = buf[idx];
            float v = in + g * bufOut;
            float out = bufOut - g * v;
            buf[idx] = v;
            idx = (idx + 1) % buf.size();
            return out;
        }

        // Helper: Smooth Linear interpolated reading from circular buffer with safe modulo
        static inline float readInterpolated(const std::vector<float>& buf, size_t writePos, float delaySamples) noexcept
        {
            size_t sz = buf.size();
            if (sz == 0) return 0.0f;

            float readPos = static_cast<float>(writePos) - delaySamples;
            while (readPos < 0.0f) readPos += static_cast<float>(sz);
            while (readPos >= static_cast<float>(sz)) readPos -= static_cast<float>(sz);

            size_t i1 = static_cast<size_t>(readPos);
            size_t i2 = (i1 + 1) % sz;
            float frac = readPos - static_cast<float>(i1);
            return buf[i1] * (1.0f - frac) + buf[i2] * frac;
        }

        // =========================================================================
        // 1. Cathedral Hall (Sacred Space: 45ms predelay, early reflections, 8 combs)
        // =========================================================================
        void processCathedral(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (preDelayBufferL.empty()) return;
            size_t preDelayLen = static_cast<size_t>(currentSampleRate * 0.045f * (0.5f + 0.5f * roomSize));
            preDelayLen = std::clamp(preDelayLen, size_t(1), preDelayBufferL.size() - 1);

            for (int s = 0; s < numSamples; ++s)
            {
                preDelayBufferL[preDelayWrite] = inL[s];
                preDelayBufferR[preDelayWrite] = inR[s];

                size_t readPos = (preDelayWrite + preDelayBufferL.size() - preDelayLen) % preDelayBufferL.size();
                float preL = preDelayBufferL[readPos];
                float preR = preDelayBufferR[readPos];
                preDelayWrite = (preDelayWrite + 1) % preDelayBufferL.size();

                float erL = preL * 0.6f + preR * 0.2f;
                float erR = preR * 0.6f + preL * 0.2f;
                float inputMono = (erL + erR) * 0.5f;

                float combSumL = 0.0f;
                float combSumR = 0.0f;

                for (int c = 0; c < 8; ++c)
                {
                    auto& cb = catCombBuffers[c];
                    size_t cIdx = catCombIndices[c];

                    float delayed = cb[cIdx];
                    catCombFilterStore[c] = delayed * (1.0f - catDamping) + catCombFilterStore[c] * catDamping;

                    if (std::abs(catCombFilterStore[c]) < 1e-15f) catCombFilterStore[c] = 0.0f;

                    cb[cIdx] = inputMono + catCombFilterStore[c] * catFeedback;
                    catCombIndices[c] = (cIdx + 1) % cb.size();

                    if (c % 2 == 0) combSumL += delayed;
                    else            combSumR += delayed;
                }

                float apL = combSumL * 0.25f;
                float apR = combSumR * 0.25f;

                for (int a = 0; a < 4; ++a)
                {
                    if (a % 2 == 0)
                        apL = processAllpass(apL, catApBuffers[a], catApIndices[a], 0.65f);
                    else
                        apR = processAllpass(apR, catApBuffers[a], catApIndices[a], 0.65f);
                }

                outL[s] = (erL * 0.25f + apL * 0.85f);
                outR[s] = (erR * 0.25f + apR * 0.85f);
            }
        }

        // =========================================================================
        // 2. Spring Tank (Confirmed Good by User - Preserved)
        // =========================================================================
        void processSpring(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (springTankBuf1.empty() || springTankBuf2.empty()) return;

            float lfoInc = static_cast<float>(1.8 * juce::MathConstants<double>::twoPi / currentSampleRate);
            // Original, short (two springs in a combo), long (three in a console), and a cheap one that rattles
            struct Tank { float length, chirp, wobble, ringing, level; int turns; };
            static constexpr Tank tanks[] = { { 1.0f, 1.0f, 3.0f, 1.0f, 1.0f, 1 }, { 0.62f, 1.18f, 2.0f, 0.94f, 1.0f, 2 },
                                              { 1.5f, 1.25f, 4.0f, 1.05f, 0.95f, 3 }, { 0.45f, 1.45f, 11.0f, 1.02f, 0.9f, 4 } };
            const auto& tank = tanks[springTank];
            const float ring = std::min(0.93f, springFeedback * tank.ringing);

            float sizeScale = (0.85f + 0.30f * roomSize) * tank.length;

            float baseD1 = static_cast<float>(currentSampleRate * 0.0482f * sizeScale);
            float baseD2 = static_cast<float>(currentSampleRate * 0.0674f * sizeScale);
            float baseD3 = static_cast<float>(currentSampleRate * 0.0565f * sizeScale);
            float baseD4 = static_cast<float>(currentSampleRate * 0.0791f * sizeScale);

            for (int s = 0; s < numSamples; ++s)
            {
                springLfoPhase += lfoInc;
                if (springLfoPhase > juce::MathConstants<float>::twoPi)
                    springLfoPhase -= juce::MathConstants<float>::twoPi;

                float inMono = (inL[s] + inR[s]) * 0.5f;
                float filtered = springLpfIn.process(springHpIn.process(inMono));
                float driven = fastTanh(filtered * 1.4f) * 0.75f;

                float dispL = driven;
                float dispR = driven;
                for (int i = 0; i < 3; ++i)
                {
                    float g = ((i == 0) ? 0.50f : (i == 1) ? 0.46f : 0.42f) * tank.chirp;
                    dispL = processAllpass(dispL, springChirpBufL[i], springChirpIdxL[i], g);
                    dispR = processAllpass(dispR, springChirpBufR[i], springChirpIdxR[i], g);
                }

                // More turns of the coil spread the notes further: the "boing"
                for (size_t t = 0; t < static_cast<size_t>(tank.turns - 1) * 4; ++t)
                {
                    dispL = springCoilsL[t].process(dispL, 0.62f);
                    dispR = springCoilsR[t].process(dispR, 0.60f);
                }

                float lpL, hpL, bpL, notchL;
                float lpR, hpR, bpR, notchR;
                springCoilFilterL.process(dispL, lpL, hpL, bpL, notchL);
                springCoilFilterR.process(dispR, lpR, hpR, bpR, notchR);

                float springInL = dispL * 0.72f + bpL * 0.28f;
                float springInR = dispR * 0.72f + bpR * 0.28f;

                float mod1 = std::sin(springLfoPhase) * tank.wobble;
                float mod2 = std::cos(springLfoPhase * 1.18f) * tank.wobble;

                float del1 = readInterpolated(springTankBuf1, springWrite1, baseD1 + mod1);
                float del2 = readInterpolated(springTankBuf2, springWrite2, baseD2 - mod1);
                float del3 = readInterpolated(springTankBuf3, springWrite3, baseD3 + mod2);
                float del4 = readInterpolated(springTankBuf4, springWrite4, baseD4 - mod2);

                springDamp1 = del1 * (1.0f - springDampingCoeff) + springDamp1 * springDampingCoeff;
                springDamp2 = del2 * (1.0f - springDampingCoeff) + springDamp2 * springDampingCoeff;
                springDamp3 = del3 * (1.0f - springDampingCoeff) + springDamp3 * springDampingCoeff;
                springDamp4 = del4 * (1.0f - springDampingCoeff) + springDamp4 * springDampingCoeff;

                float fb1 = softLimit((springDamp2 * 0.90f - springDamp3 * 0.14f) * ring);
                float fb2 = softLimit((springDamp1 * 0.90f - springDamp4 * 0.14f) * ring);
                float fb3 = softLimit((springDamp4 * 0.90f - springDamp1 * 0.14f) * ring);
                float fb4 = softLimit((springDamp3 * 0.90f - springDamp2 * 0.14f) * ring);

                springTankBuf1[springWrite1] = springInL * 0.55f + fb1;
                springTankBuf2[springWrite2] = springInR * 0.55f + fb2;
                springTankBuf3[springWrite3] = springInL * 0.45f + fb3;
                springTankBuf4[springWrite4] = springInR * 0.45f + fb4;

                springWrite1 = (springWrite1 + 1) % springTankBuf1.size();
                springWrite2 = (springWrite2 + 1) % springTankBuf2.size();
                springWrite3 = (springWrite3 + 1) % springTankBuf3.size();
                springWrite4 = (springWrite4 + 1) % springTankBuf4.size();

                outL[s] = (del1 * 0.65f + del3 * 0.45f - del2 * 0.25f) * tank.level;
                outR[s] = (del2 * 0.65f + del4 * 0.45f - del1 * 0.25f) * tank.level;
            }
        }

        // =========================================================================
        // 3. Church Plate (Multi-Stage In-Loop Diffusion - ZERO Repeating Delay)
        // =========================================================================
        void processPlate(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (plateDelayBufA1.empty() || plateDelayBufB1.empty()) return;

            float lfoInc = static_cast<float>(0.38 * juce::MathConstants<double>::twoPi / currentSampleRate);
            float plateSizeScale = 0.75f + 0.60f * roomSize;
            float baseD_A1 = static_cast<float>(currentSampleRate * 0.0215f * plateSizeScale);
            float baseD_A2 = static_cast<float>(currentSampleRate * 0.0182f * plateSizeScale);
            float baseD_B1 = static_cast<float>(currentSampleRate * 0.0264f * plateSizeScale);
            float baseD_B2 = static_cast<float>(currentSampleRate * 0.0227f * plateSizeScale);

            float modDepth = 2.0f + 1.5f * roomSize;

            for (int s = 0; s < numSamples; ++s)
            {
                plateLfoPhase += lfoInc;
                if (plateLfoPhase > juce::MathConstants<float>::twoPi)
                    plateLfoPhase -= juce::MathConstants<float>::twoPi;

                float monoIn = (inL[s] + inR[s]) * 0.5f;

                // 1. 4-Stage High-Diffusion Input Network
                float diff = monoIn;
                for (int i = 0; i < 4; ++i)
                {
                    float g = (i % 2 == 0) ? 0.65f : 0.58f;
                    diff = processAllpass(diff, plateInputApBuffers[i], plateInputApIndices[i], g);
                }

                // 2. Micro-modulation on plate delay lines (simulates steel sheet tension)
                float modA = std::sin(plateLfoPhase) * modDepth;
                float modB = std::cos(plateLfoPhase * 0.88f) * modDepth;

                // === LOOP A PROCESSING ===
                float delOutA1 = readInterpolated(plateDelayBufA1, plateWriteA1, baseD_A1 + modA);
                float apOutA2 = processAllpass(delOutA1, plateApBufA2, plateApIdxA2, 0.50f);

                plateDelayBufA2[plateWriteA2] = apOutA2;
                float delOutA2 = readInterpolated(plateDelayBufA2, plateWriteA2, baseD_A2);

                float hpA = plateHpA.process(delOutA2);
                plateDampStoreA = hpA * (1.0f - plateDampingCoeff) + plateDampStoreA * plateDampingCoeff;

                // === LOOP B PROCESSING ===
                float delOutB1 = readInterpolated(plateDelayBufB1, plateWriteB1, baseD_B1 + modB);
                float apOutB2 = processAllpass(delOutB1, plateApBufB2, plateApIdxB2, 0.50f);

                plateDelayBufB2[plateWriteB2] = apOutB2;
                float delOutB2 = readInterpolated(plateDelayBufB2, plateWriteB2, baseD_B2);

                float hpB = plateHpB.process(delOutB2);
                plateDampStoreB = hpB * (1.0f - plateDampingCoeff) + plateDampStoreB * plateDampingCoeff;

                // 3. Cross-Coupling Feedback through Allpasses A1 & B1
                // Strict loop gain ceiling (< 0.945) guaranteed mathematically immune to oscillation
                float crossInA = plateDampStoreB * plateFeedback;
                float crossInB = plateDampStoreA * plateFeedback;

                float apInA1 = diff * 0.65f + crossInA;
                float apOutA1 = processAllpass(apInA1, plateApBufA1, plateApIdxA1, 0.55f);
                plateDelayBufA1[plateWriteA1] = softLimit(apOutA1);

                float apInB1 = diff * 0.65f + crossInB;
                float apOutB1 = processAllpass(apInB1, plateApBufB1, plateApIdxB1, 0.55f);
                plateDelayBufB1[plateWriteB1] = softLimit(apOutB1);

                // Advance write positions
                plateWriteA1 = (plateWriteA1 + 1) % plateDelayBufA1.size();
                plateWriteA2 = (plateWriteA2 + 1) % plateDelayBufA2.size();
                plateWriteB1 = (plateWriteB1 + 1) % plateDelayBufB1.size();
                plateWriteB2 = (plateWriteB2 + 1) % plateDelayBufB2.size();

                // 4. Multi-Tap Distributed Output Extraction
                // Tapping decorrelated intermediate delay positions with alternating phase
                // COMPLETELY eliminates any audible repeating delay or discrete flutter!
                float tapA_mid = readInterpolated(plateDelayBufA1, plateWriteA1, baseD_A1 * 0.48f);
                float tapB_mid = readInterpolated(plateDelayBufB1, plateWriteB1, baseD_B1 * 0.48f);

                outL[s] = (delOutA2 * 0.65f + tapA_mid * 0.50f - delOutB2 * 0.40f - tapB_mid * 0.25f);
                outR[s] = (delOutB2 * 0.65f + tapB_mid * 0.50f - delOutA2 * 0.40f - tapA_mid * 0.25f);
            }
        }

        // =========================================================================
        // 4. Ambient Cloud (4-Branch Diffuse Cloud + Shimmer Halo, Zero Breakup / Saturation)
        // =========================================================================
        void processCloud(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (cloudTankBuffers[0].empty() || shimmerBuffer.empty()) return;

            float lfoInc = static_cast<float>(0.14 * juce::MathConstants<double>::twoPi / currentSampleRate);
            float windowSec = 0.065f;
            float windowSamples = static_cast<float>(currentSampleRate * windowSec);
            float phasorInc = static_cast<float>(1.0 / (currentSampleRate * windowSec));

            float sizeScale = 0.85f + 0.85f * roomSize;
            float baseDelays[4] = {
                static_cast<float>(currentSampleRate * 0.0884f * sizeScale),
                static_cast<float>(currentSampleRate * 0.1192f * sizeScale),
                static_cast<float>(currentSampleRate * 0.1547f * sizeScale),
                static_cast<float>(currentSampleRate * 0.1931f * sizeScale)
            };

            float modDepth = 14.0f * (0.6f + 0.4f * roomSize);

            for (int s = 0; s < numSamples; ++s)
            {
                cloudLfoPhase += lfoInc;
                if (cloudLfoPhase > juce::MathConstants<float>::twoPi)
                    cloudLfoPhase -= juce::MathConstants<float>::twoPi;

                float monoIn = (inL[s] + inR[s]) * 0.5f;

                // 1. 4-Stage Input Diffusers
                float diffIn = monoIn;
                for (int i = 0; i < 4; ++i)
                    diffIn = processAllpass(diffIn, cloudInputApBuffers[i], cloudInputApIndices[i], 0.60f);

                // 2. Quadrature LFO modulation across 4 branches
                float lfoMods[4] = {
                    std::sin(cloudLfoPhase) * modDepth,
                    std::cos(cloudLfoPhase) * modDepth,
                    -std::sin(cloudLfoPhase) * modDepth,
                    -std::cos(cloudLfoPhase) * modDepth
                };

                // Read all 4 tank branches
                float tankOuts[4];
                for (int i = 0; i < 4; ++i)
                {
                    tankOuts[i] = readInterpolated(cloudTankBuffers[i], cloudTankWrites[i], baseDelays[i] + lfoMods[i]);
                    cloudDampStores[i] = tankOuts[i] * (1.0f - cloudDampingCoeff) + cloudDampStores[i] * cloudDampingCoeff;
                }

                // 3. Nested allpass diffusion inside each branch (strictly unit-gain)
                float apOuts[4];
                for (int i = 0; i < 4; ++i)
                    apOuts[i] = processAllpass(cloudDampStores[i], cloudApBuffers[i], cloudApIndices[i], 0.50f);

                // 4. Octave-Up Shimmer Pitch Shifter (feeds exclusively from diffuse tank sum)
                float diffuseSum = 0.25f * (apOuts[0] + apOuts[1] + apOuts[2] + apOuts[3]);
                shimmerBuffer[shimmerWrite] = diffuseSum;

                // Advancing phasor for +1 octave
                shimmerPhasor += phasorInc;
                if (shimmerPhasor >= 1.0f) shimmerPhasor -= 1.0f;

                float delay1 = (1.0f - shimmerPhasor) * windowSamples;
                float phasor2 = std::fmod(shimmerPhasor + 0.5f, 1.0f);
                float delay2 = (1.0f - phasor2) * windowSamples;

                float tap1 = readInterpolated(shimmerBuffer, shimmerWrite, delay1);
                float tap2 = readInterpolated(shimmerBuffer, shimmerWrite, delay2);

                float win1 = 0.5f * (1.0f - std::cos(shimmerPhasor * juce::MathConstants<float>::twoPi));
                float win2 = 1.0f - win1;
                float rawShimmer = tap1 * win1 + tap2 * win2;
                shimmerWrite = (shimmerWrite + 1) % shimmerBuffer.size();

                // 5. Post-shimmer diffuser + Low-Pass Filter (prevents Nyquist buildup and harshness)
                float diffShim = processAllpass(rawShimmer, shimmerApBuffer, shimmerApIdx, 0.50f);
                float diffusedHalo = shimmerLpf.process(diffShim);

                // 6. Strict Energy-Conserving Cross-Coupling Matrix
                // Total loop gain is strictly invariant to shimmer amount and GUARANTEED <= 0.975
                // Alternating halo polarity (+ - + -) cancels common-mode buildup entirely!
                float sFraction = std::clamp(shimmerAmount * 0.20f, 0.04f, 0.15f);
                float tankGain = cloudFeedback * (1.0f - sFraction);
                float haloGain = cloudFeedback * sFraction;

                float fb[4];
                fb[0] = softLimit(apOuts[3] * tankGain + diffusedHalo * haloGain);
                fb[1] = softLimit(apOuts[0] * tankGain - diffusedHalo * haloGain);
                fb[2] = softLimit(apOuts[1] * tankGain + diffusedHalo * haloGain);
                fb[3] = softLimit(apOuts[2] * tankGain - diffusedHalo * haloGain);

                for (int i = 0; i < 4; ++i)
                {
                    cloudTankBuffers[i][cloudTankWrites[i]] = diffIn * 0.65f + fb[i];
                    cloudTankWrites[i] = (cloudTankWrites[i] + 1) % cloudTankBuffers[i].size();
                }

                // 7. Spatial Output: extracted from diffuse tank taps + direct stereo diffused halo
                float directHalo = diffusedHalo * (0.35f * shimmerAmount);
                outL[s] = (apOuts[0] * 0.75f + apOuts[2] * 0.55f - apOuts[1] * 0.35f) + directHalo;
                outR[s] = (apOuts[1] * 0.75f + apOuts[3] * 0.55f - apOuts[0] * 0.35f) - directHalo;
            }
        }
    };
}
