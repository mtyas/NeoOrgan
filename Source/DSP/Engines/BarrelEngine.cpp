#include "BarrelEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    BarrelEngine::BarrelEngine()
    {
        for (auto& p : pipes)
        {
            p = PipeVoice();
        }
    }

    void BarrelEngine::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        trackerKnockLPF.setCutoff(450.0f, static_cast<float>(currentSampleRate));
        reset();
    }

    void BarrelEngine::reset()
    {
        for (int i = 0; i < 128; ++i)
        {
            auto& p = pipes[i];
            p.isDown = false;
            p.currentGain = 0.0f;
            p.targetGain = 0.0f;
            p.harmonicPhases.fill(0.0f);
            p.chiffSamples = 0.0f;
            p.palletKnockSamples = 0.0f;
            p.releaseKnockSamples = 0.0f;

            float noteFreq = midiToFreq(i);
            // Wooden pipe acoustic body filter: rolls off harsh high frequencies with a warm wooden shelf
            p.woodBodyLPF.setCutoff(std::clamp(noteFreq * 2.8f, 250.0f, 6500.0f), static_cast<float>(currentSampleRate));
            p.woodBodyLPF.reset();

            // Breath noise filter (wind hiss in flue mouth)
            p.breathFilter.setCutoff(1800.0f, static_cast<float>(currentSampleRate));
            p.breathFilter.reset();

            // Reed conical resonator (nasal brass horn peak around 1800-2400 Hz)
            p.reedResonator.setParameters(2100.0f, 2.8f, static_cast<float>(currentSampleRate));
            p.reedResonator.reset();
        }
        activeNoteCount = 0;
        crankPhase = 0.0f;
        bellowsPressure = 1.0f;
        tremulantPhase = 0.0f;
        trackerKnockLPF.reset();
        currentHarmonicGains.fill(0.0f);
    }

    void BarrelEngine::noteOn(int midiNote, float velocity)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        auto& p = pipes[midiNote];
        if (!p.isDown)
        {
            p.isDown = true;
            p.velocity = std::clamp(velocity, 0.1f, 1.0f);
            p.targetGain = 1.0f;
            // Physical wind turbulence onset chiff (~22 ms)
            p.chiffSamples = static_cast<float>(currentSampleRate * 0.022);
            // Wooden tracker pallet knock on key strike (~10 ms)
            p.palletKnockSamples = static_cast<float>(currentSampleRate * 0.010);
            activeNoteCount++;
        }
    }

    void BarrelEngine::noteOff(int midiNote)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        auto& p = pipes[midiNote];
        if (p.isDown)
        {
            p.isDown = false;
            p.targetGain = 0.0f;
            // Wooden release click when pallet closes (~8 ms)
            p.releaseKnockSamples = static_cast<float>(currentSampleRate * 0.008);
            activeNoteCount = std::max(0, activeNoteCount - 1);
        }
    }

    void BarrelEngine::allNotesOff()
    {
        for (auto& p : pipes)
        {
            p.isDown = false;
            p.targetGain = 0.0f;
            p.currentGain = 0.0f;
            p.chiffSamples = 0.0f;
            p.palletKnockSamples = 0.0f;
            p.releaseKnockSamples = 0.0f;
        }
        activeNoteCount = 0;
        bellowsPressure = 1.0f;
    }

    bool BarrelEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return pipes[midiNote].isDown || pipes[midiNote].currentGain > 0.001f;
    }

    void BarrelEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                        const juce::AudioProcessorValueTreeState& apvts)
    {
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

        float bellowsSagAmount = apvts.getRawParameterValue(NeoOrganParams::barrelBellowsSag)->load();
        float crankSpeed = apvts.getRawParameterValue(NeoOrganParams::barrelCrankSpeed)->load();
        float flueLevel = apvts.getRawParameterValue(NeoOrganParams::barrelFlueLevel)->load();
        float reedLevel = apvts.getRawParameterValue(NeoOrganParams::barrelReedLevel)->load();
        float valveNoise = apvts.getRawParameterValue(NeoOrganParams::barrelValveNoise)->load();
        float tremulant = apvts.getRawParameterValue(NeoOrganParams::barrelTremulant)->load();
        float velSens = apvts.getRawParameterValue(NeoOrganParams::velocitySens)->load();

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        const float crankInc = TWO_PI * crankSpeed * invSampleRate;
        const float tremulantInc = TWO_PI * 5.0f * invSampleRate; // Sweet French tremulant ~5.0 Hz
        const float gainSmooth = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.012f)); // ~12ms smooth pipe speech onset

        // Target bellows air sag based on active voice count: each open pipe draws wind from reservoir
        float targetPressure = 1.0f - std::min(static_cast<float>(activeNoteCount) * 0.035f * bellowsSagAmount, 0.20f);
        bellowsPressure += (targetPressure - bellowsPressure) * 0.015f;

        for (int s = 0; s < numSamples; ++s)
        {
            // Hand crank cadence: organic ~1.8 Hz push-pull cycle of the twin feeder bellows
            crankPhase += crankInc;
            if (crankPhase >= TWO_PI) crankPhase -= TWO_PI;
            float crankMod = 1.0f + 0.025f * std::sin(crankPhase) + 0.012f * std::sin(2.0f * crankPhase);

            // Tremulant modulation (gentle air pressure throb)
            float tremMod = 1.0f;
            float tremPitchMod = 1.0f;
            if (tremulant > 0.005f)
            {
                tremulantPhase += tremulantInc;
                if (tremulantPhase >= TWO_PI) tremulantPhase -= TWO_PI;
                float tremSine = std::sin(tremulantPhase);
                tremMod = 1.0f + tremSine * (tremulant * 0.15f);
                tremPitchMod = 1.0f + tremSine * (tremulant * 0.006f); // Slight nostalgic pitch vibrato
            }

            // Effective air pressure and pitch sag factor
            float currentAir = bellowsPressure * crankMod * tremMod;
            float pitchSag = (1.0f - (1.0f - bellowsPressure) * 0.012f) * tremPitchMod;

            float pipeAccL = 0.0f;
            float pipeAccR = 0.0f;
            float mechKnock = 0.0f;

            for (int note = 24; note <= 108; ++note)
            {
                auto& p = pipes[note];
                p.currentGain += (p.targetGain - p.currentGain) * gainSmooth;

                if (p.currentGain < 0.0001f && p.chiffSamples <= 0.0f && p.releaseKnockSamples <= 0.0f)
                    continue;

                float effectiveGain = p.currentGain * currentAir;
                if (velSens > 0.01f)
                {
                    effectiveGain *= ((1.0f - velSens) + velSens * p.velocity);
                }

                float baseFreq = midiToFreq(note) * pitchSag;

                float pipeSignal = 0.0f;
                for (int h = 0; h < 16; ++h)
                {
                    float g = harmStartGains[h] + static_cast<float>(s) * harmGainSteps[h];
                    if (g <= 0.0001f) continue;

                    float harmFreq = baseFreq * harmRatios[h];
                    if (harmFreq >= currentSampleRate * 0.48f) continue;

                    float inc = TWO_PI * harmFreq * invSampleRate;
                    p.harmonicPhases[h] = std::fmod(p.harmonicPhases[h] + inc, TWO_PI);
                    float ph = p.harmonicPhases[h];

                    // Stopped Wooden Flue Pipe Model: produces odd overtones (1st, 3rd, 5th)
                    float flueFund = std::sin(ph);
                    float flue3rd  = std::sin(3.0f * ph) * 0.28f;
                    float flue5th  = std::sin(5.0f * ph) * 0.08f;
                    float woodenPipe = (flueFund + flue3rd + flue5th);

                    // Brassy Reed Pipe Model: asymmetric pulse through resonator
                    float reedPulse = (ph < 0.45f * TWO_PI) ? 0.8f : -0.2f;
                    reedPulse += (1.0f - (ph / PI)) * 0.35f;

                    float rLp, rHp, rBp, rNotch;
                    p.reedResonator.process(reedPulse, rLp, rHp, rBp, rNotch);
                    float brassReed = (reedPulse * 0.3f) + (rBp * 0.7f);

                    float combinedRank = (woodenPipe * flueLevel) + (brassReed * reedLevel * 0.55f);
                    pipeSignal += combinedRank * g;
                }

                // Wood acoustic body resonance
                pipeSignal = p.woodBodyLPF.process(pipeSignal);

                // Wind turbulence breath noise
                float breath = p.breathFilter.process(noiseDist(rng)) * 0.035f;
                pipeSignal += breath;

                // Pipe chiff transient
                if (p.chiffSamples > 0.0f)
                {
                    float chiffNorm = p.chiffSamples / (currentSampleRate * 0.022f);
                    float chiffNoise = p.breathFilter.process(noiseDist(rng)) * chiffNorm * 0.12f;
                    pipeSignal += chiffNoise;
                    p.chiffSamples -= 1.0f;
                }

                // Stereo acoustic facade dispersion
                float pipePan = (static_cast<float>(note - 24) / 84.0f) * 0.4f - 0.2f;
                float panL = 0.5f - pipePan;
                float panR = 0.5f + pipePan;

                pipeAccL += pipeSignal * effectiveGain * panL;
                pipeAccR += pipeSignal * effectiveGain * panR;

                // Wooden Mechanical Tracker Pallet Knock
                if (valveNoise > 0.005f)
                {
                    if (p.palletKnockSamples > 0.0f)
                    {
                        float knockNorm = p.palletKnockSamples / (currentSampleRate * 0.010f);
                        float knock = std::sin(TWO_PI * 140.0f * (p.palletKnockSamples * invSampleRate)) * knockNorm * 0.06f;
                        mechKnock += knock;
                        p.palletKnockSamples -= 1.0f;
                    }
                    if (p.releaseKnockSamples > 0.0f)
                    {
                        float knockNorm = p.releaseKnockSamples / (currentSampleRate * 0.008f);
                        float knock = std::sin(TWO_PI * 180.0f * (p.releaseKnockSamples * invSampleRate)) * knockNorm * 0.035f;
                        mechKnock += knock;
                        p.releaseKnockSamples -= 1.0f;
                    }
                }
            }

            // Filter mechanical wooden knock
            float filteredKnock = trackerKnockLPF.process(mechKnock) * valveNoise;

            outputL[s] += (pipeAccL * 0.040f) + filteredKnock;
            outputR[s] += (pipeAccR * 0.040f) + filteredKnock;
        }
    }
}
