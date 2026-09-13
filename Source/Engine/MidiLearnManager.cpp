#include "MidiLearnManager.h"

MidiLearnManager::MidiLearnManager()
{
    loadDefaultMapFromFile();
}

void MidiLearnManager::startLearning(const juce::String& paramID)
{
    const juce::ScopedLock sl(lock);
    learningTargetParam = paramID;
    learningActive.store(true, std::memory_order_release);
    notifyChanged();
}

void MidiLearnManager::cancelLearning()
{
    const juce::ScopedLock sl(lock);
    learningActive.store(false, std::memory_order_release);
    learningTargetParam = "";
    notifyChanged();
}

bool MidiLearnManager::isLearningParam(const juce::String& paramID) const
{
    if (!learningActive.load(std::memory_order_acquire)) return false;
    const juce::ScopedLock sl(lock);
    return learningTargetParam == paramID;
}

juce::String MidiLearnManager::getLearningParamID() const
{
    const juce::ScopedLock sl(lock);
    return learningTargetParam;
}

void MidiLearnManager::setMapping(const juce::String& paramID, int cc, int channel)
{
    const juce::ScopedLock sl(lock);
    // Remove existing mapping for this param
    mappings.erase(std::remove_if(mappings.begin(), mappings.end(),
        [&](const MidiMapping& m) { return m.paramID == paramID; }), mappings.end());

    mappings.push_back({ paramID, channel, cc });
    notifyChanged();
}

void MidiLearnManager::removeMappingForParam(const juce::String& paramID)
{
    const juce::ScopedLock sl(lock);
    mappings.erase(std::remove_if(mappings.begin(), mappings.end(),
        [&](const MidiMapping& m) { return m.paramID == paramID; }), mappings.end());
    notifyChanged();
}

void MidiLearnManager::removeMappingForCC(int cc, int channel)
{
    const juce::ScopedLock sl(lock);
    mappings.erase(std::remove_if(mappings.begin(), mappings.end(),
        [&](const MidiMapping& m) {
            return m.cc == cc && (channel == 0 || m.channel == 0 || m.channel == channel);
        }), mappings.end());
    notifyChanged();
}

void MidiLearnManager::clearAllMappings()
{
    const juce::ScopedLock sl(lock);
    mappings.clear();
    notifyChanged();
}

bool MidiLearnManager::getMappingForParam(const juce::String& paramID, int& outCC, int& outChannel) const
{
    const juce::ScopedLock sl(lock);
    for (const auto& m : mappings)
    {
        if (m.paramID == paramID)
        {
            outCC = m.cc;
            outChannel = m.channel;
            return true;
        }
    }
    return false;
}

std::vector<MidiMapping> MidiLearnManager::getAllMappings() const
{
    const juce::ScopedLock sl(lock);
    return mappings;
}

void MidiLearnManager::processMidiController(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
{
    if (!msg.isController()) return;

    int cc = msg.getControllerNumber();
    int channel = msg.getChannel();
    int val = msg.getControllerValue();
    float normalizedVal = static_cast<float>(val) / 127.0f;

    // Check if learning mode is active
    if (learningActive.load(std::memory_order_acquire))
    {
        const juce::ScopedLock sl(lock);
        if (learningTargetParam.isNotEmpty())
        {
            // Assign learned mapping
            mappings.erase(std::remove_if(mappings.begin(), mappings.end(),
                [&](const MidiMapping& m) { return m.paramID == learningTargetParam; }), mappings.end());
            mappings.push_back({ learningTargetParam, 0, cc }); // 0 = omni
            learningActive.store(false, std::memory_order_release);
            learningTargetParam = "";
            saveDefaultMapToFile();
            notifyChanged();
        }
    }

    // Apply mappings to APVTS parameters
    const juce::ScopedLock sl(lock);
    for (const auto& m : mappings)
    {
        if (m.cc == cc && (m.channel == 0 || m.channel == channel))
        {
            if (auto* param = apvts.getParameter(m.paramID))
            {
                // Immediate update for DSP audio thread
                param->setValue(normalizedVal);

                // Scheduled update on Message Thread for DAW automation and GUI attachment repaints
                juce::MessageManager::callAsync([param, normalizedVal]() {
                    param->setValueNotifyingHost(normalizedVal);
                });
            }
        }
    }
}

void MidiLearnManager::saveToXml(juce::XmlElement& xml) const
{
    const juce::ScopedLock sl(lock);
    auto* root = xml.createNewChildElement("MidiMappings");
    for (const auto& m : mappings)
    {
        auto* child = root->createNewChildElement("Mapping");
        child->setAttribute("paramID", m.paramID);
        child->setAttribute("channel", m.channel);
        child->setAttribute("cc", m.cc);
    }
}

void MidiLearnManager::loadFromXml(const juce::XmlElement& xml)
{
    const juce::ScopedLock sl(lock);
    mappings.clear();
    auto* root = xml.getChildByName("MidiMappings");
    if (!root) return;

    for (auto* child : root->getChildIterator())
    {
        if (child->hasTagName("Mapping"))
        {
            MidiMapping m;
            m.paramID = child->getStringAttribute("paramID");
            m.channel = child->getIntAttribute("channel", 0);
            m.cc = child->getIntAttribute("cc", 0);
            if (m.paramID.isNotEmpty())
            {
                mappings.push_back(m);
            }
        }
    }
    notifyChanged();
}

juce::File MidiLearnManager::getDefaultMappingsFile()
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("NeoOrgan");
    dir.createDirectory();
    return dir.getChildFile("midilearn.xml");
}

void MidiLearnManager::saveDefaultMapToFile()
{
    juce::XmlElement xml("NeoOrganMidiSettings");
    saveToXml(xml);
    xml.writeTo(getDefaultMappingsFile());
}

void MidiLearnManager::loadDefaultMapFromFile()
{
    auto file = getDefaultMappingsFile();
    if (file.existsAsFile())
    {
        auto xml = juce::parseXML(file);
        if (xml)
        {
            loadFromXml(*xml);
        }
    }
}

void MidiLearnManager::notifyChanged()
{
    if (onMappingsChanged)
    {
        juce::MessageManager::callAsync([this]() {
            if (onMappingsChanged) onMappingsChanged();
        });
    }
}
