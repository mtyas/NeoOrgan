#include "PluginProcessor.h"
#include "UI/NeoOrganEditor.h"

NeoOrganAudioProcessor::NeoOrganAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", NeoOrganParams::createParameterLayout()),
      presetManager(apvts)
{
    // Register parameter listener for all parameters to support Undo/Redo tracking
    for (auto* param : getParameters())
    {
        if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            apvts.addParameterListener(p->paramID, this);
        }
    }

    presetManager.initialize();
    undoHistory.reset(apvts.copyState());
}

NeoOrganAudioProcessor::~NeoOrganAudioProcessor()
{
    for (auto* param : getParameters())
    {
        if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            apvts.removeParameterListener(p->paramID, this);
        }
    }
}

const juce::String NeoOrganAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool NeoOrganAudioProcessor::acceptsMidi() const { return true; }
bool NeoOrganAudioProcessor::producesMidi() const { return false; }
bool NeoOrganAudioProcessor::isMidiEffect() const { return false; }
double NeoOrganAudioProcessor::getTailLengthSeconds() const { return 3.0; }

int NeoOrganAudioProcessor::getNumPrograms()
{
    return std::max(1, presetManager.getNumPresets());
}

int NeoOrganAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentPresetIndex();
}

void NeoOrganAudioProcessor::setCurrentProgram(int index)
{
    presetManager.loadPreset(index);
}

const juce::String NeoOrganAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < presetManager.getNumPresets())
        return presetManager.getPreset(index).name;
    return {};
}

void NeoOrganAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void NeoOrganAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.prepare(sampleRate, samplesPerBlock);
}

void NeoOrganAudioProcessor::releaseResources()
{
    synth.reset();
}

bool NeoOrganAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Must be stereo output
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void NeoOrganAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Clear output buffer
    buffer.clear();

    // 1. Process MIDI messages
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();
        // Check for MIDI learn controller mapping
        midiLearn.processMidiController(msg, apvts);
        // Process synthesizer note/controller event
        synth.handleMidiEvent(msg, apvts);
    }

    // 2. Query DAW Playhead / Transport for Tempo Sync
    NeoOrganDSP::PlayheadInfo playheadInfo;
    if (auto* playHead = getPlayHead())
    {
        if (auto posOpt = playHead->getPosition())
        {
            if (auto bpm = posOpt->getBpm())
                playheadInfo.bpm = *bpm;
            playheadInfo.isPlaying = posOpt->getIsPlaying();
            if (auto ppq = posOpt->getPpqPosition())
                playheadInfo.ppqPosition = *ppq;
        }
    }

    // 3. Synthesize audio
    synth.renderBlock(buffer, apvts, playheadInfo);

    // 3. Debounce parameter snapshots for Undo/Redo (~300ms after last parameter adjustment)
    if (parametersChangedSinceLastSnapshot.load(std::memory_order_relaxed))
    {
        juce::uint32 now = juce::Time::getMillisecondCounter();
        if (now - lastParamChangeTime > 300)
        {
            parametersChangedSinceLastSnapshot.store(false, std::memory_order_relaxed);
            juce::MessageManager::callAsync([this]() {
                if (!undoHistory.isPerforming())
                {
                    undoHistory.pushSnapshot(apvts.copyState());
                }
            });
        }
    }
}

void NeoOrganAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    juce::ignoreUnused(parameterID, newValue);
    if (!undoHistory.isPerforming())
    {
        lastParamChangeTime = juce::Time::getMillisecondCounter();
        parametersChangedSinceLastSnapshot.store(true, std::memory_order_relaxed);
    }
}

bool NeoOrganAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* NeoOrganAudioProcessor::createEditor()
{
    return new NeoOrganEditor(*this);
}

void NeoOrganAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::XmlElement xml("NeoOrganPluginState");

    // 1. APVTS state
    auto state = apvts.copyState();
    auto stateXml = state.createXml();
    if (stateXml)
    {
        stateXml->setTagName("Parameters");
        xml.addChildElement(stateXml.release());
    }

    // 2. MIDI Learn mappings
    midiLearn.saveToXml(xml);

    copyXmlToBinary(xml, destData);
}

void NeoOrganAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml && xml->hasTagName("NeoOrganPluginState"))
    {
        if (auto* paramXml = xml->getChildByName("Parameters"))
        {
            auto vt = juce::ValueTree::fromXml(*paramXml);
            if (vt.isValid())
            {
                apvts.replaceState(vt);
                undoHistory.reset(vt);
            }
        }

        midiLearn.loadFromXml(*xml);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NeoOrganAudioProcessor();
}
