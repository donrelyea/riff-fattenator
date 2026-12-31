#include "Presets.h"
#include <map>

namespace rf
{
namespace
{
using Patch = std::map<juce::String, float>;

void setParam (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float denorm)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (denorm));
}

Patch basePatch()
{
    Patch p;
    p[ParameterIds::inputTrim] = 0.0f;
    p[ParameterIds::outputTrim] = 0.0f;
    p[ParameterIds::mix] = 100.0f;
    p[ParameterIds::gateOn] = 1.0f;
    p[ParameterIds::gateThreshold] = -48.0f;
    p[ParameterIds::gateTight] = 62.0f;
    p[ParameterIds::gateRange] = 78.0f;
    p[ParameterIds::boostOn] = 1.0f;
    p[ParameterIds::boostDrive] = 28.0f;
    p[ParameterIds::boostTight] = 110.0f;
    p[ParameterIds::boostBite] = 42.0f;
    p[ParameterIds::boostLevel] = 0.0f;
    p[ParameterIds::subOn] = 0.0f;
    p[ParameterIds::subMinus] = 0.0f;
    p[ParameterIds::octPlus] = 0.0f;
    p[ParameterIds::subFilter] = 180.0f;
    p[ParameterIds::subBlend] = 100.0f;
    p[ParameterIds::dirtOn] = 1.0f;
    p[ParameterIds::dirtVoicing] = 0.0f;
    p[ParameterIds::dirtGain] = 58.0f;
    p[ParameterIds::dirtTone] = 52.0f;
    p[ParameterIds::dirtContour] = 48.0f;
    p[ParameterIds::dirtBlend] = 82.0f;
    p[ParameterIds::dirtLevel] = -2.0f;
    p[ParameterIds::dblOn] = 1.0f;
    p[ParameterIds::dblSpread] = 12.0f;
    p[ParameterIds::dblDetune] = 7.0f;
    p[ParameterIds::dblTilt] = 40.0f;
    p[ParameterIds::dblWidth] = 72.0f;
    p[ParameterIds::dblMonoLow] = 140.0f;
    p[ParameterIds::cabOn] = 1.0f;
    p[ParameterIds::cabType] = 0.0f;
    p[ParameterIds::cabThump] = 38.0f;
    p[ParameterIds::cabAir] = 46.0f;
    p[ParameterIds::eqOn] = 1.0f;
    for (auto* id : kEqBandIds)
        p[id] = 0.0f;
    p[ParameterIds::limiterOn] = 1.0f;
    p[ParameterIds::limiterCeiling] = -0.3f;
    return p;
}

void applyPatch (juce::AudioProcessorValueTreeState& apvts, const Patch& patch)
{
    resetToDefaults (apvts);
    for (const auto& kv : patch)
        setParam (apvts, kv.first, kv.second);
}

Patch with (Patch p, std::initializer_list<std::pair<const char*, float>> overrides)
{
    for (const auto& kv : overrides)
        p[kv.first] = kv.second;
    return p;
}

