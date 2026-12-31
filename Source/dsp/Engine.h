#pragma once

#include "../Parameters.h"
#include "DspUtils.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>

namespace rf
{
struct EngineParams
{
    float inputTrimDb = 0.0f;
    float outputTrimDb = 0.0f;
    float mix = 100.0f;

    bool gateOn = true;
    float gateThresholdDb = -48.0f;
    float gateTight = 62.0f;
    float gateRange = 78.0f;

    bool boostOn = true;
    float boostDrive = 28.0f;
    float boostTightHz = 110.0f;
    float boostBite = 42.0f;
    float boostLevelDb = 0.0f;

    bool subOn = false;
    float subMinus = 0.0f;
    float octPlus = 0.0f;
    float subFilterHz = 180.0f;
    float subBlend = 100.0f;

    bool dirtOn = true;
    int dirtVoicing = 0;
    float dirtGain = 58.0f;
    float dirtTone = 52.0f;
    float dirtContour = 48.0f;
    float dirtBlend = 82.0f;
    float dirtLevelDb = -2.0f;

    bool dblOn = true;
    float dblSpreadMs = 12.0f;
    float dblDetuneCt = 7.0f;
    float dblTilt = 40.0f;
    float dblWidth = 72.0f;
    float dblMonoLowHz = 140.0f;

    bool cabOn = true;
    int cabType = 0;
    float cabThump = 38.0f;
    float cabAir = 46.0f;

    bool eqOn = true;
    std::array<float, kNumEqBands> eqDb {};

    bool limiterOn = true;
    float limiterCeilingDb = -0.3f;
};

struct MeterState
{
    std::atomic<float> rmsL { 0 }, rmsR { 0 };
    std::atomic<float> peakL { 0 }, peakR { 0 };
    std::atomic<bool> clip { false };
};

class Engine
{
public:
    void prepare (double sampleRate, int samplesPerBlock);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const EngineParams& params);
    int getLatencySamples() const noexcept { return latencySamples; }

    MeterState inputMeter;
    MeterState outputMeter;
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<bool> gateOpen { true };

private:
    struct ChannelDirt
    {
        Biquad boostHp, boostBite, boostLp;
        Biquad subLp;
        Biquad dirtPreHp, dirtPrePeak, dirtPostTone, dirtContour, dirtPostLp;
        DcBlocker dc;
        float subPhase = 1.0f;
        float lastSample = 0.0f;
        float octEnv = 0.0f;
        OnePole octLp;
    };

    void updateSmoothers (const EngineParams& p);
    void processGate (float& l, float& r, const EngineParams& p);
    void processDirtChain (float& l, float& r, const EngineParams& p, float osRate);
    float processBoost (float x, ChannelDirt& ch, const EngineParams& p, float osRate);
    float processSubOct (float x, ChannelDirt& ch, const EngineParams& p, float osRate);
    float processDirt (float x, ChannelDirt& ch, const EngineParams& p, float osRate);
    void processDoubler (float& l, float& r, const EngineParams& p);
    void processCab (float& l, float& r, const EngineParams& p);
    void processEq (float& l, float& r, const EngineParams& p);
    void processLimiter (float& l, float& r, const EngineParams& p);
    void updateMeters (MeterState& meter, float l, float r, int n);
    void configureDirtFilters (const EngineParams& p, float osRate);
    void configureCabFilters (const EngineParams& p);

    double sr = 48000.0;
    int maxBlock = 512;
    int latencySamples = 0;
    float osRate = 192000.0f;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> stereoWork;

    ChannelDirt dirtL, dirtR;

    float gateEnv = 0.0f;
    float gateGain = 1.0f;
    int gateHold = 0;

    DelayLine delayL, delayR;
    float lfoPhase = 0.0f;
    Biquad dblLowL, dblLowR, dblHighL, dblHighR;
    Biquad tiltL, tiltR;

    Biquad cabHpL, cabHpR, cabLpL, cabLpR;
    Biquad cabPeak1L, cabPeak1R, cabPeak2L, cabPeak2R, cabPeak3L, cabPeak3R;
    Biquad cabThumpL, cabThumpR, cabAirL, cabAirR;

    std::array<Biquad, kNumEqBands> eqL {}, eqR {};

    float limEnv = 0.0f;
    float limGain = 1.0f;

    juce::SmoothedValue<float> smInput, smOutput, smMix;
    juce::SmoothedValue<float> smGateOn, smBoostOn, smSubOn, smDirtOn, smDblOn, smCabOn, smEqOn, smLimOn;
    juce::SmoothedValue<float> smGateThr, smGateTight, smGateRange;
    juce::SmoothedValue<float> smBoostDrive, smBoostTight, smBoostBite, smBoostLevel;
    juce::SmoothedValue<float> smSubMinus, smOctPlus, smSubFilter, smSubBlend;
    juce::SmoothedValue<float> smDirtGain, smDirtTone, smDirtContour, smDirtBlend, smDirtLevel;
    juce::SmoothedValue<float> smSpread, smDetune, smTilt, smWidth, smMonoLow;
    juce::SmoothedValue<float> smThump, smAir, smCeiling;
    std::array<juce::SmoothedValue<float>, kNumEqBands> smEq {};

    int lastVoicing = -1;
    int lastCab = -1;
    float lastBoostTight = -1, lastBoostBite = -1;
    float lastSubFilter = -1;
    float lastDirtGain = -1, lastDirtTone = -1, lastDirtContour = -1;
    float lastMonoLow = -1, lastTilt = -1;
    float lastThump = -1, lastAir = -1;
    std::array<float, kNumEqBands> lastEq {};
};
} // namespace rf
