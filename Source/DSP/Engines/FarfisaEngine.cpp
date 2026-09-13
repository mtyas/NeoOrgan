#include "FarfisaEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    FarfisaEngine::FarfisaEngine()
    {
        for (auto& v : voices)
        {
            v = FarfisaVoice();
        }
    }

    void FarfisaEngine::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
    }

    void FarfisaEngine::reset()
    {
        for (int i = 0; i < 128; ++i)
        {
            auto& v = voices[i];
            v.isDown = false;
            v.currentGain = 0.0f;
            v.targetGain = 0.0f;
            v.harmonicPhases.fill(0.0f);
            v.oboeBandpass.setCutoff(1800.0f, static_cast<float>(currentSampleRate));
            v.oboeBandpass.reset();
        }
        activeNoteCount = 0;
        repeatPhase = 0.0f;
        boosterFilterL.reset();
        boosterFilterR.reset();
        currentHarmonicGains.fill(0.0f);
    }

    void FarfisaEngine::noteOn(int midiNote, float velocity)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        auto& v = voices[midiNote];
        if (!v.isDown)
        {
            v.isDown = true;
            v.velocity = std::clamp(velocity, 0.05f, 1.0f);
            v.targetGain = 1.0f;
            activeNoteCount++;
        }
    }

    void FarfisaEngine::noteOff(int midiNote)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        auto& v = voices[midiNote];
        if (v.isDown)
        {
            v.isDown = false;
            v.targetGain = 0.0f;
            activeNoteCount = std::max(0, activeNoteCount - 1);
        }
    }

    void FarfisaEngine::allNotesOff()
    {
        for (auto& v : voices)
        {
            v.isDown = false;
            v.targetGain = 0.0f;
            v.currentGain = 0.0f;
        }
        activeNoteCount = 0;
    }

    bool FarfisaEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return voices[midiNote].isDown || voices[midiNote].currentGain > 0.001f;
    }

    void FarfisaEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                        const juce::AudioProcessorValueTreeState& apvts)
    {
        // 7 Voice Tabs
        bool tabBass16    = apvts.getRawParameterValue(NeoOrganParams::farfisaBass16)->load() > 0.5f;
        bool tabStrings16 = apvts.getRawParameterValue(NeoOrganParams::farfisaStrings16)->load() > 0.5f;
        bool tabFlute8    = apvts.getRawParameterValue(NeoOrganParams::farfisaFlute8)->load() > 0.5f;
        bool tabOboe8     = apvts.getRawParameterValue(NeoOrganParams::farfisaOboe8)->load() > 0.5f;
        bool tabTrumpet8  = apvts.getRawParameterValue(NeoOrganParams::farfisaTrumpet8)->load() > 0.5f;
        bool tabStrings8  = apvts.getRawParameterValue(NeoOrganParams::farfisaStrings8)->load() > 0.5f;
        bool tabClarion4  = apvts.getRawParameterValue(NeoOrganParams::farfisaClarion4)->load() > 0.5f;

        // If no tabs selected, fall back to Flute8 and Strings8
        if (!tabBass16 && !tabStrings16 && !tabFlute8 && !tabOboe8 && !tabTrumpet8 && !tabStrings8 && !tabClarion4)
        {
            tabFlute8 = true;
            tabStrings8 = true;
        }

        // Read 16 harmonic partial levels (from drawn canvas)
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
                harmonicGains[h] = apvts.getRawParameterValue(harmIDs[h])->load() / 8.0f;
            }
        }
        // Continuous block gain ramp: eliminates block-boundary clicks with 100% C0 continuity
        std::array<float, 16> harmStartGains;
        std::array<float, 16> harmGainSteps;
        for (int h = 0; h < 16; ++h)
        {
            float startG = currentHarmonicGains[h];
            float targetG = harmonicGains[h];
            harmStartGains[h] = startG;
            harmGainSteps[h] = (targetG - startG) / static_cast<float>(numSamples);
            currentHarmonicGains[h] = targetG;
        }

        const auto& harmRatios = NeoOrganParams::getHarmonicRatios();

        bool boosterOn = apvts.getRawParameterValue(NeoOrganParams::farfisaBooster)->load() > 0.5f;
        float boostAmount = apvts.getRawParameterValue(NeoOrganParams::farfisaBoostAmount)->load();
        bool repeatOn = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatEnable)->load() > 0.5f;
        float repeatRate = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatRate)->load();
        bool repeatSync = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatSync)->load() > 0.5f;
        if (repeatSync)
        {
            int rDiv = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatDiv)->load());
            float beats = NeoOrganParams::getSyncDivisionBeats(rDiv);
            double bpm = (hostBpm > 20.0 && hostBpm < 400.0) ? hostBpm : 120.0;
            repeatRate = static_cast<float>(bpm / (60.0 * beats));
        }
        float velSens = apvts.getRawParameterValue(NeoOrganParams::velocitySens)->load();

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        const float repeatPhaseInc = TWO_PI * repeatRate * invSampleRate;
        const float gainSmooth = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.005f));

        // Configure booster peaking filter (~2800 Hz, Q ~ 2.5)
        boosterFilterL.setParameters(2800.0f, 2.5f, static_cast<float>(currentSampleRate));
        boosterFilterR.setParameters(2800.0f, 2.5f, static_cast<float>(currentSampleRate));

        for (int s = 0; s < numSamples; ++s)
        {
            // Repeat Percussion envelope: sharp pulsed gating
            float repeatGate = 1.0f;
            if (repeatOn)
            {
                repeatPhase += repeatPhaseInc;
                if (repeatPhase >= TWO_PI) repeatPhase -= TWO_PI;
                float phaseNorm = repeatPhase / TWO_PI;
                repeatGate = (phaseNorm < 0.5f) ? (1.0f - phaseNorm * 1.8f) : 0.05f;
                repeatGate = std::max(0.0f, repeatGate);
            }

            float sampleAcc = 0.0f;

            for (int note = 24; note <= 108; ++note)
            {
                auto& v = voices[note];
                v.currentGain += (v.targetGain - v.currentGain) * gainSmooth;

                if (v.currentGain < 0.0001f)
                    continue;

                float effectiveGain = v.currentGain * repeatGate;
                if (velSens > 0.01f)
                {
                    effectiveGain *= ((1.0f - velSens) + velSens * v.velocity);
                }

                float baseFreq = midiToFreq(note);

                float voiceSignal = 0.0f;
                for (int h = 0; h < 16; ++h)
                {
                    float g = harmStartGains[h] + static_cast<float>(s) * harmGainSteps[h];
                    if (g <= 0.0001f) continue;

                    float harmFreq = baseFreq * harmRatios[h];
                    if (harmFreq >= currentSampleRate * 0.48f) continue;

                    float inc = TWO_PI * harmFreq * invSampleRate;
                    v.harmonicPhases[h] = std::fmod(v.harmonicPhases[h] + inc, TWO_PI);
                    float ph = v.harmonicPhases[h];

                    float saw = 1.0f - (ph / PI);
                    float square = (ph < PI) ? 0.85f : -0.85f;
                    float sine = std::sin(ph);

                    float harmMix = 0.0f;
                    if (h == 0) // 16' rank
                    {
                        if (tabBass16) harmMix += square * 0.7f;
                        if (tabStrings16) harmMix += saw * 0.6f;
                    }
                    else if (h == 3) // 8' rank
                    {
                        if (tabFlute8) harmMix += sine * 0.8f;
                        if (tabTrumpet8) harmMix += square * 0.75f;
                        if (tabStrings8) harmMix += saw * 0.65f;
                        if (tabOboe8)
                        {
                            float pulse = (ph < 0.5f * PI) ? 1.0f : -0.33f;
                            harmMix += v.oboeBandpass.process(pulse) * 0.85f;
                        }
                    }
                    else if (h == 4) // 4' rank
                    {
                        if (tabClarion4) harmMix += saw * 0.65f;
                        else harmMix += (saw * 0.5f + sine * 0.5f) * 0.5f;
                    }
                    else
                    {
                        // Higher and mutation harmonics
                        float sawWeight = (tabStrings8 || tabStrings16 || tabClarion4) ? 0.45f : 0.15f;
                        float reedWeight = (tabTrumpet8 || tabOboe8) ? 0.35f : 0.1f;
                        float sineWeight = tabFlute8 ? 0.4f : 0.2f;
                        harmMix += (saw * sawWeight + square * reedWeight + sine * sineWeight);
                    }

                    voiceSignal += harmMix * g;
                }

                sampleAcc += voiceSignal * effectiveGain;
            }

            float rawSample = sampleAcc * 0.048f;

            // Multi-tone booster
            if (boosterOn)
            {
                float lpL, hpL, bpL, notchL;
                float lpR, hpR, bpR, notchR;
                boosterFilterL.process(rawSample, lpL, hpL, bpL, notchL);
                boosterFilterR.process(rawSample, lpR, hpR, bpR, notchR);

                rawSample = rawSample + bpL * boostAmount * 1.2f;
            }

            outputL[s] += rawSample;
            outputR[s] += rawSample;
        }
    }
}
