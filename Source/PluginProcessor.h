#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "UserPresets.h"
#include "dsp/Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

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
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    rf::Engine engine;

    void loadFactoryPreset (int index);
    void refreshUserPresets();
    int getNumFactoryPresets() const;
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    juce::String getCurrentPresetName() const;
    const std::vector<rf::UserPresetInfo>& getUserPresets() const noexcept { return userPresets; }

private:
    void cacheParameterPointers();
    rf::EngineParams readParams() const;

    std::atomic<float>* inputTrimParam = nullptr;
    std::atomic<float>* outputTrimParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* gateOnParam = nullptr;
    std::atomic<float>* gateThresholdParam = nullptr;
    std::atomic<float>* gateTightParam = nullptr;
    std::atomic<float>* gateRangeParam = nullptr;
    std::atomic<float>* boostOnParam = nullptr;
    std::atomic<float>* boostDriveParam = nullptr;
    std::atomic<float>* boostTightParam = nullptr;
    std::atomic<float>* boostBiteParam = nullptr;
    std::atomic<float>* boostLevelParam = nullptr;
    std::atomic<float>* subOnParam = nullptr;
    std::atomic<float>* subMinusParam = nullptr;
    std::atomic<float>* octPlusParam = nullptr;
    std::atomic<float>* subFilterParam = nullptr;
    std::atomic<float>* subBlendParam = nullptr;
    std::atomic<float>* dirtOnParam = nullptr;
    std::atomic<float>* dirtVoicingParam = nullptr;
    std::atomic<float>* dirtGainParam = nullptr;
    std::atomic<float>* dirtToneParam = nullptr;
    std::atomic<float>* dirtContourParam = nullptr;
    std::atomic<float>* dirtBlendParam = nullptr;
    std::atomic<float>* dirtLevelParam = nullptr;
    std::atomic<float>* dblOnParam = nullptr;
    std::atomic<float>* dblSpreadParam = nullptr;
    std::atomic<float>* dblDetuneParam = nullptr;
    std::atomic<float>* dblTiltParam = nullptr;
    std::atomic<float>* dblWidthParam = nullptr;
    std::atomic<float>* dblMonoLowParam = nullptr;
    std::atomic<float>* cabOnParam = nullptr;
    std::atomic<float>* cabTypeParam = nullptr;
    std::atomic<float>* cabThumpParam = nullptr;
    std::atomic<float>* cabAirParam = nullptr;
    std::atomic<float>* eqOnParam = nullptr;
    std::atomic<float>* limiterOnParam = nullptr;
    std::atomic<float>* limiterCeilingParam = nullptr;
    std::array<std::atomic<float>*, rf::kNumEqBands> eqParams {};

    int currentProgram = 0;
    juce::String currentPresetName { "Init" };
    std::vector<rf::UserPresetInfo> userPresets;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffFattenatorProcessor)
};
