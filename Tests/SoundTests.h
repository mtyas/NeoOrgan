#pragma once

#include "ManualTests.h"
#include "../Source/DSP/Effects/ReverbEffect.h"
#include "../Source/DSP/Effects/DelayEffect.h"
#include "../Source/Engine/NewPresets.h"
#include <set>

// The wind of the barrel organ, the age of the tonewheels, the Neo Spectral waves, the reverbs and the presets
struct SoundTests : ManualTests
{
    explicit SoundTests(juce::AudioProcessorValueTreeState& s) : ManualTests { s } {}

    void run()
    {
        std::cout << "[Test 14] Testing Waves, Wind, Age, Reverbs and Presets..." << std::endl;
        waves();
        lfoTarget();
        age();
        wind();
        reverbs();
        presetList();
        plain();
        assert(failed == 0);
        std::cout << "-> [PASS] Sounds and presets verified." << std::endl;
    }

    juce::AudioBuffer<float> hold(std::initializer_list<int> notes, double seconds)
    {
        auto s = make();
        for (int n : notes) s->handleMidiEvent(M::noteOn(1, n, 1.0f), apvts);
        return render(*s, seconds);
    }
    static float level(const juce::AudioBuffer<float>& b, double from, double to)
    {
        const int a = static_cast<int>(from * rate), n = static_cast<int>((to - from) * rate);
        return juce::Decibels::gainToDecibels(b.getRMSLevel(0, a, n), -140.0f);
    }
    // The largest leftover once everything smooth is taken away: steps and clicks stand out
    static float roughness(const juce::AudioBuffer<float>& b, double from)
    {
        const float* x = b.getReadPointer(0);
        float worst = 0.0f;
        for (int i = juce::jmax(4, static_cast<int>(from * rate)); i < b.getNumSamples(); ++i)
            worst = std::max(worst, std::abs(x[i] - 4.0f * x[i - 1] + 6.0f * x[i - 2] - 4.0f * x[i - 3] + x[i - 4]));
        return worst;
    }

    void waves()
    {
        for (float morph : { 0.0f, 1.0f, 3.0f, 3.5f, 4.0f })
        {
            plain();
            set(NeoOrganParams::model, 4.0f);
            set(NeoOrganParams::neoSpectralMorph, morph);
            set(NeoOrganParams::neoFilterCutoff, 1500.0f);
            const auto b = hold({ 48, 55 }, 1.0);
            const float rough = roughness(b, 0.3);
            check(b.getMagnitude(0, b.getNumSamples()) > 0.01f && rough < 1.0e-4f, "Neo Spectral morph " + juce::String(morph, 1) + " has no clicks behind the low-pass", juce::String(rough, 7));
        }
    }

    void lfoTarget()
    {
        const auto movement = [&](float target)
        {
            plain();
            set(NeoOrganParams::model, 4.0f);
            set(NeoOrganParams::neoSpectralMorph, 1.0f);
            set(NeoOrganParams::neoFilterCutoff, 20000.0f);
            set(NeoOrganParams::neoLfoRate, 1.0f);
            set(NeoOrganParams::neoLfoDepth, 0.5f);
            set(NeoOrganParams::neoLfoTarget, target);
            const auto b = hold({ 57 }, 1.4);
            float low = 1.0f, high = 0.0f; // the second harmonic comes and goes with the saw
            for (double t = 0.2; t < 1.2; t += 0.1)
            {
                juce::AudioBuffer<float> part(1, static_cast<int>(0.1 * rate));
                part.copyFrom(0, 0, b, 0, static_cast<int>(t * rate), part.getNumSamples());
                const float share = tone(part, 440.0, 0.0) / tone(part, 220.0, 0.0);
                low = std::min(low, share);
                high = std::max(high, share);
            }
            return high - low;
        };
        const float cutoff = movement(0.0f), morph = movement(1.0f), both = movement(2.0f);
        check(cutoff < 0.02f && morph > 0.1f && both > 0.1f, "the Neo Spectral LFO moves the cutoff, the morph or both", juce::String(cutoff, 3) + ", " + juce::String(morph, 3) + ", " + juce::String(both, 3));
        check(juce::roundToInt(apvts.getParameter(NeoOrganParams::neoLfoTarget)->getDefaultValue()) == 0, "and the cutoff in older projects");
    }

