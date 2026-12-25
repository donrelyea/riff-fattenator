#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace rf
{
struct UserPresetInfo
{
    juce::String name;
    juce::File file;
};

juce::File getDefaultUserPresetDirectory();
void setUserPresetDirectoryOverride (const juce::File& directory);
juce::File getUserPresetDirectory();
std::vector<UserPresetInfo> scanUserPresets();
bool saveUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file, const juce::String& presetName);
bool loadUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file);
} // namespace rf
