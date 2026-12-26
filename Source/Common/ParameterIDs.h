#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace NeoOrganParams
{
    // Model Enum
    enum OrganModel
    {
        ModelHammond = 0,
        ModelVox,
        ModelFarfisa,
        ModelBarrel,
        ModelNeoSpectral,
        NumModels
    };

    // Rotary Speed Enum
    enum RotarySpeed
    {
        RotaryBrake = 0,
        RotarySlow,
        RotaryFast,
        NumRotarySpeeds
    };

    // Scanner Mode Enum
    enum ScannerMode
    {
        ScannerOff = 0,
        ScannerV1,
        ScannerC1,
        ScannerV2,
        ScannerC2,
        ScannerV3,
        ScannerC3,
        NumScannerModes
    };

    // Where the Neo Spectral LFO goes
    enum NeoLfoTarget
    {
        LfoToCutoff = 0,
        LfoToMorph,
        LfoToBoth
    };
    inline juce::StringArray getNeoLfoTargetNames() { return { "Cutoff", "Morph", "Both" }; }

    // Parameter ID Constants
    inline const juce::String model = "model";

    // 16 Harmonic Partials (Universal Harmonic Canvas)
    inline const juce::String harmonic1  = "drawbar_16";     // 16' Sub-Octave (0.5x)
    inline const juce::String harmonic2  = "harmonic_10_23"; // 10 2/3' Sub-Quint (0.75x)
    inline const juce::String harmonic3  = "drawbar_5_13";   // 5 1/3' Quint (1.5x)
    inline const juce::String harmonic4  = "drawbar_8";      // 8' Principal (1.0x)
    inline const juce::String harmonic5  = "drawbar_4";      // 4' Octave (2.0x)
    inline const juce::String harmonic6  = "harmonic_3_15";  // 3 1/5' Tierce (2.5x)
    inline const juce::String harmonic7  = "drawbar_2_23";   // 2 2/3' Nazard (3.0x)
    inline const juce::String harmonic8  = "drawbar_2";      // 2' Blockflote (4.0x)
    inline const juce::String harmonic9  = "drawbar_1_35";   // 1 3/5' Tierce (5.0x)
    inline const juce::String harmonic10 = "drawbar_1_13";   // 1 1/3' Larigot (6.0x)
    inline const juce::String harmonic11 = "harmonic_1_17";  // 1 1/7' Septieme (7.0x)
    inline const juce::String harmonic12 = "drawbar_1";      // 1' Sifflote (8.0x)
    inline const juce::String harmonic13 = "harmonic_9th";   // 9th Harmonic (9.0x)
    inline const juce::String harmonic14 = "harmonic_10th";  // 10th Harmonic (10.0x)
    inline const juce::String harmonic15 = "harmonic_12th";  // 12th Harmonic (12.0x)
    inline const juce::String harmonic16 = "harmonic_16th";  // 16th Harmonic (16.0x)

    // 16 Harmonic Helper Arrays
    inline const std::array<juce::String, 16>& getHarmonicParamIDs()
    {
        static const std::array<juce::String, 16> ids = {
            harmonic1, harmonic2, harmonic3, harmonic4,
            harmonic5, harmonic6, harmonic7, harmonic8,
            harmonic9, harmonic10, harmonic11, harmonic12,
            harmonic13, harmonic14, harmonic15, harmonic16
        };
        return ids;
    }

    inline const std::array<juce::String, 16>& getHarmonicFootages()
    {
        static const std::array<juce::String, 16> footages = {
            "16'", "10 2/3'", "5 1/3'", "8'",
            "4'", "3 1/5'", "2 2/3'", "2'",
            "1 3/5'", "1 1/3'", "1 1/7'", "1'",
            "9th", "10th", "12th", "16th"
        };
        return footages;
    }

    inline const std::array<float, 16>& getHarmonicRatios()
    {
        static const std::array<float, 16> ratios = {
            0.5f, 0.75f, 1.5f, 1.0f,
            2.0f, 2.5f, 3.0f, 4.0f,
            5.0f, 6.0f, 7.0f, 8.0f,
            9.0f, 10.0f, 12.0f, 16.0f
        };
        return ratios;
    }

    // Legacy 9 Drawbars Aliases
    inline const juce::String& drawbar16  = harmonic1;
    inline const juce::String& drawbar513 = harmonic3;
    inline const juce::String& drawbar8   = harmonic4;
    inline const juce::String& drawbar4   = harmonic5;
    inline const juce::String& drawbar223 = harmonic7;
    inline const juce::String& drawbar2   = harmonic8;
    inline const juce::String& drawbar135 = harmonic9;
    inline const juce::String& drawbar113 = harmonic10;
    inline const juce::String& drawbar1   = harmonic12;

    // Hammond
    inline const juce::String hammondKeyClick      = "hammond_key_click";
    inline const juce::String hammondCrosstalk     = "hammond_crosstalk";
    inline const juce::String hammondPercEnable    = "hammond_perc_enable";
    inline const juce::String hammondPercHarmonic  = "hammond_perc_harmonic";
    inline const juce::String hammondPercDecay     = "hammond_perc_decay";
    inline const juce::String hammondPercVolume    = "hammond_perc_volume";

    // Vox Continental
    inline const juce::String voxMixtureIV     = "vox_mixture_iv";
    inline const juce::String voxWaveBlend     = "vox_wave_blend";
    inline const juce::String voxVibratoRate   = "vox_vibrato_rate";
    inline const juce::String voxVibratoDepth  = "vox_vibrato_depth";
    inline const juce::String voxBassBoost     = "vox_bass_boost";

    // Farfisa Compact
    inline const juce::String farfisaBass16       = "farfisa_bass_16";
    inline const juce::String farfisaStrings16    = "farfisa_strings_16";
    inline const juce::String farfisaFlute8       = "farfisa_flute_8";
    inline const juce::String farfisaOboe8        = "farfisa_oboe_8";
    inline const juce::String farfisaTrumpet8     = "farfisa_trumpet_8";
    inline const juce::String farfisaStrings8     = "farfisa_strings_8";
    inline const juce::String farfisaClarion4     = "farfisa_clarion_4";
    inline const juce::String farfisaBooster      = "farfisa_booster";
    inline const juce::String farfisaBoostAmount  = "farfisa_boost_amount";
    inline const juce::String farfisaRepeatEnable = "farfisa_repeat_enable";
    inline const juce::String farfisaRepeatRate   = "farfisa_repeat_rate";
    inline const juce::String farfisaRepeatSync   = "farfisa_repeat_sync";
    inline const juce::String farfisaRepeatDiv    = "farfisa_repeat_div";

    // Barrel Organ
    inline const juce::String barrelBellowsSag = "barrel_bellows_sag";
    inline const juce::String barrelCrankSpeed = "barrel_crank_speed";
    inline const juce::String barrelFlueLevel  = "barrel_flue_level";
    inline const juce::String barrelReedLevel  = "barrel_reed_level";
    inline const juce::String barrelValveNoise = "barrel_valve_noise";
    inline const juce::String barrelTremulant  = "barrel_tremulant";

    // Neo Spectral Organ
    inline const juce::String neoSpectralMorph  = "neo_spectral_morph";
    inline const juce::String neoHarmonicSpread = "neo_harmonic_spread";
    inline const juce::String neoInharmonicTilt = "neo_inharmonic_tilt";
    inline const juce::String neoFilterCutoff   = "neo_filter_cutoff";
    inline const juce::String neoFilterReso     = "neo_filter_reso";
    inline const juce::String neoFilterMode     = "neo_filter_mode";
    inline const juce::String neoFilterEnv      = "neo_filter_env";
    inline const juce::String neoLfoRate        = "neo_lfo_rate";
    inline const juce::String neoLfoDepth       = "neo_lfo_depth";
    inline const juce::String neoLfoSync        = "neo_lfo_sync";
    inline const juce::String neoLfoDiv         = "neo_lfo_div";
    inline const juce::String neoLfoTarget = "neo_lfo_target"; // see NeoLfoTarget

    // FX - Rotary Speaker
    inline const juce::String rotarySpeed      = "rotary_speed";
    inline const juce::String rotarySpeedRate  = "rotary_speed_rate";
    inline const juce::String rotaryDrive      = "rotary_drive";
    inline const juce::String rotaryBalance    = "rotary_balance";
    inline const juce::String rotaryWidth      = "rotary_width";
    inline const juce::String rotaryMix        = "rotary_mix";

    // FX - Scanner Vibrato
    inline const juce::String scannerMode   = "scanner_mode";

    // FX - Tube Preamp
    inline const juce::String tubeDrive = "tube_drive";
    inline const juce::String tubeTone  = "tube_tone";
    inline const juce::String tubeMix   = "tube_mix";

    // FX - Algorithmic Reverb
    inline const juce::String reverbMode    = "reverb_mode";
    inline const juce::String reverbDecay   = "reverb_decay";
    inline const juce::String reverbDamping = "reverb_damping";
    inline const juce::String reverbSize    = "reverb_size";
    inline const juce::String reverbMix     = "reverb_mix";

    // FX - Delay
    inline const juce::String delayMode     = "delay_mode";
    inline const juce::String delayTimeMs   = "delay_time_ms";
    inline const juce::String delayFeedback = "delay_feedback";
    inline const juce::String delayTone     = "delay_tone";
    inline const juce::String delayMix      = "delay_mix";
    inline const juce::String delaySync     = "delay_sync";
    inline const juce::String delaySyncDiv  = "delay_sync_div";

    inline const juce::StringArray& getDelayModeNames()
    {
        static const juce::StringArray modes { "Digital Stereo", "Tape Echo", "Ping-Pong", "Analog BBD" };
        return modes;
    }

    inline const juce::StringArray& getReverbModeNames()
    {
        static const juce::StringArray modes { "Cathedral Hall", "Spring Tank", "Church Plate", "Ambient Cloud" };
        return modes;
    }

    // Master Section
    inline const juce::String masterVolume    = "master_volume";
    inline const juce::String swellPedal      = "swell_pedal";
    inline const juce::String masterTune      = "master_tune";
    inline const juce::String transpose       = "transpose";
    inline const juce::String velocitySens    = "velocity_sens";
    inline const juce::String pitchBendRange  = "pitch_bend_range";

    // Lower manual and pedals, and everything added after them. In the layout these come last, so that
    // automation in older projects keeps its place.
    inline const juce::String manualMode      = "manual_mode";
    inline const juce::String splitPoint      = "split_point";
    inline const juce::String pedalSplit      = "pedal_split";
    inline const juce::String lowerOctave     = "lower_octave";
    inline const juce::String pedalOctave     = "pedal_octave";
    inline const juce::String lowerChannel    = "lower_channel";
    inline const juce::String pedalChannel    = "pedal_channel";
    inline const juce::String lowerModel      = "lower_model";
    inline const juce::String pedalModel      = "pedal_model";
    inline const juce::String lowerVibrato    = "lower_vibrato";
    inline const juce::String lowerLevel      = "lower_level";
    inline const juce::String pedalLevel      = "pedal_level";
    inline const juce::String pedal16         = "pedal_drawbar_16";
    inline const juce::String pedal8          = "pedal_drawbar_8";
    inline const juce::String rotaryDistance  = "rotary_distance";
    inline const juce::String rotaryHornRamp  = "rotary_horn_ramp";
    inline const juce::String rotaryDrumRamp  = "rotary_drum_ramp";
    inline const juce::String hammondAge      = "hammond_age";
    inline const juce::String hammondGears    = "hammond_gears";
    inline const juce::String barrelCharacter = "barrel_character";
    inline const juce::String cabinet         = "cabinet";
    inline const juce::String ampModel        = "amp_model";
    inline const juce::String springTank      = "spring_tank";
    inline const juce::String presetKeys      = "preset_keys";
    inline const juce::String presetKeyBase   = "preset_key_base";
    inline const juce::String mpe             = "mpe";
    inline const juce::String mpeBend         = "mpe_bend";
    inline const juce::String rollPlay        = "roll_play";
    inline const juce::String rollLoop        = "roll_loop";

    // The lower manual's nine drawbars, 16' to 1'
    inline const std::array<juce::String, 9>& getLowerDrawbarIDs()
    {
        static const std::array<juce::String, 9> ids = {
            "lower_drawbar_16", "lower_drawbar_5_13", "lower_drawbar_8", "lower_drawbar_4", "lower_drawbar_2_23",
            "lower_drawbar_2", "lower_drawbar_1_35", "lower_drawbar_1_13", "lower_drawbar_1"
        };
        return ids;
    }

    // Which of the 16 harmonics each of the nine drawbars is
    inline const std::array<int, 9>& getDrawbarHarmonics()
    {
        static const std::array<int, 9> harmonics = { 0, 2, 3, 4, 6, 7, 8, 9, 11 };
        return harmonics;
    }

    enum ManualMode { OneManual = 0, SplitKeyboard, MidiChannels };
    enum BarrelCharacter { StreetOrgan = 0, ChurchOrgan, Harmonium };

    inline const juce::StringArray& getCabinetNames()
    {
        static const juce::StringArray names { "No Cabinet", "Combo 1x12", "Stack 4x12", "Church PA", "Pocket Radio" };
        return names;
    }

    inline const juce::StringArray& getAmpNames()
    {
        static const juce::StringArray names { "Organ Preamp", "Tweed Combo", "Clean Combo", "British Stack", "Transistor Amp" };
        return names;
    }

    inline const juce::StringArray& getSpringNames()
    {
        static const juce::StringArray names { "Studio Tank", "Short Tank", "Long Tank", "Rattling Tank" };
        return names;
    }

    // How the player's keyboards are set up. Changing presets leaves these alone.
    inline const juce::StringArray& getSetupIDs()
    {
        static const juce::StringArray ids { manualMode, splitPoint, pedalSplit, lowerOctave, pedalOctave, lowerChannel, pedalChannel,
                                             presetKeys, presetKeyBase, mpe, mpeBend, rollPlay, rollLoop };
        return ids;
    }

    // 16 Harmonic LFO Matrix Parameters
    inline juce::String getLfoWaveId(int harmonicIndex)
    {
        return "lfo_wave_" + juce::String(harmonicIndex + 1);
    }
    inline juce::String getLfoDepthId(int harmonicIndex)
    {
        return "lfo_depth_" + juce::String(harmonicIndex + 1);
    }
    inline juce::String getLfoSyncId(int harmonicIndex)
    {
        return "lfo_sync_" + juce::String(harmonicIndex + 1);
    }
    inline juce::String getLfoRateId(int harmonicIndex)
    {
        return "lfo_rate_" + juce::String(harmonicIndex + 1);
    }
    inline juce::String getLfoDivId(int harmonicIndex)
    {
        return "lfo_div_" + juce::String(harmonicIndex + 1);
    }

    inline const juce::StringArray& getLfoWaveformNames()
    {
        static const juce::StringArray names { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Random S&H" };
        return names;
    }

    inline const juce::StringArray& getSyncDivisionNames()
    {
        static const juce::StringArray divs {
            "1/32", "1/16", "1/16T", "1/16D",
            "1/8", "1/8T", "1/8D",
            "1/4", "1/4T", "1/4D",
            "1/2", "1 Bar", "2 Bars", "4 Bars"
        };
        return divs;
    }

    // Beats relative to quarter note (1 beat = 1/4 note):
    inline float getSyncDivisionBeats(int divIndex)
    {
        static const float BEATS[14] = {
            0.125f, 0.25f, 0.1666667f, 0.375f,
            0.5f, 0.3333333f, 0.75f,
            1.0f, 0.6666667f, 1.5f,
            2.0f, 4.0f, 8.0f, 16.0f
        };
        if (divIndex < 0 || divIndex >= 14) return 1.0f;
        return BEATS[divIndex];
    }

    // Factory layout builder for APVTS
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
