#include "ABCompareTest.h"
#include "PluginProcessor.h"

/** The parts of the plugin that need a window */
int main()
{
    const juce::ScopedJuceInitialiser_GUI init;
    const int failures = testABCompare<NeoOrganAudioProcessor>();
    std::cout << (failures == 0 ? "NeoOrgan editor tests passed" : "NeoOrgan editor tests FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
