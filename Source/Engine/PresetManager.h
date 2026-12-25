#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <vector>
#include <functional>

struct PresetInfo
{
    juce::String name;
    juce::String category;
    juce::File file;
    bool isFactory = false;
};

class PresetManager
{
public:
    PresetManager(juce::AudioProcessorValueTreeState& apvtsToUse);
    ~PresetManager() = default;

    void initialize();
    void rescanPresets();

    int getNumPresets() const { return static_cast<int>(presets.size()); }
    const PresetInfo& getPreset(int index) const { return presets[index]; }
    int getCurrentPresetIndex() const { return currentPresetIndex; }
    juce::String getCurrentPresetName() const { const juce::ScopedLock sl(nameLock); return currentPresetName; }
    /** Has the sound been changed since the preset was loaded or saved? */
    bool isEdited() const;
    /** For projects: which preset the sound came from. No name: a project from before this was kept. */
    void restoreName(const juce::String& name, bool edited);

    bool loadPreset(int index);
    /** Files from older versions lack the newer parameters, which would otherwise keep whatever they are now.
        A preset (not a project) also leaves the player's keyboard setup alone, and the lower manual and pedals if it doesn't know them. */
    static void completeState(juce::ValueTree& state, juce::AudioProcessorValueTreeState& apvts, bool isPreset);

    bool loadPresetFromFile(const juce::File& file, bool copyToUserFolder = false);
    bool saveCurrentPreset(const juce::String& presetName, const juce::String& category = "User");
    bool overwriteCurrentPreset();
    bool saveCurrentPresetToFile(const juce::File& file);

    void selectPreviousPreset();
    void selectNextPreset();

    juce::File getPresetsDirectory() const;
    void openPresetsFolderInExplorer();
    void restoreFactoryPresets();

    std::function<void()> onPresetsChanged;

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<PresetInfo> presets;
    juce::CriticalSection nameLock; // hosts save and load projects from other threads
    int currentPresetIndex = 0;
    void setCurrent(int index, const juce::String& name) { const juce::ScopedLock sl(nameLock); currentPresetIndex = index; currentPresetName = name; }
    juce::String currentPresetName = "B3 Classic Gospel";

    std::vector<float> soundNow() const;
    void rememberSound(bool alreadyEdited = false);
    std::vector<float> loadedSound;
    std::atomic<bool> editedBefore { false };

    void createFactoryPresets();
    void createPresetFile(const juce::File& file, const juce::String& name, const juce::String& category,
                          const std::vector<std::pair<juce::String, float>>& paramValues);
};
