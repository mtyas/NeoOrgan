#pragma once

#include "../Common/ParameterIDs.h"
#include "../DSP/Effects/ReverbEffect.h"
#include <map>
#include <vector>

/** The presets that come with the plugin. They live in the program: nothing is written to the player's disk. */
namespace FactoryPresets
{
    struct Preset
    {
        juce::String name, category, description;
        std::vector<std::pair<juce::String, float>> values; // what differs from getBaseSound()
    };

    /** What every preset starts from */
    inline std::map<juce::String, float> getBaseSound()
    {
        using namespace NeoOrganParams;
        std::map<juce::String, float> sound;

        // 1. Model
        sound[model] = 0.0f; // Hammond B3 default

        // 2. 16 Harmonics (Default 88 8000 000)
        for (int h = 0; h < 16; ++h)
        {
            sound[getHarmonicParamIDs()[h]] = (h == 0 || h == 2 || h == 3) ? 8.0f : 0.0f;
        }

        // 3. Hammond B3
        sound[hammondKeyClick] = 0.45f;
        sound[hammondCrosstalk] = 0.15f;
        sound[hammondPercEnable] = 0.0f;
        sound[hammondPercHarmonic] = 1.0f; // 3rd
        sound[hammondPercDecay] = 1.0f;    // Fast
        sound[hammondPercVolume] = 1.0f;   // Normal

        // 4. Vox Continental
        sound[voxMixtureIV] = 4.0f;
        sound[voxWaveBlend] = 0.5f;
        sound[voxVibratoRate] = 6.5f;
        sound[voxVibratoDepth] = 0.0f;
        sound[voxBassBoost] = 0.0f;

        // 5. Farfisa Compact
        sound[farfisaBass16] = 0.0f;
        sound[farfisaStrings16] = 1.0f;
        sound[farfisaFlute8] = 1.0f;
        sound[farfisaOboe8] = 0.0f;
        sound[farfisaTrumpet8] = 0.0f;
        sound[farfisaStrings8] = 1.0f;
        sound[farfisaClarion4] = 1.0f;
        sound[farfisaBooster] = 0.0f;
        sound[farfisaBoostAmount] = 0.6f;
        sound[farfisaRepeatEnable] = 0.0f;
        sound[farfisaRepeatRate] = 7.5f;
        sound[farfisaRepeatSync] = 0.0f;
        sound[farfisaRepeatDiv] = 1.0f;

        // 6. Barrel Organ
        sound[barrelBellowsSag] = 0.35f;
        sound[barrelCrankSpeed] = 1.8f;
        sound[barrelFlueLevel] = 0.8f;
        sound[barrelReedLevel] = 0.65f;
        sound[barrelValveNoise] = 0.4f;
        sound[barrelTremulant] = 0.0f;

        // 7. Neo Spectral
        sound[neoSpectralMorph] = 0.0f;
        sound[neoHarmonicSpread] = 0.5f;
        sound[neoInharmonicTilt] = 0.0f;
        sound[neoFilterCutoff] = 12000.0f;
        sound[neoFilterReso] = 1.0f;
        sound[neoFilterMode] = 0.0f;
        sound[neoFilterEnv] = 0.0f;
        sound[neoLfoRate] = 3.0f;
        sound[neoLfoDepth] = 0.0f;
        sound[neoLfoSync] = 0.0f;
        sound[neoLfoDiv] = 7.0f;

        // 8. Rotary Speaker
        sound[rotarySpeed] = 1.0f; // Slow
        sound[rotarySpeedRate] = 1.0f;
        sound[rotaryDrive] = 0.2f;
        sound[rotaryBalance] = 0.5f;
        sound[rotaryWidth] = 0.85f;
        sound[rotaryMix] = 0.8f;

        // 9. Scanner Vibrato
        sound[scannerMode] = 0.0f; // Off

        // 10. Tube Preamp
        sound[tubeDrive] = 0.25f;
        sound[tubeTone] = 0.6f;
        sound[tubeMix] = 0.0f;

        // 11. Reverb (Tasteful default - Cathedral Hall mix kept gentle!)
        sound[reverbMode] = 0.0f;   // Cathedral Hall
        sound[reverbDecay] = 2.4f;
        sound[reverbDamping] = 0.4f;
        sound[reverbSize] = 0.7f;
        sound[reverbMix] = 0.10f;  // Subtle, controlled wet level

        // 12. Delay
        sound[delayMode] = 0.0f;    // Digital Stereo
        sound[delayTimeMs] = 320.0f;
        sound[delayFeedback] = 0.35f;
        sound[delayTone] = 0.7f;
        sound[delayMix] = 0.0f;
        sound[delaySync] = 0.0f;
        sound[delaySyncDiv] = 6.0f; // 1/8D

        // 13. 16-Harmonic LFO Matrix
        for (int h = 0; h < 16; ++h)
        {
            sound[getLfoWaveId(h)] = 0.0f; // Sine
            sound[getLfoDepthId(h)] = 0.0f;
            sound[getLfoSyncId(h)] = 0.0f;
            sound[getLfoRateId(h)] = 2.0f;
            sound[getLfoDivId(h)] = 7.0f;  // 1/4
        }

        // 14. Master Section
        sound[masterVolume] = 0.0f;
        sound[swellPedal] = 1.0f;
        sound[masterTune] = 0.0f;
        sound[transpose] = 0.0f;
        sound[velocitySens] = 0.0f;
        sound[pitchBendRange] = 2.0f;
        return sound;
    }

