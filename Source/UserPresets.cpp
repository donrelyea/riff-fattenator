#include "UserPresets.h"

namespace rf
{
namespace
{
juce::File gDirectoryOverride;
}

juce::File getDefaultUserPresetDirectory()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Relyea").getChildFile ("Riff Fattenator").getChildFile ("Presets");
}

void setUserPresetDirectoryOverride (const juce::File& directory)
{
    gDirectoryOverride = directory;
}

juce::File getUserPresetDirectory()
{
    if (gDirectoryOverride != juce::File())
        return gDirectoryOverride;
    return getDefaultUserPresetDirectory();
}

std::vector<UserPresetInfo> scanUserPresets()
{
    std::vector<UserPresetInfo> presets;
    auto dir = getUserPresetDirectory();
    if (! dir.isDirectory())
        return presets;

    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.rfpreset");
    files.sort();
    for (const auto& file : files)
        presets.push_back ({ file.getFileNameWithoutExtension(), file });
    return presets;
}

bool saveUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file, const juce::String& presetName)
{
    auto parent = file.getParentDirectory();
    if (! parent.exists() && ! parent.createDirectory())
        return false;

    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr)
        return false;

    xml->setTagName ("RFPreset");
    return xml->writeTo (file);
}

bool loadUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr)
        return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid())
        return false;

    if (tree.hasType ("RFPreset"))
    {
        juce::ValueTree restored (apvts.state.getType());
        restored.copyPropertiesFrom (tree, nullptr);
        for (int i = 0; i < tree.getNumChildren(); ++i)
            restored.appendChild (tree.getChild (i).createCopy(), nullptr);
        tree = restored;
    }
    else if (! tree.hasType (apvts.state.getType()))
    {
        return false;
    }

    apvts.replaceState (tree);
    return true;
}
} // namespace rf
