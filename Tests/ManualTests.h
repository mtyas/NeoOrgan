#pragma once

#include "../Source/DSP/NeoOrganSynth.h"
#include "../Source/Engine/PresetManager.h"
#include "../Source/Engine/RollPlayer.h"
#include <iostream>
#include <memory>

// Manuals, registrations, hardware drawbars, MPE, tuning, the rotary cabinet and the paper roll
struct ManualTests
{
    using M = juce::MidiMessage;
    static constexpr double rate = 44100.0;
    juce::AudioProcessorValueTreeState& apvts;
    int failed = 0;

    void check(bool ok, const juce::String& what, const juce::String& numbers = {})
    {
        failed += ok ? 0 : 1;
        std::cout << (ok ? "  - " : "  - FAILED: ") << what << (numbers.isEmpty() ? "" : " (" + numbers + ")") << std::endl;
    }

    void set(const juce::String& id, float value)
    {
        auto* p = apvts.getParameter(id);
        jassert(p != nullptr);
        p->setValueNotifyingHost(p->convertTo0to1(value));
    }
    float get(const juce::String& id) { return apvts.getRawParameterValue(id)->load(); }

    // Sine-like organs with no effects: one drawbar, 8', on every manual
    void plain()
    {
        for (auto* p : apvts.processor.getParameters()) p->setValueNotifyingHost(p->getDefaultValue());
        for (const auto& id : NeoOrganParams::getHarmonicParamIDs()) set(id, 0.0f);
        for (const auto& id : NeoOrganParams::getLowerDrawbarIDs()) set(id, 0.0f);
        set(NeoOrganParams::drawbar8, 8.0f);
        set("lower_drawbar_8", 8.0f);
        set(NeoOrganParams::pedal16, 0.0f);
        set(NeoOrganParams::pedal8, 8.0f);
        for (const auto& id : { NeoOrganParams::rotaryMix, NeoOrganParams::reverbMix, NeoOrganParams::hammondKeyClick, NeoOrganParams::hammondCrosstalk }) set(id, 0.0f);
    }

    std::unique_ptr<NeoOrganDSP::NeoOrganSynth> make()
    {
        auto s = std::make_unique<NeoOrganDSP::NeoOrganSynth>();
        s->prepare(rate, 512);
        s->renderBlock(silent(512), apvts); // reads the parameters
        return s;
    }
    juce::AudioBuffer<float>& silent(int n) { scratch.setSize(2, n, false, false, true); scratch.clear(); return scratch; }
    juce::AudioBuffer<float> scratch;

    juce::AudioBuffer<float> render(NeoOrganDSP::NeoOrganSynth& s, double seconds)
    {
        const int n = static_cast<int>(seconds * rate);
        juce::AudioBuffer<float> out(2, n);
        out.clear();
        for (int pos = 0; pos < n; pos += 512)
        {
            juce::AudioBuffer<float> part(out.getArrayOfWritePointers(), 2, pos, std::min(512, n - pos));
            s.renderBlock(part, apvts);
        }
        return out;
    }

    static float tone(const juce::AudioBuffer<float>& b, double hz, double from = 0.1)
    {
        double re = 0.0, im = 0.0;
        const int a = static_cast<int>(from * rate), n = b.getNumSamples() - a;
        for (int i = 0; i < n; ++i)
        {
            const double w = 1.0 - std::cos(2.0 * juce::MathConstants<double>::pi * i / n), t = 2.0 * juce::MathConstants<double>::pi * hz * i / rate;
            re += w * b.getSample(0, a + i) * std::cos(t);
            im += w * b.getSample(0, a + i) * std::sin(t);
        }
        return static_cast<float>(2.0 * std::sqrt(re * re + im * im) / n);
    }
    static double hzOf(int note) { return 440.0 * std::exp2((note - 69) / 12.0); }
    static float peak(const juce::AudioBuffer<float>& b) { return b.getMagnitude(0, b.getNumSamples()); }

