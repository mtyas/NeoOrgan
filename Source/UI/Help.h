#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include "../Common/ParameterIDs.h"

/** One sentence for every control, shown when the mouse rests on it */
inline juce::String helpFor(const juce::String& id)
{
    namespace P = NeoOrganParams;
    static const std::map<juce::String, juce::String> texts {
        { P::hammondKeyClick, "The click of the key contacts closing one after the other." },
        { P::hammondCrosstalk, "Neighbouring tonewheels heard faintly behind the notes, as in a real B3." },
        { P::hammondAge, "Wear: uneven wheels, a motor that hunts for its speed, a warmer bass and a duller top." },
        { P::hammondGears, "Tunes the wheels by the gear teeth of a real B3, a hair away from equal temperament." },
        { P::hammondPercEnable, "A short extra harmonic at the start of a phrase. Notes played legato don't repeat it." },
        { P::hammondPercHarmonic, "Which harmonic the percussion plays." },
        { P::hammondPercDecay, "How fast the percussion fades." },
        { P::hammondPercVolume, "Soft percussion sits under the drawbars; Normal stands out." },
        { P::voxMixtureIV, "The bright mixture of four high ranks." },
        { P::voxWaveBlend, "From round flute tones to buzzing reeds." },
        { P::voxVibratoRate, "Speed of the Continental's own vibrato." },
        { P::voxVibratoDepth, "Depth of the Continental's own vibrato." },
        { P::voxBassBoost, "More weight in the low octaves." },
        { P::farfisaBooster, "The multi-tone booster: a bright, growling extra stage." },
        { P::farfisaBoostAmount, "How hard the booster works." },
        { P::farfisaRepeatEnable, "Repeats held notes like a fast tremolo." },
        { P::farfisaRepeatRate, "Speed of the repeat when it isn't synced." },
        { P::farfisaRepeatSync, "Repeats in time with your DAW." },
        { P::farfisaRepeatDiv, "Length of one repeat when synced." },
        { P::barrelCharacter, "The kind of organ the pipes and reeds belong to." },
        { P::barrelBellowsSag, "How much wind the notes use up. Big, low chords then sink in pitch, get softer and duller, and take a moment to recover." },
        { P::barrelCrankSpeed, "Turns of the crank per second. Slow: little wind, and it drops between the strokes. Fast: strong and steady. Also the speed of the paper roll." },
        { P::barrelFlueLevel, "Level of the wooden flue pipes." },
        { P::barrelReedLevel, "Level of the brass reeds." },
        { P::barrelValveNoise, "The knock of the valves as notes open." },
        { P::barrelTremulant, "Shakes the wind. The pace and the depth wander, and no two pipes tremble quite alike." },
        { P::rollPlay, "Plays the loaded roll. While your DAW plays, it follows the song." },
        { P::rollLoop, "Starts the roll again when it ends." },
        { P::neoSpectralMorph, "The wave behind every drawbar: 0 sine, 1 pipe, 2 saw, 3 bell, 4 vowel, and everything between." },
        { P::neoHarmonicSpread, "Spreads the harmonics between left and right." },
        { P::neoInharmonicTilt, "Stretches the upper harmonics out of tune, for metal and glass." },
        { P::neoFilterCutoff, "Where the filter starts to cut. You can drag the point on the picture too." },
        { P::neoFilterReso, "The peak at the cutoff." },
        { P::neoFilterMode, "Which part of the sound passes the filter." },
        { P::neoFilterEnv, "Each note opens (or closes, below 0) the filter by up to three octaves." },
        { P::neoLfoRate, "Speed of the LFO when it isn't synced." },
        { P::neoLfoSync, "Ties the LFO to your DAW's tempo." },
        { P::neoLfoDiv, "Length of one LFO cycle when synced." },
        { P::neoLfoDepth, "How far the LFO moves the cutoff, the morph or both." },
        { P::neoLfoTarget, "What the LFO moves: the filter's cutoff, the spectral morph, or both." },
        { P::rotarySpeed, "Speed of the rotary speaker. Horn and drum take their own time to change." },
        { P::rotarySpeedRate, "Makes both rotors faster or slower." },
        { P::rotaryDrive, "Overdrive of the rotary speaker's own tube amplifier." },
        { P::rotaryBalance, "Right is more horn, left is more drum." },
        { P::rotaryWidth, "How far apart the two microphones stand around the cabinet." },
        { P::rotaryDistance, "Close microphones hear each turn of the horn; distant ones hear more of the room." },
        { P::rotaryHornRamp, "How long the horn takes to change speed." },
        { P::rotaryDrumRamp, "How long the bass drum takes to change speed." },
        { P::rotaryMix, "How much of the sound goes through the rotary speaker." },
        { P::scannerMode, "The B3's scanner: V settings are vibrato, C settings mix in the straight sound for chorus." },
        { P::ampModel, "The amplifier that Drive, Tone and Mix belong to. Its loudspeaker is on the Manuals & Cabinet page." },
        { P::tubeDrive, "How hard the amplifier is driven." },
        { P::tubeTone, "Dark to bright." },
        { P::tubeMix, "How much of the amplifier you hear." },
        { P::delayMode, "The kind of delay." },
        { P::delaySync, "Ties the delay to your DAW's tempo." },
        { P::delaySyncDiv, "Time between repeats, in notes." },
        { P::delayTimeMs, "Time between repeats." },
        { P::delayFeedback, "How many repeats you hear." },
        { P::delayTone, "Dark to bright repeats." },
        { P::delayMix, "Level of the repeats." },
        { P::reverbMode, "The kind of room, or a spring tank." },
        { P::springTank, "Which set of springs is in the tank." },
        { P::reverbDecay, "How long the reverb rings." },
        { P::reverbDamping, "How fast the high end of the reverb fades." },
        { P::reverbSize, "Size of the room." },
        { P::reverbMix, "Level of the reverb." },
        { P::masterVolume, "Output level." },
        { P::swellPedal, "The expression pedal. It dulls the sound a little as it closes, like the real one." },
        { P::masterTune, "Fine tuning of the whole organ." },
        { P::transpose, "Moves the keyboard by semitones." },
        { P::pitchBendRange, "How far the pitch wheel bends, in semitones." },
        { P::velocitySens, "At 0%, every note is equally loud, as on a real organ." },
        { P::manualMode, "One manual, one keyboard split into three, or each manual on its own MIDI channel." },
        { P::splitPoint, "Keys below this play the lower manual." },
        { P::pedalSplit, "Keys below this play the pedals." },
        { P::lowerOctave, "Moves the lower manual by octaves." },
        { P::pedalOctave, "Moves the pedals by octaves." },
        { P::lowerChannel, "MIDI channel of the lower manual. Channels you don't give away play the upper manual." },
        { P::pedalChannel, "MIDI channel of the pedals." },
        { P::lowerModel, "The lower manual can be a different organ from the upper." },
        { P::pedalModel, "The pedals can be a different organ from the upper manual." },
        { P::lowerVibrato, "Sends the lower manual and pedals through the vibrato scanner too." },
        { P::lowerLevel, "Level of the lower manual." },
        { P::pedalLevel, "Level of the pedals." },
        { P::cabinet, "A loudspeaker between the amplifier and the rotary speaker. Turn the rotary Mix down to hear it alone." },
        { P::presetKeys, "Twelve keys pick registrations instead of playing, like the black keys of a B3." },
        { P::presetKeyBase, "The first of the twelve registration keys." },
        { P::mpe, "For MPE keyboards: each key bends on its own, and pressure makes it louder." },
        { P::mpeBend, "Bend range of each key, in semitones." }
    };
    if (const auto it = texts.find(id); it != texts.end()) return it->second;
    if (id.startsWith("lfo_wave_"))  return "Shape of this harmonic's LFO.";
    if (id.startsWith("lfo_depth_")) return "How far the LFO moves this harmonic's drawbar.";
    if (id.startsWith("lfo_sync_"))  return "Ties this LFO to your DAW's tempo.";
    if (id.startsWith("lfo_rate_"))  return "Speed of this LFO.";
    if (id.startsWith("lfo_div_"))   return "Length of one cycle, in notes.";
    if (id.startsWith("farfisa_"))   return "Adds this voice.";
    return {};
}
