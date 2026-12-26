#pragma once

#include "ParameterIDs.h"
#include <array>
#include <atomic>

namespace NeoOrganParams
{
    /**
     * Direct pointers to every parameter value the audio thread reads.
     * Looked up once, so rendering never searches the parameter tree or builds an ID string.
     */
    struct RawParams
    {
        using Value = std::atomic<float>*;

        std::atomic<float>* barrelBellowsSag = nullptr;
        std::atomic<float>* barrelCrankSpeed = nullptr;
        std::atomic<float>* barrelFlueLevel = nullptr;
        std::atomic<float>* barrelReedLevel = nullptr;
        std::atomic<float>* barrelTremulant = nullptr;
        std::atomic<float>* barrelValveNoise = nullptr;
        std::atomic<float>* delayFeedback = nullptr;
        std::atomic<float>* delayMix = nullptr;
        std::atomic<float>* delayMode = nullptr;
        std::atomic<float>* delaySync = nullptr;
        std::atomic<float>* delaySyncDiv = nullptr;
        std::atomic<float>* delayTimeMs = nullptr;
        std::atomic<float>* delayTone = nullptr;
        std::atomic<float>* farfisaBass16 = nullptr;
        std::atomic<float>* farfisaBoostAmount = nullptr;
        std::atomic<float>* farfisaBooster = nullptr;
        std::atomic<float>* farfisaClarion4 = nullptr;
        std::atomic<float>* farfisaFlute8 = nullptr;
        std::atomic<float>* farfisaOboe8 = nullptr;
        std::atomic<float>* farfisaRepeatDiv = nullptr;
        std::atomic<float>* farfisaRepeatEnable = nullptr;
        std::atomic<float>* farfisaRepeatRate = nullptr;
        std::atomic<float>* farfisaRepeatSync = nullptr;
        std::atomic<float>* farfisaStrings16 = nullptr;
        std::atomic<float>* farfisaStrings8 = nullptr;
        std::atomic<float>* farfisaTrumpet8 = nullptr;
        std::atomic<float>* hammondCrosstalk = nullptr;
        std::atomic<float>* hammondKeyClick = nullptr;
        std::atomic<float>* hammondPercDecay = nullptr;
        std::atomic<float>* hammondPercEnable = nullptr;
        std::atomic<float>* hammondPercHarmonic = nullptr;
        std::atomic<float>* hammondPercVolume = nullptr;
        std::atomic<float>* masterTune = nullptr;
        std::atomic<float>* masterVolume = nullptr;
        std::atomic<float>* model = nullptr;
        std::atomic<float>* neoFilterCutoff = nullptr;
        std::atomic<float>* neoFilterEnv = nullptr;
        std::atomic<float>* neoFilterMode = nullptr;
        std::atomic<float>* neoFilterReso = nullptr;
        std::atomic<float>* neoHarmonicSpread = nullptr;
        std::atomic<float>* neoInharmonicTilt = nullptr;
        std::atomic<float>* neoLfoDepth = nullptr;
        std::atomic<float>* neoLfoDiv = nullptr;
        std::atomic<float>* neoLfoRate = nullptr;
        std::atomic<float>* neoLfoSync = nullptr;
        std::atomic<float>* neoSpectralMorph = nullptr;
        std::atomic<float>* pitchBendRange = nullptr;
        std::atomic<float>* reverbDamping = nullptr;
        std::atomic<float>* reverbDecay = nullptr;
        std::atomic<float>* reverbMix = nullptr;
        std::atomic<float>* reverbMode = nullptr;
        std::atomic<float>* reverbSize = nullptr;
        std::atomic<float>* rotaryBalance = nullptr;
        std::atomic<float>* rotaryDrive = nullptr;
        std::atomic<float>* rotaryMix = nullptr;
        std::atomic<float>* rotarySpeed = nullptr;
        std::atomic<float>* rotarySpeedRate = nullptr;
        std::atomic<float>* rotaryWidth = nullptr;
        std::atomic<float>* scannerMode = nullptr;
        std::atomic<float>* swellPedal = nullptr;
        std::atomic<float>* transpose = nullptr;
        std::atomic<float>* tubeDrive = nullptr;
        std::atomic<float>* tubeMix = nullptr;
        std::atomic<float>* tubeTone = nullptr;
        std::atomic<float>* velocitySens = nullptr;
        std::atomic<float>* voxBassBoost = nullptr;
        std::atomic<float>* voxMixtureIV = nullptr;
        std::atomic<float>* voxVibratoDepth = nullptr;
        std::atomic<float>* voxVibratoRate = nullptr;
        std::atomic<float>* voxWaveBlend = nullptr;

