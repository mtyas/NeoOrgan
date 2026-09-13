#include "NeoOrganSynth.h"
#include "../Common/ParameterIDs.h"
#include <cmath>

namespace NeoOrganDSP
{
    NeoOrganSynth::NeoOrganSynth()
    {
    }

    void NeoOrganSynth::prepare(double sampleRate, int maxBlockSize)
    {
        currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
        int blockSize = std::max(maxBlockSize, 2048);

        engineBufferL.resize(blockSize, 0.0f);
        engineBufferR.resize(blockSize, 0.0f);

        hammond.prepare(currentSampleRate, blockSize);
        vox.prepare(currentSampleRate, blockSize);
        farfisa.prepare(currentSampleRate, blockSize);
        barrel.prepare(currentSampleRate, blockSize);
        neoSpectral.prepare(currentSampleRate, blockSize);

        scannerVibrato.prepare(currentSampleRate, blockSize);
        tubeDrive.prepare(currentSampleRate, blockSize);
        rotarySpeaker.prepare(currentSampleRate, blockSize);
        delayEffect.prepare(currentSampleRate, blockSize);
        reverbEffect.prepare(currentSampleRate, blockSize);
        lfoMatrix.prepare(currentSampleRate);

        reset();
    }

    void NeoOrganSynth::reset()
    {
        hammond.reset();
        vox.reset();
        farfisa.reset();
        barrel.reset();
        neoSpectral.reset();

        scannerVibrato.reset();
        tubeDrive.reset();
        rotarySpeaker.reset();
        delayEffect.reset();
        reverbEffect.reset();
        lfoMatrix.reset();
        currentModulatedHarmonics.fill(0.0f);
        smoothedModulatedHarmonics.fill(0.0f);
        smoothedDepths.fill(0.0f);

        pitchBendSemitones = 0.0f;
    }

    bool NeoOrganSynth::isNoteActive(int midiNote) const
    {
        switch (currentModel)
        {
            case NeoOrganParams::ModelHammond:     return hammond.isNoteActive(midiNote);
            case NeoOrganParams::ModelVox:         return vox.isNoteActive(midiNote);
            case NeoOrganParams::ModelFarfisa:     return farfisa.isNoteActive(midiNote);
            case NeoOrganParams::ModelBarrel:      return barrel.isNoteActive(midiNote);
            case NeoOrganParams::ModelNeoSpectral: return neoSpectral.isNoteActive(midiNote);
            default:                               return false;
        }
    }

