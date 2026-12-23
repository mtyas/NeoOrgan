#include "MidiLearnManager.h"

MidiLearnManager::MidiLearnManager()
{
    for (auto& slot : slots)
        slot.store(UNMAPPED);
    loadDefaultMapFromFile();
}

void MidiLearnManager::attach(juce::AudioProcessorValueTreeState& apvts)
{
    if (attachedTo == &apvts) return;

    attachedTo = &apvts;
    params.clear();
    for (auto* p : apvts.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
            if (params.size() < static_cast<size_t>(MAX_PARAMS))
                params.push_back(ranged);

    const auto waiting = std::exchange(pending, {});
    for (const auto& m : waiting)
        store(m.paramID, m.cc, m.channel);

    if (unresolvedTarget.isNotEmpty())
    {
        learningTarget.store(indexOf(unresolvedTarget));
        unresolvedTarget.clear();
    }
}

int MidiLearnManager::indexOf(const juce::String& paramID) const
{
    for (size_t i = 0; i < params.size(); ++i)
        if (params[i]->paramID == paramID)
            return static_cast<int>(i);
    return -1;
}

void MidiLearnManager::store(const juce::String& paramID, int cc, int channel)
{
    if (paramID.isEmpty() || cc < 0 || cc > 127 || channel < 0 || channel > 16) return;

    if (attachedTo == nullptr)
    {
        pending.push_back({ paramID, channel, cc });
        return;
    }

    if (const int index = indexOf(paramID); index >= 0)
        slots[static_cast<size_t>(index)].store(pack(cc, channel));
}

void MidiLearnManager::startLearning(const juce::String& paramID)
{
    learningTarget.store(indexOf(paramID));
    unresolvedTarget = (attachedTo == nullptr) ? paramID : juce::String();
    learningActive.store(true, std::memory_order_release);
    needsNotify.store(true);
}

void MidiLearnManager::cancelLearning()
{
    learningActive.store(false, std::memory_order_release);
    learningTarget.store(-1);
    unresolvedTarget.clear();
    needsNotify.store(true);
}

bool MidiLearnManager::isLearningParam(const juce::String& paramID) const
{
    return learningActive.load(std::memory_order_acquire) && paramID.isNotEmpty() && getLearningParamID() == paramID;
}

juce::String MidiLearnManager::getLearningParamID() const
{
    const int target = learningTarget.load();
    return target >= 0 ? params[static_cast<size_t>(target)]->paramID : unresolvedTarget;
}

void MidiLearnManager::setMapping(const juce::String& paramID, int cc, int channel)
{
    store(paramID, cc, channel);
    needsNotify.store(true);
    needsSave.store(true);
}

void MidiLearnManager::removeMappingForParam(const juce::String& paramID)
{
    if (const int index = indexOf(paramID); index >= 0)
        slots[static_cast<size_t>(index)].store(UNMAPPED);
    std::erase_if(pending, [&](const MidiMapping& m) { return m.paramID == paramID; });
    needsNotify.store(true);
    needsSave.store(true);
}

void MidiLearnManager::removeMappingForCC(int cc, int channel)
{
    const auto matches = [cc, channel](int mappedCC, int mappedChannel)
    {
        return mappedCC == cc && (channel == 0 || mappedChannel == 0 || mappedChannel == channel);
    };

    for (auto& slot : slots)
        if (const int packed = slot.load(); packed != UNMAPPED && matches(packed % 128, packed / 128))
            slot.store(UNMAPPED);
    std::erase_if(pending, [&](const MidiMapping& m) { return matches(m.cc, m.channel); });
    needsNotify.store(true);
    needsSave.store(true);
}

void MidiLearnManager::clearAllMappings()
{
    for (auto& slot : slots)
        slot.store(UNMAPPED);
    pending.clear();
    needsNotify.store(true);
    needsSave.store(true);
}

bool MidiLearnManager::getMappingForParam(const juce::String& paramID, int& outCC, int& outChannel) const
{
    for (const auto& m : getAllMappings())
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
    auto result = pending;
    for (size_t i = 0; i < params.size(); ++i)
        if (const int packed = slots[i].load(); packed != UNMAPPED)
            result.push_back({ params[i]->paramID, packed / 128, packed % 128 });
    return result;
}

void MidiLearnManager::processMidiController(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
{
    if (!msg.isController()) return;

    // Already done in the plugin; only unit tests get here without attaching first
    if (attachedTo != &apvts) attach(apvts);

    const int cc = msg.getControllerNumber();

    // Channel mode messages (all notes off, all sound off, ...) are never mapped
    if (cc >= 120) return;

    if (learningActive.load(std::memory_order_acquire))
    {
        const int target = learningTarget.load();
        if (target >= 0)
        {
            slots[static_cast<size_t>(target)].store(pack(cc, 0)); // 0 = omni
            learningTarget.store(-1);
            learningActive.store(false, std::memory_order_release);
            needsSave.store(true);
            needsNotify.store(true);
        }
    }

    const int omni = pack(cc, 0);
    const int onChannel = pack(cc, msg.getChannel());
    const float value = static_cast<float>(msg.getControllerValue()) / 127.0f;

    for (size_t i = 0; i < params.size(); ++i)
    {
        const int packed = slots[i].load(std::memory_order_relaxed);
        if (packed == omni || packed == onChannel)
            params[i]->setValueNotifyingHost(value);
    }
}

void MidiLearnManager::dispatchChanges()
{
    if (needsSave.exchange(false))
        saveDefaultMapToFile();
    if (needsNotify.exchange(false) && onMappingsChanged)
        onMappingsChanged();
}

void MidiLearnManager::saveToXml(juce::XmlElement& xml) const
{
    auto* root = xml.createNewChildElement("MidiMappings");
    for (const auto& m : getAllMappings())
    {
        auto* child = root->createNewChildElement("Mapping");
        child->setAttribute("paramID", m.paramID);
        child->setAttribute("channel", m.channel);
        child->setAttribute("cc", m.cc);
    }
}

void MidiLearnManager::loadFromXml(const juce::XmlElement& xml)
{
    for (auto& slot : slots)
        slot.store(UNMAPPED);
    pending.clear();
    needsNotify.store(true);

    if (auto* root = xml.getChildByName("MidiMappings"))
        for (auto* child : root->getChildWithTagNameIterator("Mapping"))
            store(child->getStringAttribute("paramID"), child->getIntAttribute("cc", 0), child->getIntAttribute("channel", 0));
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
        if (auto xml = juce::parseXML(file))
            loadFromXml(*xml);
}
