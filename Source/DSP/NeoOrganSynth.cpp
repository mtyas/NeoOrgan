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

        pitchBend = 0.0f;
        smoothedBend = 0.0f;
        smoothedMasterGain = -1.0f;
        sustainPedal = false;
        keys.fill({});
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

    OrganEngine& NeoOrganSynth::activeEngine() noexcept
    {
        switch (currentModel)
        {
            case NeoOrganParams::ModelVox:         return vox;
            case NeoOrganParams::ModelFarfisa:     return farfisa;
            case NeoOrganParams::ModelBarrel:      return barrel;
            case NeoOrganParams::ModelNeoSpectral: return neoSpectral;
            default:                               return hammond;
        }
    }

    void NeoOrganSynth::releaseAll() noexcept
    {
        hammond.allNotesOff();
        vox.allNotesOff();
        farfisa.allNotesOff();
        barrel.allNotesOff();
        neoSpectral.allNotesOff();
    }

    void NeoOrganSynth::releaseKey(int key) noexcept
    {
        auto& k = keys[static_cast<size_t>(key)];
        const int note = k.soundingNote;
        k = {};
        if (note < 0) return;

        // Another held key may be sounding the same note (transpose changed in between)
        for (const auto& other : keys)
            if (other.soundingNote == note)
                return;
        activeEngine().noteOff(note);
    }

    void NeoOrganSynth::updateModel()
    {
        const int newModel = std::clamp(static_cast<int>(params.model->load()), 0, static_cast<int>(NeoOrganParams::NumModels - 1));
        if (newModel == currentModel) return;

        releaseAll();
        currentModel = newModel;

        // Keys that are still down carry on sounding on the new organ
        for (const auto& k : keys)
            if (k.soundingNote >= 0)
                activeEngine().noteOn(k.soundingNote, k.velocity);
    }

    void NeoOrganSynth::handleMidiEvent(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
    {
        params.attach(apvts);
        updateModel();

        if (msg.isNoteOn())
        {
            const int key = msg.getNoteNumber();
            releaseKey(key);

            auto& k = keys[static_cast<size_t>(key)];
            // Remember which note this key plays, so its note-off matches even if transpose moves
            k.soundingNote = std::clamp(key + static_cast<int>(params.transpose->load()), 0, 127);
            k.velocity = msg.getFloatVelocity();
            activeEngine().noteOn(k.soundingNote, k.velocity);
        }
        else if (msg.isNoteOff())
        {
            auto& k = keys[static_cast<size_t>(msg.getNoteNumber())];
            if (sustainPedal && k.soundingNote >= 0)
                k.heldByPedal = true;
            else
                releaseKey(msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            releaseAll();
            keys.fill({});
            sustainPedal = false;
        }
        else if (msg.isPitchWheel())
        {
            pitchBend = static_cast<float>(msg.getPitchWheelValue() - 8192) / 8192.0f;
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
                    const int targetSpeed = (val >= 64) ? 2 : 1;
                    // Only when it changes: a wheel sweep would otherwise send the host dozens of
                    // identical automation points
                    if (static_cast<int>(params.rotarySpeed->load()) != targetSpeed)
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
            // CC 64 (Sustain Pedal)
            else if (cc == 64)
            {
                sustainPedal = val >= 64;
                if (!sustainPedal)
                    for (int key = 0; key < 128; ++key)
                        if (keys[static_cast<size_t>(key)].heldByPedal)
                            releaseKey(key);
            }
        }
    }

    void NeoOrganSynth::renderBlock(juce::AudioBuffer<float>& buffer, juce::AudioProcessorValueTreeState& apvts,
                                    const PlayheadInfo& playhead)
    {
        beginBlock(buffer.getNumSamples(), apvts, playhead);
        renderKeyboard(buffer.getNumSamples());
        finishBlock(buffer);
    }

    void NeoOrganSynth::beginBlock(int numSamples, juce::AudioProcessorValueTreeState& apvts, const PlayheadInfo& playhead)
    {
        params.attach(apvts);
        blockPlayhead = playhead;
        rendered = 0;

        if (static_cast<int>(engineBufferL.size()) < numSamples)
        {
            engineBufferL.resize(static_cast<size_t>(numSamples));
            engineBufferR.resize(static_cast<size_t>(numSamples));
        }

        std::fill_n(engineBufferL.begin(), std::max(0, numSamples), 0.0f);
        std::fill_n(engineBufferR.begin(), std::max(0, numSamples), 0.0f);
    }

    void NeoOrganSynth::renderKeyboard(int endSample)
    {
        updateModel();

        // Short steps keep the LFOs, bends and level changes smooth at any host buffer size
        while (rendered < endSample)
        {
            const int n = std::min(endSample - rendered, CONTROL_STEP);
            renderStep(rendered, n);
            rendered += n;
        }
    }

    void NeoOrganSynth::renderStep(int startSample, int numSamples)
    {
        float* const outL = engineBufferL.data() + startSample;
        float* const outR = engineBufferR.data() + startSample;

        // Master tuning (cents) and pitch bend, slewed over ~3 ms
        const float targetBend = pitchBend * params.pitchBendRange->load() + params.masterTune->load() * 0.01f;
        const float bendAlpha = 1.0f - std::exp(-static_cast<float>(numSamples) / (static_cast<float>(currentSampleRate) * 0.003f));
        smoothedBend += (targetBend - smoothedBend) * bendAlpha;
        if (std::abs(targetBend - smoothedBend) < 1.0e-4f) smoothedBend = targetBend;
        activeEngine().setTuningRatio(smoothedBend == 0.0f ? 1.0f : std::exp2(smoothedBend / 12.0f));

        auto playhead = blockPlayhead;
        if (playhead.isPlaying)
            playhead.ppqPosition += static_cast<double>(startSample) / currentSampleRate * playhead.bpm / 60.0;

        // 0. Advance 16-channel Harmonic LFO Matrix
        lfoMatrix.advance(numSamples, playhead.bpm, playhead.isPlaying, playhead.ppqPosition, params);

        // Smooth depth transitions (~15ms time constant) and modulated harmonic gains (~4ms time constant)
        const float blockDurationSec = static_cast<float>(numSamples) / static_cast<float>(currentSampleRate);
        const float depthAlpha = 1.0f - std::exp(-blockDurationSec / 0.015f);
        const float modAlpha = 1.0f - std::exp(-blockDurationSec / 0.004f);

        // Compute modulated harmonic gains for all 16 partials
        for (int h = 0; h < 16; ++h)
        {
            float val = params.harmonics[static_cast<size_t>(h)]->load();
            float targetDepth = params.lfoDepth[static_cast<size_t>(h)]->load();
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
                hammond.renderNextBlock(outL, outR, numSamples, params);
                break;
            case NeoOrganParams::ModelVox:
                vox.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                vox.renderNextBlock(outL, outR, numSamples, params);
                break;
            case NeoOrganParams::ModelFarfisa:
                farfisa.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                farfisa.setHostBpm(playhead.bpm);
                farfisa.renderNextBlock(outL, outR, numSamples, params);
                break;
            case NeoOrganParams::ModelBarrel:
                barrel.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                barrel.renderNextBlock(outL, outR, numSamples, params);
                break;
            case NeoOrganParams::ModelNeoSpectral:
                neoSpectral.setHarmonicGainsOverride(currentModulatedHarmonics.data());
                neoSpectral.setHostBpm(playhead.bpm);
                neoSpectral.renderNextBlock(outL, outR, numSamples, params);
                break;
        }

    }

    void NeoOrganSynth::finishBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = std::min(buffer.getNumSamples(), rendered);
        if (numSamples <= 0) return;

        // 2. Scanner Vibrato / Chorus
        int scanMode = static_cast<int>(params.scannerMode->load());
        scannerVibrato.setMode(scanMode);
        scannerVibrato.process(engineBufferL.data(), engineBufferR.data(),
                               engineBufferL.data(), engineBufferR.data(), numSamples);

        // 3. Tube Drive Saturation
        float tDrive = params.tubeDrive->load();
        float tTone  = params.tubeTone->load();
        float tMix   = params.tubeMix->load();
        tubeDrive.setParameters(tDrive, tTone, tMix, static_cast<float>(currentSampleRate));
        tubeDrive.process(engineBufferL.data(), engineBufferR.data(),
                          engineBufferL.data(), engineBufferR.data(), numSamples);

        // 4. Rotary Speaker Emulation
        int rotSpeed = static_cast<int>(params.rotarySpeed->load());
        float rotRate = params.rotarySpeedRate->load();
        float rotDrive   = params.rotaryDrive->load();
        float rotBalance = params.rotaryBalance->load();
        float rotWidth   = params.rotaryWidth->load();
        float rotMix     = params.rotaryMix->load();

        rotarySpeaker.setSpeedMultiplier(rotRate);
        rotarySpeaker.setSpeedMode(rotSpeed);
        rotarySpeaker.setDrive(rotDrive);
        rotarySpeaker.setBalance(rotBalance);
        rotarySpeaker.setStereoWidth(rotWidth);
        rotarySpeaker.setMix(rotMix);
        rotarySpeaker.process(engineBufferL.data(), engineBufferR.data(),
                              engineBufferL.data(), engineBufferR.data(), numSamples);

        // 5. Stereo Delay (with 4 selectable modes and DAW Tempo Sync)
        int dMode = static_cast<int>(params.delayMode->load());
        delayEffect.setMode(dMode);

        bool dSync = params.delaySync->load() > 0.5f;
        const double bpm = (blockPlayhead.bpm > 20.0 && blockPlayhead.bpm < 400.0) ? blockPlayhead.bpm : 120.0;
        float dTime = params.delayTimeMs->load();
        if (dSync)
        {
            int dDiv = static_cast<int>(params.delaySyncDiv->load());
            float beats = NeoOrganParams::getSyncDivisionBeats(dDiv);
            dTime = static_cast<float>((60000.0 / bpm) * beats);
        }
        float dFbk  = params.delayFeedback->load();
        float dTone = params.delayTone->load();
        float dMix  = params.delayMix->load();
        delayEffect.setParameters(dTime, dFbk, dTone, dMix);
        delayEffect.process(engineBufferL.data(), engineBufferR.data(),
                            engineBufferL.data(), engineBufferR.data(), numSamples);

        // 6. Algorithmic Reverb (with 4 selectable modes)
        int rMode = static_cast<int>(params.reverbMode->load());
        reverbEffect.setMode(rMode);

        float rDecay = params.reverbDecay->load();
        float rDamp  = params.reverbDamping->load();
        float rSize  = params.reverbSize->load();
        float rMix   = params.reverbMix->load();
        reverbEffect.setParameters(rDecay, rDamp, rSize, rMix);
        reverbEffect.process(engineBufferL.data(), engineBufferR.data(),
                             engineBufferL.data(), engineBufferR.data(), numSamples);

        // 7. Swell / Expression Pedal & Master Volume
        float swell = params.swellPedal->load();
        // Authentic swell taper: cubic logarithmic curve from 0.1 to 1.0
        float swellGain = 0.1f + 0.9f * (swell * swell * swell);

        float masterDb = params.masterVolume->load();
        float masterGain = juce::Decibels::decibelsToGain(masterDb) * swellGain;

        // Ramp to the new level across the block, so volume and swell moves don't zipper
        const float gainStart = (smoothedMasterGain < 0.0f) ? masterGain : smoothedMasterGain;
        const float gainStep = (masterGain - gainStart) / static_cast<float>(numSamples);
        smoothedMasterGain = masterGain;

        float* outL = buffer.getWritePointer(0);
        float* outR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer(1) : nullptr;

        for (int i = 0; i < numSamples; ++i)
        {
            const float gain = gainStart + gainStep * static_cast<float>(i + 1);
            float sL = clampSample(engineBufferL[i] * gain);
            float sR = clampSample(engineBufferR[i] * gain);

            outL[i] += sL;
            if (outR != nullptr)
            {
                outR[i] += sR;
            }
        }
    }
}