    void run()
    {
        std::cout << "[Test 13] Testing Manuals, Registrations, Drawbar Controllers, MPE, Tunings, Cabinet and Roll..." << std::endl;
        manuals();
        registrations();
        controllers();
        expression();
        speakers();
        organs();
        roll();
        presets();
        plain();
        assert(failed == 0);
        std::cout << "-> [PASS] Manuals and console verified." << std::endl;
    }

    void manuals()
    {
        plain();
        set(NeoOrganParams::manualMode, NeoOrganParams::SplitKeyboard);
        set("lower_drawbar_8", 0.0f); set("lower_drawbar_4", 8.0f); // the lower manual sounds an octave up
        set(NeoOrganParams::pedal8, 0.0f); set(NeoOrganParams::pedal16, 8.0f); // and the pedals an octave down
        auto s = make();
        const auto play = [&](int note, int channel = 1)
        {
            s->handleMidiEvent(M::noteOn(channel, note, 1.0f), apvts);
            auto b = render(*s, 0.4);
            s->handleMidiEvent(M::noteOff(channel, note), apvts);
            render(*s, 0.1);
            return b;
        };
        const auto up = play(72), low = play(48), ped = play(35);
        check(tone(up, hzOf(72)) > 0.02f && tone(low, hzOf(60)) > 0.02f && tone(low, hzOf(48)) < 0.001f && tone(ped, hzOf(35)) < 0.001f && peak(ped) > 0.02f,
              "a split keyboard plays three manuals with their own drawbars");

        // Moving the split while a key is down must not leave it hanging
        s->handleMidiEvent(M::noteOn(1, 50, 1.0f), apvts);
        set(NeoOrganParams::splitPoint, 40.0f);
        s->handleMidiEvent(M::noteOff(1, 50), apvts);
        render(*s, 0.1);
        check(peak(render(*s, 0.1)) < 1.0e-4f, "moving the split leaves no hanging note");

        set(NeoOrganParams::manualMode, NeoOrganParams::MidiChannels);
        const auto ch1 = play(60, 1), ch2 = play(60, 2), ch3 = play(60, 3), ch9 = play(60, 9);
        check(tone(ch1, hzOf(60)) > 0.02f && tone(ch2, hzOf(72)) > 0.02f && tone(ch3, hzOf(48)) > 0.02f && tone(ch9, hzOf(60)) > 0.02f, "each manual answers to its MIDI channel, the rest play the upper one");

        // The same key on two channels is two keys; so is the sustain pedal
        s->handleMidiEvent(M::controllerEvent(2, 64, 127), apvts);
        for (int ch : { 1, 2 }) s->handleMidiEvent(M::noteOn(ch, 60, 1.0f), apvts);
        for (int ch : { 1, 2 }) s->handleMidiEvent(M::noteOff(ch, 60), apvts);
        render(*s, 0.1);
        const auto held = render(*s, 0.4);
        check(tone(held, hzOf(60)) < 0.001f && tone(held, hzOf(72)) > 0.02f, "a sustain pedal belongs to its own manual");
        s->handleMidiEvent(M::controllerEvent(2, 64, 0), apvts);
        render(*s, 0.1);
        check(peak(render(*s, 0.1)) < 1.0e-4f, "and lets go");

        set(NeoOrganParams::lowerLevel, -40.0f);
        const float quiet = tone(play(60, 2), hzOf(72));
        set(NeoOrganParams::lowerLevel, 0.0f);
        check(std::abs(quiet / tone(play(60, 2), hzOf(72)) - 0.01f) < 0.003f, "the lower manual has its own level");
        set(NeoOrganParams::lowerModel, 1.0f + NeoOrganParams::ModelVox);
        set(NeoOrganParams::voxWaveBlend, 1.0f);
        const auto vox = play(48, 2), b3 = play(48, 1);
        check(tone(vox, hzOf(60) * 3.0) > 0.002f && tone(b3, hzOf(48) * 3.0) < 0.0005f, "the lower manual can be another organ");

        // Percussion is the upper manual's
        plain();
        set(NeoOrganParams::manualMode, NeoOrganParams::MidiChannels);
        set(NeoOrganParams::hammondPercEnable, 1.0f);
        set(NeoOrganParams::hammondPercDecay, 0.0f);
        s = make();
        s->handleMidiEvent(M::noteOn(2, 60, 1.0f), apvts);
        const float lower = tone(render(*s, 0.3), hzOf(79), 0.0);
        s->handleMidiEvent(M::noteOff(2, 60), apvts); render(*s, 0.1);
        s->handleMidiEvent(M::noteOn(1, 60, 1.0f), apvts);
        const float upper = tone(render(*s, 0.3), hzOf(79), 0.0);
        check(upper > 0.003f && lower < upper * 0.05f, "percussion only sounds on the upper manual");
    }

