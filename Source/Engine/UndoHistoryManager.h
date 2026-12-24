#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <functional>

class UndoHistoryManager
{
public:
    UndoHistoryManager(int maxHistory = 50);
    ~UndoHistoryManager() = default;

    void reset(const juce::ValueTree& initialState);
    void pushSnapshot(const juce::ValueTree& state);

    bool canUndo() const;
    bool canRedo() const;

    bool undo(juce::AudioProcessorValueTreeState& apvts);
    bool redo(juce::AudioProcessorValueTreeState& apvts);

    bool isPerforming() const { return isPerformingUndoRedo; }

    std::function<void()> onHistoryChanged;

private:
    int maxHistorySteps;
    std::vector<juce::ValueTree> history;
    int currentIndex = -1;
    bool isPerformingUndoRedo = false;

    void notifyChanged();

    JUCE_DECLARE_WEAK_REFERENCEABLE(UndoHistoryManager)
};