    void NeoOrganSynth::handleMidiEvent(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
    {
        int transposeVal = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::transpose)->load());
        int bendRange = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::pitchBendRange)->load());

        if (msg.isNoteOn())
        {
            int note = std::clamp(msg.getNoteNumber() + transposeVal, 0, 127);
            float vel = msg.getFloatVelocity();

            switch (currentModel)
            {
                case NeoOrganParams::ModelHammond:     hammond.noteOn(note, vel); break;
                case NeoOrganParams::ModelVox:         vox.noteOn(note, vel); break;
                case NeoOrganParams::ModelFarfisa:     farfisa.noteOn(note, vel); break;
                case NeoOrganParams::ModelBarrel:      barrel.noteOn(note, vel); break;
                case NeoOrganParams::ModelNeoSpectral: neoSpectral.noteOn(note, vel); break;
            }
        }
        else if (msg.isNoteOff())
        {
            int note = std::clamp(msg.getNoteNumber() + transposeVal, 0, 127);
            switch (currentModel)
            {
                case NeoOrganParams::ModelHammond:     hammond.noteOff(note); break;
                case NeoOrganParams::ModelVox:         vox.noteOff(note); break;
                case NeoOrganParams::ModelFarfisa:     farfisa.noteOff(note); break;
                case NeoOrganParams::ModelBarrel:      barrel.noteOff(note); break;
                case NeoOrganParams::ModelNeoSpectral: neoSpectral.noteOff(note); break;
            }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            hammond.allNotesOff();
            vox.allNotesOff();
            farfisa.allNotesOff();
            barrel.allNotesOff();
            neoSpectral.allNotesOff();
        }
        else if (msg.isPitchWheel())
        {
            float bendNorm = static_cast<float>(msg.getPitchWheelValue() - 8192) / 8192.0f;
            pitchBendSemitones = bendNorm * static_cast<float>(bendRange);
        }
        else if (msg.isController())
        {
            int cc = msg.getControllerNumber();
            int val = msg.getControllerValue();

            // CC 1 (Modulation Wheel) -> Rotary Speed switch (Standard organ performance technique)
            if (cc == 1)
            {
                if (auto* p = apvts.getParameter(NeoOrganParams::rotarySpeed))
                {
                    // Map 0-63 to Slow (1), 64-127 to Fast (2)
                    int targetSpeed = (val >= 64) ? 2 : 1;
                    p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(targetSpeed)));
                }
            }
            // CC 11 (Expression Pedal) -> Swell
            else if (cc == 11)
            {
                if (auto* p = apvts.getParameter(NeoOrganParams::swellPedal))
                {
                    p->setValueNotifyingHost(static_cast<float>(val) / 127.0f);
                }
            }
        }
    }

    void NeoOrganSynth::renderBlock(juce::AudioBuffer<float>& buffer, juce::AudioProcessorValueTreeState& apvts,
                                    const PlayheadInfo& playhead)
    {
        const int numSamples = buffer.getNumSamples();
        if (numSamples <= 0) return;

        if (static_cast<int>(engineBufferL.size()) < numSamples)
        {
            engineBufferL.resize(numSamples);
            engineBufferR.resize(numSamples);
        }

        std::fill(engineBufferL.begin(), engineBufferL.begin() + numSamples, 0.0f);
        std::fill(engineBufferR.begin(), engineBufferR.begin() + numSamples, 0.0f);

        // Check active model
        int newModel = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::model)->load());
        if (newModel != currentModel)
        {
            // Turn off old engine notes
            hammond.allNotesOff();
            vox.allNotesOff();
            farfisa.allNotesOff();
            barrel.allNotesOff();
            neoSpectral.allNotesOff();
            currentModel = std::clamp(newModel, 0, static_cast<int>(NeoOrganParams::NumModels - 1));
        }

        // 0. Advance 16-channel Harmonic LFO Matrix
        lfoMatrix.advance(numSamples, playhead.bpm, playhead.isPlaying, playhead.ppqPosition, apvts);

        // Smooth depth transitions (~15ms time constant) and modulated harmonic gains (~4ms time constant)
        const float blockDurationSec = static_cast<float>(numSamples) / static_cast<float>(currentSampleRate);
        const float depthAlpha = 1.0f - std::exp(-blockDurationSec / 0.015f);
        const float modAlpha = 1.0f - std::exp(-blockDurationSec / 0.004f);

        // Compute modulated harmonic gains for all 16 partials
        const auto& harmIDs = NeoOrganParams::getHarmonicParamIDs();
        for (int h = 0; h < 16; ++h)
        {
            float val = apvts.getRawParameterValue(harmIDs[h])->load();
            float targetDepth = apvts.getRawParameterValue(NeoOrganParams::getLfoDepthId(h))->load();
            smoothedDepths[h] += (targetDepth - smoothedDepths[h]) * depthAlpha;

            float lfoVal = lfoMatrix.getOutput(h);

            // Bipolar additive modulation on drawbar level [0.0, 8.0]
            // Clamped at 0.0 (stays at 0 while LFO is negative) and 8.0 (stays at 8 while LFO is positive)
            float effectiveVal = std::clamp(val + lfoVal * smoothedDepths[h] * 8.0f, 0.0f, 8.0f);

            float targetGain = (currentModel == NeoOrganParams::ModelHammond)
                             ? HammondEngine::drawbarValueToGain(effectiveVal)
                             : (effectiveVal / 8.0f);

            // Anti-click lowpass smoothing on modulated partial gains
            smoothedModulatedHarmonics[h] += (targetGain - smoothedModulatedHarmonics[h]) * modAlpha;
            if (targetGain <= 0.0f && smoothedModulatedHarmonics[h] < 1e-5f)
                smoothedModulatedHarmonics[h] = 0.0f;

            currentModulatedHarmonics[h] = smoothedModulatedHarmonics[h];
        }

        // 1. Render Active Sound Engine
        switch (currentModel)
        {
            case NeoOrganParams::ModelHammond:
                hammond.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                hammond.renderNextBlock(engineBufferL.data(), engineBufferR.data(), numSamples, apvts);
                break;
            case NeoOrganParams::ModelVox:
                vox.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                vox.renderNextBlock(engineBufferL.data(), engineBufferR.data(), numSamples, apvts);
                break;
            case NeoOrganParams::ModelFarfisa:
                farfisa.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                farfisa.setHostBpm(playhead.bpm);
                farfisa.renderNextBlock(engineBufferL.data(), engineBufferR.data(), numSamples, apvts);
                break;
            case NeoOrganParams::ModelBarrel:
                barrel.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                barrel.renderNextBlock(engineBufferL.data(), engineBufferR.data(), numSamples, apvts);
                break;
            case NeoOrganParams::ModelNeoSpectral:
                neoSpectral.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                neoSpectral.setHostBpm(playhead.bpm);
                neoSpectral.renderNextBlock(engineBufferL.data(), engineBufferR.data(), numSamples, apvts);
                break;
        }

        // 2. Scanner Vibrato / Chorus
        int scanMode = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::scannerMode)->load());
        scannerVibrato.setMode(scanMode);
        scannerVibrato.process(engineBufferL.data(), engineBufferR.data(),
                               engineBufferL.data(), engineBufferR.data(), numSamples);

        // 3. Tube Drive Saturation
        float tDrive = apvts.getRawParameterValue(NeoOrganParams::tubeDrive)->load();
        float tTone  = apvts.getRawParameterValue(NeoOrganParams::tubeTone)->load();
        float tMix   = apvts.getRawParameterValue(NeoOrganParams::tubeMix)->load();
        tubeDrive.setParameters(tDrive, tTone, tMix, static_cast<float>(currentSampleRate));
        tubeDrive.process(engineBufferL.data(), engineBufferR.data(),
                          engineBufferL.data(), engineBufferR.data(), numSamples);

        // 4. Rotary Speaker Emulation
        int rotSpeed = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::rotarySpeed)->load());
        float rotRate = 1.0f;
        if (auto* pRate = apvts.getRawParameterValue(NeoOrganParams::rotarySpeedRate))
            rotRate = pRate->load();
        float rotDrive   = apvts.getRawParameterValue(NeoOrganParams::rotaryDrive)->load();
        float rotBalance = apvts.getRawParameterValue(NeoOrganParams::rotaryBalance)->load();
        float rotWidth   = apvts.getRawParameterValue(NeoOrganParams::rotaryWidth)->load();
        float rotMix     = apvts.getRawParameterValue(NeoOrganParams::rotaryMix)->load();

        rotarySpeaker.setSpeedMultiplier(rotRate);
        rotarySpeaker.setSpeedMode(rotSpeed);
        rotarySpeaker.setDrive(rotDrive);
        rotarySpeaker.setBalance(rotBalance);
        rotarySpeaker.setStereoWidth(rotWidth);
        rotarySpeaker.setMix(rotMix);
        rotarySpeaker.process(engineBufferL.data(), engineBufferR.data(),
                              engineBufferL.data(), engineBufferR.data(), numSamples);

        // 5. Stereo Delay (with 4 selectable modes and DAW Tempo Sync)
        int dMode = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::delayMode)->load());
        delayEffect.setMode(dMode);

        bool dSync = apvts.getRawParameterValue(NeoOrganParams::delaySync)->load() > 0.5f;
        float dTime = apvts.getRawParameterValue(NeoOrganParams::delayTimeMs)->load();
        if (dSync)
        {
            int dDiv = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::delaySyncDiv)->load());
            float beats = NeoOrganParams::getSyncDivisionBeats(dDiv);
            double bpm = (playhead.bpm > 20.0 && playhead.bpm < 400.0) ? playhead.bpm : 120.0;
            dTime = static_cast<float>((60000.0 / bpm) * beats);
        }
        float dFbk  = apvts.getRawParameterValue(NeoOrganParams::delayFeedback)->load();
        float dTone = apvts.getRawParameterValue(NeoOrganParams::delayTone)->load();
        float dMix  = apvts.getRawParameterValue(NeoOrganParams::delayMix)->load();
        delayEffect.setParameters(dTime, dFbk, dTone, dMix);
        delayEffect.process(engineBufferL.data(), engineBufferR.data(),
                            engineBufferL.data(), engineBufferR.data(), numSamples);

        // 6. Algorithmic Reverb (with 4 selectable modes)
        int rMode = static_cast<int>(apvts.getRawParameterValue(NeoOrganParams::reverbMode)->load());
        reverbEffect.setMode(rMode);

        float rDecay = apvts.getRawParameterValue(NeoOrganParams::reverbDecay)->load();
        float rDamp  = apvts.getRawParameterValue(NeoOrganParams::reverbDamping)->load();
        float rSize  = apvts.getRawParameterValue(NeoOrganParams::reverbSize)->load();
        float rMix   = apvts.getRawParameterValue(NeoOrganParams::reverbMix)->load();
        reverbEffect.setParameters(rDecay, rDamp, rSize, rMix);
        reverbEffect.process(engineBufferL.data(), engineBufferR.data(),
                             engineBufferL.data(), engineBufferR.data(), numSamples);

        // 7. Swell / Expression Pedal & Master Volume
        float swell = apvts.getRawParameterValue(NeoOrganParams::swellPedal)->load();
        // Authentic swell taper: cubic logarithmic curve from 0.1 to 1.0
        float swellGain = 0.1f + 0.9f * (swell * swell * swell);

        float masterDb = apvts.getRawParameterValue(NeoOrganParams::masterVolume)->load();
        float masterGain = juce::Decibels::decibelsToGain(masterDb) * swellGain;

        float* outL = buffer.getWritePointer(0);
        float* outR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer(1) : nullptr;

        for (int i = 0; i < numSamples; ++i)
        {
            float sL = clampSample(engineBufferL[i] * masterGain);
            float sR = clampSample(engineBufferR[i] * masterGain);

            outL[i] += sL;
            if (outR != nullptr)
            {
                outR[i] += sR;
            }
        }
    }
}
