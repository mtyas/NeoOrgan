#include "NeoOrganSynth.h"
#include "../Common/ParameterIDs.h"
#include <algorithm>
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

        for (auto* b : { &plainBufferL, &plainBufferR, &manualBufferL, &manualBufferR })
            b->assign(static_cast<size_t>(blockSize), 0.0f);

        for (int n = 0; n < 128; ++n)
            noteHz[static_cast<size_t>(n)] = midiToFreq(n);
        for (auto& m : manuals)
            m.forEachEngine([&](OrganEngine& e)
            {
                e.setNoteTables(noteHz.data(), m.bend.data(), m.level.data(), false);
                e.prepare(currentSampleRate, blockSize);
            });

        scannerVibrato.prepare(currentSampleRate, blockSize);
        tubeDrive.prepare(currentSampleRate, blockSize);
        cabinet.prepare(currentSampleRate);
        rotarySpeaker.prepare(currentSampleRate, blockSize);
        delayEffect.prepare(currentSampleRate, blockSize);
        reverbEffect.prepare(currentSampleRate, blockSize);
        lfoMatrix.prepare(currentSampleRate);

        reset();
    }

    void NeoOrganSynth::reset()
    {
        for (auto& m : manuals)
        {
            m.forEachEngine([](OrganEngine& e) { e.reset(); });
            m.keys.fill({});
            m.sustainPedal = false;
            m.gains.fill(0.0f);
            m.samplesSinceUsed = 1 << 30;
        }
        mpe.reset();

        scannerVibrato.reset();
        tubeDrive.reset();
        cabinet.reset();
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
    }

    bool NeoOrganSynth::isNoteActive(int midiNote) const
    {
        if (midiNote < 0 || midiNote > 127) return false;
        for (const auto& m : manuals)
            if (m.keys[static_cast<size_t>(midiNote)].soundingNote >= 0)
                return true;
        return false;
    }

    OrganEngine& NeoOrganSynth::Manual::engine(int which) noexcept
    {
        switch (which)
        {
            case NeoOrganParams::ModelVox:         return vox;
            case NeoOrganParams::ModelFarfisa:     return farfisa;
            case NeoOrganParams::ModelBarrel:      return barrel;
            case NeoOrganParams::ModelNeoSpectral: return neoSpectral;
            default:                               return hammond;
        }
    }

    void NeoOrganSynth::Manual::releaseAll() noexcept
    {
        forEachEngine([](OrganEngine& e) { e.allNotesOff(); });
    }

    void NeoOrganSynth::Manual::releaseKey(int key) noexcept
    {
        auto& k = keys[static_cast<size_t>(key)];
        const int note = k.soundingNote;
        k = {};
        if (note < 0) return;

        // Another held key may be sounding the same note (transpose changed in between)
        for (const auto& other : keys)
            if (other.soundingNote == note)
                return;
        engine().noteOff(note);
    }

    void NeoOrganSynth::Manual::setModel(int newModel)
    {
        if (newModel == model) return;

        releaseAll();
        model = newModel;

        // Keys that are still down carry on sounding on the new organ
        for (const auto& k : keys)
            if (k.soundingNote >= 0)
                engine().noteOn(k.soundingNote, k.velocity);
    }

    void NeoOrganSynth::updateModel()
    {
        currentModel = std::clamp(static_cast<int>(params.model->load()), 0, static_cast<int>(NeoOrganParams::NumModels - 1));
        manuals[Upper].setModel(currentModel);
        const int lower = static_cast<int>(params.lowerModel->load()), pedal = static_cast<int>(params.pedalModel->load());
        manuals[Lower].setModel(lower == 0 ? currentModel : std::clamp(lower - 1, 0, static_cast<int>(NeoOrganParams::NumModels - 1)));
        manuals[Pedal].setModel(pedal == 0 ? currentModel : std::clamp(pedal - 1, 0, static_cast<int>(NeoOrganParams::NumModels - 1)));
    }

    int NeoOrganSynth::chooseManual(const juce::MidiMessage& msg) const noexcept
    {
        const int mode = static_cast<int>(params.manualMode->load());
        // An MPE keyboard uses the channels for its fingers
        if (mode == NeoOrganParams::MidiChannels && !mpe.isEnabled())
        {
            if (msg.getChannel() == static_cast<int>(params.lowerChannel->load())) return Lower;
            if (msg.getChannel() == static_cast<int>(params.pedalChannel->load())) return Pedal;
        }
        else if (mode == NeoOrganParams::SplitKeyboard && msg.isNoteOnOrOff())
        {
            if (msg.getNoteNumber() < static_cast<int>(params.pedalSplit->load())) return Pedal;
            if (msg.getNoteNumber() < static_cast<int>(params.splitPoint->load())) return Lower;
        }
        return Upper;
    }

    void NeoOrganSynth::handleMidiEvent(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
    {
        params.attach(apvts);
        registrations.attach(apvts);
        updateModel();
        const bool byChannel = static_cast<int>(params.manualMode->load()) == NeoOrganParams::MidiChannels && !mpe.isEnabled();

        if (mpe.handle(msg))
            return; // picked up by updateExpression()

        if (msg.isNoteOnOrOff() && params.presetKeys->load() > 0.5f)
        {
            // The lowest octave picks registrations, like the black-on-white keys of a console organ
            const int which = msg.getNoteNumber() - static_cast<int>(params.presetKeyBase->load());
            const bool upperOnly = !byChannel || chooseManual(msg) == Upper;
            if (which >= 0 && which < Registrations::COUNT && upperOnly)
            {
                if (msg.isNoteOn())
                    registrations.recall(which);
                return;
            }
        }

        if (msg.isNoteOn())
        {
            const int key = msg.getNoteNumber(), which = chooseManual(msg);
            if (!tuning.isNoteUsed(key)) return; // the keyboard map leaves this key silent
            auto& m = manuals[static_cast<size_t>(which)];
            m.releaseKey(key);

            auto& k = m.keys[static_cast<size_t>(key)];
            const int octave = which == Lower ? static_cast<int>(params.lowerOctave->load()) : (which == Pedal ? static_cast<int>(params.pedalOctave->load()) : 0);
            // Remember which note this key plays, so its note-off matches even if transpose moves
            k.soundingNote = std::clamp(key + static_cast<int>(params.transpose->load()) + 12 * octave, 0, 127);
            k.velocity = msg.getFloatVelocity();
            k.channel = msg.getChannel();

            const auto note = static_cast<size_t>(k.soundingNote);
            const auto expression = mpe.noteChannel(msg) > 1 ? mpe.get(msg.getChannel()) : NoteExpression {};
            m.bend[note] = m.targetBend[note] = std::exp2(expression.bendSemitones / 12.0f);
            m.level[note] = m.targetLevel[note] = 1.0f + expression.pressure;
            m.samplesSinceUsed = 0;
            m.engine().noteOn(k.soundingNote, k.velocity);
        }
        else if (msg.isNoteOff())
        {
            // The split may have moved while the key was down, so look on every manual
            for (auto& m : manuals)
            {
                auto& k = m.keys[static_cast<size_t>(msg.getNoteNumber())];
                if (k.soundingNote < 0 || (byChannel && k.channel != msg.getChannel())) continue;
                if (m.sustainPedal)
                    k.heldByPedal = true;
                else
                    m.releaseKey(msg.getNoteNumber());
            }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            for (auto& m : manuals)
            {
                m.releaseAll();
                m.keys.fill({});
                m.sustainPedal = false;
            }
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
                const int which = chooseManual(msg);
                for (int i = 0; i < NUM_MANUALS; ++i)
                {
                    if (byChannel && i != which) continue;
                    auto& m = manuals[static_cast<size_t>(i)];
                    m.sustainPedal = val >= 64;
                    if (!m.sustainPedal)
                        for (int key = 0; key < 128; ++key)
                            if (m.keys[static_cast<size_t>(key)].heldByPedal)
                                m.releaseKey(key);
                }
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
        registrations.attach(apvts);
        otherParams.attach(apvts);
        otherParams.hammondPercEnable = &noPercussion;
        mpe.configure(params.mpe->load() > 0.5f, params.mpeBend->load(), params.pitchBendRange->load());
        blockPlayhead = playhead;
        rendered = 0;
        plainBufferUsed = false;

        // Scales and MTS-ESP
        tuning.update();
        const bool tuned = tuning.isActive();
        for (int n = 0; n < 128; ++n)
            noteHz[static_cast<size_t>(n)] = tuned ? static_cast<float>(tuning.getFrequency(static_cast<float>(n))) : midiToFreq(n);
        for (auto& m : manuals)
            m.forEachEngine([&](OrganEngine& e) { e.setNoteTables(noteHz.data(), m.bend.data(), m.level.data(), tuned); });

        for (auto* b : { &engineBufferL, &engineBufferR, &plainBufferL, &plainBufferR })
        {
            if (static_cast<int>(b->size()) < numSamples)
                b->resize(static_cast<size_t>(numSamples));
            std::fill_n(b->begin(), std::max(0, numSamples), 0.0f);
        }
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
        const float ratio = smoothedBend == 0.0f ? 1.0f : std::exp2(smoothedBend / 12.0f);
        for (auto& m : manuals)
            m.engine().setTuningRatio(ratio);
        updateExpression(numSamples);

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

        // 1. Render the upper manual, and the others while they are in use
        renderManual(manuals[Upper], currentModulatedHarmonics.data(), outL, outR, numSamples, static_cast<float>(playhead.bpm));

        for (int which = Lower; which <= Pedal; ++which)
        {
            auto& m = manuals[static_cast<size_t>(which)];
            const bool playing = std::any_of(m.keys.begin(), m.keys.end(), [](const Key& k) { return k.soundingNote >= 0; });
            // Two seconds are enough for any release or click to end
            m.samplesSinceUsed = playing ? 0 : std::min(1 << 30, m.samplesSinceUsed + numSamples);
            if (m.samplesSinceUsed > 2 * static_cast<int>(currentSampleRate)) continue;

            std::array<float, 16> target {};
            if (which == Lower)
                for (size_t d = 0; d < params.lowerDrawbars.size(); ++d)
                    target[static_cast<size_t>(NeoOrganParams::getDrawbarHarmonics()[d])] = params.lowerDrawbars[d]->load();
            else
            {
                target[0] = params.pedal16->load();
                target[3] = params.pedal8->load();
            }
            for (size_t h = 0; h < 16; ++h)
            {
                const float gain = m.model == NeoOrganParams::ModelHammond ? HammondEngine::drawbarValueToGain(target[h]) : target[h] / 8.0f;
                m.gains[h] += (gain - m.gains[h]) * modAlpha;
                if (gain <= 0.0f && m.gains[h] < 1.0e-5f) m.gains[h] = 0.0f;
            }

            auto* const tempL = manualBufferL.data();
            auto* const tempR = manualBufferR.data();
            std::fill_n(tempL, numSamples, 0.0f);
            std::fill_n(tempR, numSamples, 0.0f);
            renderManual(m, m.gains.data(), tempL, tempR, numSamples, static_cast<float>(playhead.bpm));

            const bool plain = params.lowerVibrato->load() < 0.5f;
            plainBufferUsed = plainBufferUsed || plain;
            float* const toL = plain ? plainBufferL.data() + startSample : outL;
            float* const toR = plain ? plainBufferR.data() + startSample : outR;
            const float volume = juce::Decibels::decibelsToGain((which == Lower ? params.lowerLevel : params.pedalLevel)->load());
            const float step = (volume - m.volume) / static_cast<float>(numSamples);
            for (int i = 0; i < numSamples; ++i)
            {
                m.volume += step;
                toL[i] += tempL[i] * m.volume;
                toR[i] += tempR[i] * m.volume;
            }
            m.volume = volume;
        }
    }

    void NeoOrganSynth::renderManual(Manual& m, const float* harmonicGains, float* outL, float* outR, int numSamples, float bpm)
    {
        auto& engine = m.engine();
        engine.setHarmonicGainsOverride(harmonicGains);
        engine.setHostBpm(bpm);
        engine.renderNextBlock(outL, outR, numSamples, &m == &manuals[Upper] ? params : otherParams);
    }

    void NeoOrganSynth::updateExpression(int numSamples)
    {
        if (!mpe.isEnabled()) return;
        const float alpha = 1.0f - std::exp(-static_cast<float>(numSamples) / (static_cast<float>(currentSampleRate) * 0.004f));
        for (auto& m : manuals)
            for (const auto& k : m.keys)
            {
                if (k.soundingNote < 0) continue;
                const auto note = static_cast<size_t>(k.soundingNote);
                if (k.channel > 1 && !k.heldByPedal)
                {
                    const auto& e = mpe.get(k.channel);
                    m.targetBend[note] = std::exp2(e.bendSemitones / 12.0f);
                    m.targetLevel[note] = 1.0f + e.pressure;
                }
                m.bend[note] += (m.targetBend[note] - m.bend[note]) * alpha;
                if (std::abs(m.targetBend[note] - m.bend[note]) < 1.0e-6f) m.bend[note] = m.targetBend[note];
                m.level[note] += (m.targetLevel[note] - m.level[note]) * alpha;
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

        if (plainBufferUsed)
            for (int i = 0; i < numSamples; ++i)
            {
                engineBufferL[static_cast<size_t>(i)] += plainBufferL[static_cast<size_t>(i)];
                engineBufferR[static_cast<size_t>(i)] += plainBufferR[static_cast<size_t>(i)];
            }

        // 3. Tube Drive Saturation
        float tDrive = params.tubeDrive->load();
        float tTone  = params.tubeTone->load();
        float tMix   = params.tubeMix->load();
        tubeDrive.setModel(static_cast<int>(params.ampModel->load()));
        tubeDrive.setParameters(tDrive, tTone, tMix, static_cast<float>(currentSampleRate));
        tubeDrive.process(engineBufferL.data(), engineBufferR.data(),
                          engineBufferL.data(), engineBufferR.data(), numSamples);

        cabinet.setType(static_cast<int>(params.cabinet->load()));
        cabinet.process(engineBufferL.data(), engineBufferR.data(), numSamples);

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
        rotarySpeaker.setMicDistance(params.rotaryDistance->load());
        rotarySpeaker.setRampTimes(params.rotaryHornRamp->load(), params.rotaryDrumRamp->load());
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
        reverbEffect.setSpringTank(static_cast<int>(params.springTank->load()));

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
