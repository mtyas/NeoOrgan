#include "PresetManager.h"
#include "../Common/ParameterIDs.h"
#include "../DSP/Effects/ReverbEffect.h"
#include "../DSP/Effects/DelayEffect.h"
#include <algorithm>
#include <map>

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsToUse)
    : apvts(apvtsToUse)
{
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
    createFactoryPresets();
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
    presets.clear();
    auto dir = getPresetsDirectory();
    auto files = dir.findChildFiles(juce::File::findFiles, true, "*.neoorgan");

    for (const auto& file : files)
    {
        auto xml = juce::parseXML(file);
        if (xml && xml->hasTagName("NeoOrganPreset"))
        {
            PresetInfo info;
            info.name = xml->getStringAttribute("name", file.getFileNameWithoutExtension());
            info.category = xml->getStringAttribute("category", file.getParentDirectory().getFileName());
            info.file = file;
            info.isFactory = xml->getBoolAttribute("factory", false);
            presets.push_back(info);
        }
    }

    // Sort: Category first, then Name
    std::sort(presets.begin(), presets.end(), [](const PresetInfo& a, const PresetInfo& b) {
        if (a.category != b.category)
            return a.category < b.category;
        return a.name < b.name;
    });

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
            completeState(vt, apvts, true);
            apvts.replaceState(vt);
            setCurrent(currentPresetIndex, xml->getStringAttribute("name", file.getFileNameWithoutExtension()));
            rememberSound();

            if (copyToUserFolder)
            {
                auto dest = getPresetsDirectory().getChildFile("User").getChildFile(file.getFileName());
                dest.getParentDirectory().createDirectory();
                file.copyFileTo(dest);
                rescanPresets();
            }
            return true;
        }
    }
    return false;
}

