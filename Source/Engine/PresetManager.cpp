#include "PresetManager.h"
#include "../Common/ParameterIDs.h"
#include "NewPresets.h"
#include <algorithm>

/** Moves a file to the bin. On Linux, JUCE does so only if there is a bin, and an account that never threw anything away has none yet */
static bool moveToBin(const juce::File& file)
{
   #if JUCE_LINUX
    if (! juce::File("~/.Trash").isDirectory())
        juce::File("~/.local/share/Trash/files").createDirectory();
   #endif
    return file.moveToTrash();
}

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsToUse)
    : apvts(apvtsToUse)
{
}

static const std::vector<FactoryPresets::Preset>& factoryPresets()
{
    static const auto list = []
    {
        std::vector<FactoryPresets::Preset> all;
        FactoryPresets::addNewPresets(all);
        FactoryPresets::addFirstPresets(all);
        return all;
    }();
    return list;
}

juce::File PresetManager::getPresetsDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("NeoOrgan").getChildFile("Presets");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

void PresetManager::initialize()
{
    rescanPresets();
    // A new instance starts with this preset's sound
    restoreName(currentPresetName, false);
}

void PresetManager::openPresetsFolderInExplorer()
{
    getPresetsDirectory().startAsProcess();
}

void PresetManager::rescanPresets()
{
    const auto currentName = getCurrentPresetName();
    presets.clear();
    const auto& factory = factoryPresets();
    for (size_t i = 0; i < factory.size(); ++i)
        presets.push_back({ factory[i].name, factory[i].category, factory[i].description, {}, static_cast<int>(i) });

    std::vector<PresetInfo> own;
    for (const auto& file : getPresetsDirectory().findChildFiles(juce::File::findFiles, true, "*.neoorgan"))
    {
        const auto xml = juce::parseXML(file);
        // Earlier versions wrote the factory presets into this folder too
        if (xml == nullptr || !xml->hasTagName("NeoOrganPreset") || xml->getBoolAttribute("factory", false)) continue;
        own.push_back({ xml->getStringAttribute("name", file.getFileNameWithoutExtension()), xml->getStringAttribute("category", file.getParentDirectory().getFileName()), {}, file });
    }
    std::sort(own.begin(), own.end(), [](const PresetInfo& a, const PresetInfo& b)
    {
        const int order = a.category.compareNatural(b.category);
        return order != 0 ? order < 0 : a.name.compareNatural(b.name) < 0;
    });
    presets.insert(presets.end(), own.begin(), own.end());

    // The list has changed, but not what is loaded
    int current = -1;
    for (int i = 0; i < getNumPresets() && current < 0; ++i)
        if (presets[static_cast<size_t>(i)].name == currentName) current = i;
    setCurrent(current, currentName);

    if (onPresetsChanged)
        onPresetsChanged();
}

std::vector<float> PresetManager::soundNow() const
{
    std::vector<float> values;
    for (auto* p : apvts.processor.getParameters())
        if (const auto* param = dynamic_cast<juce::RangedAudioParameter*>(p); param != nullptr && !NeoOrganParams::getSetupIDs().contains(param->paramID))
            values.push_back(param->getValue());
    return values;
}

void PresetManager::rememberSound(bool alreadyEdited)
{
    auto now = soundNow();
    const juce::ScopedLock sl(nameLock);
    loadedSound = std::move(now);
    editedBefore = alreadyEdited;
}

bool PresetManager::isEdited() const
{
    if (editedBefore) return true;
    const auto now = soundNow();
    const juce::ScopedLock sl(nameLock);
    if (loadedSound.size() != now.size()) return false;
    for (size_t i = 0; i < now.size(); ++i)
        if (std::abs(now[i] - loadedSound[i]) > 1.0e-4f) return true;
    return false;
}

void PresetManager::restoreName(const juce::String& name, bool edited)
{
    int index = -1;
    for (int i = 0; i < getNumPresets() && name.isNotEmpty(); ++i)
        if (presets[static_cast<size_t>(i)].name == name) { index = i; break; }
    setCurrent(index, name);
    rememberSound(edited && name.isNotEmpty());
}

bool PresetManager::loadPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return false;

    if (const int factoryIndex = presets[index].factoryIndex; factoryIndex >= 0)
    {
        const auto& preset = factoryPresets()[static_cast<size_t>(factoryIndex)];
        auto sound = FactoryPresets::getBaseSound();
        for (const auto& [id, value] : preset.values) sound[id] = value;
        juce::ValueTree state("State");
        for (const auto& [id, value] : sound)
            state.appendChild({ "PARAM", { { "id", id }, { "value", value } } }, nullptr);
        applySound(state);
        setCurrent(index, preset.name);
        rememberSound();
        return true;
    }
    if (loadPresetFromFile(presets[index].file))
    {
        setCurrent(index, presets[index].name);
        rememberSound();
        return true;
    }
    return false;
}

