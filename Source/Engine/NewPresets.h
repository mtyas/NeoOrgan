#pragma once

#include "FactoryPresets.h"

// The second set of presets. The last number of each evens out the levels, in decibels.
namespace FactoryPresets
{
    namespace Parts
    {
        using namespace NeoOrganParams;
        using Values = std::vector<std::pair<juce::String, float>>;

        /** Drawbars the way organists write them: upper manual, and if given lower manual and pedals */
        inline Values bars(const juce::String& text)
        {
            const auto parts = juce::StringArray::fromTokens(text, " ", "");
            Values v;
            for (int h = 0; h < 16; ++h) v.push_back({ getHarmonicParamIDs()[static_cast<size_t>(h)], 0.0f });
            const auto digit = [](const juce::String& s, int i) { return static_cast<float>(s[i] - '0'); };
            for (int d = 0; d < 9; ++d)
                v.push_back({ getHarmonicParamIDs()[static_cast<size_t>(getDrawbarHarmonics()[static_cast<size_t>(d)])], digit(parts[0], d) });
            if (parts.size() == 3)
            {
                for (int d = 0; d < 9; ++d) v.push_back({ getLowerDrawbarIDs()[static_cast<size_t>(d)], digit(parts[1], d) });
                v.push_back({ pedal16, digit(parts[2], 0) });
                v.push_back({ pedal8, digit(parts[2], 1) });
            }
            return v;
        }
        /** All sixteen harmonics, in the order of the window */
        inline Values harmonics(const char* text)
        {
            Values v;
            for (int h = 0; h < 16; ++h) v.push_back({ getHarmonicParamIDs()[static_cast<size_t>(h)], static_cast<float>(text[h] - '0') });
            return v;
        }
        enum Room { Hall = 0, Spring, Plate, Cloud };
        inline Values room(Room mode, float seconds, float size, float mix, float damping = 0.4f)
        {
            return { { reverbMode, static_cast<float>(mode) }, { reverbDecay, seconds }, { reverbSize, size }, { reverbMix, mix }, { reverbDamping, damping } };
        }
        enum Echo { Digital = 0, Tape, PingPong, Analog };
        // Divisions: 0 1/32, 1 1/16, 4 1/8, 5 1/8T, 6 1/8D, 7 1/4, 9 1/4D
        inline Values echo(Echo mode, int division, float feedback, float mix, float tone = 0.6f)
        {
            return { { delayMode, static_cast<float>(mode) }, { delaySync, 1.0f }, { delaySyncDiv, static_cast<float>(division) }, { delayFeedback, feedback }, { delayMix, mix }, { delayTone, tone } };
        }
        enum Spin { Stopped = 0, Slow, Fast };
        inline Values leslie(Spin speed, float mix = 0.9f, float drive = 0.2f, float distance = 0.5f)
        {
            return { { rotarySpeed, static_cast<float>(speed) }, { rotaryMix, mix }, { rotaryDrive, drive }, { rotaryDistance, distance } };
        }
        enum Amp { Preamp = 0, Tweed, Clean, British, Transistor };
        enum Box { NoBox = 0, Combo, Stack, Church, Pocket };
        inline Values amp(Amp model, float drive, float tone, float mix, Box box = NoBox)
        {
            return { { ampModel, static_cast<float>(model) }, { tubeDrive, drive }, { tubeTone, tone }, { tubeMix, mix }, { cabinet, static_cast<float>(box) } };
        }
        inline Values percussion(bool third, bool fast, bool loud) { return { { hammondPercEnable, 1.0f }, { hammondPercHarmonic, third ? 1.0f : 0.0f }, { hammondPercDecay, fast ? 1.0f : 0.0f }, { hammondPercVolume, loud ? 1.0f : 0.0f } }; }
        /** Farfisa tabs: B(ass) S(trings 16) F(lute) O(boe) T(rumpet) s(trings 8) C(larion) */
        inline Values tabs(const juce::String& on)
        {
            const auto is = [&](char c) { return on.containsChar(static_cast<juce::juce_wchar>(c)) ? 1.0f : 0.0f; };
            return { { model, 2.0f }, { farfisaBass16, is('B') }, { farfisaStrings16, is('S') }, { farfisaFlute8, is('F') }, { farfisaOboe8, is('O') },
                     { farfisaTrumpet8, is('T') }, { farfisaStrings8, is('s') }, { farfisaClarion4, is('C') } };
        }
        inline Values vox(float reed, float mixture, float rate = 6.5f, float depth = 0.0f)
        {
            return { { model, 1.0f }, { voxWaveBlend, reed }, { voxMixtureIV, mixture }, { voxVibratoRate, rate }, { voxVibratoDepth, depth } };
        }
        inline Values pipes(int character, float flue, float reed, float sag, float crank, float tremulant, float knock)
        {
            return { { model, 3.0f }, { barrelCharacter, static_cast<float>(character) }, { barrelFlueLevel, flue }, { barrelReedLevel, reed }, { barrelBellowsSag, sag },
                     { barrelCrankSpeed, crank }, { barrelTremulant, tremulant }, { barrelValveNoise, knock } };
        }
        enum Shape { LP = 0, BP, HP, Notch };
        inline Values neo(float morph, Shape mode, float hz, float q, float env = 0.0f, float spread = 0.6f, float stretch = 0.0f)
        {
            return { { model, 4.0f }, { neoSpectralMorph, morph }, { neoFilterMode, static_cast<float>(mode) }, { neoFilterCutoff, hz }, { neoFilterReso, q },
                     { neoFilterEnv, env }, { neoHarmonicSpread, spread }, { neoInharmonicTilt, stretch } };
        }
        inline Values lfo(NeoLfoTarget target, float depth, float hz) { return { { neoLfoTarget, static_cast<float>(target) }, { neoLfoDepth, depth }, { neoLfoRate, hz } }; }
        inline Values lfoInTime(NeoLfoTarget target, float depth, int division) { return { { neoLfoTarget, static_cast<float>(target) }, { neoLfoDepth, depth }, { neoLfoSync, 1.0f }, { neoLfoDiv, static_cast<float>(division) } }; }
        /** One LFO per harmonic. Waves: 0 sine, 1 triangle, 2 saw up, 3 saw down, 4 square, 5 random */
        inline Values drift(int wave, float depth, float hz, float faster)
        {
            Values v;
            for (int h = 0; h < 16; ++h)
            {
                v.push_back({ getLfoWaveId(h), static_cast<float>(wave) });
                v.push_back({ getLfoDepthId(h), depth });
                v.push_back({ getLfoRateId(h), hz * (1.0f + faster * static_cast<float>(h)) });
            }
            return v;
        }
        inline Values pulse(int wave, float depth, std::initializer_list<int> divisions)
        {
            Values v;
            for (int h = 0; h < 16; ++h)
            {
                v.push_back({ getLfoWaveId(h), static_cast<float>(wave) });
                v.push_back({ getLfoDepthId(h), depth });
                v.push_back({ getLfoSyncId(h), 1.0f });
                v.push_back({ getLfoDivId(h), static_cast<float>(*(divisions.begin() + h % static_cast<int>(divisions.size()))) });
            }
            return v;
        }
        inline Values join(std::initializer_list<Values> parts)
        {
            Values all;
            for (const auto& p : parts) all.insert(all.end(), p.begin(), p.end());
            return all;
        }
    }