    void age()
    {
        plain();
        set(NeoOrganParams::hammondAge, 1.0f);
        check(peak(hold({ 14 }, 0.5)) < 1.0e-6f, "an old organ is silent below its lowest key");
        const auto old = hold({ 60 }, 1.5);
        float stray = 0.0f;
        const float main = tone(old, hzOf(60), 0.3);
        for (int n = 24; n < 110; ++n)
            if ((n - 60) % 12 != 0) stray = std::max(stray, tone(old, hzOf(n), 0.3) * (std::abs(n - 60) < 2 ? 0.0f : 1.0f));
        check(stray < main * 0.002f, "and plays no notes that nobody pressed", juce::String(juce::Decibels::gainToDecibels(stray / main), 1) + " dB");
        float most = -200.0f, least = 200.0f;
        for (int n = 40; n < 76; ++n) { const float l = level(hold({ n }, 0.3), 0.1, 0.3); most = std::max(most, l); least = std::min(least, l); }
        check(most - least > 3.0f, "its wheels are not equally loud", juce::String(most - least, 1) + " dB");
    }

    float pitchOf(const juce::AudioBuffer<float>& b, double hz)
    {
        double best = hz; float loudest = 0.0f;
        for (double cents = -90.0; cents <= 40.0; cents += 2.0)
            if (const float t = tone(b, hz * std::exp2(cents / 1200.0), 1.0); t > loudest) { loudest = t; best = cents; }
        return static_cast<float>(best);
    }

    void wind()
    {
        const auto play = [&](float sag, float crank, std::initializer_list<int> notes)
        {
            plain();
            set(NeoOrganParams::model, 3.0f);
            set(NeoOrganParams::barrelReedLevel, 0.0f);
            set(NeoOrganParams::barrelBellowsSag, sag);
            set(NeoOrganParams::barrelCrankSpeed, crank);
            return hold(notes, 3.0);
        };
        const auto chord = { 48, 52, 55, 60, 64, 67 };
        const float steady = level(play(0.0f, 1.8f, chord), 1.0, 3.0), sagging = level(play(1.0f, 1.8f, chord), 1.0, 3.0), slow = level(play(0.35f, 0.6f, chord), 1.0, 3.0), fast = level(play(0.35f, 3.0f, chord), 1.0, 3.0);
        check(steady - sagging > 3.0f, "a big chord uses up the wind", juce::String(steady - sagging, 1) + " dB");
        check(fast - slow > 2.5f, "a slow crank can't keep up", juce::String(fast - slow, 1) + " dB");
        const float flat = pitchOf(play(1.0f, 1.8f, chord), hzOf(60)), true_ = pitchOf(play(0.0f, 1.8f, { 60 }), hzOf(60));
        check(true_ - flat > 12.0f && std::abs(true_) <= 4.0f, "and the pipes go flat", juce::String(true_, 0) + " to " + juce::String(flat, 0) + " cents");

        plain();
        set(NeoOrganParams::model, 3.0f);
        set(NeoOrganParams::barrelReedLevel, 0.0f);
        set(NeoOrganParams::barrelBellowsSag, 0.0f);
        set(NeoOrganParams::barrelTremulant, 1.0f);
        const auto b = hold({ 72 }, 6.0);
        std::vector<float> envelope;
        for (double t = 0.5; t < 5.95; t += 0.01) envelope.push_back(b.getRMSLevel(0, static_cast<int>(t * rate), static_cast<int>(0.01 * rate)));
        std::vector<float> lengths, depths;
        float high = 0.0f, low = 1.0f; int lastPeak = -1;
        for (size_t i = 5; i + 5 < envelope.size(); ++i)
        {
            low = std::min(low, envelope[i]);
            if (envelope[i] >= *std::max_element(envelope.begin() + static_cast<long>(i) - 5, envelope.begin() + static_cast<long>(i) + 6) && (lastPeak < 0 || static_cast<int>(i) - lastPeak > 8))
            {
                high = envelope[i];
                if (lastPeak >= 0) { lengths.push_back(static_cast<float>(static_cast<int>(i) - lastPeak) * 0.01f); depths.push_back(high / low); }
                lastPeak = static_cast<int>(i);
                low = 1.0f;
            }
        }
        const auto [shortest, longest] = std::minmax_element(lengths.begin(), lengths.end());
        const auto [shallow, deep] = std::minmax_element(depths.begin(), depths.end());
        check(lengths.size() > 18 && *longest > *shortest * 1.2f && *deep > *shallow * 1.08f, "the tremulant wanders in pace and depth",
              juce::String(*shortest, 2) + " to " + juce::String(*longest, 2) + " s");
    }

