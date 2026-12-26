#include "ParameterIDs.h"
#include "ValueText.h"

namespace NeoOrganParams
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        using Range = juce::NormalisableRange<float>;
        using ValueText::Unit;
        const auto add = [&params](const juce::String& id, int version, const juce::String& name, const Range& range, float value, Unit unit)
        {
            params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, version), name, range, value, ValueText::attributes(unit, range)));
        };

        // Model Choice
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(model, 1),
            "Organ Model",
            juce::StringArray { "Hammond B3", "Vox Continental", "Farfisa Compact", "Barrel Organ", "Neo Spectral" },
            ModelHammond
        ));

        // 16 Harmonic Partials (0 to 8)
        auto addHarmonic = [&](const juce::String& id, const juce::String& name, float defaultVal) {
            add(id, 1, name, Range(0.0f, 8.0f, 0.01f), defaultVal, Unit::Level);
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
        add(hammondKeyClick, 1, "Key Click Level", Range(0.0f, 1.0f, 0.01f), 0.45f, Unit::Percent);
        add(hammondCrosstalk, 1, "Tonewheel Leakage", Range(0.0f, 1.0f, 0.01f), 0.15f, Unit::Percent);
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
        add(voxMixtureIV, 1, "Vox Mixture IV", Range(0.0f, 8.0f, 0.01f), 4.0f, Unit::Level);
        add(voxWaveBlend, 1, "Wave Blend (Sine <-> Reed)", Range(0.0f, 1.0f, 0.01f), 0.5f, Unit::Percent);
        add(voxVibratoRate, 1, "Vox Vibrato Rate", Range(2.0f, 9.0f, 0.01f), 6.5f, Unit::Hertz);
        add(voxVibratoDepth, 1, "Vox Vibrato Depth", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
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
        add(farfisaBoostAmount, 1, "Boost Amount", Range(0.0f, 1.0f, 0.01f), 0.6f, Unit::Percent);
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaRepeatEnable, 1), "Repeat Percussion", false));
        add(farfisaRepeatRate, 1, "Repeat Rate", Range(2.0f, 16.0f, 0.01f), 7.5f, Unit::Hertz);
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(farfisaRepeatSync, 1), "Repeat Sync", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(farfisaRepeatDiv, 1), "Repeat Sync Division",
            getSyncDivisionNames(), 1)); // default 1/16

        // Barrel Organ
        add(barrelBellowsSag, 1, "Bellows Pressure Sag", Range(0.0f, 1.0f, 0.01f), 0.35f, Unit::Percent);
        add(barrelCrankSpeed, 1, "Crank Speed", Range(0.5f, 3.0f, 0.01f), 1.8f, Unit::Hertz);
        add(barrelFlueLevel, 1, "Flue Pipes Level", Range(0.0f, 1.0f, 0.01f), 0.8f, Unit::Percent);
        add(barrelReedLevel, 1, "Reed Pipes Level", Range(0.0f, 1.0f, 0.01f), 0.65f, Unit::Percent);
        add(barrelValveNoise, 1, "Tracker Valve Noise", Range(0.0f, 1.0f, 0.01f), 0.4f, Unit::Percent);
        add(barrelTremulant, 1, "Tremulant", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);

        // Neo Spectral Organ
        add(neoSpectralMorph, 1, "Spectral Morph", Range(0.0f, 4.0f, 0.01f), 0.0f, Unit::Plain);
        add(neoHarmonicSpread, 1, "Harmonic Stereo Spread", Range(0.0f, 1.0f, 0.01f), 0.5f, Unit::Percent);
        add(neoInharmonicTilt, 1, "Inharmonic Shimmer", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
        add(neoFilterCutoff, 1, "Filter Cutoff", Range(20.0f, 20000.0f, 0.1f, 0.25f), 12000.0f, Unit::Hertz);
        add(neoFilterReso, 1, "Filter Resonance", Range(0.1f, 10.0f, 0.01f), 1.0f, Unit::Level);
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(neoFilterMode, 1), "Filter Mode",
            juce::StringArray { "Lowpass", "Bandpass", "Highpass", "Notch" }, 0));
        add(neoFilterEnv, 1, "Filter Env Amount", Range(-1.0f, 1.0f, 0.01f), 0.0f, Unit::SignedPercent);
        add(neoLfoRate, 1, "LFO Rate", Range(0.1f, 15.0f, 0.01f), 3.0f, Unit::Hertz);
        add(neoLfoDepth, 1, "LFO Depth", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(neoLfoSync, 1), "Neo LFO Sync", false));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(neoLfoDiv, 1), "Neo LFO Sync Division",
            getSyncDivisionNames(), 7)); // default 1/4

        // FX - Rotary Speaker
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(rotarySpeed, 1), "Rotary Speed",
            juce::StringArray { "Brake (Stop)", "Chorale (Slow)", "Tremolo (Fast)" }, RotarySlow));
        add(rotarySpeedRate, 1, "Rotary Speed Rate", Range(0.25f, 2.5f, 0.01f), 1.0f, Unit::Times);
        add(rotaryDrive, 1, "Rotary Drive", Range(0.0f, 1.0f, 0.01f), 0.2f, Unit::Percent);
        add(rotaryBalance, 1, "Horn/Drum Balance", Range(0.0f, 1.0f, 0.01f), 0.5f, Unit::Percent);
        add(rotaryWidth, 1, "Rotary Stereo Width", Range(0.0f, 1.0f, 0.01f), 0.85f, Unit::Percent);
        add(rotaryMix, 1, "Rotary Mix", Range(0.0f, 1.0f, 0.01f), 0.8f, Unit::Percent);

        // FX - Scanner Vibrato
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(scannerMode, 1), "Scanner Vibrato/Chorus",
            juce::StringArray { "Off", "V-1", "C-1", "V-2", "C-2", "V-3", "C-3" }, ScannerOff));

        // FX - Tube Preamp
        add(tubeDrive, 1, "Tube Drive", Range(0.0f, 1.0f, 0.01f), 0.25f, Unit::Percent);
        add(tubeTone, 1, "Tube Tone", Range(0.0f, 1.0f, 0.01f), 0.6f, Unit::Percent);
        add(tubeMix, 1, "Tube Mix", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);

        // FX - Reverb
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(reverbMode, 1), "Reverb Mode", getReverbModeNames(), 0));
        add(reverbDecay, 1, "Reverb Decay", Range(0.1f, 8.0f, 0.01f), 2.2f, Unit::Seconds);
        add(reverbDamping, 1, "Reverb Damping", Range(0.0f, 1.0f, 0.01f), 0.4f, Unit::Percent);
        add(reverbSize, 1, "Reverb Room Size", Range(0.0f, 1.0f, 0.01f), 0.7f, Unit::Percent);
        add(reverbMix, 1, "Reverb Mix", Range(0.0f, 1.0f, 0.01f), 0.25f, Unit::Percent);

        // FX - Delay
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(delayMode, 1), "Delay Mode", getDelayModeNames(), 0));
        add(delayTimeMs, 1, "Delay Time", Range(10.0f, 1000.0f, 0.01f), 320.0f, Unit::Milliseconds);
        add(delayFeedback, 1, "Delay Feedback", Range(0.0f, 0.9f, 0.01f), 0.35f, Unit::Percent);
        add(delayTone, 1, "Delay Tone", Range(0.0f, 1.0f, 0.01f), 0.7f, Unit::Percent);
        add(delayMix, 1, "Delay Mix", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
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
            add(getLfoDepthId(h), 1, "LFO Depth " + hName, Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);

            // Sync toggle (default false)
            params.push_back(std::make_unique<juce::AudioParameterBool>(
                juce::ParameterID(getLfoSyncId(h), 1),
                "LFO Sync " + hName,
                false));

            // Free Rate (0.05 to 20.0 Hz, default 2.0 Hz)
            add(getLfoRateId(h), 1, "LFO Rate " + hName, Range(0.05f, 20.0f, 0.01f, 0.4f), 2.0f, Unit::Hertz);

            // Synced Division (default 1/4)
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID(getLfoDivId(h), 1),
                "LFO Division " + hName,
                divNames, 7));
        }

        // Master Section
        add(masterVolume, 1, "Master Volume", Range(-60.0f, 12.0f, 0.01f), 0.0f, Unit::Decibels);
        add(swellPedal, 1, "Swell / Expression", Range(0.0f, 1.0f, 0.01f), 1.0f, Unit::Percent);
        add(masterTune, 1, "Master Tuning", Range(-100.0f, 100.0f, 0.01f), 0.0f, Unit::Cents);
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID(transpose, 1), "Transpose", -24, 24, 0));
        add(velocitySens, 1, "Velocity Sensitivity", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID(pitchBendRange, 1), "Pitch Bend Range", 0, 12, 2));

        // Added later: always at the end
        const auto note = juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); })
                                                                .withValueFromStringFunction([](const juce::String& t) { return ValueText::noteFromText(t); });
        const auto octaves = juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) { return (v > 0 ? "+" : "") + juce::String(v); });
        const juce::StringArray manualModels { "Same as Upper", "Hammond B3", "Vox Continental", "Farfisa Compact", "Barrel Organ", "Neo Spectral" };

        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(manualMode, 2), "Manuals",
            juce::StringArray { "One Manual", "Split Keyboard", "MIDI Channels" }, OneManual));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(splitPoint, 2), "Split Point", 1, 127, 60, note));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalSplit, 2), "Pedal Split Point", 0, 127, 36, note));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(lowerOctave, 2), "Lower Octave", -3, 3, 0, octaves));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalOctave, 2), "Pedal Octave", -3, 3, 0, octaves));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(lowerChannel, 2), "Lower MIDI Channel", 1, 16, 2));
        params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(pedalChannel, 2), "Pedal MIDI Channel", 1, 16, 3));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(lowerModel, 2), "Lower Organ Model", manualModels, 0));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(pedalModel, 2), "Pedal Organ Model", manualModels, 0));
        params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(lowerVibrato, 2), "Lower and Pedal Vibrato", true));
        add(lowerLevel, 2, "Lower Level", Range(-40.0f, 12.0f, 0.1f), 0.0f, Unit::Decibels);
        add(pedalLevel, 2, "Pedal Level", Range(-40.0f, 12.0f, 0.1f), 0.0f, Unit::Decibels);
        for (size_t d = 0; d < getLowerDrawbarIDs().size(); ++d)
            add(getLowerDrawbarIDs()[d], 2, "Lower " + getHarmonicFootages()[static_cast<size_t>(getDrawbarHarmonics()[d])], Range(0.0f, 8.0f, 0.01f), d == 2 ? 8.0f : (d == 3 ? 4.0f : 0.0f), Unit::Level);
        add(pedal16, 2, "Pedal 16'", Range(0.0f, 8.0f, 0.01f), 6.0f, Unit::Level);
        add(pedal8, 2, "Pedal 8'", Range(0.0f, 8.0f, 0.01f), 4.0f, Unit::Level);

        add(rotaryDistance, 2, "Rotary Mic Distance", Range(0.1f, 3.0f, 0.01f, 0.5f), 0.5f, Unit::Metres);
        add(rotaryHornRamp, 2, "Rotary Horn Ramp", Range(0.05f, 10.0f, 0.01f, 0.4f), 1.0f, Unit::Seconds);
        add(rotaryDrumRamp, 2, "Rotary Drum Ramp", Range(0.05f, 15.0f, 0.01f, 0.4f), 4.5f, Unit::Seconds);
        add(hammondAge, 2, "Tonewheel Age", Range(0.0f, 1.0f, 0.01f), 0.0f, Unit::Percent);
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

        params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(neoLfoTarget, 4), "Neo LFO Target", getNeoLfoTargetNames(), 0));

        return { params.begin(), params.end() };
    }
}