bool PresetManager::saveCurrentPreset(const juce::String& presetName, const juce::String& category)
{
    auto catDir = getPresetsDirectory().getChildFile(category.isNotEmpty() ? category : "User");
    catDir.createDirectory();

    auto file = catDir.getChildFile(presetName + ".neoorgan");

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

    const auto& info = presets[currentPresetIndex];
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

void PresetManager::createPresetFile(const juce::File& file, const juce::String& name, const juce::String& category,
                                     const std::vector<std::pair<juce::String, float>>& paramValues)
{
    file.getParentDirectory().createDirectory();

    juce::XmlElement root("NeoOrganPreset");
    root.setAttribute("name", name);
    root.setAttribute("category", category);
    root.setAttribute("factory", true);

    // Complete baseline parameter map - guarantees no bleeding of state between presets!
    std::map<juce::String, float> fullParams;

    // 1. Model
    fullParams[NeoOrganParams::model] = 0.0f; // Hammond B3 default

    // 2. 16 Harmonics (Default 88 8000 000)
    for (int h = 0; h < 16; ++h)
    {
        fullParams[NeoOrganParams::getHarmonicParamIDs()[h]] = (h == 0 || h == 2 || h == 3) ? 8.0f : 0.0f;
    }

    // 3. Hammond B3
    fullParams[NeoOrganParams::hammondKeyClick] = 0.45f;
    fullParams[NeoOrganParams::hammondCrosstalk] = 0.15f;
    fullParams[NeoOrganParams::hammondPercEnable] = 0.0f;
    fullParams[NeoOrganParams::hammondPercHarmonic] = 1.0f; // 3rd
    fullParams[NeoOrganParams::hammondPercDecay] = 1.0f;    // Fast
    fullParams[NeoOrganParams::hammondPercVolume] = 1.0f;   // Normal

    // 4. Vox Continental
    fullParams[NeoOrganParams::voxMixtureIV] = 4.0f;
    fullParams[NeoOrganParams::voxWaveBlend] = 0.5f;
    fullParams[NeoOrganParams::voxVibratoRate] = 6.5f;
    fullParams[NeoOrganParams::voxVibratoDepth] = 0.0f;
    fullParams[NeoOrganParams::voxBassBoost] = 0.0f;

    // 5. Farfisa Compact
    fullParams[NeoOrganParams::farfisaBass16] = 0.0f;
    fullParams[NeoOrganParams::farfisaStrings16] = 1.0f;
    fullParams[NeoOrganParams::farfisaFlute8] = 1.0f;
    fullParams[NeoOrganParams::farfisaOboe8] = 0.0f;
    fullParams[NeoOrganParams::farfisaTrumpet8] = 0.0f;
    fullParams[NeoOrganParams::farfisaStrings8] = 1.0f;
    fullParams[NeoOrganParams::farfisaClarion4] = 1.0f;
    fullParams[NeoOrganParams::farfisaBooster] = 0.0f;
    fullParams[NeoOrganParams::farfisaBoostAmount] = 0.6f;
    fullParams[NeoOrganParams::farfisaRepeatEnable] = 0.0f;
    fullParams[NeoOrganParams::farfisaRepeatRate] = 7.5f;
    fullParams[NeoOrganParams::farfisaRepeatSync] = 0.0f;
    fullParams[NeoOrganParams::farfisaRepeatDiv] = 1.0f;

    // 6. Barrel Organ
    fullParams[NeoOrganParams::barrelBellowsSag] = 0.35f;
    fullParams[NeoOrganParams::barrelCrankSpeed] = 1.8f;
    fullParams[NeoOrganParams::barrelFlueLevel] = 0.8f;
    fullParams[NeoOrganParams::barrelReedLevel] = 0.65f;
    fullParams[NeoOrganParams::barrelValveNoise] = 0.4f;
    fullParams[NeoOrganParams::barrelTremulant] = 0.0f;

    // 7. Neo Spectral
    fullParams[NeoOrganParams::neoSpectralMorph] = 0.0f;
    fullParams[NeoOrganParams::neoHarmonicSpread] = 0.5f;
    fullParams[NeoOrganParams::neoInharmonicTilt] = 0.0f;
    fullParams[NeoOrganParams::neoFilterCutoff] = 12000.0f;
    fullParams[NeoOrganParams::neoFilterReso] = 1.0f;
    fullParams[NeoOrganParams::neoFilterMode] = 0.0f;
    fullParams[NeoOrganParams::neoFilterEnv] = 0.0f;
    fullParams[NeoOrganParams::neoLfoRate] = 3.0f;
    fullParams[NeoOrganParams::neoLfoDepth] = 0.0f;
    fullParams[NeoOrganParams::neoLfoSync] = 0.0f;
    fullParams[NeoOrganParams::neoLfoDiv] = 7.0f;

    // 8. Rotary Speaker
    fullParams[NeoOrganParams::rotarySpeed] = 1.0f; // Slow
    fullParams[NeoOrganParams::rotarySpeedRate] = 1.0f;
    fullParams[NeoOrganParams::rotaryDrive] = 0.2f;
    fullParams[NeoOrganParams::rotaryBalance] = 0.5f;
    fullParams[NeoOrganParams::rotaryWidth] = 0.85f;
    fullParams[NeoOrganParams::rotaryMix] = 0.8f;

    // 9. Scanner Vibrato
    fullParams[NeoOrganParams::scannerMode] = 0.0f; // Off

    // 10. Tube Preamp
    fullParams[NeoOrganParams::tubeDrive] = 0.25f;
    fullParams[NeoOrganParams::tubeTone] = 0.6f;
    fullParams[NeoOrganParams::tubeMix] = 0.0f;

    // 11. Reverb (Tasteful default - Cathedral Hall mix kept gentle!)
    fullParams[NeoOrganParams::reverbMode] = 0.0f;   // Cathedral Hall
    fullParams[NeoOrganParams::reverbDecay] = 2.4f;
    fullParams[NeoOrganParams::reverbDamping] = 0.4f;
    fullParams[NeoOrganParams::reverbSize] = 0.7f;
    fullParams[NeoOrganParams::reverbMix] = 0.10f;  // Subtle, controlled wet level

    // 12. Delay
    fullParams[NeoOrganParams::delayMode] = 0.0f;    // Digital Stereo
    fullParams[NeoOrganParams::delayTimeMs] = 320.0f;
    fullParams[NeoOrganParams::delayFeedback] = 0.35f;
    fullParams[NeoOrganParams::delayTone] = 0.7f;
    fullParams[NeoOrganParams::delayMix] = 0.0f;
    fullParams[NeoOrganParams::delaySync] = 0.0f;
    fullParams[NeoOrganParams::delaySyncDiv] = 6.0f; // 1/8D

    // 13. 16-Harmonic LFO Matrix
    for (int h = 0; h < 16; ++h)
    {
        fullParams[NeoOrganParams::getLfoWaveId(h)] = 0.0f; // Sine
        fullParams[NeoOrganParams::getLfoDepthId(h)] = 0.0f;
        fullParams[NeoOrganParams::getLfoSyncId(h)] = 0.0f;
        fullParams[NeoOrganParams::getLfoRateId(h)] = 2.0f;
        fullParams[NeoOrganParams::getLfoDivId(h)] = 7.0f;  // 1/4
    }

    // 14. Master Section
    fullParams[NeoOrganParams::masterVolume] = 0.0f;
    fullParams[NeoOrganParams::swellPedal] = 1.0f;
    fullParams[NeoOrganParams::masterTune] = 0.0f;
    fullParams[NeoOrganParams::transpose] = 0.0f;
    fullParams[NeoOrganParams::velocitySens] = 0.0f;
    fullParams[NeoOrganParams::pitchBendRange] = 2.0f;

    // Overlay preset-specific parameters
    for (const auto& [paramId, val] : paramValues)
    {
        fullParams[paramId] = val;
    }

    auto* state = root.createNewChildElement("State");
    for (const auto& [paramId, val] : fullParams)
    {
        auto* p = state->createNewChildElement("PARAM");
        p->setAttribute("id", paramId);
        p->setAttribute("value", val);
    }

    root.writeTo(file);
}

void PresetManager::restoreFactoryPresets()
{
    createFactoryPresets();
    rescanPresets();
}

void PresetManager::createFactoryPresets()
{
    auto baseDir = getPresetsDirectory();

    auto cleanFactoryDir = [](const juce::File& dir) {
        if (dir.exists())
        {
            auto files = dir.findChildFiles(juce::File::findFiles, false, "*.neoorgan");
            for (auto& f : files)
                f.deleteFile();
        }
        else
        {
            dir.createDirectory();
        }
    };


    // =========================================================================
    // 1. HAMMOND B3
    // =========================================================================
    auto hamDir = baseDir.getChildFile("1. Hammond B3");
    cleanFactoryDir(hamDir);

    createPresetFile(hamDir.getChildFile("B3 Classic Gospel.neoorgan"), "B3 Classic Gospel", "1. Hammond B3", {
        { NeoOrganParams::hammondKeyClick, 0.24f }, { NeoOrganParams::hammondPercEnable, 1.0f }, { NeoOrganParams::reverbDecay, 2.6f }, { NeoOrganParams::reverbMix, 0.12f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::reverbSize, 0.65f }, { NeoOrganParams::rotaryDrive, 0.22f }, { NeoOrganParams::rotaryMix, 0.85f }, { NeoOrganParams::scannerMode, 6.0f }, { NeoOrganParams::tubeDrive, 0.42f }, { NeoOrganParams::tubeMix, 0.32f }
    });

    createPresetFile(hamDir.getChildFile("Green Onions Soul Lead.neoorgan"), "Green Onions Soul Lead", "1. Hammond B3", {
        { NeoOrganParams::drawbar2, 4.0f }, { NeoOrganParams::drawbar223, 4.0f }, { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::hammondCrosstalk, 0.25f }, { NeoOrganParams::hammondKeyClick, 0.16f }, { NeoOrganParams::reverbDamping, 0.3f }, { NeoOrganParams::reverbDecay, 1.82f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::reverbSize, 0.48f }, { NeoOrganParams::rotaryDrive, 0.38f }, { NeoOrganParams::rotaryMix, 0.9f }, { NeoOrganParams::rotarySpeed, 2.0f }, { NeoOrganParams::scannerMode, 2.0f }
    });

    createPresetFile(hamDir.getChildFile("Jimmy Jazz Trio.neoorgan"), "Jimmy Jazz Trio", "1. Hammond B3", {
        { NeoOrganParams::hammondCrosstalk, 0.34f }, { NeoOrganParams::hammondKeyClick, 0.19f }, { NeoOrganParams::hammondPercEnable, 1.0f }, { NeoOrganParams::hammondPercHarmonic, 0.0f }, { NeoOrganParams::reverbMix, 0.19f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::rotaryDrive, 0.18f }, { NeoOrganParams::rotarySpeed, 2.0f }, { NeoOrganParams::scannerMode, 6.0f }
    });

    createPresetFile(hamDir.getChildFile("Prog Rock Majestic Odyssey.neoorgan"), "Prog Rock Majestic Odyssey", "1. Hammond B3", {
        { NeoOrganParams::delayFeedback, 0.32f }, { NeoOrganParams::delayMix, 0.12f }, { NeoOrganParams::delayMode, 1.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::drawbar2, 2.0f }, { NeoOrganParams::drawbar223, 4.0f }, { NeoOrganParams::drawbar4, 6.0f }, { NeoOrganParams::hammondKeyClick, 0.22f }, { NeoOrganParams::harmonic15, 3.0f }, { NeoOrganParams::harmonic16, 3.0f }, { NeoOrganParams::getLfoDepthId(4), 0.4f }, { NeoOrganParams::getLfoDepthId(6), 0.51f }, { NeoOrganParams::getLfoDepthId(7), 0.31f }, { NeoOrganParams::getLfoRateId(4), 8.11f }, { NeoOrganParams::getLfoRateId(6), 0.84f }, { NeoOrganParams::getLfoRateId(7), 0.55f }, { NeoOrganParams::reverbDamping, 0.71f }, { NeoOrganParams::reverbDecay, 3.04f }, { NeoOrganParams::reverbMix, 0.37f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.68f }, { NeoOrganParams::rotaryDrive, 0.3f }, { NeoOrganParams::scannerMode, 4.0f }
    });

    createPresetFile(hamDir.getChildFile("Purple Deep Overdrive.neoorgan"), "Purple Deep Overdrive", "1. Hammond B3", {
        { NeoOrganParams::drawbar1, 5.6f }, { NeoOrganParams::drawbar113, 5.2f }, { NeoOrganParams::drawbar135, 5.6f }, { NeoOrganParams::drawbar2, 8.0f }, { NeoOrganParams::drawbar223, 8.0f }, { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::masterVolume, -7.1f }, { NeoOrganParams::reverbDecay, 1.8f }, { NeoOrganParams::reverbMix, 0.09f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::rotaryDrive, 0.78f }, { NeoOrganParams::rotaryMix, 0.95f }, { NeoOrganParams::rotarySpeed, 2.0f }, { NeoOrganParams::scannerMode, 1.0f }, { NeoOrganParams::swellPedal, 0.95f }, { NeoOrganParams::tubeDrive, 0.76f }, { NeoOrganParams::tubeMix, 0.49f }, { NeoOrganParams::tubeTone, 0.72f }
    });

    createPresetFile(hamDir.getChildFile("Soul Preacher Shuffler.neoorgan"), "Soul Preacher Shuffler", "1. Hammond B3", {
        { NeoOrganParams::drawbar1, 8.0f }, { NeoOrganParams::drawbar513, 0.0f }, { NeoOrganParams::hammondKeyClick, 0.27f }, { NeoOrganParams::hammondPercEnable, 1.0f }, { NeoOrganParams::reverbDecay, 2.2f }, { NeoOrganParams::reverbMix, 0.12f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(hamDir.getChildFile("Whiter Velvet Ballad.neoorgan"), "Whiter Velvet Ballad", "1. Hammond B3", {
        { NeoOrganParams::drawbar4, 4.0f }, { NeoOrganParams::hammondKeyClick, 0.35f }, { NeoOrganParams::reverbDamping, 0.5f }, { NeoOrganParams::reverbDecay, 3.2f }, { NeoOrganParams::rotaryDrive, 0.15f }, { NeoOrganParams::rotaryMix, 0.75f }, { NeoOrganParams::scannerMode, 3.0f }
    });

    // =========================================================================
    // 2. VOX CONTINENTAL
    // =========================================================================
    auto voxDir = baseDir.getChildFile("2. Vox Continental");
    cleanFactoryDir(voxDir);

    createPresetFile(voxDir.getChildFile("British Invasion '64.neoorgan"), "British Invasion '64", "2. Vox Continental", {
        { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 2.0f }, { NeoOrganParams::reverbMix, 0.2f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::reverbSize, 0.55f }, { NeoOrganParams::rotaryDrive, 0.3f }, { NeoOrganParams::rotaryMix, 0.0f }, { NeoOrganParams::rotarySpeed, 0.0f }, { NeoOrganParams::voxBassBoost, 1.0f }, { NeoOrganParams::voxMixtureIV, 6.15f }, { NeoOrganParams::voxVibratoDepth, 0.43f }, { NeoOrganParams::voxVibratoRate, 7.43f }, { NeoOrganParams::voxWaveBlend, 0.54f }
    });

    createPresetFile(voxDir.getChildFile("Carnival of Light Psych.neoorgan"), "Carnival of Light Psych", "2. Vox Continental", {
        { NeoOrganParams::delayFeedback, 0.33f }, { NeoOrganParams::delayMix, 0.12f }, { NeoOrganParams::delayMode, 2.0f }, { NeoOrganParams::delaySyncDiv, 4.0f }, { NeoOrganParams::delayTimeMs, 238.2f }, { NeoOrganParams::delayTone, 0.47f }, { NeoOrganParams::drawbar223, 4.4f }, { NeoOrganParams::drawbar4, 2.9f }, { NeoOrganParams::drawbar8, 7.5f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 3.0f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::rotaryDrive, 0.9f }, { NeoOrganParams::rotaryMix, 0.89f }, { NeoOrganParams::rotarySpeedRate, 0.92f }, { NeoOrganParams::tubeDrive, 0.46f }, { NeoOrganParams::voxMixtureIV, 5.62f }, { NeoOrganParams::voxVibratoDepth, 0.31f }, { NeoOrganParams::voxVibratoRate, 8.61f }, { NeoOrganParams::voxWaveBlend, 0.79f }
    });

    createPresetFile(voxDir.getChildFile("Psych Garage Fuzz 1966.neoorgan"), "Psych Garage Fuzz 1966", "2. Vox Continental", {
        { NeoOrganParams::delayFeedback, 0.29f }, { NeoOrganParams::delayMix, 0.12f }, { NeoOrganParams::delayMode, 1.0f }, { NeoOrganParams::delayTimeMs, 180.0f }, { NeoOrganParams::drawbar1, 2.4f }, { NeoOrganParams::drawbar16, 5.7f }, { NeoOrganParams::drawbar113, 3.4f }, { NeoOrganParams::drawbar2, 5.0f }, { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::harmonic2, 3.2f }, { NeoOrganParams::harmonic14, 1.3f }, { NeoOrganParams::harmonic15, 3.0f }, { NeoOrganParams::harmonic13, 2.4f }, { NeoOrganParams::getLfoDepthId(1), 0.24f }, { NeoOrganParams::getLfoRateId(1), 0.07f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 1.8f }, { NeoOrganParams::reverbMix, 0.12f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::rotaryDrive, 1.0f }, { NeoOrganParams::rotaryMix, 1.0f }, { NeoOrganParams::tubeDrive, 1.0f }, { NeoOrganParams::tubeMix, 1.0f }, { NeoOrganParams::tubeTone, 0.75f }, { NeoOrganParams::voxMixtureIV, 8.0f }, { NeoOrganParams::voxWaveBlend, 0.73f }
    });

    createPresetFile(voxDir.getChildFile("Ska Two-Tone Staccato.neoorgan"), "Ska Two-Tone Staccato", "2. Vox Continental", {
        { NeoOrganParams::drawbar16, 0.0f }, { NeoOrganParams::drawbar4, 7.0f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 1.4f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::reverbSize, 0.4f }, { NeoOrganParams::rotarySpeed, 0.0f }, { NeoOrganParams::voxMixtureIV, 3.0f }, { NeoOrganParams::voxWaveBlend, 0.7f }
    });

    createPresetFile(voxDir.getChildFile("Summer of Love Mod.neoorgan"), "Summer of Love Mod", "2. Vox Continental", {
        { NeoOrganParams::drawbar2, 4.0f }, { NeoOrganParams::drawbar4, 6.0f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 2.8f }, { NeoOrganParams::reverbMix, 0.09f }, { NeoOrganParams::rotaryMix, 0.6f }, { NeoOrganParams::voxMixtureIV, 5.0f }, { NeoOrganParams::voxVibratoDepth, 0.4f }
    });

    createPresetFile(voxDir.getChildFile("The Doors Sunset Strip.neoorgan"), "The Doors Sunset Strip", "2. Vox Continental", {
        { NeoOrganParams::drawbar16, 0.0f }, { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::model, 1.0f }, { NeoOrganParams::reverbDecay, 2.5f }, { NeoOrganParams::reverbMix, 0.13f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::rotarySpeed, 0.0f }, { NeoOrganParams::voxBassBoost, 1.0f }, { NeoOrganParams::voxMixtureIV, 7.0f }, { NeoOrganParams::voxVibratoDepth, 0.35f }, { NeoOrganParams::voxVibratoRate, 6.2f }, { NeoOrganParams::voxWaveBlend, 0.82f }
    });

    // =========================================================================
    // 3. FARFISA COMPACT
    // =========================================================================
    auto farDir = baseDir.getChildFile("3. Farfisa Compact");
    cleanFactoryDir(farDir);

    createPresetFile(farDir.getChildFile("Italo Space Disco.neoorgan"), "Italo Space Disco", "3. Farfisa Compact", {
        { NeoOrganParams::delayMix, 0.2f }, { NeoOrganParams::delayMode, 2.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 1.0f }, { NeoOrganParams::farfisaBoostAmount, 0.85f }, { NeoOrganParams::farfisaBooster, 1.0f }, { NeoOrganParams::farfisaRepeatEnable, 1.0f }, { NeoOrganParams::farfisaRepeatSync, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDecay, 2.2f }, { NeoOrganParams::reverbMode, 2.0f }
    });

    createPresetFile(farDir.getChildFile("Pink Floyd Celestial Echoes.neoorgan"), "Pink Floyd Celestial Echoes", "3. Farfisa Compact", {
        { NeoOrganParams::delayFeedback, 0.5f }, { NeoOrganParams::delayMix, 0.28f }, { NeoOrganParams::delayMode, 3.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delayTone, 0.65f }, { NeoOrganParams::farfisaBoostAmount, 0.7f }, { NeoOrganParams::farfisaBooster, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDecay, 4.5f }, { NeoOrganParams::reverbMix, 0.16f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.75f }
    });

    createPresetFile(farDir.getChildFile("Post-Punk Gothic Darkwave.neoorgan"), "Post-Punk Gothic Darkwave", "3. Farfisa Compact", {
        { NeoOrganParams::delayFeedback, 0.45f }, { NeoOrganParams::delayMix, 0.22f }, { NeoOrganParams::delayMode, 1.0f }, { NeoOrganParams::delayTimeMs, 340.0f }, { NeoOrganParams::delayTone, 0.4f }, { NeoOrganParams::farfisaOboe8, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDamping, 0.65f }, { NeoOrganParams::reverbDecay, 3.2f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::tubeDrive, 0.5f }, { NeoOrganParams::tubeMix, 0.4f }, { NeoOrganParams::tubeTone, 0.45f }
    });

    createPresetFile(farDir.getChildFile("Repeat Slap Fiesta.neoorgan"), "Repeat Slap Fiesta", "3. Farfisa Compact", {
        { NeoOrganParams::farfisaBass16, 1.0f }, { NeoOrganParams::farfisaRepeatEnable, 1.0f }, { NeoOrganParams::farfisaRepeatSync, 1.0f }, { NeoOrganParams::farfisaTrumpet8, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDecay, 2.0f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::reverbSize, 0.55f }
    });

    createPresetFile(farDir.getChildFile("Spaghetti Western Sunburst.neoorgan"), "Spaghetti Western Sunburst", "3. Farfisa Compact", {
        { NeoOrganParams::farfisaBoostAmount, 0.9f }, { NeoOrganParams::farfisaBooster, 1.0f }, { NeoOrganParams::farfisaOboe8, 1.0f }, { NeoOrganParams::farfisaTrumpet8, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDecay, 2.8f }, { NeoOrganParams::reverbMix, 0.18f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(farDir.getChildFile("Trans Europe Motorik.neoorgan"), "Trans Europe Motorik", "3. Farfisa Compact", {
        { NeoOrganParams::delayFeedback, 0.3f }, { NeoOrganParams::delayMix, 0.18f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 3.0f }, { NeoOrganParams::farfisaBass16, 1.0f }, { NeoOrganParams::farfisaRepeatDiv, 4.0f }, { NeoOrganParams::farfisaRepeatEnable, 1.0f }, { NeoOrganParams::farfisaRepeatSync, 1.0f }, { NeoOrganParams::model, 2.0f }, { NeoOrganParams::reverbDecay, 1.6f }, { NeoOrganParams::reverbMix, 0.08f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::tubeDrive, 0.35f }, { NeoOrganParams::tubeMix, 0.3f }
    });

    // =========================================================================
    // 4. BARREL ORGAN
    // =========================================================================
    auto barDir = baseDir.getChildFile("4. Barrel Organ");
    cleanFactoryDir(barDir);

    createPresetFile(barDir.getChildFile("Amelie Nostalgic Box.neoorgan"), "Amelie Nostalgic Box", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.5f }, { NeoOrganParams::barrelCrankSpeed, 1.4f }, { NeoOrganParams::barrelFlueLevel, 0.9f }, { NeoOrganParams::barrelReedLevel, 0.3f }, { NeoOrganParams::barrelTremulant, 0.35f }, { NeoOrganParams::barrelValveNoise, 0.35f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDamping, 0.55f }, { NeoOrganParams::reverbDecay, 3.0f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(barDir.getChildFile("Circus Troupe Calliope.neoorgan"), "Circus Troupe Calliope", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.2f }, { NeoOrganParams::barrelCrankSpeed, 2.3f }, { NeoOrganParams::barrelFlueLevel, 0.7f }, { NeoOrganParams::barrelReedLevel, 1.0f }, { NeoOrganParams::barrelTremulant, 0.45f }, { NeoOrganParams::barrelValveNoise, 0.7f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDecay, 2.2f }, { NeoOrganParams::reverbMix, 0.13f }, { NeoOrganParams::reverbMode, 1.0f }
    });

    createPresetFile(barDir.getChildFile("Fairground Carnival Calliope.neoorgan"), "Fairground Carnival Calliope", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.3f }, { NeoOrganParams::barrelCrankSpeed, 2.1f }, { NeoOrganParams::barrelFlueLevel, 1.0f }, { NeoOrganParams::barrelReedLevel, 0.85f }, { NeoOrganParams::barrelTremulant, 0.05f }, { NeoOrganParams::barrelValveNoise, 0.65f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDecay, 1.8f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(barDir.getChildFile("Parisian Carousel Walk.neoorgan"), "Parisian Carousel Walk", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.4f }, { NeoOrganParams::barrelCrankSpeed, 1.7f }, { NeoOrganParams::barrelFlueLevel, 0.85f }, { NeoOrganParams::barrelReedLevel, 0.6f }, { NeoOrganParams::barrelTremulant, 0.2f }, { NeoOrganParams::barrelValveNoise, 0.45f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDecay, 2.2f }, { NeoOrganParams::reverbMix, 0.12f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::reverbSize, 0.6f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(barDir.getChildFile("Steampunk Mechanical Clockwork.neoorgan"), "Steampunk Mechanical Clockwork", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.25f }, { NeoOrganParams::barrelCrankSpeed, 2.4f }, { NeoOrganParams::barrelFlueLevel, 0.4f }, { NeoOrganParams::barrelReedLevel, 0.95f }, { NeoOrganParams::barrelValveNoise, 0.8f }, { NeoOrganParams::delayFeedback, 0.4f }, { NeoOrganParams::delayMix, 0.18f }, { NeoOrganParams::delayMode, 3.0f }, { NeoOrganParams::delayTimeMs, 160.0f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDecay, 1.6f }, { NeoOrganParams::reverbMix, 0.09f }, { NeoOrganParams::reverbMode, 2.0f }
    });

    createPresetFile(barDir.getChildFile("Viennese Prater Organ.neoorgan"), "Viennese Prater Organ", "4. Barrel Organ", {
        { NeoOrganParams::barrelBellowsSag, 0.42f }, { NeoOrganParams::barrelCrankSpeed, 1.85f }, { NeoOrganParams::barrelFlueLevel, 0.95f }, { NeoOrganParams::barrelReedLevel, 0.7f }, { NeoOrganParams::barrelTremulant, 0.15f }, { NeoOrganParams::barrelValveNoise, 0.5f }, { NeoOrganParams::model, 3.0f }, { NeoOrganParams::reverbDecay, 2.5f }, { NeoOrganParams::reverbMix, 0.09f }, { NeoOrganParams::reverbSize, 0.65f }
    });

    // =========================================================================
    // 5. NEO SPECTRAL
    // =========================================================================
    auto neoDir = baseDir.getChildFile("5. Neo Spectral");
    cleanFactoryDir(neoDir);

    createPresetFile(neoDir.getChildFile("Cyberpunk Blade Runner Lead.neoorgan"), "Cyberpunk Blade Runner Lead", "5. Neo Spectral", {
        { NeoOrganParams::delayFeedback, 0.4f }, { NeoOrganParams::delayMix, 0.2f }, { NeoOrganParams::delayMode, 2.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 3800.0f }, { NeoOrganParams::neoFilterEnv, 0.6f }, { NeoOrganParams::neoFilterReso, 3.2f }, { NeoOrganParams::neoHarmonicSpread, 0.7f }, { NeoOrganParams::neoInharmonicTilt, 0.15f }, { NeoOrganParams::neoSpectralMorph, 2.8f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::reverbSize, 0.65f }, { NeoOrganParams::tubeDrive, 0.45f }, { NeoOrganParams::tubeMix, 0.35f }
    });

    createPresetFile(neoDir.getChildFile("Galactic Solar Drone.neoorgan"), "Galactic Solar Drone", "5. Neo Spectral", {
        { NeoOrganParams::delayFeedback, 0.55f }, { NeoOrganParams::delayMix, 0.22f }, { NeoOrganParams::delayMode, 3.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 10.0f }, { NeoOrganParams::delayTone, 0.5f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoHarmonicSpread, 1.0f }, { NeoOrganParams::neoInharmonicTilt, 0.4f }, { NeoOrganParams::neoLfoDepth, 0.45f }, { NeoOrganParams::neoLfoRate, 0.12f }, { NeoOrganParams::neoSpectralMorph, 2.0f }, { NeoOrganParams::reverbDecay, 8.0f }, { NeoOrganParams::reverbMix, 0.18f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.9f }
    });

    createPresetFile(neoDir.getChildFile("Prismatic Crystal Chimes.neoorgan"), "Prismatic Crystal Chimes", "5. Neo Spectral", {
        { NeoOrganParams::delayFeedback, 0.45f }, { NeoOrganParams::delayMix, 0.22f }, { NeoOrganParams::delayMode, 1.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 5.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 1.1e+04f }, { NeoOrganParams::neoFilterMode, 2.0f }, { NeoOrganParams::neoFilterReso, 2.5f }, { NeoOrganParams::neoHarmonicSpread, 0.95f }, { NeoOrganParams::neoInharmonicTilt, 0.65f }, { NeoOrganParams::neoSpectralMorph, 0.8f }, { NeoOrganParams::reverbDecay, 5.0f }, { NeoOrganParams::reverbMix, 0.16f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.85f }
    });

    createPresetFile(neoDir.getChildFile("Spectral Shimmer Cathedral.neoorgan"), "Spectral Shimmer Cathedral", "5. Neo Spectral", {
        { NeoOrganParams::delayMix, 0.18f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 7.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 8500.0f }, { NeoOrganParams::neoFilterReso, 1.4f }, { NeoOrganParams::neoHarmonicSpread, 0.8f }, { NeoOrganParams::neoInharmonicTilt, 0.25f }, { NeoOrganParams::neoLfoDepth, 0.3f }, { NeoOrganParams::neoLfoDiv, 10.0f }, { NeoOrganParams::neoLfoSync, 1.0f }, { NeoOrganParams::neoSpectralMorph, 1.2f }, { NeoOrganParams::reverbDecay, 6.0f }, { NeoOrganParams::reverbMix, 0.18f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.8f }
    });

    createPresetFile(neoDir.getChildFile("Sub-Bass Tonewheel Titan.neoorgan"), "Sub-Bass Tonewheel Titan", "5. Neo Spectral", {
        { NeoOrganParams::drawbar513, 0.0f }, { NeoOrganParams::harmonic2, 6.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 1200.0f }, { NeoOrganParams::neoFilterReso, 1.8f }, { NeoOrganParams::neoSpectralMorph, 0.4f }, { NeoOrganParams::reverbDecay, 1.5f }, { NeoOrganParams::reverbMix, 0.06f }, { NeoOrganParams::reverbMode, 1.0f }, { NeoOrganParams::reverbSize, 0.4f }, { NeoOrganParams::tubeDrive, 0.55f }, { NeoOrganParams::tubeMix, 0.5f }, { NeoOrganParams::tubeTone, 0.4f }
    });

    createPresetFile(neoDir.getChildFile("Vocal Formant Choir.neoorgan"), "Vocal Formant Choir", "5. Neo Spectral", {
        { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 5500.0f }, { NeoOrganParams::neoFilterMode, 1.0f }, { NeoOrganParams::neoFilterReso, 2.0f }, { NeoOrganParams::neoHarmonicSpread, 0.9f }, { NeoOrganParams::neoSpectralMorph, 3.8f }, { NeoOrganParams::reverbDamping, 0.45f }, { NeoOrganParams::reverbDecay, 3.5f }, { NeoOrganParams::reverbMix, 0.12f }, { NeoOrganParams::reverbSize, 0.75f }, { NeoOrganParams::scannerMode, 4.0f }
    });

    // =========================================================================
    // 6. HARMONIC & LFO
    // =========================================================================
    auto lfoDir = baseDir.getChildFile("6. Harmonic & LFO");
    cleanFactoryDir(lfoDir);

    createPresetFile(lfoDir.getChildFile("16-LFO Harmonic Cascade.neoorgan"), "16-LFO Harmonic Cascade", "6. Harmonic & LFO", {
        { NeoOrganParams::drawbar1, 2.0f }, { NeoOrganParams::drawbar16, 6.0f }, { NeoOrganParams::drawbar113, 3.0f }, { NeoOrganParams::drawbar135, 4.0f }, { NeoOrganParams::drawbar2, 5.0f }, { NeoOrganParams::drawbar223, 6.0f }, { NeoOrganParams::drawbar4, 8.0f }, { NeoOrganParams::drawbar513, 7.0f }, { NeoOrganParams::harmonic2, 4.0f }, { NeoOrganParams::harmonic14, 1.5f }, { NeoOrganParams::harmonic15, 1.0f }, { NeoOrganParams::harmonic16, 0.5f }, { NeoOrganParams::harmonic11, 3.0f }, { NeoOrganParams::harmonic6, 5.0f }, { NeoOrganParams::harmonic13, 2.0f }, { NeoOrganParams::getLfoDepthId(0), 0.35f }, { NeoOrganParams::getLfoDepthId(10), 0.5f }, { NeoOrganParams::getLfoDepthId(2), 0.4f }, { NeoOrganParams::getLfoDepthId(4), 0.45f }, { NeoOrganParams::getLfoDepthId(6), 0.4f }, { NeoOrganParams::getLfoDepthId(8), 0.45f }, { NeoOrganParams::getLfoRateId(0), 0.8f }, { NeoOrganParams::getLfoRateId(10), 3.4f }, { NeoOrganParams::getLfoRateId(2), 1.3f }, { NeoOrganParams::getLfoRateId(4), 1.9f }, { NeoOrganParams::getLfoRateId(6), 2.4f }, { NeoOrganParams::getLfoRateId(8), 2.9f }, { NeoOrganParams::reverbDecay, 2.8f }, { NeoOrganParams::reverbMix, 0.11f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::rotaryMix, 0.65f }
    });

    createPresetFile(lfoDir.getChildFile("Ambient Cloud Meditation.neoorgan"), "Ambient Cloud Meditation", "6. Harmonic & LFO", {
        { NeoOrganParams::delayFeedback, 0.45f }, { NeoOrganParams::delayMix, 0.33f }, { NeoOrganParams::delayMode, 3.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 7.0f }, { NeoOrganParams::drawbar1, 1.5f }, { NeoOrganParams::drawbar16, 4.0f }, { NeoOrganParams::drawbar113, 4.1f }, { NeoOrganParams::drawbar2, 3.0f }, { NeoOrganParams::drawbar4, 5.0f }, { NeoOrganParams::harmonic14, 3.4f }, { NeoOrganParams::getLfoDepthId(0), 0.25f }, { NeoOrganParams::getLfoDepthId(3), 0.2f }, { NeoOrganParams::getLfoRateId(0), 0.15f }, { NeoOrganParams::getLfoRateId(3), 0.2f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 4707.5f }, { NeoOrganParams::neoFilterEnv, 0.47f }, { NeoOrganParams::neoFilterReso, 0.39f }, { NeoOrganParams::neoHarmonicSpread, 0.87f }, { NeoOrganParams::neoInharmonicTilt, 0.03f }, { NeoOrganParams::neoSpectralMorph, 2.67f }, { NeoOrganParams::reverbDamping, 0.59f }, { NeoOrganParams::reverbDecay, 5.69f }, { NeoOrganParams::reverbMix, 0.24f }, { NeoOrganParams::reverbMode, 3.0f }, { NeoOrganParams::reverbSize, 0.95f }, { NeoOrganParams::rotarySpeed, 0.0f }
    });

    createPresetFile(lfoDir.getChildFile("Binaural Harmonic Morph.neoorgan"), "Binaural Harmonic Morph", "6. Harmonic & LFO", {
        { NeoOrganParams::delayFeedback, 0.79f }, { NeoOrganParams::delayMix, 0.19f }, { NeoOrganParams::delayMode, 2.0f }, { NeoOrganParams::delayTimeMs, 87.68f }, { NeoOrganParams::delayTone, 0.87f }, { NeoOrganParams::drawbar16, 5.2f }, { NeoOrganParams::drawbar2, 2.4f }, { NeoOrganParams::drawbar223, 2.9f }, { NeoOrganParams::drawbar4, 4.0f }, { NeoOrganParams::drawbar513, 4.3f }, { NeoOrganParams::drawbar8, 6.6f }, { NeoOrganParams::harmonic2, 4.6f }, { NeoOrganParams::getLfoDepthId(0), 1.0f }, { NeoOrganParams::getLfoDepthId(1), 0.48f }, { NeoOrganParams::getLfoDepthId(2), 0.89f }, { NeoOrganParams::getLfoDepthId(4), 0.96f }, { NeoOrganParams::getLfoDepthId(6), 0.93f }, { NeoOrganParams::getLfoDepthId(7), 0.46f }, { NeoOrganParams::getLfoRateId(0), 0.44f }, { NeoOrganParams::getLfoRateId(1), 0.37f }, { NeoOrganParams::getLfoRateId(2), 0.25f }, { NeoOrganParams::getLfoRateId(4), 0.38f }, { NeoOrganParams::getLfoRateId(6), 0.23f }, { NeoOrganParams::getLfoRateId(7), 0.21f }, { NeoOrganParams::getLfoWaveId(2), 1.0f }, { NeoOrganParams::getLfoWaveId(4), 1.0f }, { NeoOrganParams::getLfoWaveId(6), 1.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoHarmonicSpread, 0.9f }, { NeoOrganParams::reverbDecay, 2.8f }, { NeoOrganParams::rotaryMix, 0.75f }, { NeoOrganParams::rotaryWidth, 1.0f }
    });

    createPresetFile(lfoDir.getChildFile("Celestial Organ Bells.neoorgan"), "Celestial Organ Bells", "6. Harmonic & LFO", {
        { NeoOrganParams::drawbar1, 5.0f }, { NeoOrganParams::drawbar16, 0.0f }, { NeoOrganParams::drawbar113, 4.0f }, { NeoOrganParams::drawbar135, 6.0f }, { NeoOrganParams::drawbar223, 5.0f }, { NeoOrganParams::drawbar4, 4.0f }, { NeoOrganParams::drawbar8, 5.0f }, { NeoOrganParams::hammondKeyClick, 0.4f }, { NeoOrganParams::harmonic14, 3.0f }, { NeoOrganParams::harmonic15, 3.0f }, { NeoOrganParams::harmonic16, 2.0f }, { NeoOrganParams::harmonic11, 5.0f }, { NeoOrganParams::harmonic6, 6.0f }, { NeoOrganParams::harmonic13, 4.0f }, { NeoOrganParams::getLfoDepthId(10), 0.3f }, { NeoOrganParams::getLfoDepthId(5), 0.3f }, { NeoOrganParams::getLfoDepthId(8), 0.35f }, { NeoOrganParams::getLfoRateId(10), 7.1f }, { NeoOrganParams::getLfoRateId(5), 5.8f }, { NeoOrganParams::getLfoRateId(8), 6.4f }, { NeoOrganParams::reverbDecay, 3.5f }, { NeoOrganParams::reverbMix, 0.13f }, { NeoOrganParams::reverbMode, 2.0f }, { NeoOrganParams::reverbSize, 0.75f }
    });

    createPresetFile(lfoDir.getChildFile("Random S&H Computer Organ.neoorgan"), "Random S&H Computer Organ", "6. Harmonic & LFO", {
        { NeoOrganParams::delayFeedback, 0.4f }, { NeoOrganParams::delayMix, 0.2f }, { NeoOrganParams::delayMode, 1.0f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::drawbar1, 1.5f }, { NeoOrganParams::drawbar16, 6.3f }, { NeoOrganParams::drawbar113, 2.3f }, { NeoOrganParams::drawbar135, 0.5f }, { NeoOrganParams::drawbar2, 5.0f }, { NeoOrganParams::drawbar4, 0.5f }, { NeoOrganParams::drawbar513, 5.9f }, { NeoOrganParams::drawbar8, 4.1f }, { NeoOrganParams::hammondCrosstalk, 0.3f }, { NeoOrganParams::hammondKeyClick, 0.0f }, { NeoOrganParams::harmonic2, 2.1f }, { NeoOrganParams::harmonic14, 2.6f }, { NeoOrganParams::harmonic15, 0.7f }, { NeoOrganParams::harmonic16, 4.0f }, { NeoOrganParams::harmonic11, 1.0f }, { NeoOrganParams::harmonic6, 4.4f }, { NeoOrganParams::harmonic13, 0.7f }, { NeoOrganParams::getLfoDepthId(0), 0.74f }, { NeoOrganParams::getLfoDepthId(9), 1.0f }, { NeoOrganParams::getLfoDepthId(11), 1.0f }, { NeoOrganParams::getLfoDepthId(13), 1.0f }, { NeoOrganParams::getLfoDepthId(15), 1.0f }, { NeoOrganParams::getLfoDepthId(1), 0.46f }, { NeoOrganParams::getLfoDepthId(2), 0.15f }, { NeoOrganParams::getLfoDepthId(3), 1.0f }, { NeoOrganParams::getLfoDepthId(5), 1.0f }, { NeoOrganParams::getLfoDepthId(7), 1.0f }, { NeoOrganParams::getLfoDepthId(8), 0.16f }, { NeoOrganParams::getLfoDivId(9), 9.0f }, { NeoOrganParams::getLfoDivId(13), 6.0f }, { NeoOrganParams::getLfoDivId(15), 8.0f }, { NeoOrganParams::getLfoDivId(3), 10.0f }, { NeoOrganParams::getLfoDivId(5), 5.0f }, { NeoOrganParams::getLfoDivId(7), 4.0f }, { NeoOrganParams::getLfoRateId(0), 0.36f }, { NeoOrganParams::getLfoRateId(9), 5.9f }, { NeoOrganParams::getLfoRateId(11), 7.1f }, { NeoOrganParams::getLfoRateId(13), 8.3f }, { NeoOrganParams::getLfoRateId(15), 9.6f }, { NeoOrganParams::getLfoRateId(1), 0.47f }, { NeoOrganParams::getLfoRateId(2), 0.09f }, { NeoOrganParams::getLfoRateId(5), 3.2f }, { NeoOrganParams::getLfoRateId(7), 4.7f }, { NeoOrganParams::getLfoSyncId(9), 1.0f }, { NeoOrganParams::getLfoSyncId(11), 1.0f }, { NeoOrganParams::getLfoSyncId(13), 1.0f }, { NeoOrganParams::getLfoSyncId(15), 1.0f }, { NeoOrganParams::getLfoSyncId(3), 1.0f }, { NeoOrganParams::getLfoSyncId(5), 1.0f }, { NeoOrganParams::getLfoSyncId(7), 1.0f }, { NeoOrganParams::getLfoWaveId(9), 5.0f }, { NeoOrganParams::getLfoWaveId(11), 5.0f }, { NeoOrganParams::getLfoWaveId(13), 5.0f }, { NeoOrganParams::getLfoWaveId(15), 5.0f }, { NeoOrganParams::getLfoWaveId(5), 5.0f }, { NeoOrganParams::getLfoWaveId(7), 5.0f }, { NeoOrganParams::model, 4.0f }, { NeoOrganParams::neoFilterCutoff, 989.1f }, { NeoOrganParams::neoFilterEnv, 0.55f }, { NeoOrganParams::neoFilterReso, 5.81f }, { NeoOrganParams::neoLfoDepth, 0.07f }, { NeoOrganParams::neoLfoDiv, 4.0f }, { NeoOrganParams::neoLfoRate, 1.81f }, { NeoOrganParams::neoLfoSync, 1.0f }, { NeoOrganParams::reverbDamping, 0.51f }, { NeoOrganParams::reverbDecay, 5.77f }, { NeoOrganParams::reverbMix, 0.37f }, { NeoOrganParams::reverbMode, 1.0f }
    });

    createPresetFile(lfoDir.getChildFile("Rhythmic Poly-Pulse.neoorgan"), "Rhythmic Poly-Pulse", "6. Harmonic & LFO", {
        { NeoOrganParams::delayFeedback, 0.3f }, { NeoOrganParams::delayMix, 0.16f }, { NeoOrganParams::delaySync, 1.0f }, { NeoOrganParams::delaySyncDiv, 1.0f }, { NeoOrganParams::drawbar1, 4.0f }, { NeoOrganParams::drawbar16, 7.0f }, { NeoOrganParams::drawbar113, 4.0f }, { NeoOrganParams::drawbar135, 5.0f }, { NeoOrganParams::drawbar2, 5.0f }, { NeoOrganParams::drawbar223, 5.0f }, { NeoOrganParams::drawbar4, 7.0f }, { NeoOrganParams::harmonic15, 3.0f }, { NeoOrganParams::getLfoDepthId(11), 0.8f }, { NeoOrganParams::getLfoDepthId(14), 0.65f }, { NeoOrganParams::getLfoDepthId(6), 0.7f }, { NeoOrganParams::getLfoDepthId(8), 0.75f }, { NeoOrganParams::getLfoDivId(11), 2.0f }, { NeoOrganParams::getLfoDivId(14), 6.0f }, { NeoOrganParams::getLfoDivId(6), 1.0f }, { NeoOrganParams::getLfoDivId(8), 4.0f }, { NeoOrganParams::getLfoSyncId(11), 1.0f }, { NeoOrganParams::getLfoSyncId(14), 1.0f }, { NeoOrganParams::getLfoSyncId(6), 1.0f }, { NeoOrganParams::getLfoSyncId(8), 1.0f }, { NeoOrganParams::getLfoWaveId(11), 4.0f }, { NeoOrganParams::getLfoWaveId(14), 2.0f }, { NeoOrganParams::getLfoWaveId(6), 4.0f }, { NeoOrganParams::getLfoWaveId(8), 3.0f }, { NeoOrganParams::reverbDecay, 1.8f }, { NeoOrganParams::reverbMix, 0.08f }, { NeoOrganParams::reverbMode, 2.0f }
    });

}
