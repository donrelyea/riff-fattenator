#include "PluginProcessor.h"
#include "PluginEditor.h"

RiffFattenatorProcessor::RiffFattenatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout()),
      presets (apvts)
{
    presets.applyFactoryPreset (0);
}

void RiffFattenatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSr = sampleRate;
    const int maxBlock = juce::jmax (samplesPerBlock, 32);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) maxBlock);
    osLatency = (int) std::round (oversampling->getLatencyInSamples());
    setLatencySamples (osLatency);

    const double osSr = sampleRate * 4.0;
    gate.prepare (sampleRate);
    boost.prepare (osSr);
    octave.prepare (osSr);
    dirt.prepare (osSr);
    doubler.prepare (sampleRate);
    cab.prepare (sampleRate);
    eq.prepare (sampleRate);
    limiter.prepare (sampleRate);

    dryBuffer.setSize (2, maxBlock);
    scratch.setSize (2, maxBlock);
    latencyDry.setSize (2, maxBlock);
    dryDelayL.prepare (osLatency + 8);
    dryDelayR.prepare (osLatency + 8);

    auto prep = [] (rf::Smoother& s, double sr, float ms) { s.prepare (sr, ms); s.setImmediate (0.0f); };
    inputTrimSm.prepare (sampleRate, 12.0f);
    outputTrimSm.prepare (sampleRate, 12.0f);
    mixSm.prepare (sampleRate, 12.0f);
    prep (gateBypassSm, sampleRate, 8.0f);
    prep (boostBypassSm, osSr, 8.0f);
    prep (octBypassSm, osSr, 8.0f);
    prep (dirtBypassSm, osSr, 8.0f);
    prep (dblBypassSm, sampleRate, 8.0f);
    prep (cabBypassSm, sampleRate, 8.0f);
    prep (eqBypassSm, sampleRate, 8.0f);
    prep (limitSm, sampleRate, 8.0f);

    updateDspFromParameters();
    inputTrimSm.setImmediate (rf::dbToGain (raw (ParamIDs::inputTrim)));
    outputTrimSm.setImmediate (rf::dbToGain (raw (ParamIDs::outputTrim)));
    mixSm.setImmediate (raw (ParamIDs::mix) * 0.01f);
}

void RiffFattenatorProcessor::releaseResources()
{
    if (oversampling != nullptr)
        oversampling->reset();
}

bool RiffFattenatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out)
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

