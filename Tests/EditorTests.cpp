#include "ABCompareTest.h"
#include "PresetBoxTest.h"
#include "WindowTest.h"

/** The parts of the plugin that need a window */
int main()
{
    const juce::ScopedJuceInitialiser_GUI init;
    int failures = testABCompare<NeoOrganAudioProcessor>();
    testPresetBox([&](bool ok, const char* what)
    {
        std::cout << (ok ? "PASS " : "FAIL ") << what << std::endl;
        failures += ok ? 0 : 1;
    });
    testWindow([&](bool ok, const char* what)
    {
        std::cout << (ok ? "PASS " : "FAIL ") << what << std::endl;
        failures += ok ? 0 : 1;
    });
    std::cout << (failures == 0 ? "NeoOrgan editor tests passed" : "NeoOrgan editor tests FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
