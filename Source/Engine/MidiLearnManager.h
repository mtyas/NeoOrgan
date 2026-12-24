#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <functional>
#include <vector>

struct MidiMapping
{
    juce::String paramID;
    int channel = 0; // 0 = Any / Omni, 1-16 = specific channel
    int cc = 0;      // 0-127
    bool reversed = false; // 127 is the lowest value, as many drawbar controllers send it
};

/**
 * Maps MIDI controllers to parameters.
 *
 * Every mapping is one atomic per parameter, so processMidiController() can run on the audio
 * thread without locking, allocating or touching the disk. Saving the default map and telling the
 * UI about changes happen in dispatchChanges(), which the processor calls from a timer.
 */
class MidiLearnManager
{
public:
    MidiLearnManager();
    ~MidiLearnManager() = default;

    /** Connects to the plugin's parameters. Call once, before audio starts. */
    void attach(juce::AudioProcessorValueTreeState& apvts);

    void startLearning(const juce::String& paramID);
    void cancelLearning();
    bool isLearning() const { return learningActive.load(std::memory_order_acquire); }
    bool isLearningParam(const juce::String& paramID) const;
    juce::String getLearningParamID() const;

    /** Learns these one after the other: each new controller that moves takes the next parameter */
    void startLearningSequence(const juce::StringArray& paramIDs, bool reversed);
    /** How many of the sequence are done, or -1 when none is being learned */
    int getSequencePosition() const;

    void setMapping(const juce::String& paramID, int cc, int channel = 0, bool reversed = false);
    void removeMappingForParam(const juce::String& paramID);
    void removeMappingForCC(int cc, int channel = 0);
    void clearAllMappings();

    bool getMappingForParam(const juce::String& paramID, int& outCC, int& outChannel) const;
    std::vector<MidiMapping> getAllMappings() const;

    // Called on audio thread or MIDI handler
    void processMidiController(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts);

    // Called on the message thread: saves and reports anything that changed since last time
    void dispatchChanges();

    void saveToXml(juce::XmlElement& xml) const;
    void loadFromXml(const juce::XmlElement& xml);

    static juce::File getDefaultMappingsFile();
    void saveDefaultMapToFile();
    void loadDefaultMapFromFile();

    std::function<void()> onMappingsChanged;

private:
    static constexpr int MAX_PARAMS = 512;
    static constexpr int UNMAPPED = -1;

    static constexpr int REVERSED = 1 << 16;
    static int pack(int cc, int channel) noexcept { return channel * 128 + cc; }
    static int ccOf(int packed) noexcept { return packed % 128; }
    static int channelOf(int packed) noexcept { return (packed & ~REVERSED) / 128; }

    int indexOf(const juce::String& paramID) const;
    void store(const juce::String& paramID, int cc, int channel, bool reversed);

    juce::AudioProcessorValueTreeState* attachedTo = nullptr;
    std::vector<juce::RangedAudioParameter*> params;
    std::array<std::atomic<int>, MAX_PARAMS> slots; // channel * 128 + cc, perhaps with REVERSED, or UNMAPPED
    std::vector<MidiMapping> pending;               // loaded before attach()

    std::atomic<bool> learningActive { false };
    std::atomic<int> learningTarget { -1 };
    std::array<std::atomic<int>, 16> sequence {};
    std::atomic<int> sequenceLength { 0 }, sequencePosition { 0 };
    std::atomic<bool> sequenceReversed { false };
    int lastLearnedCC = -1; // audio thread, while learning a sequence
    juce::String unresolvedTarget; // asked for before attach()

    std::atomic<bool> needsNotify { false };
    std::atomic<bool> needsSave { false };
};