        std::atomic<float>* manualMode = nullptr;
        std::atomic<float>* splitPoint = nullptr;
        std::atomic<float>* pedalSplit = nullptr;
        std::atomic<float>* lowerOctave = nullptr;
        std::atomic<float>* pedalOctave = nullptr;
        std::atomic<float>* lowerChannel = nullptr;
        std::atomic<float>* pedalChannel = nullptr;
        std::atomic<float>* lowerModel = nullptr;
        std::atomic<float>* pedalModel = nullptr;
        std::atomic<float>* lowerVibrato = nullptr;
        std::atomic<float>* lowerLevel = nullptr;
        std::atomic<float>* pedalLevel = nullptr;
        std::atomic<float>* pedal16 = nullptr;
        std::atomic<float>* pedal8 = nullptr;
        std::atomic<float>* rotaryDistance = nullptr;
        std::atomic<float>* rotaryHornRamp = nullptr;
        std::atomic<float>* rotaryDrumRamp = nullptr;
        std::atomic<float>* hammondAge = nullptr;
        std::atomic<float>* neoLfoTarget = nullptr;
        std::atomic<float>* hammondGears = nullptr;
        std::atomic<float>* barrelCharacter = nullptr;
        std::atomic<float>* cabinet = nullptr;
        std::atomic<float>* ampModel = nullptr;
        std::atomic<float>* springTank = nullptr;
        std::atomic<float>* presetKeys = nullptr;
        std::atomic<float>* presetKeyBase = nullptr;
        std::atomic<float>* mpe = nullptr;
        std::atomic<float>* mpeBend = nullptr;
        std::atomic<float>* rollPlay = nullptr;
        std::atomic<float>* rollLoop = nullptr;

        std::array<Value, 9> lowerDrawbars {};
        std::array<Value, 16> harmonics {};
        std::array<Value, 16> lfoWave {}, lfoDepth {}, lfoSync {}, lfoRate {}, lfoDiv {};

        const juce::AudioProcessorValueTreeState* source = nullptr;

