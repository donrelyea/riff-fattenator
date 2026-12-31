#include "PluginProcessor.h"
#include "PluginEditor.h"

RiffFattenatorProcessor::RiffFattenatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RiffFattenator", rf::createParameterLayout())
{
    cacheParameterPointers();
    refreshUserPresets();
}

void RiffFattenatorProcessor::cacheParameterPointers()
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    inputTrimParam = raw (rf::ParameterIds::inputTrim);
    outputTrimParam = raw (rf::ParameterIds::outputTrim);
    mixParam = raw (rf::ParameterIds::mix);
    gateOnParam = raw (rf::ParameterIds::gateOn);
    gateThresholdParam = raw (rf::ParameterIds::gateThreshold);
    gateTightParam = raw (rf::ParameterIds::gateTight);
    gateRangeParam = raw (rf::ParameterIds::gateRange);
    boostOnParam = raw (rf::ParameterIds::boostOn);
    boostDriveParam = raw (rf::ParameterIds::boostDrive);
    boostTightParam = raw (rf::ParameterIds::boostTight);
    boostBiteParam = raw (rf::ParameterIds::boostBite);
    boostLevelParam = raw (rf::ParameterIds::boostLevel);
    subOnParam = raw (rf::ParameterIds::subOn);
    subMinusParam = raw (rf::ParameterIds::subMinus);
    octPlusParam = raw (rf::ParameterIds::octPlus);
    subFilterParam = raw (rf::ParameterIds::subFilter);
    subBlendParam = raw (rf::ParameterIds::subBlend);
    dirtOnParam = raw (rf::ParameterIds::dirtOn);
    dirtVoicingParam = raw (rf::ParameterIds::dirtVoicing);
    dirtGainParam = raw (rf::ParameterIds::dirtGain);
    dirtToneParam = raw (rf::ParameterIds::dirtTone);
    dirtContourParam = raw (rf::ParameterIds::dirtContour);
    dirtBlendParam = raw (rf::ParameterIds::dirtBlend);
    dirtLevelParam = raw (rf::ParameterIds::dirtLevel);
    dblOnParam = raw (rf::ParameterIds::dblOn);
    dblSpreadParam = raw (rf::ParameterIds::dblSpread);
    dblDetuneParam = raw (rf::ParameterIds::dblDetune);
    dblTiltParam = raw (rf::ParameterIds::dblTilt);
    dblWidthParam = raw (rf::ParameterIds::dblWidth);
    dblMonoLowParam = raw (rf::ParameterIds::dblMonoLow);
    cabOnParam = raw (rf::ParameterIds::cabOn);
    cabTypeParam = raw (rf::ParameterIds::cabType);
    cabThumpParam = raw (rf::ParameterIds::cabThump);
    cabAirParam = raw (rf::ParameterIds::cabAir);
    eqOnParam = raw (rf::ParameterIds::eqOn);
    limiterOnParam = raw (rf::ParameterIds::limiterOn);
    limiterCeilingParam = raw (rf::ParameterIds::limiterCeiling);
    for (int i = 0; i < rf::kNumEqBands; ++i)
        eqParams[static_cast<size_t> (i)] = raw (rf::kEqBandIds[static_cast<size_t> (i)]);
}

void RiffFattenatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (engine.getLatencySamples());
}

void RiffFattenatorProcessor::releaseResources()
{
    engine.reset();
}

bool RiffFattenatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    const auto& in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return in == out;
}

rf::EngineParams RiffFattenatorProcessor::readParams() const
{
    rf::EngineParams p;
    auto load = [] (std::atomic<float>* v) -> float { return v != nullptr ? v->load() : 0.0f; };

    p.inputTrimDb = load (inputTrimParam);
    p.outputTrimDb = load (outputTrimParam);
    p.mix = load (mixParam);
    p.gateOn = load (gateOnParam) >= 0.5f;
    p.gateThresholdDb = load (gateThresholdParam);
    p.gateTight = load (gateTightParam);
    p.gateRange = load (gateRangeParam);
    p.boostOn = load (boostOnParam) >= 0.5f;
    p.boostDrive = load (boostDriveParam);
    p.boostTightHz = load (boostTightParam);
    p.boostBite = load (boostBiteParam);
    p.boostLevelDb = load (boostLevelParam);
    p.subOn = load (subOnParam) >= 0.5f;
    p.subMinus = load (subMinusParam);
    p.octPlus = load (octPlusParam);
    p.subFilterHz = load (subFilterParam);
    p.subBlend = load (subBlendParam);
    p.dirtOn = load (dirtOnParam) >= 0.5f;
    p.dirtVoicing = static_cast<int> (load (dirtVoicingParam));
    p.dirtGain = load (dirtGainParam);
    p.dirtTone = load (dirtToneParam);
    p.dirtContour = load (dirtContourParam);
    p.dirtBlend = load (dirtBlendParam);
    p.dirtLevelDb = load (dirtLevelParam);
    p.dblOn = load (dblOnParam) >= 0.5f;
    p.dblSpreadMs = load (dblSpreadParam);
    p.dblDetuneCt = load (dblDetuneParam);
    p.dblTilt = load (dblTiltParam);
    p.dblWidth = load (dblWidthParam);
    p.dblMonoLowHz = load (dblMonoLowParam);
    p.cabOn = load (cabOnParam) >= 0.5f;
    p.cabType = static_cast<int> (load (cabTypeParam));
    p.cabThump = load (cabThumpParam);
    p.cabAir = load (cabAirParam);
    p.eqOn = load (eqOnParam) >= 0.5f;
    for (int i = 0; i < rf::kNumEqBands; ++i)
        p.eqDb[static_cast<size_t> (i)] = load (eqParams[static_cast<size_t> (i)]);
    p.limiterOn = load (limiterOnParam) >= 0.5f;
    p.limiterCeilingDb = load (limiterCeilingParam);
    return p;
}

void RiffFattenatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    engine.process (buffer, readParams());
}

juce::AudioProcessorEditor* RiffFattenatorProcessor::createEditor()
{
    return new RiffFattenatorEditor (*this);
}

int RiffFattenatorProcessor::getNumFactoryPresets() const
{
    return static_cast<int> (rf::getFactoryPresets().size());
}

void RiffFattenatorProcessor::refreshUserPresets()
{
    userPresets = rf::scanUserPresets();
}

int RiffFattenatorProcessor::getNumPrograms()
{
    return getNumFactoryPresets() + static_cast<int> (userPresets.size());
}

void RiffFattenatorProcessor::setCurrentProgram (int index)
{
    if (index < getNumFactoryPresets())
    {
        loadFactoryPreset (index);
        return;
    }

    const int userIndex = index - getNumFactoryPresets();
    if (juce::isPositiveAndBelow (userIndex, static_cast<int> (userPresets.size())))
        loadUserPreset (userPresets[static_cast<size_t> (userIndex)].file);
}

const juce::String RiffFattenatorProcessor::getProgramName (int index)
{
    const auto& presets = rf::getFactoryPresets();
    if (juce::isPositiveAndBelow (index, static_cast<int> (presets.size())))
        return presets[static_cast<size_t> (index)].name;

    const int userIndex = index - static_cast<int> (presets.size());
    if (juce::isPositiveAndBelow (userIndex, static_cast<int> (userPresets.size())))
        return userPresets[static_cast<size_t> (userIndex)].name;
    return {};
}

void RiffFattenatorProcessor::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumFactoryPresets()))
        return;
    currentProgram = index;
    currentPresetName = rf::getFactoryPresets()[static_cast<size_t> (index)].name;
    rf::applyFactoryPreset (apvts, index);
}

bool RiffFattenatorProcessor::saveUserPreset (const juce::File& file)
{
    auto target = file;
    if (! target.hasFileExtension (".rfpreset"))
        target = target.withFileExtension (".rfpreset");

    const auto name = target.getFileNameWithoutExtension();
    if (! rf::saveUserPresetFile (apvts, target, name))
        return false;

    refreshUserPresets();
    currentPresetName = name;
    currentProgram = -1;
    for (int i = 0; i < static_cast<int> (userPresets.size()); ++i)
    {
        if (userPresets[static_cast<size_t> (i)].file == target)
        {
            currentProgram = getNumFactoryPresets() + i;
            break;
        }
    }
    return true;
}

bool RiffFattenatorProcessor::loadUserPreset (const juce::File& file)
{
    if (! rf::loadUserPresetFile (apvts, file))
        return false;

    refreshUserPresets();
    currentPresetName = file.getFileNameWithoutExtension();
    currentProgram = -1;
    for (int i = 0; i < static_cast<int> (userPresets.size()); ++i)
    {
        if (userPresets[static_cast<size_t> (i)].file == file
            || userPresets[static_cast<size_t> (i)].name == currentPresetName)
        {
            currentProgram = getNumFactoryPresets() + i;
            break;
        }
    }
    return true;
}

juce::String RiffFattenatorProcessor::getCurrentPresetName() const
{
    return currentPresetName;
}

void RiffFattenatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void RiffFattenatorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            currentProgram = static_cast<int> (tree.getProperty ("currentProgram", 0));
            apvts.replaceState (tree);
        }
    }
}

#if ! RF_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RiffFattenatorProcessor();
}
#endif
