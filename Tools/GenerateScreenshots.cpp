#define JUCE_MODAL_LOOPS_PERMITTED 1
#include <juce_gui_extra/juce_gui_extra.h>
#include <iostream>
#include "../Source/PluginProcessor.h"
#include "../Source/UI/NeoOrganEditor.h"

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
    neoEditor->setBounds(0, 0, width, height);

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
        for (int i = 0; i < 10; ++i)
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

    auto setModel = [&](int modelIndex) {
        if (auto* param = processor.getAPVTS().getParameter(NeoOrganParams::model))
        {
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modelIndex)));
        }
        neoEditor->parameterChanged(NeoOrganParams::model, static_cast<float>(modelIndex));
        neoEditor->repaint();
    };

    // 1. Hammond B3 - Harmonic Contour Page
    setModel(NeoOrganParams::ModelHammond);
    neoEditor->setActiveUpperPage(0);
    captureShot("neoorgan_hammond_contour.png");

    // 2. Hammond B3 - 16-LFO Matrix Page
    neoEditor->setActiveUpperPage(1);
    captureShot("neoorgan_hammond_lfo.png");

    // 3. Vox Continental
    setModel(NeoOrganParams::ModelVox);
    neoEditor->setActiveUpperPage(0);
    captureShot("neoorgan_vox.png");

    // 4. Farfisa Compact
    setModel(NeoOrganParams::ModelFarfisa);
    neoEditor->setActiveUpperPage(0);
    captureShot("neoorgan_farfisa.png");

    // 5. French Barrel Organ
    setModel(NeoOrganParams::ModelBarrel);
    neoEditor->setActiveUpperPage(0);
    captureShot("neoorgan_barrel.png");

    // 6. Neo Spectral Additive Synth
    setModel(NeoOrganParams::ModelNeoSpectral);
    neoEditor->setActiveUpperPage(0);
    captureShot("neoorgan_spectral.png");

    std::cout << "All screenshots generated successfully in docs/screenshots!" << std::endl;
    return 0;
}