    void registrations()
    {
        plain();
        auto s = make();
        auto& r = s->getRegistrations();
        const auto send = [&](const M& m) { s->handleMidiEvent(m, apvts); };
        set(NeoOrganParams::presetKeys, 1.0f);
        send(M::noteOn(1, 24, 1.0f)); send(M::noteOff(1, 24));
        check(get(NeoOrganParams::drawbar16) == 8.0f && get(NeoOrganParams::drawbar1) == 0.0f && r.getActive() == 0 && peak(render(*s, 0.1)) < 1.0e-5f, "a registration key sets the drawbars and makes no sound");
        set(NeoOrganParams::drawbar1, 5.0f); set("lower_drawbar_2", 3.0f); set(NeoOrganParams::pedal8, 7.0f);
        r.store(4, apvts);
        send(M::noteOn(1, 26, 1.0f));
        const bool other = get(NeoOrganParams::drawbar1) == 8.0f;
        send(M::noteOn(1, 28, 1.0f));
        check(other && std::abs(get(NeoOrganParams::drawbar1) - 5.0f) < 0.02f && std::abs(get("lower_drawbar_2") - 3.0f) < 0.02f && std::abs(get(NeoOrganParams::pedal8) - 7.0f) < 0.02f, "stored registrations hold all three manuals");
        NeoOrganDSP::Registrations copy;
        copy.fromText(r.toText());
        check(copy.describe(4) == r.describe(4) && copy.describe(4) != NeoOrganDSP::Registrations().describe(4), "and are saved", r.describe(4));
        copy.fromText("nonsense");
        check(copy.toText() == NeoOrganDSP::Registrations().toText(), "damaged data falls back to the factory set");
    }

    void controllers()
    {
        plain();
        MidiLearnManager learn;
        learn.attach(apvts);
        learn.clearAllMappings();
        juce::StringArray bars;
        for (const auto& id : NeoOrganParams::getLowerDrawbarIDs()) bars.add(id);
        learn.startLearningSequence(bars, true);
        // Each drawbar sends a stream of values on the way
        for (int d = 0; d < 9; ++d)
            for (int v = 127; v >= 0; v -= 30)
                learn.processMidiController(M::controllerEvent(1, 70 + d, v), apvts);
        int cc = 0, channel = 0;
        bool all = !learn.isLearning();
        for (int d = 0; d < 9; ++d) all = all && learn.getMappingForParam(bars[d], cc, channel) && cc == 70 + d;
        learn.processMidiController(M::controllerEvent(1, 72, 0), apvts);
        const bool out = get(bars[2]) == 8.0f;
        learn.processMidiController(M::controllerEvent(1, 72, 127), apvts);
        check(all && out && get(bars[2]) == 0.0f, "nine drawbars are learned in one go, and can run backwards");
        juce::XmlElement xml("Test");
        learn.saveToXml(xml);
        learn.clearAllMappings();
        learn.loadFromXml(xml);
        learn.processMidiController(M::controllerEvent(1, 73, 0), apvts);
        check(get(bars[3]) == 8.0f, "their direction is saved");
        learn.clearAllMappings();
    }

