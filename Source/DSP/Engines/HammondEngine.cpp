#include "HammondEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    // Authentic rational tooth counts / gear ratios in Hammond B3 (frequencies relative to A=440Hz):
    // Note 1 (C1 ~ 32.7Hz, Wheel 1) up to Note 91 (F#8 ~ 5920Hz, Wheel 91)
    static const float HAMMOND_TONEWHEEL_FREQS[91] = {
        // Octave 1 (Wheels 1-12)
        32.703f, 34.648f, 36.708f, 38.891f, 41.203f, 43.654f,
        46.249f, 48.999f, 51.913f, 55.000f, 58.270f, 61.735f,
        // Octave 2 (Wheels 13-24)
        65.406f, 69.296f, 73.416f, 77.782f, 82.407f, 87.307f,
        92.499f, 97.999f, 103.83f, 110.00f, 116.54f, 123.47f,
        // Octave 3 (Wheels 25-36)
        130.81f, 138.59f, 146.83f, 155.56f, 164.81f, 174.61f,
        185.00f, 196.00f, 207.65f, 220.00f, 233.08f, 246.94f,
        // Octave 4 (Wheels 37-48)
        261.63f, 277.18f, 293.66f, 311.13f, 329.63f, 349.23f,
        369.99f, 392.00f, 415.30f, 440.00f, 466.16f, 493.88f,
        // Octave 5 (Wheels 49-60)
        523.25f, 554.37f, 587.33f, 622.25f, 659.26f, 698.46f,
        739.99f, 783.99f, 830.61f, 880.00f, 932.33f, 987.77f,
        // Octave 6 (Wheels 61-72)
        1046.5f, 1108.7f, 1174.7f, 1244.5f, 1318.5f, 1396.9f,
        1480.0f, 1568.0f, 1661.2f, 1760.0f, 1864.7f, 1975.5f,
        // Octave 7 (Wheels 73-84)
        2093.0f, 2217.5f, 2349.3f, 2489.0f, 2637.0f, 2793.8f,
        2960.0f, 3136.0f, 3322.4f, 3520.0f, 3729.3f, 3951.1f,
        // Octave 8 (Wheels 85-91)
        4186.0f, 4434.9f, 4698.6f, 4978.0f, 5274.0f, 5587.7f, 5919.9f
    };

    HammondEngine::HammondEngine()
    {
        wheelPhases.fill(0.0f);
        wheelPhaseIncs.fill(0.0f);
        wheelCurrentGains.fill(0.0f);
        for (auto& ks : keyStates)
        {
            ks = KeyState();
        }
    }

    void HammondEngine::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;

        for (int i = 0; i < NUM_TONEWHEELS; ++i)
        {
            wheelPhaseIncs[i] = TWO_PI * HAMMOND_TONEWHEEL_FREQS[i] / static_cast<float>(currentSampleRate);
        }
        reset();
    }

    void HammondEngine::reset()
    {
        for (auto& ks : keyStates)
        {
            ks.isDown = false;
            ks.currentGain = 0.0f;
            ks.targetGain = 0.0f;
            ks.clickSamplesRemaining = 0.0f;
            ks.releaseClickSamples = 0.0f;
        }
        wheelCurrentGains.fill(0.0f);
        activeNoteCount = 0;
        percussionArmed = true;
        percussionEnv = 0.0f;
    }

    int HammondEngine::getTonewheelForHarmonic(int midiNote, int harmonicIndex)
    {
        // 16 Harmonic semitone offsets relative to key fundamental:
        // 0 (16'):     -12 semitones
        // 1 (10 2/3'):  -5 semitones (sub-quint)
        // 2 (5 1/3'):   +7 semitones (quint)
        // 3 (8'):        0 semitones (fundamental)
        // 4 (4'):      +12 semitones
        // 5 (3 1/5'):  +16 semitones
        // 6 (2 2/3'):  +19 semitones
        // 7 (2'):      +24 semitones
        // 8 (1 3/5'):  +28 semitones
        // 9 (1 1/3'):  +31 semitones
        // 10 (1 1/7'): +34 semitones
        // 11 (1'):     +36 semitones
        // 12 (9th):    +38 semitones
        // 13 (10th):   +40 semitones
        // 14 (12th):   +43 semitones
        // 15 (16th):   +48 semitones
        static const int SEMITONE_OFFSETS[16] = {
            -12, -5, 7, 0, 12, 16, 19, 24, 28, 31, 34, 36, 38, 40, 43, 48
        };

        int clampedIdx = std::clamp(harmonicIndex, 0, 15);
        int rawTargetNote = midiNote + SEMITONE_OFFSETS[clampedIdx];

        // Bottom foldback: 16' and 10 2/3' fold up 1 octave if below C2 (MIDI 36)
        while (rawTargetNote < 36 && clampedIdx < 2)
        {
            rawTargetNote += 12;
        }

        // Top foldback: if above top tonewheel (wheel 90 = MIDI 114 / F#8), fold down by octaves
        while (rawTargetNote > 114)
        {
            rawTargetNote -= 12;
        }

        int wheelIndex = rawTargetNote - 24;
        return std::clamp(wheelIndex, 0, NUM_TONEWHEELS - 1);
    }

    float HammondEngine::drawbarValueToGain(float val)
    {
        if (val <= 0.01f) return 0.0f;
        // Authentic ~ -3dB per step from 8 down to 1
        float stepsDown = 8.0f - val;
        return std::pow(10.0f, (-3.0f * stepsDown) / 20.0f);
    }

    void HammondEngine::noteOn(int midiNote, float velocity)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        if (!keyStates[midiNote].isDown)
        {
            keyStates[midiNote].isDown = true;
            keyStates[midiNote].velocity = std::clamp(velocity, 0.05f, 1.0f);
            keyStates[midiNote].targetGain = 1.0f;
            // Short key-click transient (~3-5 ms)
            keyStates[midiNote].clickSamplesRemaining = static_cast<float>(currentSampleRate * 0.0035);
            keyStates[midiNote].clickAmp = 0.7f + 0.3f * keyStates[midiNote].velocity;
            activeNoteCount++;

            // Check if percussion should trigger (legato single-trigger: only triggers if no other keys held)
            if (percussionArmed)
            {
                percussionEnv = 1.0f;
                lastPercussionNote = midiNote;
                percussionArmed = false;
            }
        }
    }

    void HammondEngine::noteOff(int midiNote)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        if (keyStates[midiNote].isDown)
        {
            keyStates[midiNote].isDown = false;
            keyStates[midiNote].targetGain = 0.0f;
            // Key release transient (~1.5 ms)
            keyStates[midiNote].releaseClickSamples = static_cast<float>(currentSampleRate * 0.0018);
            activeNoteCount = std::max(0, activeNoteCount - 1);

            if (activeNoteCount == 0)
            {
                percussionArmed = true; // All keys released: arm percussion for next attack
            }
        }
    }

    void HammondEngine::allNotesOff()
    {
        for (auto& ks : keyStates)
        {
            ks.isDown = false;
            ks.targetGain = 0.0f;
            ks.currentGain = 0.0f;
            ks.clickSamplesRemaining = 0.0f;
            ks.releaseClickSamples = 0.0f;
        }
        activeNoteCount = 0;
        percussionArmed = true;
        percussionEnv = 0.0f;
    }

    bool HammondEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return keyStates[midiNote].isDown;
    }

    void HammondEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                        const juce::AudioProcessorValueTreeState& apvts)
    {
        // 1. Read all 16 harmonic partial levels
        float harmonicGains[16];
        if (externalHarmonicGains != nullptr)
        {
            for (int h = 0; h < 16; ++h)
                harmonicGains[h] = externalHarmonicGains[h];
        }
        else
        {
            const auto& harmIDs = NeoOrganParams::getHarmonicParamIDs();
            for (int h = 0; h < 16; ++h)
            {
                float val = apvts.getRawParameterValue(harmIDs[h])->load();
                harmonicGains[h] = drawbarValueToGain(val);
            }
        }

        // Hammond specific parameters
        float clickLevel = apvts.getRawParameterValue(NeoOrganParams::hammondKeyClick)->load();
        float crosstalkLevel = apvts.getRawParameterValue(NeoOrganParams::hammondCrosstalk)->load() * 0.04f;
        bool percEnable = apvts.getRawParameterValue(NeoOrganParams::hammondPercEnable)->load() > 0.5f;
        int percHarmonic = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::hammondPercHarmonic)->load()); // 0: 2nd, 1: 3rd
        int percDecay = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::hammondPercDecay)->load());       // 0: Slow, 1: Fast
        int percVolume = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::hammondPercVolume)->load());     // 0: Soft, 1: Normal
        float velSens = apvts.getRawParameterValue(NeoOrganParams::velocitySens)->load();

        // On genuine B3, when percussion is ON, Drawbar 9 (1', harmonic index 11) is disabled
        if (percEnable)
        {
            harmonicGains[11] *= 0.1f;
        }

        // Percussion decay rate (authentic snappy B3: ~90ms fast, ~350ms slow)
        float decayTimeMs = (percDecay == 1) ? 90.0f : 350.0f;
        percussionDecayCoeff = std::exp(-1.0f / (static_cast<float>(currentSampleRate) * decayTimeMs * 0.001f));
        float percGain = (percVolume == 0) ? 0.7f : 1.2f;

        // 2. Compute target wheel gains for all 91 tonewheels
        std::array<float, NUM_TONEWHEELS> wheelTargetGains;
        wheelTargetGains.fill(0.0f);

        for (int note = 24; note <= 108; ++note)
        {
            const auto& ks = keyStates[note];
            if (!ks.isDown)
                continue;

            float keyVel = (velSens > 0.01f) ? ((1.0f - velSens) + velSens * ks.velocity) : 1.0f;

            for (int h = 0; h < 16; ++h)
            {
                if (harmonicGains[h] > 0.0001f)
                {
                    int wheelIdx = getTonewheelForHarmonic(note, h);
                    wheelTargetGains[wheelIdx] += keyVel * harmonicGains[h];
                }
            }
        }

        // Apply crosstalk
        std::array<float, NUM_TONEWHEELS> finalTargetGains = wheelTargetGains;
        if (crosstalkLevel > 0.0001f)
        {
            for (int w = 0; w < NUM_TONEWHEELS; ++w)
            {
                float tg = wheelTargetGains[w];
                if (tg > 0.001f)
                {
                    if (w >= 12) finalTargetGains[w - 12] += tg * crosstalkLevel;
                    if (w + 12 < NUM_TONEWHEELS) finalTargetGains[w + 12] += tg * crosstalkLevel;
                }
            }
        }

        // 3. Continuous block gain ramp: eliminates block-boundary click with 100% C0 continuity
        // Time constant ~5ms provides silky click-free attack and release
        float alpha = 1.0f - std::exp(-static_cast<float>(numSamples) / (static_cast<float>(currentSampleRate) * 0.005f));

        std::array<float, NUM_TONEWHEELS> wheelStartGains;
        std::array<float, NUM_TONEWHEELS> wheelGainSteps;

        for (int w = 0; w < NUM_TONEWHEELS; ++w)
        {
            float startG = wheelCurrentGains[w];
            float targetG = finalTargetGains[w];
            float endG = startG + (targetG - startG) * alpha;

            if (endG < 1e-5f && targetG < 1e-5f)
            {
                endG = 0.0f;
            }

            wheelStartGains[w] = startG;
            wheelGainSteps[w] = (endG - startG) / static_cast<float>(numSamples);
            wheelCurrentGains[w] = endG;
        }

        // 4. Per-sample audio rendering
        for (int s = 0; s < numSamples; ++s)
        {
            float sampleAcc = 0.0f;
            float clickAcc = 0.0f;

            // Tonewheel summation
            for (int w = 0; w < NUM_TONEWHEELS; ++w)
            {
                float wGain = wheelStartGains[w] + static_cast<float>(s) * wheelGainSteps[w];
                if (wGain > 0.00001f)
                {
                    sampleAcc += std::sin(wheelPhases[w]) * wGain;
                }
                wheelPhases[w] += wheelPhaseIncs[w];
                if (wheelPhases[w] >= TWO_PI) wheelPhases[w] -= TWO_PI;
            }

            // Key click transient (only if clickLevel > 0)
            if (clickLevel > 0.001f)
            {
                for (int note = 24; note <= 108; ++note)
                {
                    auto& ks = keyStates[note];
                    if (ks.clickSamplesRemaining > 0.0f)
                    {
                        float burst = clickDist(rng) * ks.clickAmp * clickLevel * 0.08f;
                        clickAcc += burst;
                        ks.clickSamplesRemaining -= 1.0f;
                    }
                    if (ks.releaseClickSamples > 0.0f)
                    {
                        float burst = clickDist(rng) * 0.4f * clickLevel * 0.04f;
                        clickAcc += burst;
                        ks.releaseClickSamples -= 1.0f;
                    }
                }
            }

            // Monophonic legato percussion
            if (percEnable && percussionEnv > 0.001f)
            {
                // 2nd harmonic = 4' (index 4), 3rd harmonic = 2 2/3' (index 6)
                int percHarm = (percHarmonic == 0) ? 4 : 6;
                int percWheel = getTonewheelForHarmonic(lastPercussionNote, percHarm);
                float percSine = std::sin(wheelPhases[percWheel]);
                sampleAcc += percSine * percussionEnv * percGain * 0.35f;
                percussionEnv *= percussionDecayCoeff;
            }

            float finalSample = (sampleAcc * 0.050f) + clickAcc;
            outputL[s] += finalSample;
            outputR[s] += finalSample;
        }
    }
}