const std::vector<FactoryPreset>& presetsMeta()
{
    static const std::vector<FactoryPreset> meta {
        { "Init", "Factory" },
        { "Tight Palm-Mute Chug", "Modern Chug" },
        { "Drop-C Breakdown", "Modern Chug" },
        { "7-String Surgical Snap", "Modern Chug" },
        { "Modern Djent Gate", "Modern Chug" },
        { "Tight Preamp Rhythm", "Modern Chug" },
        { "Bay Area Thrash", "Thrash & Metal" },
        { "Scooped Arena Wall", "Thrash & Metal" },
        { "Mid-Bark Classic Crunch", "Thrash & Metal" },
        { "Twin-Guitar Thrash", "Thrash & Metal" },
        { "Doom Wall Fuzz", "Doom & Stoner" },
        { "Rodent Into Fuzz", "Doom & Stoner" },
        { "Sub-Octave Sludge", "Doom & Stoner" },
        { "Stoner Baritone Drone", "Doom & Stoner" },
        { "Octave Fuzz Monolith", "Doom & Stoner" },
        { "Stockholm Chainsaw", "Industrial & Chainsaw" },
        { "Parallel Chainsaw Fuzz", "Industrial & Chainsaw" },
        { "Industrial Machine Riff", "Industrial & Chainsaw" },
        { "Nine-Inch Buzzsaw", "Industrial & Chainsaw" },
        { "Cyber Grind Chug", "Industrial & Chainsaw" },
        { "Quad-Tracked Riff Wall", "Riffinator Fatteners" },
        { "Wide Stereo Doubler", "Riffinator Fatteners" },
        { "Mono-Punch Parallel Glue", "Riffinator Fatteners" },
        { "Sub-Weight Riff Thickener", "Riffinator Fatteners" },
        { "Amp-Ready Pedalboard (No Cab)", "Riffinator Fatteners" },
        { "Surgical Gate Rhythm", "Modern Chug" },
        { "Arena Double Stack", "Thrash & Metal" },
        { "Fuzz Octave Doom", "Doom & Stoner" }
    };
    return meta;
}