    void expression()
    {
        for (int model = 0; model < 5; ++model)
        {
            plain();
            set(NeoOrganParams::model, static_cast<float>(model));
            set(NeoOrganParams::barrelReedLevel, 0.0f);
            set(NeoOrganParams::voxMixtureIV, 0.0f);
            set(NeoOrganParams::mpe, 1.0f);
            auto s = make();
            s->handleMidiEvent(M::noteOn(2, 60, 1.0f), apvts);
            s->handleMidiEvent(M::noteOn(3, 67, 1.0f), apvts);
            render(*s, 0.1);
            s->handleMidiEvent(M::pitchWheel(2, 8192 + 8192 * 2 / 48), apvts);
            render(*s, 0.1);
            const auto b = render(*s, 0.6);
            const float bent = tone(b, hzOf(62)), old = tone(b, hzOf(60)), kept = tone(b, hzOf(67));
            s->handleMidiEvent(M::channelPressureChange(3, 127), apvts);
            render(*s, 0.1);
            const auto c = render(*s, 0.6);
            const float swell = tone(c, hzOf(67)) / kept;
            // The barrel organ's wind swells and sinks by itself
            check(bent > old * 8.0f && kept > old * 8.0f && swell > (model == 3 ? 1.5f : 1.95f) && swell < (model == 3 ? 2.6f : 2.05f) && std::abs(tone(c, hzOf(62)) / bent - 1.0f) < (model == 3 ? 0.3f : 0.05f),
                  "MPE bends and swells one key on organ " + juce::String(model + 1), "swell " + juce::String(swell, 2));
        }

        plain();
        set(NeoOrganParams::mpe, 1.0f);
        auto s = make();
        s->handleMidiEvent(M::noteOn(2, 60, 1.0f), apvts);
        render(*s, 0.2);
        const auto before = render(*s, 0.1);
        s->handleMidiEvent(M::pitchWheel(2, 8192 + 40), apvts);
        const auto after = render(*s, 0.05);
        float usual = 0.0f, jump = 0.0f, last = 0.0f;
        for (int i = 1; i < before.getNumSamples(); ++i) usual = std::max(usual, std::abs(before.getSample(0, i) - before.getSample(0, i - 1)));
        last = before.getSample(0, before.getNumSamples() - 1);
        for (int i = 0; i < after.getNumSamples(); ++i) { jump = std::max(jump, std::abs(after.getSample(0, i) - last)); last = after.getSample(0, i); }
        check(jump < usual * 1.25f, "a key leaves the tonewheels without a click", juce::String(jump, 5) + " against " + juce::String(usual, 5));

        for (int model = 0; model < 5; ++model)
        {
            plain();
            set(NeoOrganParams::model, static_cast<float>(model));
            set(NeoOrganParams::voxMixtureIV, 0.0f);
            auto t = make();
            t->getTuning().setScale(NoteTuning::getEqualScale(24), "Quarter tones");
            t->handleMidiEvent(M::noteOn(1, 70, 1.0f), apvts);
            const auto b = render(*t, 0.8);
            check(tone(b, 440.0 * std::exp2(1.0 / 24.0)) > tone(b, hzOf(70)) * 8.0f, "organ " + juce::String(model + 1) + " follows a quarter-tone scale");
        }
    }

