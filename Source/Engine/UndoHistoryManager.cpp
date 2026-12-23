#include "UndoHistoryManager.h"

UndoHistoryManager::UndoHistoryManager(int maxHistory)
    : maxHistorySteps(maxHistory)
{
}

void UndoHistoryManager::reset(const juce::ValueTree& initialState)
{
    history.clear();
    if (initialState.isValid())
    {
        history.push_back(initialState.createCopy());
        currentIndex = 0;
    }
    else
    {
        currentIndex = -1;
    }
    notifyChanged();
}

void UndoHistoryManager::pushSnapshot(const juce::ValueTree& state)
{
    if (isPerformingUndoRedo || !state.isValid())
        return;

    // Check if the state actually changed compared to current top
    if (currentIndex >= 0 && currentIndex < static_cast<int>(history.size()))
    {
        if (history[currentIndex].isEquivalentTo(state))
            return;
    }

    // Discard redo forward history
    if (currentIndex + 1 < static_cast<int>(history.size()))
    {
        history.erase(history.begin() + (currentIndex + 1), history.end());
    }

    history.push_back(state.createCopy());
    currentIndex = static_cast<int>(history.size()) - 1;

    // Trim older history if exceeds max
    if (static_cast<int>(history.size()) > maxHistorySteps)
    {
        history.erase(history.begin());
        currentIndex--;
    }

    notifyChanged();
}

bool UndoHistoryManager::canUndo() const
{
    return currentIndex > 0 && !history.empty();
}

bool UndoHistoryManager::canRedo() const
{
    return currentIndex >= 0 && currentIndex + 1 < static_cast<int>(history.size());
}

bool UndoHistoryManager::undo(juce::AudioProcessorValueTreeState& apvts)
{
    if (!canUndo()) return false;

    isPerformingUndoRedo = true;
    currentIndex--;
    apvts.replaceState(history[currentIndex].createCopy());
    isPerformingUndoRedo = false;

    notifyChanged();
    return true;
}

bool UndoHistoryManager::redo(juce::AudioProcessorValueTreeState& apvts)
{
    if (!canRedo()) return false;

    isPerformingUndoRedo = true;
    currentIndex++;
    apvts.replaceState(history[currentIndex].createCopy());
    isPerformingUndoRedo = false;

    notifyChanged();
    return true;
}

void UndoHistoryManager::notifyChanged()
{
    if (onHistoryChanged)
    {
        juce::MessageManager::callAsync([weak = juce::WeakReference<UndoHistoryManager>(this)]() {
            if (weak != nullptr && weak->onHistoryChanged) weak->onHistoryChanged();
        });
    }
}