    inline void addNewPresets(std::vector<Preset>& list)
    {
        using namespace Parts;
        const auto add = [&list](const char* category, const char* name, const char* description, std::initializer_list<Values> parts, float level)
        {
            auto values = join(parts);
            values.push_back({ masterVolume, level });
            list.push_back({ name, category, description, std::move(values) });
        };
        const auto one = [](const juce::String& id, float value) { return Values { { id, value } }; };

        // ---- Tonewheel
        const char* const wheels = "Tonewheel";
        add(wheels, "First Three Out", "The plain jazz registration with third harmonic percussion. Mod wheel for the fast rotors.",
            { bars("888000000 008400000 60"), percussion(true, true, false), leslie(Slow), room(Hall, 1.8f, 0.5f, 0.08f), one(scannerMode, 6) }, -2.7f);
        add(wheels, "Smoky Ballroom", "Soft flutes and a deep chorus, far from the microphones. For slow ballads.",
            { bars("808400008 008500000 50"), leslie(Slow, 1.0f, 0.1f, 1.8f), one(scannerMode, 6), one(hammondKeyClick, 0.12f), room(Plate, 2.6f, 0.6f, 0.14f) }, -0.7f);
        add(wheels, "Forty Years On Tour", "A worn instrument: uneven wheels, a tired motor and a dull top.",
            { bars("888600000 008800000 64"), one(hammondAge, 0.75f), one(hammondCrosstalk, 0.5f), one(hammondKeyClick, 0.7f), one(hammondGears, 1), leslie(Slow, 0.95f, 0.35f), room(Spring, 1.6f, 0.5f, 0.1f) }, -4.1f);
        add(wheels, "Sunday Shout", "Everything out and the rotors at full speed.",
            { bars("888888888 008888000 88"), leslie(Fast, 1.0f, 0.4f, 0.4f), one(hammondCrosstalk, 0.3f), amp(Preamp, 0.3f, 0.7f, 0.3f), room(Hall, 2.4f, 0.8f, 0.12f) }, -9.2f);
        add(wheels, "Whistle and Hum", "The lowest and highest drawbars only, with a slow chorus.",
            { bars("800000888 808000000 80"), leslie(Slow, 0.9f, 0.1f), one(scannerMode, 4), room(Plate, 2.0f, 0.5f, 0.12f) }, -0.9f);
        add(wheels, "Second Percussion Trio", "Short second harmonic percussion over hollow flutes.",
            { bars("828000000 005400000 60"), percussion(false, true, true), leslie(Stopped, 0.7f, 0.15f), one(hammondKeyClick, 0.3f), room(Spring, 1.2f, 0.4f, 0.09f) }, -1.2f);
        add(wheels, "Theatre Curtain", "A wide tremolo and warm middle drawbars, with a long tail.",
            { bars("568886544 007654000 65"), one(scannerMode, 5), leslie(Fast, 0.55f, 0.1f, 1.2f), room(Hall, 4.2f, 0.9f, 0.22f) }, -4.5f);
        add(wheels, "Room Next Door", "The cabinet from three metres away, through the wall.",
            { bars("886400000 006500000 50"), leslie(Slow, 1.0f, 0.3f, 3.0f), amp(Clean, 0.2f, 0.25f, 0.8f, Combo), room(Plate, 1.4f, 0.3f, 0.2f, 0.7f) }, -1.7f);

        // ---- Tonewheel, driven
        const char* const driven = "Driven Tonewheel";
        add(driven, "Tweed on Ten", "A small valve combo pushed hard. Play fifths.",
            { bars("888400000 008800000 64"), amp(Tweed, 0.7f, 0.6f, 1.0f, Combo), leslie(Slow, 0.4f, 0.3f), room(Spring, 1.6f, 0.5f, 0.12f) }, -8.1f);
        add(driven, "British Wall", "Straight into a stack, with the rotors standing still.",
            { bars("888800000 008800000 88"), amp(British, 0.75f, 0.65f, 1.0f, Stack), leslie(Stopped, 0.0f), one(scannerMode, 6), one(hammondKeyClick, 0.6f), room(Plate, 1.6f, 0.5f, 0.1f) }, -10.4f);
        add(driven, "Highway Growl", "The rotary speaker's own amplifier at its limit, at full speed.",
            { bars("886800000 008600000 80"), leslie(Fast, 1.0f, 0.95f, 0.35f), amp(Preamp, 0.6f, 0.6f, 0.7f), percussion(true, false, true), room(Hall, 1.6f, 0.5f, 0.07f) }, -6.5f);
        add(driven, "Transistor Riot", "Hard transistor clipping and a tape echo.",
            { bars("880080008 008800000 80"), amp(Transistor, 0.7f, 0.7f, 0.9f, Combo), leslie(Stopped, 0.0f), echo(Tape, 4, 0.35f, 0.18f), room(Spring, 1.4f, 0.4f, 0.1f) }, -11.0f);
        add(driven, "Broken Motor", "An old organ whose speed wanders, through a pushed combo.",
            { bars("878600000 006600000 60"), one(hammondAge, 1.0f), amp(Tweed, 0.45f, 0.45f, 0.9f, Combo), leslie(Slow, 0.6f, 0.5f), one(rotarySpeedRate, 0.6f), room(Spring, 2.0f, 0.6f, 0.16f) }, -5.7f);
        add(driven, "Chapel on Fire", "Full drawbars through a church loudspeaker and a big plate.",
            { bars("888868866 008888000 88"), amp(British, 0.5f, 0.55f, 0.8f, Church), leslie(Fast, 0.5f, 0.5f), room(Plate, 3.4f, 0.8f, 0.22f) }, -7.7f);

        // ---- Combo organs
        const char* const combo = "Combo Organ";
        add(combo, "Garage Reeds", "Bright reeds through a small amplifier with a rattling spring.",
            { bars("008808000 008800000 60"), vox(0.95f, 7.0f), amp(Tweed, 0.35f, 0.7f, 0.9f, Combo), one(springTank, 3), room(Spring, 1.6f, 0.4f, 0.16f), leslie(Stopped, 0.0f) }, -3.3f);
        add(combo, "Paisley Flutes", "Soft flutes with a slow, deep vibrato.",
            { bars("608400000 008400000 60"), vox(0.12f, 3.0f, 5.2f, 0.45f), leslie(Stopped, 0.0f), echo(Tape, 6, 0.4f, 0.16f), room(Plate, 2.2f, 0.6f, 0.16f) }, 0.6f);
        add(combo, "Stab Machine", "Dry, short and shrill: for off-beat chords.",
            { bars("008060000 008800000 80"), vox(0.8f, 8.0f), one(voxBassBoost, 1), leslie(Stopped, 0.0f), amp(Clean, 0.3f, 0.8f, 0.8f, Combo), room(Spring, 0.9f, 0.3f, 0.08f) }, -1.6f);
        add(combo, "Liquid Light", "A thin reed organ in a cloud of repeats.",
            { bars("004800000 008600000 60"), vox(0.65f, 5.0f, 6.0f, 0.25f), leslie(Slow, 0.5f), echo(Analog, 9, 0.55f, 0.26f, 0.45f), room(Cloud, 4.0f, 0.7f, 0.18f) }, 5.1f);
        add(combo, "Seaside Pier", "All the tabs of the Italian organ, with a fast vibrato and a spring.",
            { bars("888800000 008800000 80"), tabs("SFOTsC"), one(scannerMode, 3), leslie(Stopped, 0.0f), room(Spring, 1.8f, 0.5f, 0.14f) }, -9.1f);
        add(combo, "Space Tango", "Oboe and strings with the booster, bouncing from side to side.",
            { bars("888800000 008800000 80"), tabs("OsC"), one(farfisaBooster, 1), one(farfisaBoostAmount, 0.45f), leslie(Stopped, 0.0f), echo(PingPong, 6, 0.45f, 0.24f), room(Plate, 2.0f, 0.5f, 0.12f) }, -3.1f);
        add(combo, "Velvet Drone", "Two tabs, a long echo, and hours to go.",
            { bars("888800000 008800000 80"), tabs("SF"), leslie(Slow, 0.65f), echo(Tape, 7, 0.68f, 0.32f, 0.4f), room(Hall, 5.0f, 0.9f, 0.24f) }, -0.6f);
        add(combo, "Pocket Transistor", "A combo organ out of a pocket radio.",
            { bars("008880000 008800000 60"), vox(0.7f, 6.0f, 6.8f, 0.2f), amp(Transistor, 0.35f, 0.5f, 1.0f, Pocket), leslie(Stopped, 0.0f), room(Spring, 1.0f, 0.3f, 0.06f) }, -3.2f);

        // ---- Fairground
        const char* const fair = "Fairground";
        add(fair, "Corner Barrel", "A small street organ turned by a tired arm. Big chords bend its pitch.",
            { bars("008805000 008600000 60"), pipes(StreetOrgan, 0.9f, 0.4f, 0.75f, 1.2f, 0.25f, 0.5f), leslie(Stopped, 0.0f), room(Plate, 1.2f, 0.3f, 0.1f) }, 10.0f);
        add(fair, "Merry-Go-Round", "Reeds and flutes at a good pace, shaken by the tremulant.",
            { bars("008848000 008600000 80"), pipes(StreetOrgan, 0.8f, 0.85f, 0.4f, 2.1f, 0.6f, 0.4f), leslie(Stopped, 0.0f), room(Hall, 1.6f, 0.4f, 0.1f) }, 6.4f);
        add(fair, "Steam Whistles", "Loud flutes only, with a wild tremulant.",
            { bars("008080000 008000000 80"), pipes(StreetOrgan, 1.0f, 0.0f, 0.2f, 2.8f, 0.95f, 0.15f), leslie(Stopped, 0.0f), room(Plate, 2.4f, 0.7f, 0.2f) }, 7.5f);
        add(fair, "Out of Breath", "The crank hardly turns: the wind drops between the strokes.",
            { bars("808800000 008600000 60"), pipes(StreetOrgan, 1.0f, 0.7f, 0.7f, 0.7f, 0.1f, 0.6f), leslie(Stopped, 0.0f), room(Spring, 1.6f, 0.4f, 0.12f) }, 9.3f);
        add(fair, "Clockwork Parade", "Valves and pallets louder than the pipes, with a short echo.",
            { bars("008808000 008600000 80"), pipes(StreetOrgan, 0.7f, 1.0f, 0.3f, 2.5f, 0.0f, 1.0f), leslie(Stopped, 0.0f), echo(PingPong, 1, 0.3f, 0.16f), room(Plate, 1.0f, 0.3f, 0.1f) }, 8.7f);

        // ---- Church
        const char* const church = "Church & Chapel";
        add(church, "Village Church", "Principals in a small stone church. The blower gives steady wind.",
            { bars("008804000 008600000 84"), pipes(ChurchOrgan, 0.9f, 0.1f, 0.2f, 1.8f, 0.0f, 0.25f), leslie(Stopped, 0.0f), room(Hall, 2.8f, 0.6f, 0.26f) }, 4.4f);
        add(church, "Full Organ Toccata", "Flutes, mixtures and reeds in a cathedral.",
            { bars("808868868 008888000 88"), pipes(ChurchOrgan, 0.85f, 0.7f, 0.3f, 2.2f, 0.0f, 0.3f), leslie(Stopped, 0.0f), room(Hall, 5.5f, 1.0f, 0.32f) }, 0.3f);
        add(church, "Vox Humana", "A quiet stop with a tremulant that never shakes twice in the same way.",
            { bars("008300000 008200000 60"), pipes(ChurchOrgan, 0.8f, 0.35f, 0.3f, 1.8f, 0.8f, 0.1f), leslie(Stopped, 0.0f), room(Plate, 3.6f, 0.8f, 0.3f, 0.55f) }, 10.4f);
        add(church, "Thirty-Two Foot", "Deep flutes for slow bass lines. The floor should move.",
            { bars("886000000 008000000 88"), pipes(ChurchOrgan, 1.0f, 0.0f, 0.4f, 1.6f, 0.0f, 0.1f), leslie(Stopped, 0.0f), room(Hall, 6.5f, 1.0f, 0.3f) }, 4.5f);
        add(church, "Kitchen Harmonium", "Two sets of reeds beating against each other, and feet on the bellows.",
            { bars("608400000 008400000 60"), pipes(Harmonium, 0.8f, 0.25f, 0.5f, 1.5f, 0.1f, 0.5f), leslie(Stopped, 0.0f), room(Plate, 0.9f, 0.2f, 0.09f) }, 9.1f);
        add(church, "Lullaby Reeds", "The harmonium played softly, late at night.",
            { bars("008800000 008600000 40"), pipes(Harmonium, 0.95f, 0.0f, 0.6f, 1.1f, 0.3f, 0.6f), leslie(Stopped, 0.0f), room(Plate, 2.6f, 0.6f, 0.2f, 0.65f) }, 10.1f);
        add(church, "Electric Chapel", "Tonewheels through the loudspeakers of a big plate-echoed church.",
            { bars("008868000 008640000 64"), amp(Clean, 0.2f, 0.6f, 0.7f, Church), leslie(Stopped, 0.0f), one(scannerMode, 2), one(hammondKeyClick, 0.1f), room(Plate, 4.5f, 0.9f, 0.3f) }, -0.8f);

        // ---- Neo Spectral
        const char* const keys = "Neo Keys";
        add(keys, "Glass Harmonium", "Rounded sines and a hint of bell. Clear and quiet.",
            { harmonics("0008050400200100"), neo(0.6f, LP, 5200.0f, 0.9f, 0.15f), room(Plate, 3.0f, 0.7f, 0.24f), leslie(Stopped, 0.0f), lfo(LfoToMorph, 0.2f, 0.3f) }, 3.4f);
        add(keys, "Talking Drawbars", "The morph opens and closes the vowels by itself.",
            { harmonics("6008604030200000"), neo(3.4f, LP, 4200.0f, 1.4f, 0.0f, 0.7f), lfo(LfoToMorph, 0.5f, 0.45f), leslie(Stopped, 0.0f), echo(Analog, 6, 0.35f, 0.16f), room(Hall, 2.2f, 0.6f, 0.14f) }, 5.1f);
        add(keys, "Bell Tower Keys", "Metallic bells with a filter that closes after the stroke.",
            { harmonics("0008040300020000"), neo(3.0f, LP, 1800.0f, 1.2f, 0.75f, 0.8f, 0.15f), leslie(Stopped, 0.0f), echo(PingPong, 6, 0.4f, 0.2f), room(Cloud, 4.0f, 0.7f, 0.2f) }, 8.5f);
        add(keys, "Rubber Pluck", "A resonant filter with a quick envelope on every key.",
            { harmonics("6008060200000000"), neo(2.0f, LP, 380.0f, 3.2f, 0.95f, 0.4f), leslie(Stopped, 0.0f), echo(Digital, 4, 0.3f, 0.16f), room(Plate, 1.4f, 0.4f, 0.1f) }, 0.6f);
        add(keys, "Night Drive Lead", "A saw lead with a tape echo. One note at a time.",
            { harmonics("5008040000000000"), neo(2.1f, LP, 2600.0f, 1.8f, 0.35f, 0.5f), lfo(LfoToCutoff, 0.12f, 5.2f), amp(Tweed, 0.35f, 0.6f, 0.5f), leslie(Stopped, 0.0f), echo(Tape, 6, 0.42f, 0.24f), room(Plate, 2.4f, 0.6f, 0.14f) }, 1.9f);
        add(keys, "Hollow Notch", "Every partial a little out of tune, with a notch sweeping through.",
            { harmonics("6048054030200000"), neo(1.6f, Notch, 900.0f, 0.6f, 0.0f, 0.9f, 0.35f), lfo(LfoToCutoff, 0.9f, 0.25f), leslie(Slow, 0.4f), room(Plate, 2.4f, 0.6f, 0.16f) }, 5.5f);

        // ---- Pads
        const char* const pads = "Neo Pads & Drones";
        add(pads, "Slow Vowels", "Both the morph and the filter breathe. Hold a chord for a long time.",
            { harmonics("6048064040302000"), neo(3.0f, LP, 1500.0f, 1.3f, 0.0f, 1.0f), lfo(LfoToBoth, 0.45f, 0.1f), leslie(Stopped, 0.0f), room(Cloud, 7.0f, 0.9f, 0.4f) }, 9.2f);
        add(pads, "Northern Lights", "Sixteen slow waves, one for each partial, in a big cloud.",
            { harmonics("4058065050403020"), neo(0.8f, LP, 7000.0f, 0.8f, 0.0f, 1.0f), drift(0, 0.55f, 0.07f, 0.12f), leslie(Stopped, 0.0f), room(Cloud, 8.0f, 1.0f, 0.45f) }, -1.4f);
        add(pads, "Deep Station", "Low sines and a slow filter, for the floor of a track.",
            { harmonics("8408300000000000"), neo(0.9f, LP, 700.0f, 1.6f, 0.0f, 0.4f), lfo(LfoToCutoff, 0.4f, 0.13f), leslie(Stopped, 0.0f), room(Hall, 6.0f, 1.0f, 0.3f) }, 3.4f);
        add(pads, "Frozen Plate", "Bells left to ring in steel for eight seconds.",
            { harmonics("0008070605040300"), neo(2.8f, BP, 900.0f, 1.8f, 0.0f, 1.0f, 0.2f), lfo(LfoToMorph, 0.35f, 0.16f), leslie(Stopped, 0.0f), room(Plate, 8.0f, 1.0f, 0.55f, 0.2f) }, 6.7f);
        add(pads, "Whale Song", "Partials that rise and fall at their own pace, far away.",
            { harmonics("8008060806050000"), neo(3.7f, LP, 1500.0f, 2.0f, 0.0f, 1.0f), drift(1, 0.8f, 0.05f, 0.2f), leslie(Stopped, 0.0f), echo(Tape, 9, 0.6f, 0.3f, 0.35f), room(Cloud, 6.0f, 0.9f, 0.35f) }, 11.2f);
        add(pads, "Tape Choir", "Voices through a worn tape, a little out of tune.",
            { harmonics("6008080806050403"), neo(3.9f, BP, 800.0f, 1.6f, 0.0f, 0.9f, 0.08f), lfo(LfoToMorph, 0.15f, 0.6f), one(scannerMode, 5), leslie(Stopped, 0.0f), echo(Tape, 7, 0.3f, 0.18f, 0.35f), room(Plate, 4.0f, 0.8f, 0.3f, 0.6f) }, 12.0f);

        // ---- Motion
        const char* const motion = "Rhythm & Motion";
        add(motion, "Partial Sequencer", "Each partial steps in a rhythm of its own, in time with the song.",
            { harmonics("6058065040403000"), neo(1.4f, LP, 6000.0f, 1.0f), pulse(4, 0.9f, { 4, 1, 6, 7 }), leslie(Stopped, 0.0f), echo(PingPong, 6, 0.4f, 0.2f), room(Plate, 1.6f, 0.4f, 0.1f) }, -2.4f);
        add(motion, "Morph Gate", "The waveform swings on every beat.",
            { harmonics("5008050400300000"), neo(2.0f, LP, 3600.0f, 1.8f), lfoInTime(LfoToMorph, 1.0f, 7), leslie(Stopped, 0.0f), echo(Digital, 6, 0.35f, 0.16f), room(Plate, 1.6f, 0.5f, 0.1f) }, 3.9f);
        add(motion, "Eighth Note Wah", "Tonewheel colours through a resonant filter that moves in eighths.",
            { harmonics("8088060000000000"), neo(1.0f, BP, 900.0f, 2.6f, 0.0f, 0.3f), lfoInTime(LfoToCutoff, 0.95f, 4), amp(Tweed, 0.35f, 0.6f, 0.6f, Combo), leslie(Stopped, 0.0f), room(Spring, 1.4f, 0.4f, 0.1f) }, 2.4f);
        add(motion, "Falling Drawbars", "Tonewheels that sink away after each eighth, from the top down.",
            { bars("888888888 008888000 88"), pulse(3, 1.0f, { 7, 4, 4, 7, 4, 1 }), leslie(Slow, 0.8f), room(Hall, 1.6f, 0.5f, 0.1f) }, -6.7f);
        add(motion, "Random Lab", "Every partial jumps on its own dice, sixteen times a bar.",
            { harmonics("5048054044303020"), neo(0.5f, LP, 9000.0f, 0.9f, 0.0f, 1.0f), pulse(5, 1.0f, { 1, 4 }), leslie(Stopped, 0.0f), echo(PingPong, 4, 0.45f, 0.22f), room(Cloud, 3.0f, 0.6f, 0.16f) }, 0.2f);
        add(motion, "Repeat Offender", "The Italian organ's repeat percussion locked to sixteenths.",
            { bars("888800000 008800000 80"), tabs("SFTC"), one(farfisaRepeatEnable, 1), one(farfisaRepeatSync, 1), one(farfisaRepeatDiv, 1), leslie(Stopped, 0.0f), echo(Tape, 6, 0.35f, 0.2f), room(Spring, 1.4f, 0.4f, 0.1f) }, 1.6f);

        // ---- Bass
        const char* const bass = "Bass & Pedals";
        add(bass, "Left Foot", "Two drawbars and a long click: the bass pedals under your hands.",
            { bars("808000000 808000000 84"), one(hammondKeyClick, 0.5f), leslie(Stopped, 0.0f), amp(Clean, 0.25f, 0.35f, 0.7f, Combo), room(Hall, 1.0f, 0.3f, 0.0f) }, 4.6f);
        add(bass, "Tonewheel Fuzz Bass", "The same through a pushed British stack.",
            { bars("888000000 808000000 88"), amp(British, 0.8f, 0.4f, 1.0f, Stack), leslie(Stopped, 0.0f), room(Spring, 1.0f, 0.3f, 0.05f) }, -10.1f);
        add(bass, "Rubber Sub", "A round synthetic bass whose filter snaps shut.",
            { harmonics("8008300000000000"), neo(1.8f, LP, 160.0f, 2.2f, 0.7f, 0.0f), leslie(Stopped, 0.0f), room(Hall, 1.0f, 0.3f, 0.0f) }, 8.5f);
        add(bass, "Formant Growl", "A vowel-like bass that talks in quarter notes.",
            { harmonics("8008050400000000"), neo(2.9f, LP, 900.0f, 2.0f, 0.2f, 0.2f), lfoInTime(LfoToBoth, 0.55f, 7), amp(Tweed, 0.5f, 0.5f, 0.8f), leslie(Stopped, 0.0f), room(Hall, 1.0f, 0.3f, 0.0f) }, 2.3f);
    }
}
