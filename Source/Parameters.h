#pragma once

#include <JuceHeader.h>

namespace ParamIDs
{
    inline constexpr auto inputTrim     = "inputTrim";
    inline constexpr auto mix           = "mix";
    inline constexpr auto outputTrim    = "outputTrim";

    inline constexpr auto gateBypass    = "gateBypass";
    inline constexpr auto gateThreshold = "gateThreshold";
    inline constexpr auto gateTight     = "gateTight";
    inline constexpr auto gateRange     = "gateRange";

    inline constexpr auto boostBypass   = "boostBypass";
    inline constexpr auto boostDrive    = "boostDrive";
    inline constexpr auto boostTight    = "boostTight";
    inline constexpr auto boostBite     = "boostBite";
    inline constexpr auto boostLevel    = "boostLevel";

    inline constexpr auto octBypass     = "octBypass";
    inline constexpr auto octSub        = "octSub";
    inline constexpr auto octUp         = "octUp";
    inline constexpr auto octSubFilter  = "octSubFilter";
    inline constexpr auto octBlend      = "octBlend";

    inline constexpr auto dirtBypass    = "dirtBypass";
    inline constexpr auto dirtVoicing   = "dirtVoicing";
    inline constexpr auto dirtGain      = "dirtGain";
    inline constexpr auto dirtTone      = "dirtTone";
    inline constexpr auto dirtContour   = "dirtContour";
    inline constexpr auto dirtBlend     = "dirtBlend";
    inline constexpr auto dirtLevel     = "dirtLevel";

    inline constexpr auto dblBypass     = "dblBypass";
    inline constexpr auto dblSpread     = "dblSpread";
    inline constexpr auto dblDetune     = "dblDetune";
    inline constexpr auto dblTilt       = "dblTilt";
    inline constexpr auto dblWidth      = "dblWidth";
    inline constexpr auto dblMonoLow    = "dblMonoLow";

    inline constexpr auto cabBypass     = "cabBypass";
    inline constexpr auto cabType       = "cabType";
    inline constexpr auto cabThump      = "cabThump";
    inline constexpr auto cabAir        = "cabAir";

    inline constexpr auto eqBypass      = "eqBypass";
    inline constexpr auto eq80          = "eq80";
    inline constexpr auto eq160         = "eq160";
    inline constexpr auto eq400         = "eq400";
    inline constexpr auto eq1k          = "eq1k";
    inline constexpr auto eq2k5         = "eq2k5";
    inline constexpr auto eq5k          = "eq5k";
    inline constexpr auto eq10k         = "eq10k";

    inline constexpr auto limitOn       = "limitOn";
    inline constexpr auto limitCeiling  = "limitCeiling";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using APF   = juce::AudioParameterFloat;
    using APB   = juce::AudioParameterBool;
    using APC   = juce::AudioParameterChoice;
    using Range = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto dbRange = [] (float lo, float hi) { return Range (lo, hi, 0.01f); };
    auto pct     = [] { return Range (0.0f, 100.0f, 0.1f); };

