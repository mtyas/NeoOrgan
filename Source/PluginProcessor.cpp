#include "PluginProcessor.h"
#include "UI/NeoOrganEditor.h"

NeoOrganAudioProcessor::NeoOrganAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", NeoOrganParams::createParameterLayout()),
      presetManager(apvts)
{
    addListener(this);

    midiLearn.attach(apvts);
    presetManager.initialize();
    undoHistory.reset(apvts.copyState());
    startTimerHz(10);
}

NeoOrganAudioProcessor::~NeoOrganAudioProcessor()
{
    stopTimer();
    removeListener(this);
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
    return std::max(0, presetManager.getCurrentPresetIndex());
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
    blockMidi.ensureSize(16384);
}

void NeoOrganAudioProcessor::playKey(int note, float velocity)
{
    const auto scope = screenKeys.write(1);
    if (scope.blockSize1 > 0)
        screenKeyData[static_cast<size_t>(scope.startIndex1)] = { note, velocity };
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
    blockMidi.clear();
    {
        const auto scope = screenKeys.read(screenKeys.getNumReady());
        scope.forEach([this](int i)
        {
            const auto [note, velocity] = screenKeyData[static_cast<size_t>(i)];
            blockMidi.addEvent(velocity > 0.0f ? juce::MidiMessage::noteOn(1, note, velocity) : juce::MidiMessage::noteOff(1, note), 0);
        });
    }
    if (numSamples > 0)
    {
        const auto value = [this](const juce::String& id) { return apvts.getRawParameterValue(id)->load(); };
        // The crank's middle speed plays the roll as it was written
        roll.process(blockMidi, numSamples, getSampleRate(), value(NeoOrganParams::rollPlay) > 0.5f, value(NeoOrganParams::rollLoop) > 0.5f,
                     value(NeoOrganParams::barrelCrankSpeed) / 1.8f, playheadInfo.isPlaying ? std::max(0.0, playheadInfo.ppqPosition) : -1.0, playheadInfo.bpm);
    }
    blockMidi.addEvents(midiMessages, 0, -1, 0);

    synth.beginBlock(numSamples, apvts, playheadInfo);
    for (const auto metadata : blockMidi)
    {
        synth.renderKeyboard(juce::jlimit(0, numSamples, metadata.samplePosition));

        const auto msg = metadata.getMessage();
        midiLearn.processMidiController(msg, apvts);
        synth.handleMidiEvent(msg, apvts);
    }
    synth.renderKeyboard(numSamples);
    synth.finishBlock(buffer);
    for (int ch = 0; ch < juce::jmin(2, buffer.getNumChannels()); ++ch)
    {
        auto& peak = outputPeaks[static_cast<size_t>(ch)];
        peak = juce::jmax(peak.load(), buffer.getMagnitude(ch, 0, numSamples));
    }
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

void NeoOrganAudioProcessor::audioProcessorParameterChanged(juce::AudioProcessor*, int, float)
{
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
    xml.setAttribute("editorWidth", editorWidth.load());
    xml.setAttribute("preset", presetManager.getCurrentPresetName());
    xml.setAttribute("presetEdited", presetManager.isEdited());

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

    // 3. Tuning, stored registrations and the paper roll
    xml.createNewChildElement("Tuning")->setAttribute("data", synth.getTuning().toText());
    xml.createNewChildElement("Registrations")->setAttribute("levels", synth.getRegistrations().toText());
    if (roll.isLoaded())
    {
        auto* rollXml = xml.createNewChildElement("Roll");
        rollXml->setAttribute("name", roll.getName());
        rollXml->addTextElement(roll.getSource().toBase64Encoding());
    }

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
                PresetManager::completeState(vt, apvts, false);
                apvts.replaceState(vt);
                undoHistory.reset(vt);
            }
        }
        editorWidth = juce::jlimit(600, 4000, xml->getIntAttribute("editorWidth", editorWidth.load()));
        presetManager.restoreName(xml->getStringAttribute("preset"), xml->getBoolAttribute("presetEdited", true));

        midiLearn.loadFromXml(*xml);

        const auto attribute = [&xml](const char* child, const char* name)
        {
            const auto* e = xml->getChildByName(child);
            return e != nullptr ? e->getStringAttribute(name) : juce::String();
        };
        synth.getTuning().fromText(attribute("Tuning", "data"));
        synth.getRegistrations().fromText(attribute("Registrations", "levels"));
        juce::MemoryBlock rollData;
        if (const auto* rollXml = xml->getChildByName("Roll"); rollXml != nullptr && rollData.fromBase64Encoding(rollXml->getAllSubText()))
        {
            if (!roll.isLoaded() || roll.getSource() != rollData) // a roll that is playing goes on
                roll.load(rollData, rollXml->getStringAttribute("name"));
        }
        else
            roll.clear();
        abCompare.projectLoaded();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NeoOrganAudioProcessor();
}
