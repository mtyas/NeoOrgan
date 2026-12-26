#include "BarrelEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>
#include <utility>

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
        crankStrength = 1.0f;
        windIsUp = false;
        flueNow = -1.0f;
        tremulantPhase = 0.0f;
        trackerKnockLPF.reset();
        currentHarmonicGains.fill(0.0f);
        if (const int kept = std::exchange(character, static_cast<int>(NeoOrganParams::StreetOrgan)); kept != character)
            setCharacter(kept);
    }

    void BarrelEngine::setCharacter(int newCharacter)
    {
        if (newCharacter == character) return;
        character = newCharacter;
        // Metal pipes and open reeds are brighter than wooden pipes
        const float ratio = character == NeoOrganParams::StreetOrgan ? 2.8f : (character == NeoOrganParams::ChurchOrgan ? 7.0f : 6.0f);
        const float top = character == NeoOrganParams::StreetOrgan ? 6500.0f : 9500.0f;
        for (int i = 0; i < 128; ++i)
            pipes[static_cast<size_t>(i)].woodBodyLPF.setCutoff(std::clamp(midiToFreq(i) * ratio, 250.0f, top), static_cast<float>(currentSampleRate));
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
    }

    bool BarrelEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return pipes[midiNote].isDown || pipes[midiNote].currentGain > 0.001f;
    }

    void BarrelEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                        const NeoOrganParams::RawParams& params)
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
            for (int h = 0; h < 16; ++h)
            {
                harmonicGains[h] = params.harmonics[static_cast<size_t>(h)]->load() / 8.0f;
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

        setCharacter(static_cast<int>(params.barrelCharacter->load()));
        const bool church = character == NeoOrganParams::ChurchOrgan, harmonium = character == NeoOrganParams::Harmonium;

        const auto& harmRatios = NeoOrganParams::getHarmonicRatios();

        float bellowsSagAmount = params.barrelBellowsSag->load();
        float crankSpeed = params.barrelCrankSpeed->load();
        float flueLevel = params.barrelFlueLevel->load();
        float reedLevel = params.barrelReedLevel->load();
        float valveNoise = params.barrelValveNoise->load();
        float tremulant = params.barrelTremulant->load();
        float velSens = params.velocitySens->load();

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        const float gainSmooth = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * (church ? 0.030f : (harmonium ? 0.045f : 0.012f)))); // pipes and reeds take a moment to speak

        // How much wind the pipes take: a low pipe drinks more than a high one
        float draw = 0.0f;
        for (int note = 24; note <= 108; ++note)
            if (pipes[static_cast<size_t>(note)].isDown)
                draw += std::clamp(1.0f + static_cast<float>(60 - note) / 40.0f, 0.4f, 2.0f);

        // The crank (feet on a harmonium, a blower in the church) feeds the reservoir. Turned slowly it can't keep up.
        const float feed = crankSpeed / 1.8f;
        const float thirst = draw * (church ? 0.022f : (harmonium ? 0.042f : 0.050f)) * bellowsSagAmount * std::pow(feed, -0.6f);
        const float wantedPressure = std::clamp(1.0f + 0.10f * (feed - 1.0f) - thirst, 0.42f, 1.15f);
        const float spring = TWO_PI * (church ? 0.9f : 1.5f), friction = church ? 0.35f : 0.42f;
        if (!windIsUp)
        {
            windIsUp = true;
            bellowsPressure = wantedPressure;
            bellowsSpeed = 0.0f;
        }
        // A slow turn lets the wind drop between the strokes; a fast one runs smoothly
        const float strokeDepth = church ? 0.0f : (harmonium ? 0.050f : 0.042f) * std::pow(1.0f / feed, 0.9f) * (0.55f + 1.1f * bellowsSagAmount);
        const float blockSeconds = static_cast<float>(numSamples) * invSampleRate;
        const float crankInc = TWO_PI * crankSpeed * invSampleRate * (1.0f + 0.10f * hand.step(blockSeconds, 0.6f));

        const float tremulantInc = TWO_PI * 5.0f * invSampleRate * (1.0f + 0.22f * shakePace.step(blockSeconds, 0.5f));
        if (flueNow < 0.0f) { flueNow = flueLevel; reedNow = reedLevel; }
        const float flueStep = (flueLevel - flueNow) / static_cast<float>(numSamples), reedStep = (reedLevel - reedNow) / static_cast<float>(numSamples);

        const float airBefore = shakeAir.get(), depthBefore = shakeDepth.get();
        const float airStep = (shakeAir.step(blockSeconds, 0.09f) - airBefore) / static_cast<float>(numSamples);
        const float depthStep = (shakeDepth.step(blockSeconds, 0.35f) - depthBefore) / static_cast<float>(numSamples);

        for (int s = 0; s < numSamples; ++s)
        {
            bellowsSpeed += (spring * spring * (wantedPressure - bellowsPressure) - 2.0f * friction * spring * bellowsSpeed) * invSampleRate;
            bellowsPressure += bellowsSpeed * invSampleRate;

            // Two feeder bellows, one push after the other, and no two turns alike
            crankPhase += crankInc;
            if (crankPhase >= TWO_PI)
            {
                crankPhase -= TWO_PI;
                crankStrength = 1.0f + 0.35f * hand.random();
            }
            const float push = std::sin(crankPhase);
            const float stroke = strokeDepth * (push * crankStrength + 0.45f * std::sin(2.0f * crankPhase + 0.7f));

            float shakeSin = 0.0f, shakeCos = 0.0f, shakeAll = 0.0f, shakeAmount = 0.0f;
            if (tremulant > 0.005f)
            {
                tremulantPhase += tremulantInc;
                if (tremulantPhase >= TWO_PI) tremulantPhase -= TWO_PI;
                const float along = static_cast<float>(s);
                shakeAmount = tremulant * (1.0f + 0.55f * (depthBefore + depthStep * along));
                shakeSin = std::sin(tremulantPhase);
                shakeCos = std::cos(tremulantPhase);
                shakeAll = 0.45f * shakeSin * shakeCos + 0.8f * (airBefore + airStep * along);
            }

            const float wind = std::max(0.3f, bellowsPressure + stroke);
            const float currentAir = wind * std::sqrt(wind);
            const float pitchSag = 1.0f + (wind - 1.0f) * 0.050f; // flat when the wind is low
            const float overtones = std::clamp(1.0f + 1.8f * (wind - 1.0f), 0.15f, 1.4f); // and dull

            flueNow += flueStep;
            reedNow += reedStep;

            float pipeAccL = 0.0f;
            float pipeAccR = 0.0f;
            float mechKnock = 0.0f;

            for (int note = 24; note <= 108; ++note)
            {
                auto& p = pipes[note];
                p.currentGain += (p.targetGain - p.currentGain) * gainSmooth;

                if (p.currentGain < 0.0001f && p.chiffSamples <= 0.0f && p.releaseKnockSamples <= 0.0f)
                    continue;

                float effectiveGain = p.currentGain * noteLevel[note] * currentAir;
                if (velSens > 0.01f)
                {
                    effectiveGain *= ((1.0f - velSens) + velSens * p.velocity);
                }

                // The shaken wind reaches each pipe a little later or stronger than its neighbour
                float shake = 0.0f;
                if (shakeAmount > 0.0f)
                {
                    const float lag = 0.13f * static_cast<float>((note * 7) % 6), share = 0.8f + 0.08f * static_cast<float>((note * 5) % 6);
                    shake = shakeAmount * share * (shakeSin * (1.0f - 0.5f * lag * lag) - shakeCos * lag + shakeAll);
                    effectiveGain *= 1.0f + 0.16f * shake;
                }
                float baseFreq = noteHz[note] * noteBend[note] * tuningRatio * pitchSag * (1.0f + 0.0062f * shake);

                float pipeSignal = 0.0f;
                for (int h = 0; h < 16; ++h)
                {
                    float g = harmStartGains[h] + static_cast<float>(s) * harmGainSteps[h];
                    if (g <= 0.0001f) continue;

                    float harmFreq = baseFreq * harmRatios[h];
                    if (harmFreq >= currentSampleRate * 0.48f) continue;

                    float inc = TWO_PI * harmFreq * invSampleRate;
                    p.harmonicPhases[h] += inc;
                    if (p.harmonicPhases[h] >= TWO_PI) p.harmonicPhases[h] -= TWO_PI;
                    float ph = p.harmonicPhases[h];

                    // Stopped Wooden Flue Pipe Model: produces odd overtones (1st, 3rd, 5th)
                    float flueFund = std::sin(ph);
                    float flue3rd  = std::sin(3.0f * ph) * 0.28f;
                    float flue5th  = std::sin(5.0f * ph) * 0.08f;
                    float woodenPipe = flueFund + (flue3rd + flue5th) * overtones;
                    if (church) // open metal pipes have every overtone
                        woodenPipe = flueFund + (0.30f * std::sin(2.0f * ph) + 0.12f * std::sin(3.0f * ph) + 0.05f * std::sin(4.0f * ph)) * overtones;
                    else if (harmonium)
                    {
                        // Two sets of free reeds, one a little sharp, beat slowly against each other
                        auto& ph2 = p.secondPhases[h];
                        ph2 += inc * 1.0022f;
                        if (ph2 >= TWO_PI) ph2 -= TWO_PI;
                        const auto reedSet = [](float x) { return std::sin(x) + 0.55f * std::sin(2.0f * x) + 0.38f * std::sin(3.0f * x) + 0.22f * std::sin(4.0f * x) + 0.14f * std::sin(5.0f * x); };
                        woodenPipe = 0.62f * reedSet(ph) + 0.24f * reedSet(ph2);
                    }

                    // Brassy Reed Pipe Model: asymmetric pulse through resonator
                    float reedPulse = (ph < 0.45f * TWO_PI) ? 0.8f : -0.2f;
                    reedPulse += (1.0f - (ph / PI)) * 0.35f;

                    float rLp, rHp, rBp, rNotch;
                    p.reedResonator.process(reedPulse, rLp, rHp, rBp, rNotch);
                    float brassReed = (reedPulse * 0.3f) + (rBp * 0.7f);

                    float combinedRank = (woodenPipe * flueNow) + (brassReed * reedNow * 0.55f);
                    pipeSignal += combinedRank * g;
                }

                // Wood acoustic body resonance
                pipeSignal = p.woodBodyLPF.process(pipeSignal);

                // Wind turbulence breath noise
                float breath = p.breathFilter.process(noiseDist(rng)) * (harmonium ? 0.012f : 0.035f);
                pipeSignal += breath;

                // Pipe chiff transient
                if (p.chiffSamples > 0.0f)
                {
                    float chiffNorm = p.chiffSamples / (currentSampleRate * 0.022f);
                    float chiffNoise = p.breathFilter.process(noiseDist(rng)) * chiffNorm * (church ? 0.22f : (harmonium ? 0.0f : 0.12f));
                    pipeSignal += chiffNoise;
                    p.chiffSamples -= 1.0f;
                }

                // Stereo acoustic facade dispersion
                float pipePan = (static_cast<float>(note - 24) / 84.0f) * 0.4f - 0.2f;
                if (church) pipePan = (note % 2 == 0 ? -0.32f : 0.32f) * (1.0f - static_cast<float>(note - 24) / 110.0f); // C side and C sharp side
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
            float filteredKnock = trackerKnockLPF.process(mechKnock) * valveNoise * (church ? 0.35f : 1.0f);

            outputL[s] += (pipeAccL * 0.040f) + filteredKnock;
            outputR[s] += (pipeAccR * 0.040f) + filteredKnock;
        }
    }
}