    void speakers()
    {
        // Rotary: how long the rotors take, and what distance does
        NeoOrganDSP::RotarySpeaker rotary;
        std::vector<float> in(441), l(441), r(441);
        const auto reach = [&](float ramp, bool drum)
        {
            rotary.prepare(rate, 512);
            rotary.setRampTimes(ramp, ramp);
            rotary.setSpeedMode(1);
            rotary.reset();
            rotary.setSpeedMode(2);
            const float target = drum ? 0.58f + 0.95f * (5.70f - 0.58f) : 0.68f + 0.95f * (6.80f - 0.68f);
            for (int i = 1; i < 2000; ++i)
            {
                rotary.process(in.data(), in.data(), l.data(), r.data(), 441);
                if ((drum ? rotary.getDrumSpeed() : rotary.getHornSpeed()) >= target) return static_cast<float>(i) * 0.01f;
            }
            return 99.0f;
        };
        const float horn = reach(1.0f, false), drum = reach(4.5f, true);
        check(std::abs(horn - 1.0f) < 0.05f && std::abs(drum - 4.5f) < 0.1f, "the rotors take as long as set to change speed", juce::String(horn, 2) + " s and " + juce::String(drum, 2) + " s");

        const auto swing = [&](float metres)
        {
            NeoOrganDSP::RotarySpeaker rs;
            rs.setMicDistance(metres);
            rs.setDrive(0.0f); rs.setMix(1.0f); rs.setBalance(1.0f); rs.setSpeedMode(2);
            rs.prepare(rate, 512);
            float loudest = 0.0f, softest = 9.0f;
            juce::Random random(5);
            for (int i = 0; i < 100; ++i)
            {
                for (int k = 0; k < 441; ++k) in[static_cast<size_t>(k)] = 0.3f * (random.nextFloat() * 2.0f - 1.0f); // a single tone would comb-filter in the room
                rs.process(in.data(), in.data(), l.data(), r.data(), 441);
                double sum = 0.0;
                for (float v : l) sum += v * v;
                const float level = static_cast<float>(std::sqrt(sum / 441.0));
                if (i > 20) { loudest = std::max(loudest, level); softest = std::min(softest, level); }
            }
            return loudest / std::max(1.0e-6f, softest);
        };
        const float close = swing(0.15f), usual = swing(0.5f), far = swing(3.0f);
        check(close > usual * 1.3f && far < usual * 0.95f, "close microphones hear more of the horn's swing", juce::String(close, 1) + ", " + juce::String(usual, 1) + ", " + juce::String(far, 1));

        // Cabinets: finite, audible, and silent about it when off
        for (int type = 1; type <= 4; ++type)
        {
            NeoOrganDSP::Cabinet cab;
            cab.prepare(rate);
            cab.setType(type);
            const auto gainAt = [&](double hz)
            {
                juce::AudioBuffer<float> b(2, 22050);
                for (int i = 0; i < 22050; ++i) for (int ch = 0; ch < 2; ++ch) b.setSample(ch, i, 0.5f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * hz * i / rate)));
                cab.process(b.getWritePointer(0), b.getWritePointer(1), 22050);
                return tone(b, hz, 0.25) / 0.5f;
            };
            const float mid = gainAt(1000.0), top = gainAt(12000.0), bottom = gainAt(30.0);
            check(mid > 0.5f && mid < 2.0f && top < mid * 0.25f && bottom < mid * 0.4f, NeoOrganParams::getCabinetNames()[type] + " sounds like a speaker");
        }
        NeoOrganDSP::Cabinet off;
        off.prepare(rate);
        off.setType(0);
        float a[] = { 0.1f, -0.7f, 0.3f }, b[] = { 0.2f, 0.4f, -0.1f };
        off.process(a, b, 3);
        check(a[1] == -0.7f && b[2] == -0.1f, "no cabinet changes nothing");
        ampsAndSprings();
    }

    void ampsAndSprings()
    {
        // An organ-like chord of sines through each amplifier
        const auto sine = [](double hz, float level, int n)
        {
            juce::AudioBuffer<float> x(2, n);
            for (int i = 0; i < n; ++i) for (int ch = 0; ch < 2; ++ch) x.setSample(ch, i, level * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * hz * i / rate)));
            return x;
        };
        const auto through = [](int model, float drive, juce::AudioBuffer<float> x)
        {
            NeoOrganDSP::TubeDrive t;
            t.prepare(rate, 512);
            t.setModel(model);
            t.setParameters(drive, 1.0f, 0.0f, static_cast<float>(rate));
            float* const l = x.getWritePointer(0); float* const r = x.getWritePointer(1);
            t.process(l, r, l, r, 1); // off, so the change of model is immediate
            t.setParameters(drive, 1.0f, 1.0f, static_cast<float>(rate));
            t.process(l, r, l, r, x.getNumSamples());
            return x;
        };
        const auto rms = [](const juce::AudioBuffer<float>& x) { return x.getRMSLevel(0, x.getNumSamples() / 2, x.getNumSamples() / 2); };
        const auto dB = [](float x) { return 20.0f * std::log10(std::max(1.0e-9f, x)); };
        const auto chord = [&](float level) { auto x = sine(196.0, level, 22050); const auto y = sine(294.0, level, 22050), z = sine(392.0, level, 22050); for (int ch = 0; ch < 2; ++ch) { x.addFrom(ch, 0, y, ch, 0, 22050); x.addFrom(ch, 0, z, ch, 0, 22050); } return x; };
        const float organSoft = dB(rms(through(0, 0.25f, chord(0.1f)))), organLoud = dB(rms(through(0, 0.8f, chord(0.2f))));
        for (int model = 1; model <= 4; ++model)
        {
            const auto name = NeoOrganParams::getAmpNames()[model];
            const float soft = dB(rms(through(model, 0.25f, chord(0.1f)))) - organSoft, loud = dB(rms(through(model, 0.8f, chord(0.2f)))) - organLoud;
            check(std::abs(soft) < 4.0f && std::abs(loud) < 4.0f, name + " is about as loud as the organ's own preamp", juce::String(soft, 1) + " and " + juce::String(loud, 1) + " dB");
            // Overtones grow with the drive
            const auto quiet = through(model, 0.0f, sine(440.0, 0.1f, 22050)), hot = through(model, 1.0f, sine(440.0, 0.1f, 22050));
            const float clean = tone(quiet, 1320.0) / tone(quiet, 440.0), dirty = tone(hot, 1320.0) / tone(hot, 440.0);
            check(clean < 0.08f && dirty > 0.15f, name + " is clean at first and dirty when driven", "third harmonic " + juce::String(dB(clean), 0) + " and " + juce::String(dB(dirty), 0) + " dB");
            // A high note driven hard: what folds back below it must be far down
            const auto high = through(model, 0.7f, sine(4186.0, 0.2f, 44100));
            float folded = 0.0f;
            for (int h = 6; h < 22; ++h) { double f = std::fmod(4186.0 * h, rate); if (f > rate / 2) f = rate - f; if (f < 3800.0) folded = std::max(folded, tone(high, f)); }
            check(dB(folded / tone(high, 4186.0)) < -34.0f, name + " hardly folds overtones back", juce::String(dB(folded / tone(high, 4186.0)), 0) + " dB");
        }
        {
            // Changing the amplifier in the middle of a note
            NeoOrganDSP::TubeDrive t;
            t.prepare(rate, 512);
            t.setParameters(0.5f, 0.6f, 1.0f, static_cast<float>(rate));
            auto x = sine(220.0, 0.2f, 22050);
            const auto steepest = [](const juce::AudioBuffer<float>& b) { float w = 0.0f; for (int i = 1; i < b.getNumSamples(); ++i) w = std::max(w, std::abs(b.getSample(0, i) - b.getSample(0, i - 1))); return w; };
            float usual = 0.0f; // of the steadily playing amplifiers
            for (int model = 0; model <= 4; ++model) usual = std::max(usual, steepest(through(model, 0.5f, x)));
            for (int start = 0; start < 22050; start += 441)
            {
                t.setModel((start / 2205) % 5);
                t.process(x.getReadPointer(0, start), x.getReadPointer(1, start), x.getWritePointer(0, start), x.getWritePointer(1, start), std::min(441, 22050 - start));
            }
            float worst = 0.0f;
            for (int i = 1; i < 22050; ++i) worst = std::max(worst, std::abs(x.getSample(0, i) - x.getSample(0, i - 1)));
            check(worst < usual * 1.5f, "changing the amplifier doesn't click", juce::String(worst / usual, 1) + " times the steepest amplifier's own waveform");
        }
        float lengths[4] {}, starts[4] {};
        for (int tank = 0; tank < 4; ++tank)
        {
            NeoOrganDSP::ReverbEffect r;
            r.prepare(rate, 512);
            r.setMode(1);
            r.setSpringTank(tank);
            r.setParameters(3.0f, 0.3f, 0.7f, 1.0f);
            const int n = 4 * 44100;
            juce::AudioBuffer<float> x(2, n);
            x.clear();
            for (int i = 0; i < 40; ++i) for (int ch = 0; ch < 2; ++ch) x.setSample(ch, i, 0.5f);
            for (int pos = 0; pos < n; pos += 512)
                r.process(x.getReadPointer(0, pos), x.getReadPointer(1, pos), x.getWritePointer(0, pos), x.getWritePointer(1, pos), std::min(512, n - pos));
            const float top = peak(x);
            for (int i = 0; i < n; ++i) if (std::abs(x.getSample(0, i)) > top * 0.05f) { starts[tank] = static_cast<float>(i / rate); break; }
            for (int i = n; --i >= 0;) if (std::abs(x.getSample(0, i)) > top * 0.01f) { lengths[tank] = static_cast<float>(i / rate); break; }
            check(top > 0.02f && top < 1.0f && x.getMagnitude(n - 4410, 4410) < top * 0.02f, NeoOrganParams::getSpringNames()[tank] + " rings and dies away",
                  "first echo " + juce::String(starts[tank] * 1000.0f, 0) + " ms, rings " + juce::String(lengths[tank], 2) + " s, peak " + juce::String(top, 2));
        }
        check(starts[1] < starts[0] && starts[2] > starts[0] && lengths[2] > lengths[1], "a longer tank answers later and rings longer");
    }

    void organs()
    {
        plain();
        set(NeoOrganParams::model, NeoOrganParams::ModelBarrel);
        set(NeoOrganParams::barrelReedLevel, 0.0f);
        set(NeoOrganParams::barrelValveNoise, 0.0f);
        float second[3] {}, third[3] {};
        for (int type = 0; type < 3; ++type)
        {
            set(NeoOrganParams::barrelCharacter, static_cast<float>(type));
            auto s = make();
            s->handleMidiEvent(M::noteOn(1, 60, 1.0f), apvts);
            render(*s, 0.4);
            const auto x = render(*s, 1.0);
            const float one = tone(x, hzOf(60));
            second[type] = tone(x, hzOf(60) * 2.0) / one;
            third[type] = tone(x, hzOf(60) * 3.0) / one;
            check(peak(x) > 0.01f && peak(x) < 0.9f, juce::StringArray { "street organ", "church organ", "harmonium" }[type] + " sounds",
                  "overtones " + juce::String(second[type], 2) + ", " + juce::String(third[type], 2) + ", peak " + juce::String(peak(x), 2));
        }
        check(second[0] < 0.05f && second[1] > 0.15f && second[2] > second[1], "stopped pipes have no octave; open pipes and reeds do");

        plain();
        const auto wheels = [&](int note)
        {
            auto s = make();
            s->handleMidiEvent(M::noteOn(1, note, 1.0f), apvts);
            const auto x = render(*s, 2.0);
            double best = 0.0; float bestLevel = 0.0f;
            for (double cents = -4.0; cents <= 4.0; cents += 0.1)
                if (const float t = tone(x, hzOf(note) * std::exp2(cents / 1200.0)); t > bestLevel) { bestLevel = t; best = cents; }
            return best;
        };
        set(NeoOrganParams::hammondGears, 1.0f);
        // C#: 71/82 x 20 x 16 teeth is 277.07 Hz, 0.7 cents flat. A is exact.
        const double cSharp = wheels(61), a = wheels(69);
        check(std::abs(cSharp + 0.68) < 0.15 && std::abs(a) < 0.15, "gear tuning has the B3's small errors", juce::String(cSharp, 1) + " and " + juce::String(a, 1) + " cents");
        set(NeoOrganParams::hammondGears, 0.0f);
        const auto levels = [&](int note) { auto s = make(); s->handleMidiEvent(M::noteOn(1, note, 1.0f), apvts); return tone(render(*s, 0.5), hzOf(note)); };
        const auto spread = [&] { float low = 9.0f, high = 0.0f; for (int n = 60; n < 72; ++n) { const float l = levels(n); low = std::min(low, l); high = std::max(high, l); } return high / low; };
        const float fresh = spread();
        set(NeoOrganParams::hammondAge, 1.0f);
        const float worn = spread();
        check(fresh < 1.01f && worn > 1.4f && worn < 3.0f, "an old organ's wheels are uneven", juce::String(fresh, 2) + " new, " + juce::String(worn, 2) + " old");
    }

    void roll()
    {
        juce::MidiFile file;
        file.setTicksPerQuarterNote(480);
        juce::MidiMessageSequence track;
        track.addEvent(M::tempoMetaEvent(500000), 0.0); // 120 bpm
        for (int i = 0; i < 4; ++i) { track.addEvent(M::noteOn(1, 60 + i, 0.8f), i * 480.0); track.addEvent(M::noteOff(1, 60 + i), i * 480.0 + 240.0); }
        file.addTrack(track);
        juce::MemoryOutputStream stream;
        file.writeTo(stream);
        RollPlayer player;
        check(player.load(stream.getMemoryBlock(), "Test").isEmpty() && player.isLoaded(), "a MIDI file loads as a roll");
        check(player.load(juce::MemoryBlock("junk", 4), "x").isNotEmpty() && player.getName() == "Test", "a broken file is refused and the old roll stays");

        const auto run = [&](double seconds, bool play, bool loop, float speed, double startBeat)
        {
            std::vector<std::pair<double, M>> out;
            const int blocks = static_cast<int>(seconds * rate / 256.0);
            for (int i = 0; i < blocks; ++i)
            {
                juce::MidiBuffer midi;
                const double t = i * 256.0 / rate;
                player.process(midi, 256, rate, play, loop, speed, startBeat >= 0.0 ? startBeat + t * 2.0 : -1.0, 120.0);
                for (const auto m : midi) out.push_back({ t + m.samplePosition / rate, m.getMessage() });
            }
            return out;
        };
        const auto on = [](const std::vector<std::pair<double, M>>& e) { std::vector<double> t; for (const auto& [time, m] : e) if (m.isNoteOn()) t.push_back(time); return t; };
        const auto balanced = [](const std::vector<std::pair<double, M>>& e) { int n = 0; for (const auto& [time, m] : e) n += m.isNoteOn() ? 1 : -1; return n; };
        run(0.1, false, false, 1.0f, -1.0);
        const auto normal = on(run(3.0, true, false, 1.0f, -1.0));
        run(0.1, false, false, 1.0f, -1.0);
        const auto fast = on(run(3.0, true, false, 2.0f, -1.0));
        run(0.1, false, false, 1.0f, -1.0);
        check(normal.size() == 4 && std::abs(normal[3] - 1.5) < 0.001 && fast.size() == 4 && std::abs(fast[3] - 0.75) < 0.001, "the crank sets the speed");
        const auto song = run(5.0, true, true, 1.0f, 2.0);
        const auto songOn = on(song);
        check(songOn.size() >= 10 && std::abs(songOn[0]) < 0.01 && song[0].second.getNoteNumber() == 62 && std::abs(songOn[2] - 1.0) < 0.01, "in a playing DAW it follows the song and loops");
        const auto stop = run(0.05, false, true, 1.0f, -1.0);
        check(balanced(song) + balanced(stop) == 0, "stopping lets every key go");
    }

    void presets()
    {
        plain();
        auto old = apvts.copyState();
        for (const auto& id : { NeoOrganParams::manualMode, NeoOrganParams::hammondAge, NeoOrganParams::lowerLevel })
            old.removeChild(old.getChildWithProperty("id", id), nullptr);
        set(NeoOrganParams::manualMode, 2.0f); set(NeoOrganParams::hammondAge, 0.7f); set(NeoOrganParams::lowerLevel, -6.0f); set(NeoOrganParams::mpe, 1.0f);
        auto preset = old.createCopy();
        PresetManager::completeState(preset, apvts, true);
        apvts.replaceState(preset);
        check(get(NeoOrganParams::manualMode) == 2.0f && get(NeoOrganParams::hammondAge) == 0.0f && std::abs(get(NeoOrganParams::lowerLevel) + 6.0f) < 0.1f && get(NeoOrganParams::mpe) == 1.0f,
              "a preset from an older version sounds as it did and keeps your keyboards");
        auto project = old.createCopy();
        PresetManager::completeState(project, apvts, false);
        apvts.replaceState(project);
        check(get(NeoOrganParams::manualMode) == 0.0f && std::abs(get(NeoOrganParams::lowerLevel)) < 0.01f, "an older project opens with one manual");
    }
};
