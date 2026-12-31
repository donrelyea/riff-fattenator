#pragma once

#include "Parameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace rf
{
struct FactoryPreset
{
    const char* name = "";
    const char* category = "";
};

const std::vector<FactoryPreset>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index);
void resetToDefaults (juce::AudioProcessorValueTreeState& apvts);
} // namespace rf
