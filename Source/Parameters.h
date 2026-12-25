#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace rf
{
inline constexpr int kNumEqBands = 7;
inline constexpr int kNumDirtVoicings = 4;
inline constexpr int kNumCabTypes = 4;
inline constexpr int kNumPedals = 6;

inline constexpr std::array<float, kNumEqBands> kEqFrequencies {{
    80.0f, 160.0f, 400.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f
}};

inline constexpr std::array<const char*, kNumEqBands> kEqBandIds {{
    "eq80", "eq160", "eq400", "eq1k", "eq2k5", "eq5k", "eq10k"
}};

inline constexpr std::array<const char*, kNumEqBands> kEqBandLabels {{
    "80", "160", "400", "1k", "2.5k", "5k", "10k"
}};

inline constexpr std::array<const char*, kNumDirtVoicings> kDirtVoicingNames {{
    "Tight Chug", "Chainsaw", "Rodent Crunch", "Doom Fuzz"
}};

inline constexpr std::array<const char*, kNumCabTypes> kCabTypeNames {{
    "4x12 Modern", "4x12 Vintage", "4x12 Doom", "2x12 Industrial"
}};

inline constexpr std::array<const char*, kNumPedals> kPedalOnIds {{
    "gateOn", "boostOn", "subOn", "dirtOn", "dblOn", "cabOn"
}};

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

struct ParameterIds
{
    static constexpr const char* inputTrim = "inputTrim";
    static constexpr const char* outputTrim = "outputTrim";
    static constexpr const char* mix = "mix";

    static constexpr const char* gateOn = "gateOn";
    static constexpr const char* gateThreshold = "gateThreshold";
    static constexpr const char* gateTight = "gateTight";
    static constexpr const char* gateRange = "gateRange";

    static constexpr const char* boostOn = "boostOn";
    static constexpr const char* boostDrive = "boostDrive";
    static constexpr const char* boostTight = "boostTight";
    static constexpr const char* boostBite = "boostBite";
    static constexpr const char* boostLevel = "boostLevel";

    static constexpr const char* subOn = "subOn";
    static constexpr const char* subMinus = "subMinus";
    static constexpr const char* octPlus = "octPlus";
    static constexpr const char* subFilter = "subFilter";
    static constexpr const char* subBlend = "subBlend";

    static constexpr const char* dirtOn = "dirtOn";
    static constexpr const char* dirtVoicing = "dirtVoicing";
    static constexpr const char* dirtGain = "dirtGain";
    static constexpr const char* dirtTone = "dirtTone";
    static constexpr const char* dirtContour = "dirtContour";
    static constexpr const char* dirtBlend = "dirtBlend";
    static constexpr const char* dirtLevel = "dirtLevel";

    static constexpr const char* dblOn = "dblOn";
    static constexpr const char* dblSpread = "dblSpread";
    static constexpr const char* dblDetune = "dblDetune";
    static constexpr const char* dblTilt = "dblTilt";
    static constexpr const char* dblWidth = "dblWidth";
    static constexpr const char* dblMonoLow = "dblMonoLow";

    static constexpr const char* cabOn = "cabOn";
    static constexpr const char* cabType = "cabType";
    static constexpr const char* cabThump = "cabThump";
    static constexpr const char* cabAir = "cabAir";

    static constexpr const char* eqOn = "eqOn";
    static constexpr const char* limiterOn = "limiterOn";
    static constexpr const char* limiterCeiling = "limiterCeiling";
};
} // namespace rf
