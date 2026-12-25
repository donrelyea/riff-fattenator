#include "Presets.h"
#include "Parameters.h"

namespace
{
    FactoryPreset makePreset (const juce::String& category, const juce::String& name,
                              std::initializer_list<std::pair<const char*, float>> values)
    {
        FactoryPreset p;
        p.category = category;
        p.name = name;
        for (auto& v : values)
            p.values[v.first] = v.second;
        return p;
    }
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    buildFactoryPresets();
    refreshUserPresets();
}

juce::File PresetManager::getUserPresetDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Relyea")
                   .getChildFile ("Riff Fattenator")
                   .getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

void PresetManager::refreshUserPresets()
{
    userFiles.clear();
    auto dir = getUserPresetDirectory();
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.rfpreset"))
        userFiles.add (f);

    std::sort (userFiles.begin(), userFiles.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension()) < 0;
    });
}

juce::StringArray PresetManager::getUserPresetNames() const
{
    juce::StringArray names;
    for (auto& f : userFiles)
        names.add (f.getFileNameWithoutExtension());
    return names;
}

void PresetManager::setParam (const juce::String& id, float actualValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (actualValue));
}

void PresetManager::applyDefaults()
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void PresetManager::applyFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factory.size()))
        return;

    applyDefaults();
    const auto& preset = factory[(size_t) index];
    for (auto& kv : preset.values)
        setParam (kv.first, kv.second);

    currentName = preset.name;
    apvts.state.setProperty (statePresetNameProp, currentName, nullptr);
}

bool PresetManager::saveUserPreset (const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty (statePresetNameProp, file.getFileNameWithoutExtension(), nullptr);
    if (auto xml = state.createXml())
    {
        file.getParentDirectory().createDirectory();
        const bool ok = xml->writeTo (file);
        if (ok)
        {
            currentName = file.getFileNameWithoutExtension();
            refreshUserPresets();
        }
        return ok;
    }
    return false;
}

bool PresetManager::loadUserPreset (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    if (auto xml = juce::XmlDocument::parse (file))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid())
            return false;

        apvts.replaceState (tree);
        currentName = file.getFileNameWithoutExtension();
        apvts.state.setProperty (statePresetNameProp, currentName, nullptr);
        return true;
    }
    return false;
}

juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    for (auto& p : factory)
        names.add (p.name);
    names.addArray (getUserPresetNames());
    return names;
}

int PresetManager::indexOfCurrent() const
{
    auto names = getAllPresetNames();
    return names.indexOf (currentName);
}

void PresetManager::stepPreset (int delta)
{
    auto names = getAllPresetNames();
    if (names.isEmpty())
        return;

    int idx = indexOfCurrent();
    if (idx < 0) idx = 0;
    idx = (idx + delta) % names.size();
    if (idx < 0) idx += names.size();

    if (idx < (int) factory.size())
    {
        applyFactoryPreset (idx);
        return;
    }

    const int userIdx = idx - (int) factory.size();
    if (juce::isPositiveAndBelow (userIdx, userFiles.size()))
        loadUserPreset (userFiles.getReference (userIdx));
}