float RiffFattenatorProcessor::raw (const char* id) const
{
    if (auto* v = apvts.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

bool RiffFattenatorProcessor::flag (const char* id) const
{
    return raw (id) >= 0.5f;
}

void RiffFattenatorProcessor::updateDspFromParameters()
{
    inputTrimSm.setTarget (rf::dbToGain (raw (ParamIDs::inputTrim)));
    outputTrimSm.setTarget (rf::dbToGain (raw (ParamIDs::outputTrim)));
    mixSm.setTarget (rf::clamp (raw (ParamIDs::mix) * 0.01f, 0.0f, 1.0f));

    gate.setParameters (raw (ParamIDs::gateThreshold), raw (ParamIDs::gateTight), raw (ParamIDs::gateRange));
    boost.setParameters (raw (ParamIDs::boostDrive), raw (ParamIDs::boostTight), raw (ParamIDs::boostBite), raw (ParamIDs::boostLevel));
    octave.setParameters (raw (ParamIDs::octSub), raw (ParamIDs::octUp), raw (ParamIDs::octSubFilter), raw (ParamIDs::octBlend));
    dirt.setParameters ((int) raw (ParamIDs::dirtVoicing), raw (ParamIDs::dirtGain), raw (ParamIDs::dirtTone),
                        raw (ParamIDs::dirtContour), raw (ParamIDs::dirtBlend), raw (ParamIDs::dirtLevel));
    doubler.setParameters (raw (ParamIDs::dblSpread), raw (ParamIDs::dblDetune), raw (ParamIDs::dblTilt),
                           raw (ParamIDs::dblWidth), raw (ParamIDs::dblMonoLow));
    cab.setParameters ((int) raw (ParamIDs::cabType), raw (ParamIDs::cabThump), raw (ParamIDs::cabAir));

    float eqGains[7] = {
        raw (ParamIDs::eq80), raw (ParamIDs::eq160), raw (ParamIDs::eq400), raw (ParamIDs::eq1k),
        raw (ParamIDs::eq2k5), raw (ParamIDs::eq5k), raw (ParamIDs::eq10k)
    };
    eq.setBandGains (eqGains);
    limiter.setCeilingDb (raw (ParamIDs::limitCeiling));

    gateBypassSm.setTarget (flag (ParamIDs::gateBypass) ? 0.0f : 1.0f);
    boostBypassSm.setTarget (flag (ParamIDs::boostBypass) ? 0.0f : 1.0f);
    octBypassSm.setTarget (flag (ParamIDs::octBypass) ? 0.0f : 1.0f);
    dirtBypassSm.setTarget (flag (ParamIDs::dirtBypass) ? 0.0f : 1.0f);
    dblBypassSm.setTarget (flag (ParamIDs::dblBypass) ? 0.0f : 1.0f);
    cabBypassSm.setTarget (flag (ParamIDs::cabBypass) ? 0.0f : 1.0f);
    eqBypassSm.setTarget (flag (ParamIDs::eqBypass) ? 0.0f : 1.0f);
    limitSm.setTarget (flag (ParamIDs::limitOn) ? 1.0f : 0.0f);
}

void RiffFattenatorProcessor::processPedalBypass (juce::AudioBuffer<float>& wet, const juce::AudioBuffer<float>& dry,
                                                  rf::Smoother& wetAmt, bool /*bypassed*/)
{
    const int n = wet.getNumSamples();
    auto* wl = wet.getWritePointer (0);
    auto* wr = wet.getWritePointer (wet.getNumChannels() > 1 ? 1 : 0);
    const auto* dl = dry.getReadPointer (0);
    const auto* dr = dry.getReadPointer (dry.getNumChannels() > 1 ? 1 : 0);

    for (int i = 0; i < n; ++i)
    {
        const float w = wetAmt.next();
        wl[i] = rf::lerp (dl[i], wl[i], w);
        wr[i] = rf::lerp (dr[i], wr[i], w);
    }
}

void RiffFattenatorProcessor::capturePeaks (const juce::AudioBuffer<float>& buffer, std::atomic<float>* dest)
{
    for (int ch = 0; ch < 2; ++ch)
    {
        const int src = juce::jmin (ch, buffer.getNumChannels() - 1);
        float peak = dest[ch].load();
        peak *= 0.92f;
        if (buffer.getNumSamples() > 0)
            peak = juce::jmax (peak, buffer.getMagnitude (src, 0, buffer.getNumSamples()));
        dest[ch].store (peak);
    }
}

void RiffFattenatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    // Work in a stereo scratch so mono hosts still get the stereo chain internally.
    scratch.setSize (2, numSamples, false, false, true);
    dryBuffer.setSize (2, numSamples, false, false, true);
    latencyDry.setSize (2, numSamples, false, false, true);

    if (numCh == 1)
    {
        scratch.copyFrom (0, 0, buffer, 0, 0, numSamples);
        scratch.copyFrom (1, 0, buffer, 0, 0, numSamples);
    }
    else
    {
        scratch.copyFrom (0, 0, buffer, 0, 0, numSamples);
        scratch.copyFrom (1, 0, buffer, 1, 0, numSamples);
    }

    updateDspFromParameters();

    auto* l = scratch.getWritePointer (0);
    auto* r = scratch.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = inputTrimSm.next();
        l[i] *= g;
        r[i] *= g;
    }

    capturePeaks (scratch, inputPeak);
    dryBuffer.makeCopyOf (scratch, true);

    // Gate
    {
        juce::AudioBuffer<float> pre;
        pre.makeCopyOf (scratch, true);
        gate.process (l, r, numSamples);
        processPedalBypass (scratch, pre, gateBypassSm, flag (ParamIDs::gateBypass));
        gateOpen.store (gate.isOpen());
        l = scratch.getWritePointer (0);
        r = scratch.getWritePointer (1);
    }

    // Oversampled nonlinear stages: Tight Boost -> Sub/Octave -> Heavy Dirt
    if (oversampling != nullptr)
    {
        juce::dsp::AudioBlock<float> block (scratch);
        auto osBlock = oversampling->processSamplesUp (block);
        const int osN = (int) osBlock.getNumSamples();
        auto* ol = osBlock.getChannelPointer (0);
        auto* orr = osBlock.getChannelPointer (1);

        juce::HeapBlock<float> tmpL ((size_t) osN), tmpR ((size_t) osN);

        auto runStage = [&] (auto&& processor, rf::Smoother& bypassSm)
        {
            juce::FloatVectorOperations::copy (tmpL.getData(), ol, osN);
            juce::FloatVectorOperations::copy (tmpR.getData(), orr, osN);
            processor (ol, orr, osN);
            for (int i = 0; i < osN; ++i)
            {
                const float w = bypassSm.next();
                ol[i]  = rf::lerp (tmpL[i], ol[i], w);
                orr[i] = rf::lerp (tmpR[i], orr[i], w);
            }
        };

        runStage ([this] (float* a, float* b, int n) { boost.process (a, b, n); }, boostBypassSm);
        runStage ([this] (float* a, float* b, int n) { octave.process (a, b, n); }, octBypassSm);
        runStage ([this] (float* a, float* b, int n) { dirt.process (a, b, n); }, dirtBypassSm);

        oversampling->processSamplesDown (block);
        l = scratch.getWritePointer (0);
        r = scratch.getWritePointer (1);
    }

    auto runNative = [&] (auto&& processor, rf::Smoother& bypassSm)
    {
        juce::AudioBuffer<float> pre;
        pre.makeCopyOf (scratch, true);
        processor (scratch.getWritePointer (0), scratch.getWritePointer (1), numSamples);
        processPedalBypass (scratch, pre, bypassSm, false);
    };

    runNative ([this] (float* a, float* b, int n) { doubler.process (a, b, n); }, dblBypassSm);
    runNative ([this] (float* a, float* b, int n) { cab.process (a, b, n); }, cabBypassSm);
    runNative ([this] (float* a, float* b, int n) { eq.process (a, b, n); }, eqBypassSm);

    {
        juce::AudioBuffer<float> pre;
        pre.makeCopyOf (scratch, true);
        limiter.process (scratch.getWritePointer (0), scratch.getWritePointer (1), numSamples);
        processPedalBypass (scratch, pre, limitSm, ! flag (ParamIDs::limitOn));
        limiterGrDb.store (flag (ParamIDs::limitOn) ? limiter.getGainReductionDb() : 0.0f);
    }

    l = scratch.getWritePointer (0);
    r = scratch.getWritePointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = outputTrimSm.next();
        l[i] *= g;
        r[i] *= g;
    }

    // Latency-compensated dry for global Mix
    const auto* dryL = dryBuffer.getReadPointer (0);
    const auto* dryR = dryBuffer.getReadPointer (1);
    auto* latL = latencyDry.getWritePointer (0);
    auto* latR = latencyDry.getWritePointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        latL[i] = dryDelayL.process (dryL[i], (float) osLatency);
        latR[i] = dryDelayR.process (dryR[i], (float) osLatency);
        const float mix = mixSm.next();
        l[i] = rf::lerp (latL[i], l[i], mix);
        r[i] = rf::lerp (latR[i], r[i], mix);
    }

    capturePeaks (scratch, outputPeak);

    if (numCh == 1)
    {
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (0, i, 0.5f * (l[i] + r[i]));
    }
    else
    {
        buffer.copyFrom (0, 0, scratch, 0, 0, numSamples);
        if (numCh > 1)
            buffer.copyFrom (1, 0, scratch, 1, 0, numSamples);
    }
}

void RiffFattenatorProcessor::flattenEq()
{
    for (auto& id : graphicEqParamIDs())
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
}

void RiffFattenatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty (PresetManager::statePresetNameProp, presets.getCurrentPresetName(), nullptr);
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
            apvts.replaceState (tree);
            presets.setCurrentPresetName (tree.getProperty (PresetManager::statePresetNameProp, presets.getCurrentPresetName()).toString());
        }
    }
}

juce::AudioProcessorEditor* RiffFattenatorProcessor::createEditor()
{
    return new RiffFattenatorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RiffFattenatorProcessor();
}
