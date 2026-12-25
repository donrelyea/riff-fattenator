#pragma once

#include <JuceHeader.h>
#include "Parameters.h"
#include "Presets.h"
#include "Dsp/ChugGate.h"
#include "Dsp/TightBoost.h"
#include "Dsp/SubOctave.h"
#include "Dsp/HeavyDirt.h"
#include "Dsp/StereoDoubler.h"
#include "Dsp/CabSim.h"
#include "Dsp/GraphicEq.h"
#include "Dsp/PeakLimiter.h"
#include "Dsp/DspCommon.h"

class RiffFattenatorProcessor : public juce::AudioProcessor
{
public:
    RiffFattenatorProcessor();
    ~RiffFattenatorProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

    float getInputPeak (int ch) const noexcept { return inputPeak[ch].load(); }
    float getOutputPeak (int ch) const noexcept { return outputPeak[ch].load(); }
    bool isGateOpen() const noexcept { return gateOpen.load(); }
    float getLimiterGrDb() const noexcept { return limiterGrDb.load(); }

    void flattenEq();

private:
    float raw (const char* id) const;
    bool flag (const char* id) const;
    void updateDspFromParameters();
    void processPedalBypass (juce::AudioBuffer<float>& wet, const juce::AudioBuffer<float>& dry,
                             rf::Smoother& wetAmt, bool bypassed);
    static void capturePeaks (const juce::AudioBuffer<float>& buffer, std::atomic<float>* dest);

    rf::ChugGate gate;
    rf::TightBoost boost;
    rf::SubOctave octave;
    rf::HeavyDirt dirt;
    rf::StereoDoubler doubler;
    rf::CabSim cab;
    rf::GraphicEq eq;
    rf::PeakLimiter limiter;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> scratch;
    juce::AudioBuffer<float> latencyDry;
    rf::DelayLine dryDelayL, dryDelayR;

    rf::Smoother inputTrimSm, outputTrimSm, mixSm;
    rf::Smoother gateBypassSm, boostBypassSm, octBypassSm, dirtBypassSm, dblBypassSm, cabBypassSm, eqBypassSm, limitSm;

    std::atomic<float> inputPeak[2]  { { 0.0f }, { 0.0f } };
    std::atomic<float> outputPeak[2] { { 0.0f }, { 0.0f } };
    std::atomic<bool> gateOpen { true };
    std::atomic<float> limiterGrDb { 0.0f };

    double currentSr = 48000.0;
    int osLatency = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffFattenatorProcessor)
};
