#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <bitset>

/**
 * Plays a MIDI file the way a barrel organ plays a punched paper roll: the crank sets the speed.
 * While the DAW plays, the roll follows the song position instead.
 */
class RollPlayer
{
public:
    /** Message thread. Returns an error message, or an empty string. */
    juce::String load(const juce::MemoryBlock& data, const juce::String& newName)
    {
        juce::MemoryInputStream in(data, false);
        juce::MidiFile file;
        if (!file.readFrom(in))
            return "This isn't a MIDI file.";
        const int ticksPerBeat = file.getTimeFormat();
        if (ticksPerBeat <= 0)
            return "This MIDI file counts time in film frames, which the roll can't play.";

        std::vector<Event> next;
        juce::MidiMessageSequence all;
        for (int t = 0; t < file.getNumTracks(); ++t)
            all.addSequence(*file.getTrack(t), 0.0);
        all.updateMatchedPairs();
        double beatEnd = 0.0;
        for (const auto* e : all)
        {
            // Drums would only rattle the pipes
            if (!e->message.isNoteOnOrOff() || e->message.getChannel() == 10) continue;
            const double beat = e->message.getTimeStamp() / ticksPerBeat;
            next.push_back({ beat, 0.0, static_cast<juce::uint8>(e->message.getNoteNumber()), e->message.isNoteOn() ? e->message.getVelocity() : static_cast<juce::uint8>(0) });
            beatEnd = std::max(beatEnd, beat);
        }
        if (next.empty())
            return "This MIDI file has no notes.";

        file.convertTimestampTicksToSeconds();
        juce::MidiMessageSequence timed;
        for (int t = 0; t < file.getNumTracks(); ++t)
            timed.addSequence(*file.getTrack(t), 0.0);
        size_t i = 0;
        double secondEnd = 0.0;
        for (const auto* e : timed)
            if (e->message.isNoteOnOrOff() && e->message.getChannel() != 10 && i < next.size())
                secondEnd = std::max(secondEnd, next[i++].second = e->message.getTimeStamp());

        {
            const juce::SpinLock::ScopedLockType sl(lock);
            events.swap(next);
            lengthBeats = std::ceil(beatEnd / 4.0 - 0.001) * 4.0;
            lengthSeconds = secondEnd + 0.5;
            position = 0.0;
            index = 0;
        }
        source = data;
        name = newName;
        return {};
    }

    void clear()
    {
        std::vector<Event> none;
        {
            const juce::SpinLock::ScopedLockType sl(lock);
            events.swap(none);
        }
        source.reset();
        name.clear();
    }

    const juce::String& getName() const noexcept { return name; }
    bool isLoaded() const noexcept { return source.getSize() > 0; }
    const juce::MemoryBlock& getSource() const noexcept { return source; }
    float getProgress() const noexcept { return progress.load(); }

    /** Audio thread: adds this block's notes. hostBeat below zero means the DAW is stopped. */
    void process(juce::MidiBuffer& midi, int numSamples, double sampleRate, bool play, bool loop, float speed, double hostBeat, double bpm)
    {
        const juce::SpinLock::ScopedTryLockType sl(lock);
        if (!sl.isLocked()) return;

        if (!play || events.empty())
        {
            releaseAll(midi, 0);
            position = 0.0;
            index = 0;
            wasFollowing = false;
            progress.store(0.0f);
            return;
        }

        const bool follow = hostBeat >= 0.0;
        const double length = follow ? lengthBeats : lengthSeconds;
        const double perSample = follow ? bpm / 60.0 / sampleRate : speed / sampleRate;
        const auto timeOf = [follow](const Event& e) { return follow ? e.beat : e.second; };

        if (follow != wasFollowing)
        {
            releaseAll(midi, 0);
            wasFollowing = follow;
            if (!follow) { position = 0.0; index = 0; }
            else seek(loop ? std::fmod(hostBeat, length) : hostBeat, follow);
        }
        else if (follow)
        {
            const double wanted = loop ? std::fmod(hostBeat, length) : hostBeat;
            const double off = std::abs(wanted - position);
            if (off > 0.02 && std::abs(off - length) > 0.02) // the song position jumped
            {
                releaseAll(midi, 0);
                seek(wanted, follow);
            }
            else if (off <= 0.02)
                position = wanted;
        }

        double done = 0.0;
        for (;;)
        {
            const double end = position + (numSamples - done) * perSample;
            while (index < events.size() && timeOf(events[index]) < std::min(end, length))
            {
                const auto& e = events[index++];
                const int sample = juce::jlimit(0, numSamples - 1, static_cast<int>(done + (timeOf(e) - position) / perSample));
                if (e.velocity > 0) midi.addEvent(juce::MidiMessage::noteOn(1, e.note, e.velocity), sample);
                else midi.addEvent(juce::MidiMessage::noteOff(1, e.note), sample);
                held.set(e.note, e.velocity > 0);
            }
            if (end < length || length <= 0.0) { position = end; break; }

            const double used = std::max(0.0, (length - position) / perSample);
            releaseAll(midi, juce::jlimit(0, numSamples - 1, static_cast<int>(done + used)));
            if (!loop) { position = end; break; }
            done += used;
            position = 0.0;
            index = 0;
            if (done >= numSamples) break;
        }
        progress.store(static_cast<float>(juce::jlimit(0.0, 1.0, position / length)));
    }

private:
    struct Event
    {
        double beat = 0.0, second = 0.0;
        juce::uint8 note = 0, velocity = 0;
    };

    void seek(double to, bool beats)
    {
        position = to;
        index = 0;
        while (index < events.size() && (beats ? events[index].beat : events[index].second) < to - 1.0e-9) ++index;
    }

    void releaseAll(juce::MidiBuffer& midi, int sample)
    {
        if (held.none()) return;
        for (size_t n = 0; n < held.size(); ++n)
            if (held[n])
                midi.addEvent(juce::MidiMessage::noteOff(1, static_cast<int>(n)), sample);
        held.reset();
    }

    juce::SpinLock lock;
    std::vector<Event> events;
    double lengthBeats = 0.0, lengthSeconds = 0.0, position = 0.0;
    size_t index = 0;
    bool wasFollowing = false;
    std::bitset<128> held;
    std::atomic<float> progress { 0.0f };

    // Message thread
    juce::MemoryBlock source;
    juce::String name;
};