void PresetManager::completeState(juce::ValueTree& state, juce::AudioProcessorValueTreeState& apvts, bool isPreset)
{
    const auto isLowerManual = [](const juce::String& id)
    {
        using namespace NeoOrganParams;
        const auto& bars = getLowerDrawbarIDs();
        return id == lowerModel || id == pedalModel || id == lowerVibrato || id == lowerLevel || id == pedalLevel || id == pedal16 || id == pedal8
            || std::find(bars.begin(), bars.end(), id) != bars.end();
    };

    for (auto* p : apvts.processor.getParameters())
    {
        auto* param = dynamic_cast<juce::RangedAudioParameter*>(p);
        if (param == nullptr) continue;
        auto child = state.getChildWithProperty("id", param->paramID);
        const bool isMissing = !child.isValid();
        const bool isSetup = NeoOrganParams::getSetupIDs().contains(param->paramID);
        const bool keep = isPreset && (isSetup || (isMissing && isLowerManual(param->paramID)));
        if (!isMissing && !keep) continue;

        if (isMissing)
        {
            child = juce::ValueTree("PARAM");
            child.setProperty("id", param->paramID, nullptr);
            state.appendChild(child, nullptr);
        }
        child.setProperty("value", param->convertFrom0to1(keep ? param->getValue() : param->getDefaultValue()), nullptr);
    }
}

void PresetManager::applySound(juce::ValueTree state)
{
    completeState(state, apvts, true);
    apvts.replaceState(state);
}

bool PresetManager::loadPresetFromFile(const juce::File& file, bool copyToUserFolder)
{
    if (!file.existsAsFile()) return false;

    auto xml = juce::parseXML(file);
    if (!xml || !xml->hasTagName("NeoOrganPreset"))
        return false;

    auto* stateXml = xml->getChildByName("State");
    if (stateXml)
    {
        auto vt = juce::ValueTree::fromXml(*stateXml);
        if (vt.isValid())
        {
            applySound(vt);
            setCurrent(currentPresetIndex, xml->getStringAttribute("name", file.getFileNameWithoutExtension()));
            rememberSound();

            if (copyToUserFolder)
            {
                auto dest = getPresetsDirectory().getChildFile("My Presets").getChildFile(file.getFileName());
                dest.getParentDirectory().createDirectory();
                file.copyFileTo(dest);
                rescanPresets();
            }
            return true;
        }
    }
    return false;
}

juce::File PresetManager::fileFor(const juce::String& name, const juce::String& category) const
{
    return getPresetsDirectory().getChildFile(juce::File::createLegalFileName(category.isNotEmpty() ? category : juce::String("My Presets")))
                                .getChildFile(juce::File::createLegalFileName(name) + ".neoorgan");
}

bool PresetManager::exists(const juce::String& name, const juce::String& category) const { return fileFor(name, category).existsAsFile(); }

bool PresetManager::renamePreset(int index, const juce::String& newName)
{
    if (index < 0 || index >= getNumPresets() || presets[static_cast<size_t>(index)].isFactory() || newName.trim().isEmpty()) return false;
    const auto info = presets[static_cast<size_t>(index)];
    const auto target = info.file.getSiblingFile(juce::File::createLegalFileName(newName.trim()) + ".neoorgan");
    if (target != info.file && target.existsAsFile()) return false;
    const auto xml = juce::parseXML(info.file);
    if (xml == nullptr) return false;
    xml->setAttribute("name", newName.trim());
    if (!xml->writeTo(target)) return false;
    if (target != info.file) info.file.deleteFile();
    if (index == currentPresetIndex) setCurrent(index, newName.trim());
    rescanPresets();
    return true;
}

bool PresetManager::removePreset(int index)
{
    if (index < 0 || index >= getNumPresets() || presets[static_cast<size_t>(index)].isFactory()) return false;
    if (!moveToBin(presets[static_cast<size_t>(index)].file)) return false;
    rescanPresets();
    return true;
}

bool PresetManager::saveCurrentPreset(const juce::String& presetName, const juce::String& category)
{
    const auto file = fileFor(presetName, category);
    file.getParentDirectory().createDirectory();

    juce::XmlElement root("NeoOrganPreset");
    root.setAttribute("name", presetName);
    root.setAttribute("category", category);
    root.setAttribute("factory", false);

    auto stateVt = apvts.copyState();
    auto stateXml = stateVt.createXml();
    if (stateXml)
    {
        stateXml->setTagName("State");
        root.addChildElement(stateXml.release());
    }

    if (root.writeTo(file))
    {
        rescanPresets();
        for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        {
            if (presets[i].file == file)
            {
                setCurrent(i, presetName);
                rememberSound();
                break;
            }
        }
        return true;
    }
    return false;
}

bool PresetManager::overwriteCurrentPreset()
{
    if (currentPresetIndex < 0 || currentPresetIndex >= static_cast<int>(presets.size()))
        return false;

    const auto info = presets[static_cast<size_t>(currentPresetIndex)];
    if (info.isFactory()) return false;
    const bool saved = saveCurrentPresetToFile(info.file);
    if (saved) rememberSound();
    return saved;
}

bool PresetManager::saveCurrentPresetToFile(const juce::File& file)
{
    juce::XmlElement root("NeoOrganPreset");
    root.setAttribute("name", file.getFileNameWithoutExtension());
    root.setAttribute("category", file.getParentDirectory().getFileName());
    root.setAttribute("factory", false);

    auto stateVt = apvts.copyState();
    auto stateXml = stateVt.createXml();
    if (stateXml)
    {
        stateXml->setTagName("State");
        root.addChildElement(stateXml.release());
    }

    return root.writeTo(file);
}

void PresetManager::selectPreviousPreset()
{
    if (presets.empty()) return;
    int nextIdx = (std::max(0, currentPresetIndex) - 1 + static_cast<int>(presets.size())) % static_cast<int>(presets.size());
    loadPreset(nextIdx);
}

void PresetManager::selectNextPreset()
{
    if (presets.empty()) return;
    int nextIdx = (currentPresetIndex + 1) % static_cast<int>(presets.size());
    loadPreset(nextIdx);
}

