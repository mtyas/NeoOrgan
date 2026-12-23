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

    midiLearn.attach(apvts);
    presetManager.initialize();
    undoHistory.reset(apvts.copyState());
    startTimerHz(10);
}

NeoOrganAudioProcessor::~NeoOrganAudioProcessor()
{
    stopTimer();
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
double NeoOrganAudioProcessor::getTailLengthSeconds() const
{
    // The reverb's decay, plus the delay repeating down to -60 dB
    const auto value = [this](const juce::String& id) { return static_cast<double>(apvts.getRawParameterValue(id)->load()); };
    double tail = 0.5;
    if (value(NeoOrganParams::reverbMix) > 0.001)
        tail += value(NeoOrganParams::reverbDecay);
    if (value(NeoOrganParams::delayMix) > 0.001)
    {
        const double feedback = juce::jlimit(0.001, 0.95, value(NeoOrganParams::delayFeedback));
        tail += juce::jmin(20.0, value(NeoOrganParams::delayTimeMs) * 0.001 * (1.0 + std::log(0.001) / std::log(feedback)));
    }
    return tail;
}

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

    // 1. Query DAW Playhead / Transport for Tempo Sync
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

    // 2. Synthesize audio, stopping at each MIDI event so notes start on their exact sample
    const int numSamples = buffer.getNumSamples();
    synth.beginBlock(numSamples, apvts, playheadInfo);
    for (const auto metadata : midiMessages)
    {
        synth.renderKeyboard(juce::jlimit(0, numSamples, metadata.samplePosition));

        const auto msg = metadata.getMessage();
        midiLearn.processMidiController(msg, apvts);
        synth.handleMidiEvent(msg, apvts);
    }
    synth.renderKeyboard(numSamples);
    synth.finishBlock(buffer);
}

void NeoOrganAudioProcessor::timerCallback()
{
    midiLearn.dispatchChanges();

    // Take one undo snapshot ~300 ms after the last parameter adjustment
    if (parametersChangedSinceLastSnapshot.load() && juce::Time::getMillisecondCounter() - lastParamChangeTime.load() > 300)
    {
        parametersChangedSinceLastSnapshot.store(false);
        if (!undoHistory.isPerforming())
            undoHistory.pushSnapshot(apvts.copyState());
    }
}

void NeoOrganAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    juce::ignoreUnused(parameterID, newValue);
    if (!undoHistory.isPerforming())
    {
        lastParamChangeTime.store(juce::Time::getMillisecondCounter());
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
