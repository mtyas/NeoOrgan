#define JUCE_MODAL_LOOPS_PERMITTED 1
#include <juce_gui_extra/juce_gui_extra.h>
#include <iostream>
#include "../Source/PluginProcessor.h"
#include "../Source/UI/NeoOrganEditor.h"
#include "../Source/UI/PresetBox.h"

int main(int argc, char* argv[])
{
    juce::ignoreUnused(argc, argv);
    juce::ScopedJuceInitialiser_GUI guiInit;

    std::cout << "Rendering NeoOrgan screenshots..." << std::endl;

    NeoOrganAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorIfNeeded());
    if (!editor)
    {
        std::cerr << "Failed to create editor!" << std::endl;
        return 1;
    }

    auto* neoEditor = dynamic_cast<NeoOrganEditor*>(editor.get());
    if (!neoEditor)
    {
        std::cerr << "Failed to cast to NeoOrganEditor!" << std::endl;
        return 1;
    }

    const int width = 1260;
    const int height = 780;
    neoEditor->setVisible(true);
    neoEditor->setBounds(-4000, 0, width, height);
    neoEditor->addToDesktop(juce::ComponentPeer::windowIgnoresMouseClicks | juce::ComponentPeer::windowIsTemporary); // the drawbars only follow while the window shows

    // Pump message queue to ensure components are positioned and updated
    for (int i = 0; i < 20; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(10);

    juce::File screenshotDir = juce::File::getCurrentWorkingDirectory().getChildFile("docs/screenshots");
    screenshotDir.createDirectory();

    std::cout << "Editor bounds: " << neoEditor->getBounds().toString() << " visible=" << neoEditor->isVisible() << std::endl;
    for (int i = 0; i < neoEditor->getNumChildComponents(); ++i)
    {
        auto* c = neoEditor->getChildComponent(i);
        std::cout << "  Child " << i << ": " << typeid(*c).name() << " bounds=" << c->getBounds().toString() << " visible=" << c->isVisible() << std::endl;
    }

    auto captureShot = [&](const juce::String& filename) {
        for (int i = 0; i < 40; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil(10);

        auto img = neoEditor->createComponentSnapshot(neoEditor->getLocalBounds(), false, 1.0f);
        std::cout << "  Snapshot " << filename << " (" << img.getWidth() << "x" << img.getHeight() << ")" << std::endl;

        juce::File outFile = screenshotDir.getChildFile(filename);
        outFile.deleteFile();
        {
            juce::FileOutputStream fos(outFile);
            if (fos.openedOk())
            {
                juce::PNGImageFormat png;
                png.writeImageToStream(img, fos);
            }
        }
        std::cout << "  - Generated: " << outFile.getFullPathName() << " (" << outFile.getSize() << " bytes)" << std::endl;
    };

    auto load = [&](const juce::String& name, int page) {
        auto& presets = processor.getPresetManager();
        for (int i = 0; i < presets.getNumPresets(); ++i)
            if (presets.getPreset(i).name == name) presets.loadPreset(i);
        neoEditor->setActiveUpperPage(page);
        neoEditor->repaint();
    };

    load("First Three Out", 0);
    captureShot("neoorgan_hammond_contour.png");
    load("Partial Sequencer", 1);
    captureShot("neoorgan_hammond_lfo.png");
    load("Garage Reeds", 0);
    captureShot("neoorgan_vox.png");
    load("Repeat Offender", 0);
    captureShot("neoorgan_farfisa.png");
    load("Corner Barrel", 0);
    captureShot("neoorgan_barrel.png");
    load("Slow Vowels", 0);
    captureShot("neoorgan_spectral.png");

    // The preset browser
    std::function<PresetBox*(juce::Component&)> findBox = [&](juce::Component& c) -> PresetBox* {
        if (auto* box = dynamic_cast<PresetBox*>(&c)) return box;
        for (auto* child : c.getChildren())
            if (auto* box = findBox(*child)) return box;
        return nullptr;
    };
    if (auto* box = findBox(*neoEditor)) box->showPopup();
    captureShot("neoorgan_presets.png");

    std::cout << "All screenshots generated successfully in docs/screenshots!" << std::endl;
    return 0;
}
