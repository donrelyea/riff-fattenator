#pragma once

#include <JuceHeader.h>
#include <map>

struct FactoryPreset
{
    juce::String category;
    juce::String name;
    std::map<juce::String, float> values; // actual parameter values (not normalised)
};

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factory; }
    juce::StringArray getUserPresetNames() const;
    juce::File getUserPresetDirectory() const;

    int getNumFactory() const noexcept { return (int) factory.size(); }
    juce::String getCurrentPresetName() const { return currentName; }
    void setCurrentPresetName (const juce::String& name) { currentName = name; }

    void applyFactoryPreset (int index);
    void applyDefaults();
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    void refreshUserPresets();

    juce::StringArray getAllPresetNames() const;
    int indexOfCurrent() const;
    void stepPreset (int delta);

    static constexpr const char* statePresetNameProp = "currentPresetName";

private:
    void setParam (const juce::String& id, float actualValue);
    void buildFactoryPresets();

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<FactoryPreset> factory;
    juce::Array<juce::File> userFiles;
    juce::String currentName { "Tight Palm-Mute Chug" };
};
