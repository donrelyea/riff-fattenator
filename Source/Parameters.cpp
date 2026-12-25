#include "Parameters.h"

namespace rf
{
namespace
{
juce::String dbLabel (float v, int)
{
    return juce::String (v, 1) + " dB";
}

juce::String pctLabel (float v, int)
{
    return juce::String (juce::roundToInt (v)) + " %";
}

juce::String hzLabel (float v, int)
{
    return juce::String (juce::roundToInt (v)) + " Hz";
}

juce::String msLabel (float v, int)
{
    return juce::String (v, 1) + " ms";
}

juce::String centLabel (float v, int)
{
    return juce::String (v, 1) + " ct";
}

std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id,
                                                      const juce::String& name,
                                                      juce::NormalisableRange<float> range,
                                                      float def,
                                                      std::function<juce::String (float, int)> fmt)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (fmt)));
}

std::unique_ptr<juce::AudioParameterBool> makeBool (const juce::String& id, const juce::String& name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back (makeFloat (ParameterIds::inputTrim, "Input Trim", { -24.0f, 12.0f, 0.01f }, 0.0f, dbLabel));
    p.push_back (makeFloat (ParameterIds::outputTrim, "Output Trim", { -24.0f, 12.0f, 0.01f }, 0.0f, dbLabel));
    p.push_back (makeFloat (ParameterIds::mix, "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, pctLabel));

    p.push_back (makeBool (ParameterIds::gateOn, "Gate On", true));
    p.push_back (makeFloat (ParameterIds::gateThreshold, "Gate Threshold", { -80.0f, 0.0f, 0.1f }, -48.0f, dbLabel));
    p.push_back (makeFloat (ParameterIds::gateTight, "Gate Tight", { 0.0f, 100.0f, 0.1f }, 62.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::gateRange, "Gate Range", { 0.0f, 100.0f, 0.1f }, 78.0f, pctLabel));

    p.push_back (makeBool (ParameterIds::boostOn, "Boost On", true));
    p.push_back (makeFloat (ParameterIds::boostDrive, "Boost Drive", { 0.0f, 100.0f, 0.1f }, 28.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::boostTight, "Boost Tight", { 60.0f, 240.0f, 0.1f }, 110.0f, hzLabel));
    p.push_back (makeFloat (ParameterIds::boostBite, "Boost Bite", { 0.0f, 100.0f, 0.1f }, 42.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::boostLevel, "Boost Level", { -24.0f, 12.0f, 0.01f }, 0.0f, dbLabel));

    p.push_back (makeBool (ParameterIds::subOn, "Sub On", false));
    p.push_back (makeFloat (ParameterIds::subMinus, "Sub -1", { 0.0f, 100.0f, 0.1f }, 0.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::octPlus, "Oct +1", { 0.0f, 100.0f, 0.1f }, 0.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::subFilter, "Sub Filter", { 80.0f, 400.0f, 0.1f }, 180.0f, hzLabel));
    p.push_back (makeFloat (ParameterIds::subBlend, "Sub Blend", { 0.0f, 100.0f, 0.1f }, 100.0f, pctLabel));

    p.push_back (makeBool (ParameterIds::dirtOn, "Dirt On", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIds::dirtVoicing, 1 }, "Dirt Voicing",
        juce::StringArray { "Tight Chug", "Chainsaw", "Rodent Crunch", "Doom Fuzz" }, 0));
    p.push_back (makeFloat (ParameterIds::dirtGain, "Dirt Gain", { 0.0f, 100.0f, 0.1f }, 58.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dirtTone, "Dirt Tone", { 0.0f, 100.0f, 0.1f }, 52.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dirtContour, "Dirt Contour", { 0.0f, 100.0f, 0.1f }, 48.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dirtBlend, "Dirt Blend", { 0.0f, 100.0f, 0.1f }, 82.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dirtLevel, "Dirt Level", { -24.0f, 12.0f, 0.01f }, -2.0f, dbLabel));

    p.push_back (makeBool (ParameterIds::dblOn, "Doubler On", true));
    p.push_back (makeFloat (ParameterIds::dblSpread, "Doubler Spread", { 0.0f, 28.0f, 0.01f }, 12.0f, msLabel));
    p.push_back (makeFloat (ParameterIds::dblDetune, "Doubler Detune", { 0.0f, 18.0f, 0.01f }, 7.0f, centLabel));
    p.push_back (makeFloat (ParameterIds::dblTilt, "Doubler Tilt", { 0.0f, 100.0f, 0.1f }, 40.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dblWidth, "Doubler Width", { 0.0f, 100.0f, 0.1f }, 72.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::dblMonoLow, "Doubler Mono Low", { 80.0f, 250.0f, 0.1f }, 140.0f, hzLabel));

    p.push_back (makeBool (ParameterIds::cabOn, "Cab On", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIds::cabType, 1 }, "Cab Type",
        juce::StringArray { "4x12 Modern", "4x12 Vintage", "4x12 Doom", "2x12 Industrial" }, 0));
    p.push_back (makeFloat (ParameterIds::cabThump, "Cab Thump", { 0.0f, 100.0f, 0.1f }, 38.0f, pctLabel));
    p.push_back (makeFloat (ParameterIds::cabAir, "Cab Air", { 0.0f, 100.0f, 0.1f }, 46.0f, pctLabel));

    p.push_back (makeBool (ParameterIds::eqOn, "EQ On", true));
    for (int i = 0; i < kNumEqBands; ++i)
        p.push_back (makeFloat (kEqBandIds[static_cast<size_t> (i)],
                                juce::String ("EQ ") + kEqBandLabels[static_cast<size_t> (i)],
                                { -12.0f, 12.0f, 0.01f }, 0.0f, dbLabel));

    p.push_back (makeBool (ParameterIds::limiterOn, "Limiter On", true));
    p.push_back (makeFloat (ParameterIds::limiterCeiling, "Limiter Ceiling", { -12.0f, -0.1f, 0.01f }, -0.3f, dbLabel));

    return { p.begin(), p.end() };
}
} // namespace rf