    template <typename Effect, typename Set>
    juce::AudioBuffer<float> through(Effect& effect, double seconds, Set change)
    {
        juce::AudioBuffer<float> b(2, static_cast<int>(seconds * rate) / 256 * 256);
        for (int i = 0; i < b.getNumSamples(); ++i)
            for (int c = 0; c < 2; ++c)
                b.setSample(c, i, 0.2f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * 220.0 * i / rate)));
        for (int i = 0; i < b.getNumSamples(); i += 256)
        {
            change(static_cast<double>(i) / rate);
            effect.process(b.getReadPointer(0, i), b.getReadPointer(1, i), b.getWritePointer(0, i), b.getWritePointer(1, i), 256);
        }
        return b;
    }

    void reverbs()
    {
        for (int mode = 0; mode < 4; ++mode)
        {
            float worst = 0.0f;
            for (int which = 0; which < 4; ++which)
            {
                NeoOrganDSP::ReverbEffect r;
                r.prepare(rate, 256);
                const auto b = through(r, 2.0, [&](double t)
                {
                    const float turn = 0.5f + 0.45f * static_cast<float>(std::sin(t * 9.0));
                    r.setMode(mode);
                    r.setParameters(which == 0 ? 0.3f + 6.0f * turn : 2.0f, which == 1 ? turn : 0.4f, which == 2 ? turn : 0.6f, which == 3 ? turn : 0.5f);
                });
                // The dry note starts with a step: the spring's own echoes of it are over after a second
                worst = std::max(worst, roughness(b, 1.0));
            }
            check(worst < 3.0e-4f, NeoOrganParams::getReverbModeNames()[mode] + ": decay, damping, size and mix turn without steps", juce::String(worst, 6));
        }

        for (int mode = 0; mode < 4; ++mode)
        {
            NeoOrganDSP::DelayEffect d;
            d.prepare(rate, 256);
            const auto b = through(d, 2.5, [&](double t)
            {
                const float turn = 0.5f + 0.4f * static_cast<float>(std::sin(t * 9.0));
                d.setMode(mode);
                d.setParameters(180.0f, turn * 0.6f, 0.6f, turn);
            });
            const float rough = roughness(b, 1.5);
            check(rough < 3.0e-4f, "Delay " + NeoOrganParams::getDelayModeNames()[mode] + " has no clicks", juce::String(rough, 6));
        }

        // A plate has no echo: what is left of a chord must not pulse at a steady pace
        NeoOrganDSP::ReverbEffect plate;
        plate.prepare(rate, 256);
        juce::AudioBuffer<float> b(2, 256 * 460);
        b.clear();
        for (int i = 0; i < 8820; ++i)
            for (double hz : { 220.0, 330.0, 440.0, 659.3 })
                for (int c = 0; c < 2; ++c)
                    b.addSample(c, i, 0.1f * std::min(1.0f, static_cast<float>(std::min(i, 8820 - i)) / 400.0f) * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * hz * i / rate)));
        for (int i = 0; i < b.getNumSamples(); i += 256)
        {
            plate.setMode(NeoOrganDSP::ReverbEffect::ChurchPlate);
            plate.setParameters(3.0f, 0.4f, 0.7f, 1.0f);
            plate.process(b.getReadPointer(0, i), b.getReadPointer(1, i), b.getWritePointer(0, i), b.getWritePointer(1, i), 256);
        }
        std::vector<double> d;
        for (int i = 10000; i < 10000 + 66000; i += 220) d.push_back(juce::Decibels::gainToDecibels(b.getRMSLevel(0, i, 880)));
        const auto n = static_cast<double>(d.size());
        double sx = 0, sy = 0, sxy = 0, sxx = 0;
        for (size_t i = 0; i < d.size(); ++i) { const auto x = static_cast<double>(i); sx += x; sy += d[i]; sxy += x * d[i]; sxx += x * x; }
        const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx), start = (sy - slope * sx) / n;
        double power = 0, repeat = 0;
        for (size_t i = 0; i < d.size(); ++i) { d[i] -= start + slope * static_cast<double>(i); power += d[i] * d[i]; }
        for (size_t lag = 14; lag < 80; ++lag)
        {
            double sum = 0;
            for (size_t i = 0; i + lag < d.size(); ++i) sum += d[i] * d[i + lag];
            repeat = std::max(repeat, sum / power * n / (n - static_cast<double>(lag)));
        }
        check(slope < 0.0 && repeat < 0.5, "Church Plate: the tail of a chord doesn't loop", juce::String(repeat, 2));

        // Turned down and up again, neither the reverb nor the delay plays what it held before
        NeoOrganDSP::ReverbEffect r;
        r.prepare(rate, 256);
        NeoOrganDSP::DelayEffect delay;
        delay.prepare(rate, 256);
        const auto left = [&](auto& effect, auto setMix)
        {
            juce::AudioBuffer<float> x(2, 256);
            float after = 0.0f;
            for (int i = 0; i < 400; ++i)
            {
                x.clear();
                if (i < 100) for (int k = 0; k < 256; ++k) for (int c = 0; c < 2; ++c) x.setSample(c, k, 0.3f * std::sin(0.03f * static_cast<float>(i * 256 + k)));
                setMix(i < 110 || i > 120 ? 0.5f : 0.0f);
                effect.process(x.getReadPointer(0), x.getReadPointer(1), x.getWritePointer(0), x.getWritePointer(1), 256);
                if (i > 120) after = std::max(after, x.getMagnitude(0, 256));
            }
            return after;
        };
        const float oldRoom = left(r, [&](float m) { r.setMode(2); r.setParameters(6.0f, 0.2f, 0.7f, m); });
        const float oldEcho = left(delay, [&](float m) { delay.setMode(1); delay.setParameters(400.0f, 0.6f, 0.6f, m); });
        check(oldRoom < 1.0e-6f && oldEcho < 1.0e-6f, "no old echoes return when reverb or delay is turned up again");
    }

    void presetList()
    {
        PresetManager manager(apvts);
        manager.initialize();
        std::vector<FactoryPresets::Preset> all;
        FactoryPresets::addNewPresets(all);
        const size_t added = all.size();
        FactoryPresets::addFirstPresets(all);
        std::set<juce::String> names, categories;
        bool known = true, described = true;
        for (const auto& p : all)
        {
            names.insert(p.name);
            categories.insert(p.category);
            described = described && p.description.isNotEmpty();
            for (const auto& [id, value] : p.values)
            {
                const auto* param = apvts.getParameter(id);
                known = known && param != nullptr && param->getNormalisableRange().getRange().getStart() <= value && value <= param->getNormalisableRange().end;
            }
        }
        check(names.size() == all.size() && known && described, juce::String(static_cast<int>(added)) + " new presets and " + juce::String(static_cast<int>(all.size() - added)) + " of the first version, in "
                                                                    + juce::String(static_cast<int>(categories.size())) + " categories, with legal values");

        juce::StringArray silent;
        float loudest = 0.0f;
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
        {
            manager.loadPreset(i);
            const bool bass = manager.getPreset(i).category.startsWith("Bass");
            const auto b = bass ? hold({ 36 }, 0.7) : hold({ 48, 55, 60 }, 0.7);
            if (b.getRMSLevel(0, 0, b.getNumSamples()) < 0.004f) silent.add(manager.getPreset(i).name);
            loudest = std::max(loudest, peak(b));
        }
        check(silent.isEmpty() && loudest < 1.0f, "every preset sounds and none clips", silent.isEmpty() ? "peak " + juce::String(loudest, 2) : silent.joinIntoString(", "));

        manager.loadPreset(1);
        check(!manager.overwriteCurrentPreset() && !manager.renamePreset(1, "X") && !manager.removePreset(1), "presets of the plugin can't be changed or removed");
        manager.saveCurrentPreset("Mine: 1", "Live");
        const int mine = manager.getCurrentPresetIndex();
        check(mine >= static_cast<int>(all.size()) && !manager.getPreset(mine).isFactory() && manager.getPreset(mine).name == "Mine: 1" && manager.exists("Mine: 1", "Live"), "your own are saved in a category of your choice");
        check(manager.renamePreset(mine, "Mine 2") && !manager.exists("Mine: 1", "Live") && manager.exists("Mine 2", "Live") && manager.getCurrentPresetName() == "Mine 2", "and can be renamed");
        manager.getPreset(manager.getCurrentPresetIndex()).file.deleteFile();
    }
};