        void attach(const juce::AudioProcessorValueTreeState& apvts)
        {
            if (source == &apvts) return;
            source = &apvts;

            barrelBellowsSag = apvts.getRawParameterValue(NeoOrganParams::barrelBellowsSag);
            barrelCrankSpeed = apvts.getRawParameterValue(NeoOrganParams::barrelCrankSpeed);
            barrelFlueLevel = apvts.getRawParameterValue(NeoOrganParams::barrelFlueLevel);
            barrelReedLevel = apvts.getRawParameterValue(NeoOrganParams::barrelReedLevel);
            barrelTremulant = apvts.getRawParameterValue(NeoOrganParams::barrelTremulant);
            barrelValveNoise = apvts.getRawParameterValue(NeoOrganParams::barrelValveNoise);
            delayFeedback = apvts.getRawParameterValue(NeoOrganParams::delayFeedback);
            delayMix = apvts.getRawParameterValue(NeoOrganParams::delayMix);
            delayMode = apvts.getRawParameterValue(NeoOrganParams::delayMode);
            delaySync = apvts.getRawParameterValue(NeoOrganParams::delaySync);
            delaySyncDiv = apvts.getRawParameterValue(NeoOrganParams::delaySyncDiv);
            delayTimeMs = apvts.getRawParameterValue(NeoOrganParams::delayTimeMs);
            delayTone = apvts.getRawParameterValue(NeoOrganParams::delayTone);
            farfisaBass16 = apvts.getRawParameterValue(NeoOrganParams::farfisaBass16);
            farfisaBoostAmount = apvts.getRawParameterValue(NeoOrganParams::farfisaBoostAmount);
            farfisaBooster = apvts.getRawParameterValue(NeoOrganParams::farfisaBooster);
            farfisaClarion4 = apvts.getRawParameterValue(NeoOrganParams::farfisaClarion4);
            farfisaFlute8 = apvts.getRawParameterValue(NeoOrganParams::farfisaFlute8);
            farfisaOboe8 = apvts.getRawParameterValue(NeoOrganParams::farfisaOboe8);
            farfisaRepeatDiv = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatDiv);
            farfisaRepeatEnable = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatEnable);
            farfisaRepeatRate = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatRate);
            farfisaRepeatSync = apvts.getRawParameterValue(NeoOrganParams::farfisaRepeatSync);
            farfisaStrings16 = apvts.getRawParameterValue(NeoOrganParams::farfisaStrings16);
            farfisaStrings8 = apvts.getRawParameterValue(NeoOrganParams::farfisaStrings8);
            farfisaTrumpet8 = apvts.getRawParameterValue(NeoOrganParams::farfisaTrumpet8);
            hammondCrosstalk = apvts.getRawParameterValue(NeoOrganParams::hammondCrosstalk);
            hammondKeyClick = apvts.getRawParameterValue(NeoOrganParams::hammondKeyClick);
            hammondPercDecay = apvts.getRawParameterValue(NeoOrganParams::hammondPercDecay);
            hammondPercEnable = apvts.getRawParameterValue(NeoOrganParams::hammondPercEnable);
            hammondPercHarmonic = apvts.getRawParameterValue(NeoOrganParams::hammondPercHarmonic);
            hammondPercVolume = apvts.getRawParameterValue(NeoOrganParams::hammondPercVolume);
            masterTune = apvts.getRawParameterValue(NeoOrganParams::masterTune);
            masterVolume = apvts.getRawParameterValue(NeoOrganParams::masterVolume);
            model = apvts.getRawParameterValue(NeoOrganParams::model);
            neoFilterCutoff = apvts.getRawParameterValue(NeoOrganParams::neoFilterCutoff);
            neoFilterEnv = apvts.getRawParameterValue(NeoOrganParams::neoFilterEnv);
            neoFilterMode = apvts.getRawParameterValue(NeoOrganParams::neoFilterMode);
            neoFilterReso = apvts.getRawParameterValue(NeoOrganParams::neoFilterReso);
            neoHarmonicSpread = apvts.getRawParameterValue(NeoOrganParams::neoHarmonicSpread);
            neoInharmonicTilt = apvts.getRawParameterValue(NeoOrganParams::neoInharmonicTilt);
            neoLfoDepth = apvts.getRawParameterValue(NeoOrganParams::neoLfoDepth);
            neoLfoDiv = apvts.getRawParameterValue(NeoOrganParams::neoLfoDiv);
            neoLfoRate = apvts.getRawParameterValue(NeoOrganParams::neoLfoRate);
            neoLfoSync = apvts.getRawParameterValue(NeoOrganParams::neoLfoSync);
            neoSpectralMorph = apvts.getRawParameterValue(NeoOrganParams::neoSpectralMorph);
            pitchBendRange = apvts.getRawParameterValue(NeoOrganParams::pitchBendRange);
            reverbDamping = apvts.getRawParameterValue(NeoOrganParams::reverbDamping);
            reverbDecay = apvts.getRawParameterValue(NeoOrganParams::reverbDecay);
            reverbMix = apvts.getRawParameterValue(NeoOrganParams::reverbMix);
            reverbMode = apvts.getRawParameterValue(NeoOrganParams::reverbMode);
            reverbSize = apvts.getRawParameterValue(NeoOrganParams::reverbSize);
            rotaryBalance = apvts.getRawParameterValue(NeoOrganParams::rotaryBalance);
            rotaryDrive = apvts.getRawParameterValue(NeoOrganParams::rotaryDrive);
            rotaryMix = apvts.getRawParameterValue(NeoOrganParams::rotaryMix);
            rotarySpeed = apvts.getRawParameterValue(NeoOrganParams::rotarySpeed);
            rotarySpeedRate = apvts.getRawParameterValue(NeoOrganParams::rotarySpeedRate);
            rotaryWidth = apvts.getRawParameterValue(NeoOrganParams::rotaryWidth);
            scannerMode = apvts.getRawParameterValue(NeoOrganParams::scannerMode);
            swellPedal = apvts.getRawParameterValue(NeoOrganParams::swellPedal);
            transpose = apvts.getRawParameterValue(NeoOrganParams::transpose);
            tubeDrive = apvts.getRawParameterValue(NeoOrganParams::tubeDrive);
            tubeMix = apvts.getRawParameterValue(NeoOrganParams::tubeMix);
            tubeTone = apvts.getRawParameterValue(NeoOrganParams::tubeTone);
            velocitySens = apvts.getRawParameterValue(NeoOrganParams::velocitySens);
            voxBassBoost = apvts.getRawParameterValue(NeoOrganParams::voxBassBoost);
            voxMixtureIV = apvts.getRawParameterValue(NeoOrganParams::voxMixtureIV);
            voxVibratoDepth = apvts.getRawParameterValue(NeoOrganParams::voxVibratoDepth);
            voxVibratoRate = apvts.getRawParameterValue(NeoOrganParams::voxVibratoRate);
            voxWaveBlend = apvts.getRawParameterValue(NeoOrganParams::voxWaveBlend);

            manualMode = apvts.getRawParameterValue(NeoOrganParams::manualMode);
            splitPoint = apvts.getRawParameterValue(NeoOrganParams::splitPoint);
            pedalSplit = apvts.getRawParameterValue(NeoOrganParams::pedalSplit);
            lowerOctave = apvts.getRawParameterValue(NeoOrganParams::lowerOctave);
            pedalOctave = apvts.getRawParameterValue(NeoOrganParams::pedalOctave);
            lowerChannel = apvts.getRawParameterValue(NeoOrganParams::lowerChannel);
            pedalChannel = apvts.getRawParameterValue(NeoOrganParams::pedalChannel);
            lowerModel = apvts.getRawParameterValue(NeoOrganParams::lowerModel);
            pedalModel = apvts.getRawParameterValue(NeoOrganParams::pedalModel);
            lowerVibrato = apvts.getRawParameterValue(NeoOrganParams::lowerVibrato);
            lowerLevel = apvts.getRawParameterValue(NeoOrganParams::lowerLevel);
            pedalLevel = apvts.getRawParameterValue(NeoOrganParams::pedalLevel);
            pedal16 = apvts.getRawParameterValue(NeoOrganParams::pedal16);
            pedal8 = apvts.getRawParameterValue(NeoOrganParams::pedal8);
            rotaryDistance = apvts.getRawParameterValue(NeoOrganParams::rotaryDistance);
            rotaryHornRamp = apvts.getRawParameterValue(NeoOrganParams::rotaryHornRamp);
            rotaryDrumRamp = apvts.getRawParameterValue(NeoOrganParams::rotaryDrumRamp);
            hammondAge = apvts.getRawParameterValue(NeoOrganParams::hammondAge);
            neoLfoTarget = apvts.getRawParameterValue(NeoOrganParams::neoLfoTarget);
            hammondGears = apvts.getRawParameterValue(NeoOrganParams::hammondGears);
            barrelCharacter = apvts.getRawParameterValue(NeoOrganParams::barrelCharacter);
            cabinet = apvts.getRawParameterValue(NeoOrganParams::cabinet);
            ampModel = apvts.getRawParameterValue(NeoOrganParams::ampModel);
            springTank = apvts.getRawParameterValue(NeoOrganParams::springTank);
            presetKeys = apvts.getRawParameterValue(NeoOrganParams::presetKeys);
            presetKeyBase = apvts.getRawParameterValue(NeoOrganParams::presetKeyBase);
            mpe = apvts.getRawParameterValue(NeoOrganParams::mpe);
            mpeBend = apvts.getRawParameterValue(NeoOrganParams::mpeBend);
            rollPlay = apvts.getRawParameterValue(NeoOrganParams::rollPlay);
            rollLoop = apvts.getRawParameterValue(NeoOrganParams::rollLoop);
            for (size_t d = 0; d < lowerDrawbars.size(); ++d)
                lowerDrawbars[d] = apvts.getRawParameterValue(getLowerDrawbarIDs()[d]);

            for (int h = 0; h < 16; ++h)
            {
                const auto i = static_cast<size_t>(h);
                harmonics[i] = apvts.getRawParameterValue(getHarmonicParamIDs()[i]);
                lfoWave[i]   = apvts.getRawParameterValue(getLfoWaveId(h));
                lfoDepth[i]  = apvts.getRawParameterValue(getLfoDepthId(h));
                lfoSync[i]   = apvts.getRawParameterValue(getLfoSyncId(h));
                lfoRate[i]   = apvts.getRawParameterValue(getLfoRateId(h));
                lfoDiv[i]    = apvts.getRawParameterValue(getLfoDivId(h));
            }
        }
    };
}
