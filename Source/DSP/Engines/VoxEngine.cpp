#include "VoxEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    VoxEngine::VoxEngine()
    {
        for (auto& v : voices)
        {
            v = KeyVoice();
        }
    }

    void VoxEngine::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
    }

    void VoxEngine::reset()
    {
        for (int i = 0; i < 128; ++i)
        {
            auto& v = voices[i];
            v.isDown = false;
            v.currentGain = 0.0f;
            v.targetGain = 0.0f;
            v.harmonicPhases.fill(0.0f);

            float freq = midiToFreq(i);
            v.fluteFilter.setCutoff(freq * 1.8f, static_cast<float>(currentSampleRate));
            v.fluteFilter.reset();
        }
        activeNoteCount = 0;
        vibratoPhase = 0.0f;
        currentHarmonicGains.fill(0.0f);
    }

    void VoxEngine::noteOn(int midiNote, float velocity)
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

    void VoxEngine::noteOff(int midiNote)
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

    void VoxEngine::allNotesOff()
    {
        for (auto& v : voices)
        {
            v.isDown = false;
            v.targetGain = 0.0f;
            v.currentGain = 0.0f;
        }
        activeNoteCount = 0;
    }

    bool VoxEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return voices[midiNote].isDown || voices[midiNote].currentGain > 0.001f;
    }

    void VoxEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                    const juce::AudioProcessorValueTreeState& apvts)
    {
        // 16 Harmonic partials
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

        // Mixture IV adds extra boost to harmonics 6, 7, 8, 11 (2 2/3', 2', 1 3/5', 1')
        float gIV = apvts.getRawParameterValue(NeoOrganParams::voxMixtureIV)->load() / 8.0f;
        if (gIV > 0.001f)
        {
            harmonicGains[6]  += gIV * 0.4f;
            harmonicGains[7]  += gIV * 0.5f;
            harmonicGains[8]  += gIV * 0.4f;
            harmonicGains[11] += gIV * 0.6f;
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

        float blend = apvts.getRawParameterValue(NeoOrganParams::voxWaveBlend)->load(); // 0: Flute (Sine), 1: Reed (Pulse)
        float vibRate = apvts.getRawParameterValue(NeoOrganParams::voxVibratoRate)->load();
        float vibDepth = apvts.getRawParameterValue(NeoOrganParams::voxVibratoDepth)->load() * 0.035f; // Pitch vibrato
        bool bassBoost = apvts.getRawParameterValue(NeoOrganParams::voxBassBoost)->load() > 0.5f;
        float velSens = apvts.getRawParameterValue(NeoOrganParams::velocitySens)->load();

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        const float vibPhaseInc = TWO_PI * vibRate * invSampleRate;
        const float gainSmooth = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.005f));

        for (int s = 0; s < numSamples; ++s)
        {
            // Advance vibrato
            vibratoPhase += vibPhaseInc;
            if (vibratoPhase >= TWO_PI) vibratoPhase -= TWO_PI;
            float vibMod = 1.0f + vibDepth * std::sin(vibratoPhase);

            float sampleAcc = 0.0f;

            for (int note = 24; note <= 108; ++note)
            {
                auto& v = voices[note];
                v.currentGain += (v.targetGain - v.currentGain) * gainSmooth;

                if (v.currentGain < 0.0001f)
                    continue;

                float effectiveGain = v.currentGain;
                if (velSens > 0.01f)
                {
                    effectiveGain *= ((1.0f - velSens) + velSens * v.velocity);
                }

                // Bass boost below C3 (note 48)
                if (bassBoost && note < 48)
                {
                    effectiveGain *= 1.6f;
                }

                float baseFreq = midiToFreq(note) * vibMod;

                float voiceSignal = 0.0f;
                for (int h = 0; h < 16; ++h)
                {
                    float g = harmStartGains[h] + static_cast<float>(s) * harmGainSteps[h];
                    if (g <= 0.0001f) continue;

                    float harmFreq = baseFreq * harmRatios[h];
                    if (harmFreq >= currentSampleRate * 0.48f) continue;

                    float inc = TWO_PI * harmFreq * invSampleRate;
                    v.harmonicPhases[h] = std::fmod(v.harmonicPhases[h] + inc, TWO_PI);

                    float reed = pulseWave(v.harmonicPhases[h]);
                    float flute = std::sin(v.harmonicPhases[h]);
                    float harmWave = flute * (1.0f - blend) + reed * blend * 0.7f;

                    voiceSignal += harmWave * g;
                }

                // Filter the flute signal slightly for warm organic quality
                voiceSignal = v.fluteFilter.process(voiceSignal);

                sampleAcc += voiceSignal * effectiveGain;
            }

            float finalSample = sampleAcc * 0.048f;
            outputL[s] += finalSample;
            outputR[s] += finalSample;
        }
    }
}