    params.push_back (std::make_unique<APF> (ParamIDs::inputTrim,  "Input Trim",  dbRange (-24.0f, 12.0f), 0.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<APF> (ParamIDs::mix,        "Mix",         pct(), 100.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::outputTrim, "Output Trim", dbRange (-24.0f, 12.0f), 0.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<APB> (ParamIDs::gateBypass,    "Gate Bypass", false));
    params.push_back (std::make_unique<APF> (ParamIDs::gateThreshold, "Gate Threshold", dbRange (-80.0f, 0.0f), -42.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<APF> (ParamIDs::gateTight,     "Gate Tight", pct(), 62.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::gateRange,     "Gate Range", pct(), 78.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<APB> (ParamIDs::boostBypass, "Boost Bypass", false));
    params.push_back (std::make_unique<APF> (ParamIDs::boostDrive,  "Boost Drive", pct(), 28.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::boostTight,  "Boost Tight", Range (60.0f, 240.0f, 0.1f), 110.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<APF> (ParamIDs::boostBite,   "Boost Bite", pct(), 42.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::boostLevel,  "Boost Level", dbRange (-18.0f, 12.0f), 0.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<APB> (ParamIDs::octBypass,    "Octave Bypass", true));
    params.push_back (std::make_unique<APF> (ParamIDs::octSub,       "Sub -1", pct(), 0.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::octUp,        "Oct +1", pct(), 0.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::octSubFilter, "Sub Filter", Range (60.0f, 280.0f, 0.1f), 140.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<APF> (ParamIDs::octBlend,     "Octave Blend", pct(), 100.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<APB> (ParamIDs::dirtBypass,  "Dirt Bypass", false));
    params.push_back (std::make_unique<APC> (ParamIDs::dirtVoicing, "Dirt Voicing",
                                             juce::StringArray { "Tight Chug", "Chainsaw", "Rodent Crunch", "Doom Fuzz" }, 0));
    params.push_back (std::make_unique<APF> (ParamIDs::dirtGain,    "Dirt Gain", pct(), 48.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dirtTone,    "Dirt Tone", pct(), 55.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dirtContour, "Dirt Contour", pct(), 42.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dirtBlend,   "Dirt Blend", pct(), 82.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dirtLevel,   "Dirt Level", dbRange (-18.0f, 12.0f), -1.5f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<APB> (ParamIDs::dblBypass,  "Doubler Bypass", false));
    params.push_back (std::make_unique<APF> (ParamIDs::dblSpread,  "Spread", Range (0.0f, 28.0f, 0.01f), 14.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("ms")));
    params.push_back (std::make_unique<APF> (ParamIDs::dblDetune,  "Detune", Range (0.0f, 18.0f, 0.01f), 7.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("ct")));
    params.push_back (std::make_unique<APF> (ParamIDs::dblTilt,    "Tilt", pct(), 38.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dblWidth,   "Width", pct(), 78.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::dblMonoLow, "Mono Low", Range (80.0f, 250.0f, 0.1f), 140.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<APB> (ParamIDs::cabBypass, "Cab Bypass", false));
    params.push_back (std::make_unique<APC> (ParamIDs::cabType,   "Cab Type",
                                             juce::StringArray { "4x12 Modern", "4x12 Vintage", "4x12 Doom", "2x12 Industrial" }, 0));
    params.push_back (std::make_unique<APF> (ParamIDs::cabThump,  "Thump", pct(), 46.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<APF> (ParamIDs::cabAir,    "Air", pct(), 52.0f,
                                             juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<APB> (ParamIDs::eqBypass, "EQ Bypass", false));
    auto eqAttr = juce::AudioParameterFloatAttributes().withLabel ("dB");
    params.push_back (std::make_unique<APF> (ParamIDs::eq80,  "EQ 80",   dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq160, "EQ 160",  dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq400, "EQ 400",  dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq1k,  "EQ 1k",   dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq2k5, "EQ 2.5k", dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq5k,  "EQ 5k",   dbRange (-12.0f, 12.0f), 0.0f, eqAttr));
    params.push_back (std::make_unique<APF> (ParamIDs::eq10k, "EQ 10k",  dbRange (-12.0f, 12.0f), 0.0f, eqAttr));

    params.push_back (std::make_unique<APB> (ParamIDs::limitOn, "Limiter", true));
    params.push_back (std::make_unique<APF> (ParamIDs::limitCeiling, "Ceiling", dbRange (-12.0f, -0.1f), -0.3f,
                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return { params.begin(), params.end() };
}

inline juce::StringArray graphicEqParamIDs()
{
    return { ParamIDs::eq80, ParamIDs::eq160, ParamIDs::eq400, ParamIDs::eq1k,
             ParamIDs::eq2k5, ParamIDs::eq5k, ParamIDs::eq10k };
}