    /** The sounds of the first version */
    inline void addFirstPresets(std::vector<Preset>& list)
    {
        using namespace NeoOrganParams;
        const char* const category = "Version 1";
        list.push_back({ "B3 Classic Gospel", category, "Tonewheel organ", {
            { hammondKeyClick, 0.24f }, { hammondPercEnable, 1.0f }, { reverbDecay, 2.6f }, { reverbMix, 0.12f }, { reverbMode, 1.0f }, { reverbSize, 0.65f }, { rotaryDrive, 0.22f }, { rotaryMix, 0.85f }, { scannerMode, 6.0f }, { tubeDrive, 0.42f }, { tubeMix, 0.32f } } });
        list.push_back({ "Green Onions Soul Lead", category, "Tonewheel organ", {
            { drawbar2, 4.0f }, { drawbar223, 4.0f }, { drawbar4, 8.0f }, { hammondCrosstalk, 0.25f }, { hammondKeyClick, 0.16f }, { reverbDamping, 0.3f }, { reverbDecay, 1.82f }, { reverbMix, 0.11f }, { reverbMode, 2.0f }, { reverbSize, 0.48f }, { rotaryDrive, 0.38f }, { rotaryMix, 0.9f }, { rotarySpeed, 2.0f }, { scannerMode, 2.0f } } });
        list.push_back({ "Jimmy Jazz Trio", category, "Tonewheel organ", {
            { hammondCrosstalk, 0.34f }, { hammondKeyClick, 0.19f }, { hammondPercEnable, 1.0f }, { hammondPercHarmonic, 0.0f }, { reverbMix, 0.19f }, { reverbMode, 1.0f }, { rotaryDrive, 0.18f }, { rotarySpeed, 2.0f }, { scannerMode, 6.0f } } });
        list.push_back({ "Prog Rock Majestic Odyssey", category, "Tonewheel organ", {
            { delayFeedback, 0.32f }, { delayMix, 0.12f }, { delayMode, 1.0f }, { delaySync, 1.0f }, { drawbar2, 2.0f }, { drawbar223, 4.0f }, { drawbar4, 6.0f }, { hammondKeyClick, 0.22f }, { harmonic15, 3.0f }, { harmonic16, 3.0f }, { getLfoDepthId(4), 0.4f }, { getLfoDepthId(6), 0.51f }, { getLfoDepthId(7), 0.31f }, { getLfoRateId(4), 8.11f }, { getLfoRateId(6), 0.84f }, { getLfoRateId(7), 0.55f }, { reverbDamping, 0.71f }, { reverbDecay, 3.04f }, { reverbMix, 0.37f }, { reverbMode, 3.0f }, { reverbSize, 0.68f }, { rotaryDrive, 0.3f }, { scannerMode, 4.0f } } });
        list.push_back({ "Purple Deep Overdrive", category, "Tonewheel organ", {
            { drawbar1, 5.6f }, { drawbar113, 5.2f }, { drawbar135, 5.6f }, { drawbar2, 8.0f }, { drawbar223, 8.0f }, { drawbar4, 8.0f }, { masterVolume, -7.1f }, { reverbDecay, 1.8f }, { reverbMix, 0.09f }, { reverbMode, 2.0f }, { rotaryDrive, 0.78f }, { rotaryMix, 0.95f }, { rotarySpeed, 2.0f }, { scannerMode, 1.0f }, { swellPedal, 0.95f }, { tubeDrive, 0.76f }, { tubeMix, 0.49f }, { tubeTone, 0.72f } } });
        list.push_back({ "Soul Preacher Shuffler", category, "Tonewheel organ", {
            { drawbar1, 8.0f }, { drawbar513, 0.0f }, { hammondKeyClick, 0.27f }, { hammondPercEnable, 1.0f }, { reverbDecay, 2.2f }, { reverbMix, 0.12f }, { reverbMode, 1.0f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Whiter Velvet Ballad", category, "Tonewheel organ", {
            { drawbar4, 4.0f }, { hammondKeyClick, 0.35f }, { reverbDamping, 0.5f }, { reverbDecay, 3.2f }, { rotaryDrive, 0.15f }, { rotaryMix, 0.75f }, { scannerMode, 3.0f } } });
        list.push_back({ "British Invasion '64", category, "Vox combo organ", {
            { drawbar4, 8.0f }, { model, 1.0f }, { reverbDecay, 2.0f }, { reverbMix, 0.2f }, { reverbMode, 1.0f }, { reverbSize, 0.55f }, { rotaryDrive, 0.3f }, { rotaryMix, 0.0f }, { rotarySpeed, 0.0f }, { voxBassBoost, 1.0f }, { voxMixtureIV, 6.15f }, { voxVibratoDepth, 0.43f }, { voxVibratoRate, 7.43f }, { voxWaveBlend, 0.54f } } });
        list.push_back({ "Carnival of Light Psych", category, "Vox combo organ", {
            { delayFeedback, 0.33f }, { delayMix, 0.12f }, { delayMode, 2.0f }, { delaySyncDiv, 4.0f }, { delayTimeMs, 238.2f }, { delayTone, 0.47f }, { drawbar223, 4.4f }, { drawbar4, 2.9f }, { drawbar8, 7.5f }, { model, 1.0f }, { reverbDecay, 3.0f }, { reverbMix, 0.11f }, { reverbMode, 2.0f }, { rotaryDrive, 0.9f }, { rotaryMix, 0.89f }, { rotarySpeedRate, 0.92f }, { tubeDrive, 0.46f }, { voxMixtureIV, 5.62f }, { voxVibratoDepth, 0.31f }, { voxVibratoRate, 8.61f }, { voxWaveBlend, 0.79f } } });
        list.push_back({ "Psych Garage Fuzz 1966", category, "Vox combo organ", {
            { delayFeedback, 0.29f }, { delayMix, 0.12f }, { delayMode, 1.0f }, { delayTimeMs, 180.0f }, { drawbar1, 2.4f }, { drawbar16, 5.7f }, { drawbar113, 3.4f }, { drawbar2, 5.0f }, { drawbar4, 8.0f }, { harmonic2, 3.2f }, { harmonic14, 1.3f }, { harmonic15, 3.0f }, { harmonic13, 2.4f }, { getLfoDepthId(1), 0.24f }, { getLfoRateId(1), 0.07f }, { model, 1.0f }, { reverbDecay, 1.8f }, { reverbMix, 0.12f }, { reverbMode, 2.0f }, { rotaryDrive, 1.0f }, { rotaryMix, 1.0f }, { tubeDrive, 1.0f }, { tubeMix, 1.0f }, { tubeTone, 0.75f }, { voxMixtureIV, 8.0f }, { voxWaveBlend, 0.73f } } });
        list.push_back({ "Ska Two-Tone Staccato", category, "Vox combo organ", {
            { drawbar16, 0.0f }, { drawbar4, 7.0f }, { model, 1.0f }, { reverbDecay, 1.4f }, { reverbMode, 1.0f }, { reverbSize, 0.4f }, { rotarySpeed, 0.0f }, { voxMixtureIV, 3.0f }, { voxWaveBlend, 0.7f } } });
        list.push_back({ "Summer of Love Mod", category, "Vox combo organ", {
            { drawbar2, 4.0f }, { drawbar4, 6.0f }, { model, 1.0f }, { reverbDecay, 2.8f }, { reverbMix, 0.09f }, { rotaryMix, 0.6f }, { voxMixtureIV, 5.0f }, { voxVibratoDepth, 0.4f } } });
        list.push_back({ "The Doors Sunset Strip", category, "Vox combo organ", {
            { drawbar16, 0.0f }, { drawbar4, 8.0f }, { model, 1.0f }, { reverbDecay, 2.5f }, { reverbMix, 0.13f }, { reverbMode, 1.0f }, { rotarySpeed, 0.0f }, { voxBassBoost, 1.0f }, { voxMixtureIV, 7.0f }, { voxVibratoDepth, 0.35f }, { voxVibratoRate, 6.2f }, { voxWaveBlend, 0.82f } } });
        list.push_back({ "Italo Space Disco", category, "Farfisa combo organ", {
            { delayMix, 0.2f }, { delayMode, 2.0f }, { delaySync, 1.0f }, { delaySyncDiv, 1.0f }, { farfisaBoostAmount, 0.85f }, { farfisaBooster, 1.0f }, { farfisaRepeatEnable, 1.0f }, { farfisaRepeatSync, 1.0f }, { model, 2.0f }, { reverbDecay, 2.2f }, { reverbMode, 2.0f } } });
        list.push_back({ "Pink Floyd Celestial Echoes", category, "Farfisa combo organ", {
            { delayFeedback, 0.5f }, { delayMix, 0.28f }, { delayMode, 3.0f }, { delaySync, 1.0f }, { delayTone, 0.65f }, { farfisaBoostAmount, 0.7f }, { farfisaBooster, 1.0f }, { model, 2.0f }, { reverbDecay, 4.5f }, { reverbMix, 0.16f }, { reverbMode, 3.0f }, { reverbSize, 0.75f } } });
        list.push_back({ "Post-Punk Gothic Darkwave", category, "Farfisa combo organ", {
            { delayFeedback, 0.45f }, { delayMix, 0.22f }, { delayMode, 1.0f }, { delayTimeMs, 340.0f }, { delayTone, 0.4f }, { farfisaOboe8, 1.0f }, { model, 2.0f }, { reverbDamping, 0.65f }, { reverbDecay, 3.2f }, { reverbMix, 0.11f }, { tubeDrive, 0.5f }, { tubeMix, 0.4f }, { tubeTone, 0.45f } } });
        list.push_back({ "Repeat Slap Fiesta", category, "Farfisa combo organ", {
            { farfisaBass16, 1.0f }, { farfisaRepeatEnable, 1.0f }, { farfisaRepeatSync, 1.0f }, { farfisaTrumpet8, 1.0f }, { model, 2.0f }, { reverbDecay, 2.0f }, { reverbMix, 0.11f }, { reverbMode, 2.0f }, { reverbSize, 0.55f } } });
        list.push_back({ "Spaghetti Western Sunburst", category, "Farfisa combo organ", {
            { farfisaBoostAmount, 0.9f }, { farfisaBooster, 1.0f }, { farfisaOboe8, 1.0f }, { farfisaTrumpet8, 1.0f }, { model, 2.0f }, { reverbDecay, 2.8f }, { reverbMix, 0.18f }, { reverbMode, 1.0f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Trans Europe Motorik", category, "Farfisa combo organ", {
            { delayFeedback, 0.3f }, { delayMix, 0.18f }, { delaySync, 1.0f }, { delaySyncDiv, 3.0f }, { farfisaBass16, 1.0f }, { farfisaRepeatDiv, 4.0f }, { farfisaRepeatEnable, 1.0f }, { farfisaRepeatSync, 1.0f }, { model, 2.0f }, { reverbDecay, 1.6f }, { reverbMix, 0.08f }, { reverbMode, 2.0f }, { tubeDrive, 0.35f }, { tubeMix, 0.3f } } });
        list.push_back({ "Amelie Nostalgic Box", category, "Street organ", {
            { barrelBellowsSag, 0.5f }, { barrelCrankSpeed, 1.4f }, { barrelFlueLevel, 0.9f }, { barrelReedLevel, 0.3f }, { barrelTremulant, 0.35f }, { barrelValveNoise, 0.35f }, { model, 3.0f }, { reverbDamping, 0.55f }, { reverbDecay, 3.0f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Circus Troupe Calliope", category, "Street organ", {
            { barrelBellowsSag, 0.2f }, { barrelCrankSpeed, 2.3f }, { barrelFlueLevel, 0.7f }, { barrelReedLevel, 1.0f }, { barrelTremulant, 0.45f }, { barrelValveNoise, 0.7f }, { model, 3.0f }, { reverbDecay, 2.2f }, { reverbMix, 0.13f }, { reverbMode, 1.0f } } });
        list.push_back({ "Fairground Carnival Calliope", category, "Street organ", {
            { barrelBellowsSag, 0.3f }, { barrelCrankSpeed, 2.1f }, { barrelFlueLevel, 1.0f }, { barrelReedLevel, 0.85f }, { barrelTremulant, 0.05f }, { barrelValveNoise, 0.65f }, { model, 3.0f }, { reverbDecay, 1.8f }, { reverbMix, 0.11f }, { reverbMode, 1.0f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Parisian Carousel Walk", category, "Street organ", {
            { barrelBellowsSag, 0.4f }, { barrelCrankSpeed, 1.7f }, { barrelFlueLevel, 0.85f }, { barrelReedLevel, 0.6f }, { barrelTremulant, 0.2f }, { barrelValveNoise, 0.45f }, { model, 3.0f }, { reverbDecay, 2.2f }, { reverbMix, 0.12f }, { reverbMode, 2.0f }, { reverbSize, 0.6f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Steampunk Mechanical Clockwork", category, "Street organ", {
            { barrelBellowsSag, 0.25f }, { barrelCrankSpeed, 2.4f }, { barrelFlueLevel, 0.4f }, { barrelReedLevel, 0.95f }, { barrelValveNoise, 0.8f }, { delayFeedback, 0.4f }, { delayMix, 0.18f }, { delayMode, 3.0f }, { delayTimeMs, 160.0f }, { model, 3.0f }, { reverbDecay, 1.6f }, { reverbMix, 0.09f }, { reverbMode, 2.0f } } });
        list.push_back({ "Viennese Prater Organ", category, "Street organ", {
            { barrelBellowsSag, 0.42f }, { barrelCrankSpeed, 1.85f }, { barrelFlueLevel, 0.95f }, { barrelReedLevel, 0.7f }, { barrelTremulant, 0.15f }, { barrelValveNoise, 0.5f }, { model, 3.0f }, { reverbDecay, 2.5f }, { reverbMix, 0.09f }, { reverbSize, 0.65f } } });
        list.push_back({ "Cyberpunk Blade Runner Lead", category, "Neo Spectral", {
            { delayFeedback, 0.4f }, { delayMix, 0.2f }, { delayMode, 2.0f }, { delaySync, 1.0f }, { model, 4.0f }, { neoFilterCutoff, 3800.0f }, { neoFilterEnv, 0.6f }, { neoFilterReso, 3.2f }, { neoHarmonicSpread, 0.7f }, { neoInharmonicTilt, 0.15f }, { neoSpectralMorph, 2.8f }, { reverbMix, 0.11f }, { reverbMode, 2.0f }, { reverbSize, 0.65f }, { tubeDrive, 0.45f }, { tubeMix, 0.35f } } });
        list.push_back({ "Galactic Solar Drone", category, "Neo Spectral", {
            { delayFeedback, 0.55f }, { delayMix, 0.22f }, { delayMode, 3.0f }, { delaySync, 1.0f }, { delaySyncDiv, 10.0f }, { delayTone, 0.5f }, { model, 4.0f }, { neoHarmonicSpread, 1.0f }, { neoInharmonicTilt, 0.4f }, { neoLfoDepth, 0.45f }, { neoLfoRate, 0.12f }, { neoSpectralMorph, 2.0f }, { reverbDecay, 8.0f }, { reverbMix, 0.18f }, { reverbMode, 3.0f }, { reverbSize, 0.9f } } });
        list.push_back({ "Prismatic Crystal Chimes", category, "Neo Spectral", {
            { delayFeedback, 0.45f }, { delayMix, 0.22f }, { delayMode, 1.0f }, { delaySync, 1.0f }, { delaySyncDiv, 5.0f }, { model, 4.0f }, { neoFilterCutoff, 400.0f }, { masterVolume, 6.0f }, { neoFilterMode, 2.0f }, { neoFilterReso, 2.5f }, { neoHarmonicSpread, 0.95f }, { neoInharmonicTilt, 0.65f }, { neoSpectralMorph, 0.8f }, { reverbDecay, 5.0f }, { reverbMix, 0.16f }, { reverbMode, 3.0f }, { reverbSize, 0.85f } } });
        list.push_back({ "Spectral Shimmer Cathedral", category, "Neo Spectral", {
            { delayMix, 0.18f }, { delaySync, 1.0f }, { delaySyncDiv, 7.0f }, { model, 4.0f }, { neoFilterCutoff, 8500.0f }, { neoFilterReso, 1.4f }, { neoHarmonicSpread, 0.8f }, { neoInharmonicTilt, 0.25f }, { neoLfoDepth, 0.3f }, { neoLfoDiv, 10.0f }, { neoLfoSync, 1.0f }, { neoSpectralMorph, 1.2f }, { reverbDecay, 6.0f }, { reverbMix, 0.18f }, { reverbMode, 3.0f }, { reverbSize, 0.8f } } });
        list.push_back({ "Sub-Bass Tonewheel Titan", category, "Neo Spectral", {
            { drawbar513, 0.0f }, { harmonic2, 6.0f }, { model, 4.0f }, { neoFilterCutoff, 1200.0f }, { neoFilterReso, 1.8f }, { neoSpectralMorph, 0.4f }, { reverbDecay, 1.5f }, { reverbMix, 0.06f }, { reverbMode, 1.0f }, { reverbSize, 0.4f }, { tubeDrive, 0.55f }, { tubeMix, 0.5f }, { tubeTone, 0.4f } } });
        list.push_back({ "Vocal Formant Choir", category, "Neo Spectral", {
            { model, 4.0f }, { neoFilterCutoff, 750.0f }, { masterVolume, 6.0f }, { neoFilterMode, 1.0f }, { neoFilterReso, 2.0f }, { neoHarmonicSpread, 0.9f }, { neoSpectralMorph, 3.8f }, { reverbDamping, 0.45f }, { reverbDecay, 3.5f }, { reverbMix, 0.12f }, { reverbSize, 0.75f }, { scannerMode, 4.0f } } });
        list.push_back({ "16-LFO Harmonic Cascade", category, "Moving harmonics", {
            { drawbar1, 2.0f }, { drawbar16, 6.0f }, { drawbar113, 3.0f }, { drawbar135, 4.0f }, { drawbar2, 5.0f }, { drawbar223, 6.0f }, { drawbar4, 8.0f }, { drawbar513, 7.0f }, { harmonic2, 4.0f }, { harmonic14, 1.5f }, { harmonic15, 1.0f }, { harmonic16, 0.5f }, { harmonic11, 3.0f }, { harmonic6, 5.0f }, { harmonic13, 2.0f }, { getLfoDepthId(0), 0.35f }, { getLfoDepthId(10), 0.5f }, { getLfoDepthId(2), 0.4f }, { getLfoDepthId(4), 0.45f }, { getLfoDepthId(6), 0.4f }, { getLfoDepthId(8), 0.45f }, { getLfoRateId(0), 0.8f }, { getLfoRateId(10), 3.4f }, { getLfoRateId(2), 1.3f }, { getLfoRateId(4), 1.9f }, { getLfoRateId(6), 2.4f }, { getLfoRateId(8), 2.9f }, { reverbDecay, 2.8f }, { reverbMix, 0.11f }, { reverbMode, 2.0f }, { rotaryMix, 0.65f } } });
        list.push_back({ "Ambient Cloud Meditation", category, "Moving harmonics", {
            { delayFeedback, 0.45f }, { delayMix, 0.33f }, { delayMode, 3.0f }, { delaySync, 1.0f }, { delaySyncDiv, 7.0f }, { drawbar1, 1.5f }, { drawbar16, 4.0f }, { drawbar113, 4.1f }, { drawbar2, 3.0f }, { drawbar4, 5.0f }, { harmonic14, 3.4f }, { getLfoDepthId(0), 0.25f }, { getLfoDepthId(3), 0.2f }, { getLfoRateId(0), 0.15f }, { getLfoRateId(3), 0.2f }, { model, 4.0f }, { neoFilterCutoff, 4707.5f }, { neoFilterEnv, 0.47f }, { neoFilterReso, 0.39f }, { neoHarmonicSpread, 0.87f }, { neoInharmonicTilt, 0.03f }, { neoSpectralMorph, 2.67f }, { reverbDamping, 0.59f }, { reverbDecay, 5.69f }, { reverbMix, 0.24f }, { reverbMode, 3.0f }, { reverbSize, 0.95f }, { rotarySpeed, 0.0f } } });
        list.push_back({ "Binaural Harmonic Morph", category, "Moving harmonics", {
            { delayFeedback, 0.79f }, { delayMix, 0.19f }, { delayMode, 2.0f }, { delayTimeMs, 87.68f }, { delayTone, 0.87f }, { drawbar16, 5.2f }, { drawbar2, 2.4f }, { drawbar223, 2.9f }, { drawbar4, 4.0f }, { drawbar513, 4.3f }, { drawbar8, 6.6f }, { harmonic2, 4.6f }, { getLfoDepthId(0), 1.0f }, { getLfoDepthId(1), 0.48f }, { getLfoDepthId(2), 0.89f }, { getLfoDepthId(4), 0.96f }, { getLfoDepthId(6), 0.93f }, { getLfoDepthId(7), 0.46f }, { getLfoRateId(0), 0.44f }, { getLfoRateId(1), 0.37f }, { getLfoRateId(2), 0.25f }, { getLfoRateId(4), 0.38f }, { getLfoRateId(6), 0.23f }, { getLfoRateId(7), 0.21f }, { getLfoWaveId(2), 1.0f }, { getLfoWaveId(4), 1.0f }, { getLfoWaveId(6), 1.0f }, { model, 4.0f }, { neoHarmonicSpread, 0.9f }, { reverbDecay, 2.8f }, { rotaryMix, 0.75f }, { rotaryWidth, 1.0f } } });
        list.push_back({ "Celestial Organ Bells", category, "Moving harmonics", {
            { drawbar1, 5.0f }, { drawbar16, 0.0f }, { drawbar113, 4.0f }, { drawbar135, 6.0f }, { drawbar223, 5.0f }, { drawbar4, 4.0f }, { drawbar8, 5.0f }, { hammondKeyClick, 0.4f }, { harmonic14, 3.0f }, { harmonic15, 3.0f }, { harmonic16, 2.0f }, { harmonic11, 5.0f }, { harmonic6, 6.0f }, { harmonic13, 4.0f }, { getLfoDepthId(10), 0.3f }, { getLfoDepthId(5), 0.3f }, { getLfoDepthId(8), 0.35f }, { getLfoRateId(10), 7.1f }, { getLfoRateId(5), 5.8f }, { getLfoRateId(8), 6.4f }, { reverbDecay, 3.5f }, { reverbMix, 0.13f }, { reverbMode, 2.0f }, { reverbSize, 0.75f } } });
        list.push_back({ "Random S&H Computer Organ", category, "Moving harmonics", {
            { delayFeedback, 0.4f }, { delayMix, 0.2f }, { delayMode, 1.0f }, { delaySync, 1.0f }, { drawbar1, 1.5f }, { drawbar16, 6.3f }, { drawbar113, 2.3f }, { drawbar135, 0.5f }, { drawbar2, 5.0f }, { drawbar4, 0.5f }, { drawbar513, 5.9f }, { drawbar8, 4.1f }, { hammondCrosstalk, 0.3f }, { hammondKeyClick, 0.0f }, { harmonic2, 2.1f }, { harmonic14, 2.6f }, { harmonic15, 0.7f }, { harmonic16, 4.0f }, { harmonic11, 1.0f }, { harmonic6, 4.4f }, { harmonic13, 0.7f }, { getLfoDepthId(0), 0.74f }, { getLfoDepthId(9), 1.0f }, { getLfoDepthId(11), 1.0f }, { getLfoDepthId(13), 1.0f }, { getLfoDepthId(15), 1.0f }, { getLfoDepthId(1), 0.46f }, { getLfoDepthId(2), 0.15f }, { getLfoDepthId(3), 1.0f }, { getLfoDepthId(5), 1.0f }, { getLfoDepthId(7), 1.0f }, { getLfoDepthId(8), 0.16f }, { getLfoDivId(9), 9.0f }, { getLfoDivId(13), 6.0f }, { getLfoDivId(15), 8.0f }, { getLfoDivId(3), 10.0f }, { getLfoDivId(5), 5.0f }, { getLfoDivId(7), 4.0f }, { getLfoRateId(0), 0.36f }, { getLfoRateId(9), 5.9f }, { getLfoRateId(11), 7.1f }, { getLfoRateId(13), 8.3f }, { getLfoRateId(15), 9.6f }, { getLfoRateId(1), 0.47f }, { getLfoRateId(2), 0.09f }, { getLfoRateId(5), 3.2f }, { getLfoRateId(7), 4.7f }, { getLfoSyncId(9), 1.0f }, { getLfoSyncId(11), 1.0f }, { getLfoSyncId(13), 1.0f }, { getLfoSyncId(15), 1.0f }, { getLfoSyncId(3), 1.0f }, { getLfoSyncId(5), 1.0f }, { getLfoSyncId(7), 1.0f }, { getLfoWaveId(9), 5.0f }, { getLfoWaveId(11), 5.0f }, { getLfoWaveId(13), 5.0f }, { getLfoWaveId(15), 5.0f }, { getLfoWaveId(5), 5.0f }, { getLfoWaveId(7), 5.0f }, { model, 4.0f }, { neoFilterCutoff, 989.1f }, { neoFilterEnv, 0.55f }, { neoFilterReso, 5.81f }, { neoLfoDepth, 0.07f }, { neoLfoDiv, 4.0f }, { neoLfoRate, 1.81f }, { neoLfoSync, 1.0f }, { reverbDamping, 0.51f }, { reverbDecay, 5.77f }, { reverbMix, 0.37f }, { reverbMode, 1.0f } } });
        list.push_back({ "Rhythmic Poly-Pulse", category, "Moving harmonics", {
            { delayFeedback, 0.3f }, { delayMix, 0.16f }, { delaySync, 1.0f }, { delaySyncDiv, 1.0f }, { drawbar1, 4.0f }, { drawbar16, 7.0f }, { drawbar113, 4.0f }, { drawbar135, 5.0f }, { drawbar2, 5.0f }, { drawbar223, 5.0f }, { drawbar4, 7.0f }, { harmonic15, 3.0f }, { getLfoDepthId(11), 0.8f }, { getLfoDepthId(14), 0.65f }, { getLfoDepthId(6), 0.7f }, { getLfoDepthId(8), 0.75f }, { getLfoDivId(11), 2.0f }, { getLfoDivId(14), 6.0f }, { getLfoDivId(6), 1.0f }, { getLfoDivId(8), 4.0f }, { getLfoSyncId(11), 1.0f }, { getLfoSyncId(14), 1.0f }, { getLfoSyncId(6), 1.0f }, { getLfoSyncId(8), 1.0f }, { getLfoWaveId(11), 4.0f }, { getLfoWaveId(14), 2.0f }, { getLfoWaveId(6), 4.0f }, { getLfoWaveId(8), 3.0f }, { reverbDecay, 1.8f }, { reverbMix, 0.08f }, { reverbMode, 2.0f } } });
    }
}