Patch patchFor (int index)
{
    auto p = basePatch();
    switch (index)
    {
        case 0: // Init
            return p;
        case 1: // Tight Palm-Mute Chug
            return with (p, {
                { ParameterIds::gateThreshold, -42.0f }, { ParameterIds::gateTight, 88.0f }, { ParameterIds::gateRange, 92.0f },
                { ParameterIds::boostDrive, 34.0f }, { ParameterIds::boostTight, 140.0f }, { ParameterIds::boostBite, 58.0f },
                { ParameterIds::dirtGain, 64.0f }, { ParameterIds::dirtTone, 58.0f }, { ParameterIds::dirtContour, 38.0f },
                { ParameterIds::dirtBlend, 78.0f }, { ParameterIds::dblSpread, 9.0f }, { ParameterIds::dblWidth, 64.0f },
                { ParameterIds::cabThump, 52.0f }, { "eq80", 1.5f }, { "eq400", -2.0f }, { "eq2k5", 2.0f }
            });
        case 2: // Drop-C Breakdown
            return with (p, {
                { ParameterIds::gateThreshold, -40.0f }, { ParameterIds::gateTight, 84.0f },
                { ParameterIds::boostTight, 155.0f }, { ParameterIds::boostDrive, 40.0f },
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 28.0f }, { ParameterIds::subFilter, 150.0f },
                { ParameterIds::dirtGain, 70.0f }, { ParameterIds::dirtContour, 34.0f },
                { ParameterIds::dblMonoLow, 170.0f }, { ParameterIds::cabThump, 62.0f }, { ParameterIds::cabType, 0.0f },
                { "eq80", 3.0f }, { "eq160", 1.5f }, { "eq400", -2.5f }
            });
        case 3: // 7-String Surgical Snap
            return with (p, {
                { ParameterIds::gateThreshold, -38.0f }, { ParameterIds::gateTight, 92.0f }, { ParameterIds::gateRange, 96.0f },
                { ParameterIds::boostTight, 175.0f }, { ParameterIds::boostBite, 70.0f }, { ParameterIds::boostDrive, 22.0f },
                { ParameterIds::dirtGain, 55.0f }, { ParameterIds::dirtTone, 64.0f }, { ParameterIds::dirtBlend, 70.0f },
                { ParameterIds::dblSpread, 7.0f }, { ParameterIds::dblWidth, 58.0f }, { ParameterIds::cabAir, 38.0f },
                { "eq160", -1.5f }, { "eq1k", 1.5f }, { "eq5k", 2.0f }
            });
        case 4: // Modern Djent Gate
            return with (p, {
                { ParameterIds::gateThreshold, -36.0f }, { ParameterIds::gateTight, 96.0f }, { ParameterIds::gateRange, 100.0f },
                { ParameterIds::boostTight, 190.0f }, { ParameterIds::boostBite, 64.0f },
                { ParameterIds::dirtGain, 72.0f }, { ParameterIds::dirtTone, 60.0f }, { ParameterIds::dirtContour, 30.0f },
                { ParameterIds::dblOn, 0.0f }, { ParameterIds::cabThump, 44.0f },
                { "eq80", 2.0f }, { "eq400", -3.0f }, { "eq2k5", 2.5f }
            });
        case 5: // Tight Preamp Rhythm
            return with (p, {
                { ParameterIds::boostDrive, 18.0f }, { ParameterIds::boostTight, 120.0f },
                { ParameterIds::dirtGain, 48.0f }, { ParameterIds::dirtBlend, 68.0f }, { ParameterIds::dirtTone, 50.0f },
                { ParameterIds::dblWidth, 50.0f }, { ParameterIds::cabType, 0.0f }
            });
        case 6: // Bay Area Thrash
            return with (p, {
                { ParameterIds::gateTight, 70.0f }, { ParameterIds::boostDrive, 36.0f }, { ParameterIds::boostBite, 62.0f },
                { ParameterIds::dirtVoicing, 0.0f }, { ParameterIds::dirtGain, 60.0f }, { ParameterIds::dirtTone, 66.0f },
                { ParameterIds::dirtContour, 58.0f }, { ParameterIds::cabType, 1.0f }, { ParameterIds::dblSpread, 11.0f },
                { "eq400", 1.5f }, { "eq1k", 2.0f }, { "eq2k5", 1.5f }
            });
        case 7: // Scooped Arena Wall
            return with (p, {
                { ParameterIds::dirtGain, 74.0f }, { ParameterIds::dirtContour, 18.0f }, { ParameterIds::dirtTone, 70.0f },
                { ParameterIds::dblSpread, 16.0f }, { ParameterIds::dblWidth, 88.0f }, { ParameterIds::dblDetune, 9.0f },
                { ParameterIds::cabType, 0.0f }, { "eq80", 3.5f }, { "eq400", -4.0f }, { "eq1k", -2.0f }, { "eq5k", 3.0f }
            });
        case 8: // Mid-Bark Classic Crunch
            return with (p, {
                { ParameterIds::gateOn, 0.0f }, { ParameterIds::boostDrive, 44.0f }, { ParameterIds::boostBite, 50.0f },
                { ParameterIds::dirtVoicing, 2.0f }, { ParameterIds::dirtGain, 46.0f }, { ParameterIds::dirtContour, 68.0f },
                { ParameterIds::dirtBlend, 74.0f }, { ParameterIds::cabType, 1.0f }, { ParameterIds::dblWidth, 46.0f },
                { "eq400", 2.5f }, { "eq1k", 2.0f }
            });
        case 9: // Twin-Guitar Thrash
            return with (p, {
                { ParameterIds::dirtGain, 58.0f }, { ParameterIds::dirtTone, 62.0f },
                { ParameterIds::dblSpread, 18.0f }, { ParameterIds::dblDetune, 11.0f }, { ParameterIds::dblWidth, 92.0f },
                { ParameterIds::dblTilt, 55.0f }, { ParameterIds::cabType, 1.0f }
            });
        case 10: // Doom Wall Fuzz
            return with (p, {
                { ParameterIds::gateOn, 0.0f }, { ParameterIds::boostOn, 0.0f },
                { ParameterIds::dirtVoicing, 3.0f }, { ParameterIds::dirtGain, 82.0f }, { ParameterIds::dirtTone, 38.0f },
                { ParameterIds::dirtContour, 62.0f }, { ParameterIds::dirtBlend, 90.0f },
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 22.0f }, { ParameterIds::subFilter, 160.0f },
                { ParameterIds::cabType, 2.0f }, { ParameterIds::cabThump, 70.0f }, { ParameterIds::cabAir, 62.0f },
                { ParameterIds::dblSpread, 20.0f }, { ParameterIds::dblWidth, 80.0f }
            });
        case 11: // Rodent Into Fuzz
            return with (p, {
                { ParameterIds::boostDrive, 52.0f }, { ParameterIds::dirtVoicing, 2.0f }, { ParameterIds::dirtGain, 68.0f },
                { ParameterIds::dirtTone, 44.0f }, { ParameterIds::cabType, 2.0f }, { ParameterIds::gateOn, 0.0f }
            });
        case 12: // Sub-Octave Sludge
            return with (p, {
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 62.0f }, { ParameterIds::octPlus, 12.0f },
                { ParameterIds::subFilter, 140.0f }, { ParameterIds::dirtVoicing, 3.0f }, { ParameterIds::dirtGain, 70.0f },
                { ParameterIds::cabType, 2.0f }, { ParameterIds::cabThump, 74.0f }, { ParameterIds::dblMonoLow, 200.0f }
            });
        case 13: // Stoner Baritone Drone
            return with (p, {
                { ParameterIds::gateOn, 0.0f }, { ParameterIds::boostDrive, 30.0f }, { ParameterIds::boostTight, 80.0f },
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 40.0f }, { ParameterIds::dirtVoicing, 3.0f },
                { ParameterIds::dirtGain, 64.0f }, { ParameterIds::dirtTone, 34.0f }, { ParameterIds::cabType, 2.0f },
                { ParameterIds::dblSpread, 22.0f }, { ParameterIds::dblWidth, 76.0f }
            });
        case 14: // Octave Fuzz Monolith
            return with (p, {
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 35.0f }, { ParameterIds::octPlus, 48.0f },
                { ParameterIds::dirtVoicing, 3.0f }, { ParameterIds::dirtGain, 88.0f }, { ParameterIds::dirtBlend, 94.0f },
                { ParameterIds::cabType, 2.0f }, { ParameterIds::dblWidth, 70.0f }, { ParameterIds::gateOn, 0.0f }
            });
        case 15: // Stockholm Chainsaw
            return with (p, {
                { ParameterIds::boostDrive, 20.0f }, { ParameterIds::dirtVoicing, 1.0f }, { ParameterIds::dirtGain, 78.0f },
                { ParameterIds::dirtTone, 72.0f }, { ParameterIds::dirtContour, 70.0f }, { ParameterIds::dirtBlend, 92.0f },
                { ParameterIds::cabType, 3.0f }, { ParameterIds::cabAir, 28.0f }, { ParameterIds::dblWidth, 60.0f },
                { "eq400", 3.0f }, { "eq2k5", 3.5f }
            });
        case 16: // Parallel Chainsaw Fuzz
            return with (p, {
                { ParameterIds::dirtVoicing, 1.0f }, { ParameterIds::dirtGain, 80.0f }, { ParameterIds::dirtBlend, 58.0f },
                { ParameterIds::subOn, 1.0f }, { ParameterIds::octPlus, 30.0f }, { ParameterIds::cabType, 3.0f },
                { ParameterIds::mix, 86.0f }
            });
        case 17: // Industrial Machine Riff
            return with (p, {
                { ParameterIds::gateThreshold, -44.0f }, { ParameterIds::gateTight, 80.0f },
                { ParameterIds::dirtVoicing, 1.0f }, { ParameterIds::dirtGain, 70.0f }, { ParameterIds::dirtTone, 58.0f },
                { ParameterIds::cabType, 3.0f }, { ParameterIds::dblSpread, 6.0f }, { ParameterIds::dblWidth, 40.0f },
                { "eq1k", -1.5f }, { "eq2k5", 4.0f }, { "eq5k", 2.0f }
            });
        case 18: // Nine-Inch Buzzsaw
            return with (p, {
                { ParameterIds::dirtVoicing, 1.0f }, { ParameterIds::dirtGain, 86.0f }, { ParameterIds::dirtTone, 76.0f },
                { ParameterIds::dirtContour, 74.0f }, { ParameterIds::boostBite, 72.0f },
                { ParameterIds::cabType, 3.0f }, { ParameterIds::dblDetune, 8.0f }, { ParameterIds::dblWidth, 78.0f }
            });
        case 19: // Cyber Grind Chug
            return with (p, {
                { ParameterIds::gateTight, 94.0f }, { ParameterIds::gateRange, 98.0f },
                { ParameterIds::dirtVoicing, 1.0f }, { ParameterIds::dirtGain, 76.0f },
                { ParameterIds::boostTight, 180.0f }, { ParameterIds::cabType, 3.0f }, { ParameterIds::dblOn, 0.0f }
            });
        case 20: // Quad-Tracked Riff Wall
            return with (p, {
                { ParameterIds::dirtBlend, 64.0f }, { ParameterIds::dirtGain, 62.0f },
                { ParameterIds::dblSpread, 24.0f }, { ParameterIds::dblDetune, 14.0f }, { ParameterIds::dblWidth, 100.0f },
                { ParameterIds::dblTilt, 62.0f }, { ParameterIds::dblMonoLow, 160.0f }, { ParameterIds::cabType, 0.0f }
            });
        case 21: // Wide Stereo Doubler
            return with (p, {
                { ParameterIds::dirtOn, 0.0f }, { ParameterIds::boostDrive, 12.0f },
                { ParameterIds::dblSpread, 26.0f }, { ParameterIds::dblDetune, 16.0f }, { ParameterIds::dblWidth, 100.0f },
                { ParameterIds::dblTilt, 70.0f }, { ParameterIds::cabOn, 1.0f }
            });
        case 22: // Mono-Punch Parallel Glue
            return with (p, {
                { ParameterIds::mix, 62.0f }, { ParameterIds::dirtBlend, 55.0f }, { ParameterIds::dirtGain, 50.0f },
                { ParameterIds::dblWidth, 28.0f }, { ParameterIds::dblSpread, 5.0f }, { ParameterIds::dblMonoLow, 220.0f },
                { ParameterIds::cabThump, 48.0f }
            });
        case 23: // Sub-Weight Riff Thickener
            return with (p, {
                { ParameterIds::subOn, 1.0f }, { ParameterIds::subMinus, 54.0f }, { ParameterIds::subFilter, 130.0f },
                { ParameterIds::dirtBlend, 60.0f }, { ParameterIds::dblMonoLow, 190.0f }, { ParameterIds::cabThump, 66.0f },
                { "eq80", 3.0f }, { "eq160", 2.0f }
            });
        case 24: // Amp-Ready Pedalboard (No Cab)
            return with (p, {
                { ParameterIds::cabOn, 0.0f }, { ParameterIds::dirtBlend, 72.0f }, { ParameterIds::limiterOn, 1.0f },
                { ParameterIds::outputTrim, -1.5f }
            });
        case 25: // Surgical Gate Rhythm
            return with (p, {
                { ParameterIds::gateThreshold, -34.0f }, { ParameterIds::gateTight, 98.0f }, { ParameterIds::gateRange, 100.0f },
                { ParameterIds::boostTight, 200.0f }, { ParameterIds::dirtGain, 52.0f }, { ParameterIds::dblOn, 0.0f }
            });
        case 26: // Arena Double Stack
            return with (p, {
                { ParameterIds::dirtGain, 68.0f }, { ParameterIds::dblSpread, 19.0f }, { ParameterIds::dblWidth, 94.0f },
                { ParameterIds::cabType, 1.0f }, { ParameterIds::cabThump, 50.0f }, { "eq80", 2.0f }, { "eq5k", 1.5f }
            });
        default: // Fuzz Octave Doom
            return with (p, {
                { ParameterIds::subOn, 1.0f }, { ParameterIds::octPlus, 40.0f }, { ParameterIds::subMinus, 30.0f },
                { ParameterIds::dirtVoicing, 3.0f }, { ParameterIds::dirtGain, 84.0f }, { ParameterIds::cabType, 2.0f },
                { ParameterIds::gateOn, 0.0f }
            });
    }
}
} // namespace

const std::vector<FactoryPreset>& getFactoryPresets()
{
    return presetsMeta();
}

void resetToDefaults (juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const int n = static_cast<int> (getFactoryPresets().size());
    if (! juce::isPositiveAndBelow (index, n))
        return;
    applyPatch (apvts, patchFor (index));
}
} // namespace rf
