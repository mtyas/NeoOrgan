#include "ParameterIDs.h"

namespace NeoOrganParams
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        // Model Choice
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(model, 1),
            "Organ Model",
            juce::StringArray { "Hammond B3", "Vox Continental", "Farfisa Compact", "Barrel Organ", "Neo Spectral" },
            ModelHammond
        ));

        // 16 Harmonic Partials (0 to 8)
        auto addHarmonic = [&](const juce::String& id, const juce::String& name, float defaultVal) {
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(id, 1),
                name,
                juce::NormalisableRange<float>(0.0f, 8.0f, 0.01f),
                defaultVal,
                juce::AudioParameterFloatAttributes().withLabel("harmonic")
            ));
        };

        addHarmonic(harmonic1,  "16' Sub-Octave",  8.0f);
        addHarmonic(harmonic2,  "10 2/3' Sub-5th", 0.0f);
        addHarmonic(harmonic3,  "5 1/3' Quint",    8.0f);
        addHarmonic(harmonic4,  "8' Principal",    8.0f);
        addHarmonic(harmonic5,  "4' Octave",       0.0f);
        addHarmonic(harmonic6,  "3 1/5' 10th",     0.0f);
        addHarmonic(harmonic7,  "2 2/3' Nazard",   0.0f);
        addHarmonic(harmonic8,  "2' Blockflote",   0.0f);
        addHarmonic(harmonic9,  "1 3/5' Tierce",   0.0f);
        addHarmonic(harmonic10, "1 1/3' Larigot",  0.0f);
        addHarmonic(harmonic11, "1 1/7' Septieme", 0.0f);
        addHarmonic(harmonic12, "1' Sifflote",     0.0f);
        addHarmonic(harmonic13, "9th Harmonic",    0.0f);
        addHarmonic(harmonic14, "10th Harmonic",   0.0f);
        addHarmonic(harmonic15, "12th Harmonic",   0.0f);
        addHarmonic(harmonic16, "16th Harmonic",   0.0f);

        // Hammond Specific
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(hammondKeyClick, 1), "Key Click Level", 0.0f, 1.0f, 0.45f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(hammondCrosstalk, 1), "Tonewheel Leakage", 0.0f, 1.0f, 0.15f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(hammondPercEnable, 1), "Percussion Enable", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(hammondPercHarmonic, 1), "Percussion Harmonic",
            juce::StringArray { "2nd (4')", "3rd (2 2/3')" }, 1));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(hammondPercDecay, 1), "Percussion Decay",
            juce::StringArray { "Slow", "Fast" }, 1));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(hammondPercVolume, 1), "Percussion Volume",
            juce::StringArray { "Soft", "Normal" }, 1));

        // Vox Continental
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(voxMixtureIV, 1), "Vox Mixture IV", 0.0f, 8.0f, 4.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(voxWaveBlend, 1), "Wave Blend (Sine <-> Reed)", 0.0f, 1.0f, 0.5f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(voxVibratoRate, 1), "Vox Vibrato Rate", 2.0f, 9.0f, 6.5f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(voxVibratoDepth, 1), "Vox Vibrato Depth", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(voxBassBoost, 1), "Vox Bass Boost", false));

        // Farfisa Compact
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaBass16, 1), "Farfisa Bass 16'", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaStrings16, 1), "Farfisa Strings 16'", true));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaFlute8, 1), "Farfisa Flute 8'", true));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaOboe8, 1), "Farfisa Oboe 8'", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaTrumpet8, 1), "Farfisa Trumpet 8'", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaStrings8, 1), "Farfisa Strings 8'", true));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaClarion4, 1), "Farfisa Clarion 4'", true));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaBooster, 1), "Multi-Tone Booster", false));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(farfisaBoostAmount, 1), "Boost Amount", 0.0f, 1.0f, 0.6f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaRepeatEnable, 1), "Repeat Percussion", false));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(farfisaRepeatRate, 1), "Repeat Rate", 2.0f, 16.0f, 7.5f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaRepeatSync, 1), "Repeat Sync", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(farfisaRepeatDiv, 1), "Repeat Sync Division",
            getSyncDivisionNames(), 1)); // default 1/16

        // Barrel Organ
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelBellowsSag, 1), "Bellows Pressure Sag", 0.0f, 1.0f, 0.35f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelCrankSpeed, 1), "Crank Speed", 0.5f, 3.0f, 1.8f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelFlueLevel, 1), "Flue Pipes Level", 0.0f, 1.0f, 0.8f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelReedLevel, 1), "Reed Pipes Level", 0.0f, 1.0f, 0.65f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelValveNoise, 1), "Tracker Valve Noise", 0.0f, 1.0f, 0.4f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(barrelTremulant, 1), "Tremulant", 0.0f, 1.0f, 0.0f));

        // Neo Spectral Organ
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoSpectralMorph, 1), "Spectral Morph", 0.0f, 4.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoHarmonicSpread, 1), "Harmonic Stereo Spread", 0.0f, 1.0f, 0.5f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoInharmonicTilt, 1), "Inharmonic Shimmer", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoFilterCutoff, 1), "Filter Cutoff",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.25f), 12000.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoFilterReso, 1), "Filter Resonance", 0.1f, 10.0f, 1.0f));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(neoFilterMode, 1), "Filter Mode",
            juce::StringArray { "Lowpass", "Bandpass", "Highpass", "Notch" }, 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoFilterEnv, 1), "Filter Env Amount", -1.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoLfoRate, 1), "LFO Rate", 0.1f, 15.0f, 3.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(neoLfoDepth, 1), "LFO Depth", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(neoLfoSync, 1), "Neo LFO Sync", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(neoLfoDiv, 1), "Neo LFO Sync Division",
            getSyncDivisionNames(), 7)); // default 1/4

        // FX - Rotary Speaker
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(rotarySpeed, 1), "Rotary Speed",
            juce::StringArray { "Brake (Stop)", "Chorale (Slow)", "Tremolo (Fast)" }, RotarySlow));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(rotarySpeedRate, 1), "Rotary Speed Rate",
            juce::NormalisableRange<float>(0.25f, 2.5f, 0.01f), 1.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(rotaryDrive, 1), "Rotary Drive", 0.0f, 1.0f, 0.2f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(rotaryBalance, 1), "Horn/Drum Balance", 0.0f, 1.0f, 0.5f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(rotaryWidth, 1), "Rotary Stereo Width", 0.0f, 1.0f, 0.85f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(rotaryMix, 1), "Rotary Mix", 0.0f, 1.0f, 0.8f));

        // FX - Scanner Vibrato
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(scannerMode, 1), "Scanner Vibrato/Chorus",
            juce::StringArray { "Off", "V-1", "C-1", "V-2", "C-2", "V-3", "C-3" }, ScannerOff));

        // FX - Tube Preamp
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(tubeDrive, 1), "Tube Drive", 0.0f, 1.0f, 0.25f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(tubeTone, 1), "Tube Tone", 0.0f, 1.0f, 0.6f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(tubeMix, 1), "Tube Mix", 0.0f, 1.0f, 0.0f));

        // FX - Reverb
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(reverbMode, 1), "Reverb Mode", getReverbModeNames(), 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(reverbDecay, 1), "Reverb Decay", 0.1f, 8.0f, 2.2f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(reverbDamping, 1), "Reverb Damping", 0.0f, 1.0f, 0.4f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(reverbSize, 1), "Reverb Room Size", 0.0f, 1.0f, 0.7f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(reverbMix, 1), "Reverb Mix", 0.0f, 1.0f, 0.25f));

        // FX - Delay
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(delayMode, 1), "Delay Mode", getDelayModeNames(), 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(delayTimeMs, 1), "Delay Time", 10.0f, 1000.0f, 320.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(delayFeedback, 1), "Delay Feedback", 0.0f, 0.9f, 0.35f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(delayTone, 1), "Delay Tone", 0.0f, 1.0f, 0.7f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(delayMix, 1), "Delay Mix", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(delaySync, 1), "Delay Sync", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(delaySyncDiv, 1), "Delay Sync Division",
            getSyncDivisionNames(), 6)); // default 1/8D (dotted eighth)

        // 16 Harmonic LFO Matrix Parameters
        auto waveNames = getLfoWaveformNames();
        auto divNames = getSyncDivisionNames();
        auto footages = getHarmonicFootages();

        for (int h = 0; h < 16; ++h)
        {
            juce::String hName = footages[h];

            // Waveform (default Sine)
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID(getLfoWaveId(h), 1),
                "LFO Wave " + hName,
                waveNames, 0));

            // Depth (0.0 to 1.0, default 0.0)
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(getLfoDepthId(h), 1),
                "LFO Depth " + hName,
                0.0f, 1.0f, 0.0f));

            // Sync toggle (default false)
            params.push_back(std::make_unique<juce::AudioParameterBool>(
                juce::ParameterID(getLfoSyncId(h), 1),
                "LFO Sync " + hName,
                false));

            // Free Rate (0.05 to 20.0 Hz, default 2.0 Hz)
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(getLfoRateId(h), 1),
                "LFO Rate " + hName,
                juce::NormalisableRange<float>(0.05f, 20.0f, 0.01f, 0.4f),
                2.0f));

            // Synced Division (default 1/4)
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID(getLfoDivId(h), 1),
                "LFO Division " + hName,
                divNames, 7));
        }

        // Master Section
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(masterVolume, 1), "Master Volume", -60.0f, 12.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(swellPedal, 1), "Swell / Expression", 0.0f, 1.0f, 1.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(masterTune, 1), "Master Tuning", -100.0f, 100.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID(transpose, 1), "Transpose", -24, 24, 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(velocitySens, 1), "Velocity Sensitivity", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID(pitchBendRange, 1), "Pitch Bend Range", 0, 12, 2));

        // Added later: always at the end
        const auto note = juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); });
        const auto decibels = juce::AudioParameterFloatAttributes().withLabel("dB");
        const auto seconds = juce::AudioParameterFloatAttributes().withLabel("s");
        const juce::StringArray manualModels { "Same as Upper", "Hammond B3", "Vox Continental", "Farfisa Compact", "Barrel Organ", "Neo Spectral" };

        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(manualMode, 2), "Manuals",
            juce::StringArray { "One Manual", "Split Keyboard", "MIDI Channels" }, OneManual));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(splitPoint, 2), "Split Point", 1, 127, 60, note));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalSplit, 2), "Pedal Split Point", 0, 127, 36, note));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(lowerOctave, 2), "Lower Octave", -3, 3, 0));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalOctave, 2), "Pedal Octave", -3, 3, 0));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(lowerChannel, 2), "Lower MIDI Channel", 1, 16, 2));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalChannel, 2), "Pedal MIDI Channel", 1, 16, 3));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(lowerModel, 2), "Lower Organ Model", manualModels, 0));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(pedalModel, 2), "Pedal Organ Model", manualModels, 0));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(lowerVibrato, 2), "Lower and Pedal Vibrato", true));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(lowerLevel, 2), "Lower Level", juce::NormalisableRange<float>(-40.0f, 12.0f, 0.1f), 0.0f, decibels));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(pedalLevel, 2), "Pedal Level", juce::NormalisableRange<float>(-40.0f, 12.0f, 0.1f), 0.0f, decibels));
        for (size_t d = 0; d < getLowerDrawbarIDs().size(); ++d)
            params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(getLowerDrawbarIDs()[d], 2),
                "Lower " + getHarmonicFootages()[static_cast<size_t>(getDrawbarHarmonics()[d])],
                juce::NormalisableRange<float>(0.0f, 8.0f, 0.01f), d == 2 ? 8.0f : (d == 3 ? 4.0f : 0.0f)));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(pedal16, 2), "Pedal 16'", juce::NormalisableRange<float>(0.0f, 8.0f, 0.01f), 6.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(pedal8, 2), "Pedal 8'", juce::NormalisableRange<float>(0.0f, 8.0f, 0.01f), 4.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(rotaryDistance, 2), "Rotary Mic Distance",
            juce::NormalisableRange<float>(0.1f, 3.0f, 0.01f, 0.5f), 0.5f, juce::AudioParameterFloatAttributes().withLabel("m")));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(rotaryHornRamp, 2), "Rotary Horn Ramp",
            juce::NormalisableRange<float>(0.05f, 10.0f, 0.01f, 0.4f), 1.0f, seconds));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(rotaryDrumRamp, 2), "Rotary Drum Ramp",
            juce::NormalisableRange<float>(0.05f, 15.0f, 0.01f, 0.4f), 4.5f, seconds));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(hammondAge, 2), "Tonewheel Age", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(hammondGears, 2), "Tonewheel Gear Tuning", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(barrelCharacter, 2), "Barrel Organ Type",
            juce::StringArray { "Street Organ", "Church Organ", "Harmonium" }, StreetOrgan));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(cabinet, 2), "Cabinet", getCabinetNames(), 0));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(presetKeys, 2), "Registration Keys", false));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(presetKeyBase, 2), "First Registration Key", 0, 108, 24, note));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(mpe, 2), "MPE", false));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(mpeBend, 2), "MPE Bend Range", 1, 96, 48));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(rollPlay, 2), "Play Roll", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(rollLoop, 2), "Loop Roll", true));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(ampModel, 3), "Amplifier", getAmpNames(), 0));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(springTank, 3), "Spring Tank", getSpringNames(), 0));

        return { params.begin(), params.end() };
    }
}