void PresetManager::buildFactoryPresets()
{
    factory.clear();

    factory.push_back (makePreset ("Modern Chug", "Tight Palm-Mute Chug", {
        { ParamIDs::gateThreshold, -38.0f }, { ParamIDs::gateTight, 78.0f }, { ParamIDs::gateRange, 86.0f },
        { ParamIDs::boostDrive, 32.0f }, { ParamIDs::boostTight, 125.0f }, { ParamIDs::boostBite, 48.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 52.0f }, { ParamIDs::dirtTone, 58.0f },
        { ParamIDs::dirtContour, 38.0f }, { ParamIDs::dirtBlend, 80.0f },
        { ParamIDs::dblSpread, 12.0f }, { ParamIDs::dblDetune, 6.0f }, { ParamIDs::dblWidth, 72.0f }, { ParamIDs::dblMonoLow, 150.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 54.0f }, { ParamIDs::cabAir, 48.0f },
        { ParamIDs::eq80, 1.5f }, { ParamIDs::eq400, -1.5f }, { ParamIDs::eq2k5, 1.5f }
    }));

    factory.push_back (makePreset ("Modern Chug", "Drop-C Breakdown", {
        { ParamIDs::gateThreshold, -36.0f }, { ParamIDs::gateTight, 84.0f }, { ParamIDs::gateRange, 90.0f },
        { ParamIDs::boostDrive, 36.0f }, { ParamIDs::boostTight, 140.0f }, { ParamIDs::boostBite, 44.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 28.0f }, { ParamIDs::octSubFilter, 120.0f }, { ParamIDs::octBlend, 70.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 58.0f }, { ParamIDs::dirtTone, 52.0f },
        { ParamIDs::dirtContour, 46.0f }, { ParamIDs::dirtBlend, 84.0f },
        { ParamIDs::dblSpread, 15.0f }, { ParamIDs::dblWidth, 80.0f }, { ParamIDs::dblMonoLow, 165.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 68.0f }, { ParamIDs::cabAir, 42.0f },
        { ParamIDs::eq80, 2.5f }, { ParamIDs::eq160, 1.0f }
    }));

    factory.push_back (makePreset ("Modern Chug", "7-String Surgical Snap", {
        { ParamIDs::gateThreshold, -34.0f }, { ParamIDs::gateTight, 88.0f }, { ParamIDs::gateRange, 92.0f },
        { ParamIDs::boostDrive, 40.0f }, { ParamIDs::boostTight, 155.0f }, { ParamIDs::boostBite, 62.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 50.0f }, { ParamIDs::dirtTone, 64.0f },
        { ParamIDs::dirtContour, 34.0f }, { ParamIDs::dirtBlend, 76.0f },
        { ParamIDs::dblSpread, 11.0f }, { ParamIDs::dblDetune, 5.0f }, { ParamIDs::dblWidth, 70.0f }, { ParamIDs::dblMonoLow, 175.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 48.0f }, { ParamIDs::cabAir, 58.0f },
        { ParamIDs::eq400, -2.0f }, { ParamIDs::eq2k5, 2.5f }, { ParamIDs::eq5k, 1.0f }
    }));

    factory.push_back (makePreset ("Modern Chug", "Modern Djent Gate", {
        { ParamIDs::gateThreshold, -32.0f }, { ParamIDs::gateTight, 92.0f }, { ParamIDs::gateRange, 96.0f },
        { ParamIDs::boostDrive, 44.0f }, { ParamIDs::boostTight, 170.0f }, { ParamIDs::boostBite, 58.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 46.0f }, { ParamIDs::dirtTone, 60.0f },
        { ParamIDs::dirtContour, 52.0f }, { ParamIDs::dirtBlend, 78.0f },
        { ParamIDs::dblSpread, 10.0f }, { ParamIDs::dblWidth, 66.0f }, { ParamIDs::dblMonoLow, 180.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 42.0f }, { ParamIDs::cabAir, 55.0f },
        { ParamIDs::eq80, 1.0f }, { ParamIDs::eq400, -2.5f }, { ParamIDs::eq1k, 1.0f }
    }));

    factory.push_back (makePreset ("Modern Chug", "Tight Preamp Rhythm", {
        { ParamIDs::gateThreshold, -44.0f }, { ParamIDs::gateTight, 64.0f }, { ParamIDs::gateRange, 72.0f },
        { ParamIDs::boostDrive, 24.0f }, { ParamIDs::boostTight, 105.0f }, { ParamIDs::boostBite, 40.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 42.0f }, { ParamIDs::dirtTone, 54.0f },
        { ParamIDs::dirtContour, 40.0f }, { ParamIDs::dirtBlend, 88.0f },
        { ParamIDs::dblSpread, 13.0f }, { ParamIDs::dblWidth, 74.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 50.0f }, { ParamIDs::cabAir, 50.0f }
    }));

    factory.push_back (makePreset ("Thrash & Metal", "Bay Area Thrash", {
        { ParamIDs::gateThreshold, -46.0f }, { ParamIDs::gateTight, 58.0f }, { ParamIDs::gateRange, 70.0f },
        { ParamIDs::boostDrive, 38.0f }, { ParamIDs::boostTight, 95.0f }, { ParamIDs::boostBite, 55.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 56.0f }, { ParamIDs::dirtTone, 62.0f },
        { ParamIDs::dirtContour, 28.0f }, { ParamIDs::dirtBlend, 86.0f },
        { ParamIDs::dblSpread, 16.0f }, { ParamIDs::dblDetune, 8.0f }, { ParamIDs::dblWidth, 82.0f },
        { ParamIDs::cabType, 1.0f }, { ParamIDs::cabThump, 40.0f }, { ParamIDs::cabAir, 60.0f },
        { ParamIDs::eq400, 1.5f }, { ParamIDs::eq2k5, 2.0f }, { ParamIDs::eq5k, 1.5f }
    }));

    factory.push_back (makePreset ("Thrash & Metal", "Scooped Arena Wall", {
        { ParamIDs::gateThreshold, -48.0f }, { ParamIDs::gateTight, 50.0f },
        { ParamIDs::boostDrive, 30.0f }, { ParamIDs::boostTight, 100.0f }, { ParamIDs::boostBite, 36.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 62.0f }, { ParamIDs::dirtTone, 50.0f },
        { ParamIDs::dirtContour, 78.0f }, { ParamIDs::dirtBlend, 90.0f },
        { ParamIDs::dblSpread, 18.0f }, { ParamIDs::dblDetune, 9.0f }, { ParamIDs::dblWidth, 90.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 58.0f }, { ParamIDs::cabAir, 46.0f },
        { ParamIDs::eq80, 3.0f }, { ParamIDs::eq400, -3.5f }, { ParamIDs::eq5k, 2.0f }
    }));

    factory.push_back (makePreset ("Thrash & Metal", "Mid-Bark Classic Crunch", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostDrive, 34.0f }, { ParamIDs::boostTight, 85.0f }, { ParamIDs::boostBite, 50.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 2.0f }, { ParamIDs::dirtGain, 44.0f }, { ParamIDs::dirtTone, 42.0f },
        { ParamIDs::dirtContour, 22.0f }, { ParamIDs::dirtBlend, 84.0f },
        { ParamIDs::dblSpread, 14.0f }, { ParamIDs::dblWidth, 76.0f },
        { ParamIDs::cabType, 1.0f }, { ParamIDs::cabThump, 36.0f }, { ParamIDs::cabAir, 54.0f },
        { ParamIDs::eq400, 2.5f }, { ParamIDs::eq1k, 2.0f }
    }));

    factory.push_back (makePreset ("Thrash & Metal", "Twin-Guitar Thrash", {
        { ParamIDs::gateThreshold, -45.0f }, { ParamIDs::gateTight, 60.0f },
        { ParamIDs::boostDrive, 36.0f }, { ParamIDs::boostBite, 52.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 54.0f }, { ParamIDs::dirtContour, 30.0f },
        { ParamIDs::dblSpread, 20.0f }, { ParamIDs::dblDetune, 11.0f }, { ParamIDs::dblTilt, 48.0f }, { ParamIDs::dblWidth, 94.0f },
        { ParamIDs::cabType, 1.0f }, { ParamIDs::cabAir, 58.0f },
        { ParamIDs::eq2k5, 1.5f }
    }));

    factory.push_back (makePreset ("Doom & Stoner", "Doom Wall Fuzz", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostBypass, 1.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 22.0f }, { ParamIDs::octSubFilter, 150.0f },
        { ParamIDs::dirtVoicing, 3.0f }, { ParamIDs::dirtGain, 72.0f }, { ParamIDs::dirtTone, 40.0f },
        { ParamIDs::dirtContour, 30.0f }, { ParamIDs::dirtBlend, 92.0f },
        { ParamIDs::dblSpread, 17.0f }, { ParamIDs::dblWidth, 84.0f }, { ParamIDs::dblMonoLow, 120.0f },
        { ParamIDs::cabType, 2.0f }, { ParamIDs::cabThump, 74.0f }, { ParamIDs::cabAir, 34.0f },
        { ParamIDs::eq80, 3.5f }, { ParamIDs::eq160, 2.0f }
    }));

    factory.push_back (makePreset ("Doom & Stoner", "Rodent Into Fuzz", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostDrive, 48.0f }, { ParamIDs::boostBite, 46.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 3.0f }, { ParamIDs::dirtGain, 68.0f }, { ParamIDs::dirtTone, 46.0f },
        { ParamIDs::dirtContour, 34.0f }, { ParamIDs::dirtBlend, 88.0f },
        { ParamIDs::dblSpread, 15.0f }, { ParamIDs::dblWidth, 80.0f },
        { ParamIDs::cabType, 2.0f }, { ParamIDs::cabThump, 62.0f }, { ParamIDs::cabAir, 38.0f }
    }));

    factory.push_back (makePreset ("Doom & Stoner", "Sub-Octave Sludge", {
        { ParamIDs::gateThreshold, -50.0f }, { ParamIDs::gateTight, 40.0f }, { ParamIDs::gateRange, 60.0f },
        { ParamIDs::boostDrive, 28.0f }, { ParamIDs::boostTight, 80.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 62.0f }, { ParamIDs::octUp, 12.0f },
        { ParamIDs::octSubFilter, 130.0f }, { ParamIDs::octBlend, 85.0f },
        { ParamIDs::dirtVoicing, 3.0f }, { ParamIDs::dirtGain, 64.0f }, { ParamIDs::dirtTone, 38.0f },
        { ParamIDs::dirtBlend, 86.0f },
        { ParamIDs::dblSpread, 14.0f }, { ParamIDs::dblWidth, 78.0f }, { ParamIDs::dblMonoLow, 130.0f },
        { ParamIDs::cabType, 2.0f }, { ParamIDs::cabThump, 80.0f }, { ParamIDs::cabAir, 32.0f },
        { ParamIDs::eq80, 4.0f }, { ParamIDs::eq160, 2.5f }
    }));

    factory.push_back (makePreset ("Doom & Stoner", "Stoner Baritone Drone", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostDrive, 22.0f }, { ParamIDs::boostTight, 70.0f }, { ParamIDs::boostBite, 28.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 40.0f }, { ParamIDs::octSubFilter, 160.0f },
        { ParamIDs::dirtVoicing, 3.0f }, { ParamIDs::dirtGain, 58.0f }, { ParamIDs::dirtTone, 36.0f },
        { ParamIDs::dirtContour, 26.0f }, { ParamIDs::dirtBlend, 90.0f },
        { ParamIDs::dblSpread, 19.0f }, { ParamIDs::dblWidth, 86.0f }, { ParamIDs::dblMonoLow, 115.0f },
        { ParamIDs::cabType, 2.0f }, { ParamIDs::cabThump, 70.0f }, { ParamIDs::cabAir, 30.0f },
        { ParamIDs::eq160, 2.0f }, { ParamIDs::eq400, 1.5f }
    }));

    factory.push_back (makePreset ("Doom & Stoner", "Octave Fuzz Monolith", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostBypass, 1.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 48.0f }, { ParamIDs::octUp, 36.0f },
        { ParamIDs::octSubFilter, 145.0f }, { ParamIDs::octBlend, 90.0f },
        { ParamIDs::dirtVoicing, 3.0f }, { ParamIDs::dirtGain, 76.0f }, { ParamIDs::dirtTone, 42.0f },
        { ParamIDs::dirtBlend, 94.0f },
        { ParamIDs::dblSpread, 16.0f }, { ParamIDs::dblWidth, 82.0f },
        { ParamIDs::cabType, 2.0f }, { ParamIDs::cabThump, 72.0f }, { ParamIDs::cabAir, 36.0f }
    }));

    factory.push_back (makePreset ("Industrial & Chainsaw", "Stockholm Chainsaw", {
        { ParamIDs::gateThreshold, -40.0f }, { ParamIDs::gateTight, 70.0f }, { ParamIDs::gateRange, 80.0f },
        { ParamIDs::boostDrive, 42.0f }, { ParamIDs::boostTight, 115.0f }, { ParamIDs::boostBite, 60.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 1.0f }, { ParamIDs::dirtGain, 70.0f }, { ParamIDs::dirtTone, 68.0f },
        { ParamIDs::dirtContour, 24.0f }, { ParamIDs::dirtBlend, 92.0f },
        { ParamIDs::dblSpread, 13.0f }, { ParamIDs::dblWidth, 76.0f },
        { ParamIDs::cabType, 3.0f }, { ParamIDs::cabThump, 44.0f }, { ParamIDs::cabAir, 62.0f },
        { ParamIDs::eq400, 2.0f }, { ParamIDs::eq2k5, 3.0f }, { ParamIDs::eq5k, 1.5f }
    }));

    factory.push_back (makePreset ("Industrial & Chainsaw", "Parallel Chainsaw Fuzz", {
        { ParamIDs::gateThreshold, -42.0f }, { ParamIDs::gateTight, 66.0f },
        { ParamIDs::boostDrive, 38.0f }, { ParamIDs::boostBite, 50.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octUp, 24.0f }, { ParamIDs::octBlend, 60.0f },
        { ParamIDs::dirtVoicing, 1.0f }, { ParamIDs::dirtGain, 66.0f }, { ParamIDs::dirtTone, 64.0f },
        { ParamIDs::dirtBlend, 62.0f },
        { ParamIDs::dblSpread, 14.0f }, { ParamIDs::dblWidth, 80.0f },
        { ParamIDs::cabType, 3.0f }, { ParamIDs::cabAir, 58.0f }
    }));

    factory.push_back (makePreset ("Industrial & Chainsaw", "Industrial Machine Riff", {
        { ParamIDs::gateThreshold, -35.0f }, { ParamIDs::gateTight, 86.0f }, { ParamIDs::gateRange, 94.0f },
        { ParamIDs::boostDrive, 46.0f }, { ParamIDs::boostTight, 150.0f }, { ParamIDs::boostBite, 64.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 1.0f }, { ParamIDs::dirtGain, 62.0f }, { ParamIDs::dirtTone, 70.0f },
        { ParamIDs::dirtContour, 48.0f }, { ParamIDs::dirtBlend, 80.0f },
        { ParamIDs::dblSpread, 9.0f }, { ParamIDs::dblWidth, 64.0f }, { ParamIDs::dblMonoLow, 170.0f },
        { ParamIDs::cabType, 3.0f }, { ParamIDs::cabThump, 38.0f }, { ParamIDs::cabAir, 66.0f },
        { ParamIDs::eq2k5, 2.5f }, { ParamIDs::eq5k, 2.0f }
    }));

    factory.push_back (makePreset ("Industrial & Chainsaw", "Nine-Inch Buzzsaw", {
        { ParamIDs::gateThreshold, -39.0f }, { ParamIDs::gateTight, 74.0f },
        { ParamIDs::boostDrive, 50.0f }, { ParamIDs::boostTight, 130.0f }, { ParamIDs::boostBite, 58.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octUp, 18.0f },
        { ParamIDs::dirtVoicing, 1.0f }, { ParamIDs::dirtGain, 74.0f }, { ParamIDs::dirtTone, 72.0f },
        { ParamIDs::dirtContour, 40.0f }, { ParamIDs::dirtBlend, 78.0f },
        { ParamIDs::dblSpread, 12.0f }, { ParamIDs::dblDetune, 8.0f }, { ParamIDs::dblWidth, 78.0f },
        { ParamIDs::cabType, 3.0f }, { ParamIDs::cabAir, 64.0f },
        { ParamIDs::eq1k, 1.5f }, { ParamIDs::eq2k5, 2.5f }
    }));

    factory.push_back (makePreset ("Industrial & Chainsaw", "Cyber Grind Chug", {
        { ParamIDs::gateThreshold, -33.0f }, { ParamIDs::gateTight, 90.0f }, { ParamIDs::gateRange, 95.0f },
        { ParamIDs::boostDrive, 48.0f }, { ParamIDs::boostTight, 165.0f }, { ParamIDs::boostBite, 66.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 1.0f }, { ParamIDs::dirtGain, 60.0f }, { ParamIDs::dirtTone, 66.0f },
        { ParamIDs::dirtContour, 56.0f }, { ParamIDs::dirtBlend, 74.0f },
        { ParamIDs::dblSpread, 8.0f }, { ParamIDs::dblWidth, 60.0f }, { ParamIDs::dblMonoLow, 185.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 40.0f }, { ParamIDs::cabAir, 60.0f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Quad-Tracked Riff Wall", {
        { ParamIDs::gateThreshold, -40.0f }, { ParamIDs::gateTight, 72.0f },
        { ParamIDs::boostDrive, 30.0f }, { ParamIDs::boostTight, 120.0f }, { ParamIDs::boostBite, 46.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 18.0f }, { ParamIDs::octBlend, 55.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 50.0f }, { ParamIDs::dirtBlend, 70.0f },
        { ParamIDs::dblBypass, 0.0f }, { ParamIDs::dblSpread, 22.0f }, { ParamIDs::dblDetune, 12.0f },
        { ParamIDs::dblTilt, 52.0f }, { ParamIDs::dblWidth, 100.0f }, { ParamIDs::dblMonoLow, 155.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 52.0f },
        { ParamIDs::mix, 100.0f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Wide Stereo Doubler", {
        { ParamIDs::gateBypass, 1.0f },
        { ParamIDs::boostBypass, 1.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtBypass, 1.0f },
        { ParamIDs::dblSpread, 24.0f }, { ParamIDs::dblDetune, 14.0f }, { ParamIDs::dblTilt, 60.0f },
        { ParamIDs::dblWidth, 100.0f }, { ParamIDs::dblMonoLow, 145.0f },
        { ParamIDs::cabBypass, 1.0f },
        { ParamIDs::eqBypass, 1.0f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Mono-Punch Parallel Glue", {
        { ParamIDs::gateThreshold, -43.0f }, { ParamIDs::gateTight, 68.0f },
        { ParamIDs::boostDrive, 26.0f }, { ParamIDs::boostTight, 115.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 44.0f }, { ParamIDs::dirtBlend, 55.0f },
        { ParamIDs::dblSpread, 6.0f }, { ParamIDs::dblDetune, 3.0f }, { ParamIDs::dblWidth, 28.0f }, { ParamIDs::dblMonoLow, 200.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 50.0f },
        { ParamIDs::mix, 78.0f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Sub-Weight Riff Thickener", {
        { ParamIDs::gateThreshold, -46.0f }, { ParamIDs::gateTight, 60.0f },
        { ParamIDs::boostDrive, 22.0f }, { ParamIDs::boostTight, 100.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 55.0f }, { ParamIDs::octUp, 8.0f },
        { ParamIDs::octSubFilter, 125.0f }, { ParamIDs::octBlend, 80.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 40.0f }, { ParamIDs::dirtBlend, 68.0f },
        { ParamIDs::dblSpread, 12.0f }, { ParamIDs::dblWidth, 70.0f }, { ParamIDs::dblMonoLow, 160.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 72.0f },
        { ParamIDs::eq80, 3.0f }, { ParamIDs::eq160, 1.5f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Amp-Ready Pedalboard (No Cab)", {
        { ParamIDs::gateThreshold, -41.0f }, { ParamIDs::gateTight, 74.0f },
        { ParamIDs::boostDrive, 34.0f }, { ParamIDs::boostTight, 120.0f }, { ParamIDs::boostBite, 50.0f },
        { ParamIDs::octBypass, 1.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 48.0f }, { ParamIDs::dirtBlend, 76.0f },
        { ParamIDs::dblSpread, 13.0f }, { ParamIDs::dblWidth, 74.0f },
        { ParamIDs::cabBypass, 1.0f },
        { ParamIDs::eqBypass, 0.0f }, { ParamIDs::eq2k5, 1.0f }
    }));

    factory.push_back (makePreset ("Modern Chug", "Low-Tune Chug Wall", {
        { ParamIDs::gateThreshold, -37.0f }, { ParamIDs::gateTight, 82.0f }, { ParamIDs::gateRange, 88.0f },
        { ParamIDs::boostDrive, 34.0f }, { ParamIDs::boostTight, 135.0f }, { ParamIDs::boostBite, 46.0f },
        { ParamIDs::octBypass, 0.0f }, { ParamIDs::octSub, 34.0f }, { ParamIDs::octSubFilter, 118.0f },
        { ParamIDs::dirtVoicing, 0.0f }, { ParamIDs::dirtGain, 55.0f }, { ParamIDs::dirtBlend, 82.0f },
        { ParamIDs::dblSpread, 16.0f }, { ParamIDs::dblWidth, 84.0f }, { ParamIDs::dblMonoLow, 170.0f },
        { ParamIDs::cabType, 0.0f }, { ParamIDs::cabThump, 70.0f }, { ParamIDs::cabAir, 44.0f },
        { ParamIDs::eq80, 2.0f }
    }));

    factory.push_back (makePreset ("Riffinator Fatteners", "Default Board", {
        { ParamIDs::mix, 100.0f }
    }));
}
