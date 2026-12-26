#include "NeoSpectralEngine.h"
#include "../../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    NeoSpectralEngine::NeoSpectralEngine()
    {
        for (auto& v : voices)
        {
            v = NeoVoice();
        }
    }

    void NeoSpectralEngine::prepare(double sampleRate, int maxBlockSize)
    {
        juce::ignoreUnused(maxBlockSize);
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
    }

    void NeoSpectralEngine::reset()
    {
        for (auto& v : voices)
        {
            v.isDown = false;
            v.currentGain = 0.0f;
            v.targetGain = 0.0f;
            v.envValue = 0.0f;
            v.harmonicPhases.fill(0.0f);
            v.bellPhases.fill(0.0f);
            v.filterL.reset();
            v.filterR.reset();
        }
        activeNoteCount = 0;
        lfoPhase = 0.0f;
        cutoffNow = -1.0f;
        currentHarmonicGains.fill(0.0f);
    }

    void NeoSpectralEngine::noteOn(int midiNote, float velocity)
    {
        if (midiNote < 0 || midiNote >= 128) return;

        auto& v = voices[midiNote];
        if (!v.isDown)
        {
            v.isDown = true;
            v.velocity = std::clamp(velocity, 0.05f, 1.0f);
            v.targetGain = 1.0f;
            v.envValue = 1.0f;
            activeNoteCount++;
        }
    }

    void NeoSpectralEngine::noteOff(int midiNote)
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

    void NeoSpectralEngine::allNotesOff()
    {
        for (auto& v : voices)
        {
            v.isDown = false;
            v.targetGain = 0.0f;
            v.currentGain = 0.0f;
            v.envValue = 0.0f;
        }
        activeNoteCount = 0;
    }

    bool NeoSpectralEngine::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return voices[midiNote].isDown || voices[midiNote].currentGain > 0.001f;
    }

    // Rounds off a jump of 2 at phase 0, over one sample on either side of it
    static inline float roundJump(float phase, float increment) noexcept
    {
        if (phase < increment)
        {
            const float t = phase / increment;
            return t + t - t * t - 1.0f;
        }
        if (phase > TWO_PI - increment)
        {
            const float t = (phase - TWO_PI) / increment;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    float NeoSpectralEngine::computeMorphedHarmonic(float phase, float increment, float bellPhase, float morph, int harmonicIdx) noexcept
    {
        // Five waveforms, crossfaded in pairs; only the two either side of the morph position are
        // evaluated. 0: pure sine, 1: pipe organ, 2: saw/square, 3: metallic FM bell, 4: vocal formant.
        const auto shape = [phase, increment, bellPhase, harmonicIdx](int index) noexcept
        {
            switch (index)
            {
                case 0:  return std::sin(phase);
                case 1:  return fastTanh(std::sin(phase) * 1.5f);
                case 2:
                {
                    const float half = phase < PI ? phase + PI : phase - PI;
                    return 0.5f * ((1.0f - (phase / PI)) + ((phase < PI) ? 0.8f : -0.8f)
                                   + 1.8f * roundJump(phase, increment) - 0.8f * roundJump(half, increment));
                }
                case 3:
                {
                    const float strike = std::sin(bellPhase);
                    return 0.88f * std::sin(phase + strike * 1.8f) + 0.30f * std::sin(3.0f * phase + strike * 2.6f);
                }
                // The window closes at the end of each cycle, where the formant starts again
                default:
                {
                    const float ratio = 1.0f + static_cast<float>(harmonicIdx) * 0.3f, window = 0.5f - 0.5f * std::cos(phase);
                    return window * (0.80f * std::sin(phase * ratio) + 0.42f * std::sin(phase * (ratio + 2.5f)) + 0.28f * std::sin(phase * (ratio + 5.7f)));
                }
            }
        };

        const float position = std::clamp(morph, 0.0f, 4.0f);
        const int lower = std::min(static_cast<int>(position), 3);
        const float mix = position - static_cast<float>(lower);

        if (mix <= 0.0f) return shape(lower);
        if (mix >= 1.0f) return shape(lower + 1);
        return shape(lower) * (1.0f - mix) + shape(lower + 1) * mix;
    }

    void NeoSpectralEngine::renderNextBlock(float* outputL, float* outputR, int numSamples,
                                            const NeoOrganParams::RawParams& params)
    {
        // 16 Harmonic partial levels (from drawn canvas)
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

        const auto& harmRatios = NeoOrganParams::getHarmonicRatios();

        float morph = params.neoSpectralMorph->load();
        float stereoSpread = params.neoHarmonicSpread->load();
        float inharmonicTilt = params.neoInharmonicTilt->load();

        float baseCutoff = params.neoFilterCutoff->load();
        float resonance = params.neoFilterReso->load();
        int filterMode = static_cast<int>(params.neoFilterMode->load());
        float filterEnvAmt = params.neoFilterEnv->load();
        float lfoRate = params.neoLfoRate->load();
        bool lfoSync = params.neoLfoSync->load() > 0.5f;
        if (lfoSync)
        {
            int lfoDiv = static_cast<int>(params.neoLfoDiv->load());
            float beats = NeoOrganParams::getSyncDivisionBeats(lfoDiv);
            double bpm = (hostBpm > 20.0 && hostBpm < 400.0) ? hostBpm : 120.0;
            lfoRate = static_cast<float>(bpm / (60.0 * beats));
        }
        float lfoDepth = params.neoLfoDepth->load();
        float velSens = params.velocitySens->load();

        const float invSampleRate = 1.0f / static_cast<float>(currentSampleRate);
        // The LFO moves the cutoff, the morph or both
        const int destination = static_cast<int>(params.neoLfoTarget->load());
        const float cutoffDepth = destination == NeoOrganParams::LfoToMorph ? 0.0f : lfoDepth, morphDepth = destination == NeoOrganParams::LfoToCutoff ? 0.0f : lfoDepth;
        if (cutoffNow < 0.0f)
        {
            cutoffNow = std::log2(baseCutoff);
            morphNow = morph;
            lfoToCutoff = cutoffDepth;
            lfoToMorph = morphDepth;
        }
        const float wantedCutoff = std::log2(baseCutoff);
        const float follow = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.008f));

        const float lfoPhaseInc = TWO_PI * lfoRate * invSampleRate;
        const float gainSmooth = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.005f));
        const float envDecay = std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.45f)); // Filter env decay ~450ms

        // Per-harmonic values that stay constant for the whole block
        std::array<float, 16> harmMult;
        std::array<float, 16> harmGainL;
        std::array<float, 16> harmGainR;
        for (int h = 0; h < 16; ++h)
        {
            // Inharmonic tilt: f_k = f * k^(1 + tilt * 0.18)
            float mult = harmRatios[h];
            if (inharmonicTilt > 0.001f && mult > 1.0f)
                mult = std::pow(mult, 1.0f + inharmonicTilt * 0.18f);
            harmMult[h] = mult;

            // Stereo dispersion: odd harmonics lean left, even harmonics lean right
            const float pan = (h % 2 == 0) ? (-0.8f * stereoSpread) : (0.8f * stereoSpread);
            harmGainL[h] = std::cos((pan + 1.0f) * 0.25f * PI);
            harmGainR[h] = std::sin((pan + 1.0f) * 0.25f * PI);
        }
        const float nyquistLimit = static_cast<float>(currentSampleRate * 0.48);
        const bool filterMoves = std::abs(filterEnvAmt) > 0.0001f || cutoffDepth > 0.0001f || lfoToCutoff > 0.0001f || std::abs(wantedCutoff - cutoffNow) > 0.0005f;

        for (int s = 0; s < numSamples; ++s)
        {
            // LFO for filter/morph modulation
            lfoPhase += lfoPhaseInc;
            if (lfoPhase >= TWO_PI) lfoPhase -= TWO_PI;
            float lfoVal = std::sin(lfoPhase);
            cutoffNow += (wantedCutoff - cutoffNow) * follow;
            morphNow += (morph - morphNow) * follow;
            lfoToCutoff += (cutoffDepth - lfoToCutoff) * follow;
            lfoToMorph += (morphDepth - lfoToMorph) * follow;
            const float shapeNow = morphNow + 2.0f * lfoToMorph * lfoVal;

            float accL = 0.0f;
            float accR = 0.0f;

            for (int note = 24; note <= 108; ++note)
            {
                auto& v = voices[note];
                v.currentGain += (v.targetGain - v.currentGain) * gainSmooth;

                if (v.currentGain < 0.0001f)
                    continue;

                v.envValue *= envDecay;

                float effectiveGain = v.currentGain * noteLevel[note];
                if (velSens > 0.01f)
                {
                    effectiveGain *= ((1.0f - velSens) + velSens * v.velocity);
                }

                const float baseFreq = noteHz[note] * noteBend[note] * tuningRatio;

                // Modulate filter cutoff per voice. The envelope and LFO are far slower than audio, so
                // updating the coefficients every 8 samples is inaudible and saves a pow and two tans.
                if (s == 0 || (filterMoves && (s & 7) == 0))
                {
                    float modCutoff = std::exp2(cutoffNow + filterEnvAmt * v.envValue * 3.0f + lfoToCutoff * lfoVal * 1.5f);
                    modCutoff = std::clamp(modCutoff, 20.0f, static_cast<float>(currentSampleRate * 0.45f));
                    v.filterL.setParameters(modCutoff, resonance, static_cast<float>(currentSampleRate));
                    v.filterR.g = v.filterL.g;
                    v.filterR.R = v.filterL.R;
                }

                float voiceSumL = 0.0f;
                float voiceSumR = 0.0f;

                for (int h = 0; h < 16; ++h)
                {
                    float g = harmStartGains[h] + static_cast<float>(s) * harmGainSteps[h];
                    if (g <= 0.0001f) continue;

                    const float harmFreq = baseFreq * harmMult[h];
                    if (harmFreq >= nyquistLimit)
                        continue;

                    float phInc = TWO_PI * harmFreq * invSampleRate;
                    v.harmonicPhases[h] += phInc;
                    if (v.harmonicPhases[h] >= TWO_PI) v.harmonicPhases[h] -= TWO_PI;

                    v.bellPhases[h] += phInc * 1.4142f;
                    if (v.bellPhases[h] >= TWO_PI) v.bellPhases[h] -= TWO_PI;

                    float rawHarm = computeMorphedHarmonic(v.harmonicPhases[h], phInc, v.bellPhases[h], shapeNow, h);

                    voiceSumL += rawHarm * g * harmGainL[h];
                    voiceSumR += rawHarm * g * harmGainR[h];
                }

                // Process through SVF filter
                float lpL, hpL, bpL, notchL;
                float lpR, hpR, bpR, notchR;
                v.filterL.process(voiceSumL, lpL, hpL, bpL, notchL);
                v.filterR.process(voiceSumR, lpR, hpR, bpR, notchR);

                float filteredL = lpL;
                float filteredR = lpR;
                switch (filterMode)
                {
                    case 0: filteredL = lpL; filteredR = lpR; break;
                    case 1: filteredL = bpL; filteredR = bpR; break;
                    case 2: filteredL = hpL; filteredR = hpR; break;
                    case 3: filteredL = notchL; filteredR = notchR; break;
                }

                accL += filteredL * effectiveGain;
                accR += filteredR * effectiveGain;
            }

            outputL[s] += accL * 0.045f;
            outputR[s] += accR * 0.045f;
        }
    }
}
