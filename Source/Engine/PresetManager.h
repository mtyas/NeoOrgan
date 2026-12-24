#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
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
    juce::String getCurrentPresetName() const { return currentPresetName; }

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
    int currentPresetIndex = 0;
    juce::String currentPresetName = "B3 Classic Gospel";

    void createFactoryPresets();
    void createPresetFile(const juce::File& file, const juce::String& name, const juce::String& category,
                          const std::vector<std::pair<juce::String, float>>& paramValues);
};
