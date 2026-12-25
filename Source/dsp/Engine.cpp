#include "Engine.h"
#include <cmath>

namespace rf
{
namespace
{
void resetMeter (MeterState& m)
{
    m.rmsL.store (0);
    m.rmsR.store (0);
    m.peakL.store (0);
    m.peakR.store (0);
    m.clip.store (false);
}

float follow (float current, float target, float coeff) noexcept
{
    return current + (target - current) * coeff;
}
} // namespace

void Engine::prepare (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBlock = std::max (16, samplesPerBlock);

    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler->initProcessing (static_cast<size_t> (maxBlock));
    latencySamples = static_cast<int> (std::round (oversampler->getLatencyInSamples()));
    osRate = static_cast<float> (sr) * 4.0f;

    dryBuffer.setSize (2, maxBlock);
    stereoWork.setSize (2, maxBlock);

    const int maxDelay = static_cast<int> (sr * 0.08) + 8;
    delayL.prepare (maxDelay);
    delayR.prepare (maxDelay);

    auto initSmooth = [this] (juce::SmoothedValue<float>& s, float v)
    {
        s.reset (sr, 0.02);
        s.setCurrentAndTargetValue (v);
    };

    initSmooth (smInput, 1.0f);
    initSmooth (smOutput, 1.0f);
    initSmooth (smMix, 1.0f);
    initSmooth (smGateOn, 1.0f);
    initSmooth (smBoostOn, 1.0f);
    initSmooth (smSubOn, 0.0f);
    initSmooth (smDirtOn, 1.0f);
    initSmooth (smDblOn, 1.0f);
    initSmooth (smCabOn, 1.0f);
    initSmooth (smEqOn, 1.0f);
    initSmooth (smLimOn, 1.0f);
    initSmooth (smGateThr, -48.0f);
    initSmooth (smGateTight, 62.0f);
    initSmooth (smGateRange, 78.0f);
    initSmooth (smBoostDrive, 28.0f);
    initSmooth (smBoostTight, 110.0f);
    initSmooth (smBoostBite, 42.0f);
    initSmooth (smBoostLevel, 0.0f);
    initSmooth (smSubMinus, 0.0f);
    initSmooth (smOctPlus, 0.0f);
    initSmooth (smSubFilter, 180.0f);
    initSmooth (smSubBlend, 100.0f);
    initSmooth (smDirtGain, 58.0f);
    initSmooth (smDirtTone, 52.0f);
    initSmooth (smDirtContour, 48.0f);
    initSmooth (smDirtBlend, 82.0f);
    initSmooth (smDirtLevel, -2.0f);
    initSmooth (smSpread, 12.0f);
    initSmooth (smDetune, 7.0f);
    initSmooth (smTilt, 40.0f);
    initSmooth (smWidth, 72.0f);
    initSmooth (smMonoLow, 140.0f);
    initSmooth (smThump, 38.0f);
    initSmooth (smAir, 46.0f);
    initSmooth (smCeiling, -0.3f);
    for (auto& s : smEq)
        initSmooth (s, 0.0f);

    reset();
}

void Engine::reset()
{
    if (oversampler != nullptr)
        oversampler->reset();

    dirtL = {};
    dirtR = {};
    dirtL.octLp.setLowpass (osRate, 2400.0f);
    dirtR.octLp.setLowpass (osRate, 2400.0f);

    gateEnv = 0.0f;
    gateGain = 1.0f;
    gateHold = 0;
    delayL.reset();
    delayR.reset();
    lfoPhase = 0.0f;
    dblLowL.reset(); dblLowR.reset(); dblHighL.reset(); dblHighR.reset();
    tiltL.reset(); tiltR.reset();
    cabHpL.reset(); cabHpR.reset(); cabLpL.reset(); cabLpR.reset();
    cabPeak1L.reset(); cabPeak1R.reset(); cabPeak2L.reset(); cabPeak2R.reset();
    cabPeak3L.reset(); cabPeak3R.reset();
    cabThumpL.reset(); cabThumpR.reset(); cabAirL.reset(); cabAirR.reset();
    for (int i = 0; i < kNumEqBands; ++i)
    {
        eqL[static_cast<size_t> (i)].reset();
        eqR[static_cast<size_t> (i)].reset();
        lastEq[static_cast<size_t> (i)] = 1.0e9f;
    }
    limEnv = 0.0f;
    limGain = 1.0f;
    lastVoicing = -1;
    lastCab = -1;
    lastBoostTight = lastBoostBite = lastSubFilter = -1;
    lastDirtGain = lastDirtTone = lastDirtContour = -1;
    lastMonoLow = lastTilt = lastThump = lastAir = -1;
    resetMeter (inputMeter);
    resetMeter (outputMeter);
    gainReductionDb.store (0.0f);
    gateOpen.store (true);
}

void Engine::updateSmoothers (const EngineParams& p)
{
    smInput.setTargetValue (dbToGain (p.inputTrimDb));
    smOutput.setTargetValue (dbToGain (p.outputTrimDb));
    smMix.setTargetValue (clamp01 (p.mix * 0.01f));
    smGateOn.setTargetValue (p.gateOn ? 1.0f : 0.0f);
    smBoostOn.setTargetValue (p.boostOn ? 1.0f : 0.0f);
    smSubOn.setTargetValue (p.subOn ? 1.0f : 0.0f);
    smDirtOn.setTargetValue (p.dirtOn ? 1.0f : 0.0f);
    smDblOn.setTargetValue (p.dblOn ? 1.0f : 0.0f);
    smCabOn.setTargetValue (p.cabOn ? 1.0f : 0.0f);
    smEqOn.setTargetValue (p.eqOn ? 1.0f : 0.0f);
    smLimOn.setTargetValue (p.limiterOn ? 1.0f : 0.0f);
    smGateThr.setTargetValue (p.gateThresholdDb);
    smGateTight.setTargetValue (p.gateTight);
    smGateRange.setTargetValue (p.gateRange);
    smBoostDrive.setTargetValue (p.boostDrive);
    smBoostTight.setTargetValue (p.boostTightHz);
    smBoostBite.setTargetValue (p.boostBite);
    smBoostLevel.setTargetValue (p.boostLevelDb);
    smSubMinus.setTargetValue (p.subMinus);
    smOctPlus.setTargetValue (p.octPlus);
    smSubFilter.setTargetValue (p.subFilterHz);
    smSubBlend.setTargetValue (p.subBlend);
    smDirtGain.setTargetValue (p.dirtGain);
    smDirtTone.setTargetValue (p.dirtTone);
    smDirtContour.setTargetValue (p.dirtContour);
    smDirtBlend.setTargetValue (p.dirtBlend);
    smDirtLevel.setTargetValue (p.dirtLevelDb);
    smSpread.setTargetValue (p.dblSpreadMs);
    smDetune.setTargetValue (p.dblDetuneCt);
    smTilt.setTargetValue (p.dblTilt);
    smWidth.setTargetValue (p.dblWidth);
    smMonoLow.setTargetValue (p.dblMonoLowHz);
    smThump.setTargetValue (p.cabThump);
    smAir.setTargetValue (p.cabAir);
    smCeiling.setTargetValue (p.limiterCeilingDb);
    for (int i = 0; i < kNumEqBands; ++i)
        smEq[static_cast<size_t> (i)].setTargetValue (p.eqDb[static_cast<size_t> (i)]);
}

void Engine::updateMeters (MeterState& meter, float l, float r, int n)
{
    juce::ignoreUnused (n);
    const float aL = std::abs (l);
    const float aR = std::abs (r);
    const float prevRmsL = meter.rmsL.load();
    const float prevRmsR = meter.rmsR.load();
    meter.rmsL.store (follow (prevRmsL, aL, aL > prevRmsL ? 0.35f : 0.08f));
    meter.rmsR.store (follow (prevRmsR, aR, aR > prevRmsR ? 0.35f : 0.08f));
    meter.peakL.store (std::max (meter.peakL.load() * 0.92f, aL));
    meter.peakR.store (std::max (meter.peakR.load() * 0.92f, aR));
    if (aL > 0.999f || aR > 0.999f)
        meter.clip.store (true);
}

void Engine::processGate (float& l, float& r, const EngineParams& p)
{
    juce::ignoreUnused (p);
    const float on = smGateOn.getNextValue();
    const float thrDb = smGateThr.getNextValue();
    const float tight = smGateTight.getNextValue() * 0.01f;
    const float range = smGateRange.getNextValue() * 0.01f;

    const float detector = std::max (std::abs (l), std::abs (r));
    const float attack = 0.35f;
    const float release = 0.002f + (1.0f - tight) * 0.045f;
    gateEnv = detector > gateEnv ? follow (gateEnv, detector, attack)
                                 : follow (gateEnv, detector, release);

    const float thr = dbToGain (thrDb);
    const int holdSamples = static_cast<int> (sr * (0.004 + (1.0 - static_cast<double> (tight)) * 0.08));
    bool open = gateEnv >= thr;
    if (open)
        gateHold = holdSamples;
    else if (gateHold > 0)
    {
        --gateHold;
        open = true;
    }

    const float closedGain = dbToGain (-6.0f - range * 74.0f);
    const float target = open ? 1.0f : closedGain;
    const float gCoeff = open ? 0.45f : (0.02f + tight * 0.25f);
    gateGain = follow (gateGain, target, gCoeff);
    gateOpen.store (open || on < 0.5f);

    const float g = 1.0f + (gateGain - 1.0f) * on;
    l *= g;
    r *= g;
}

void Engine::configureDirtFilters (const EngineParams& p, float rate)
{
    const float tightHz = smBoostTight.getCurrentValue();
    const float bite = smBoostBite.getCurrentValue();
    const float subHz = smSubFilter.getCurrentValue();
    const float gain = smDirtGain.getCurrentValue();
    const float tone = smDirtTone.getCurrentValue();
    const float contour = smDirtContour.getCurrentValue();
    const int voicing = juce::jlimit (0, 3, p.dirtVoicing);

    const bool boostChanged = std::abs (tightHz - lastBoostTight) > 0.4f || std::abs (bite - lastBoostBite) > 0.2f;
    const bool subChanged = std::abs (subHz - lastSubFilter) > 0.4f;
    const bool dirtChanged = voicing != lastVoicing
                          || std::abs (gain - lastDirtGain) > 0.2f
                          || std::abs (tone - lastDirtTone) > 0.2f
                          || std::abs (contour - lastDirtContour) > 0.2f;

    auto applyBoost = [&] (ChannelDirt& ch)
    {
        ch.boostHp.setHighpass (rate, tightHz, 0.75f);
        ch.boostBite.setPeak (rate, 980.0f, 1.1f, bite * 0.12f);
        ch.boostLp.setLowpass (rate, 6200.0f, 0.7f);
        ch.octLp.setLowpass (rate, 2400.0f);
    };
    auto applySub = [&] (ChannelDirt& ch)
    {
        ch.subLp.setLowpass (rate, subHz, 0.8f);
    };
    auto applyDirt = [&] (ChannelDirt& ch)
    {
        const float t = tone * 0.01f;
        const float c = (contour - 50.0f) * 0.01f;
        switch (voicing)
        {
            case 1: // Chainsaw
                ch.dirtPreHp.setHighpass (rate, 90.0f, 0.7f);
                ch.dirtPrePeak.setPeak (rate, 780.0f, 1.6f, 8.0f + gain * 0.04f);
                ch.dirtContour.setPeak (rate, 2400.0f, 1.8f, 7.0f + c * 8.0f);
                ch.dirtPostTone.setLowpass (rate, 1800.0f + t * 6200.0f, 0.8f);
                ch.dirtPostLp.setHighShelf (rate, 4200.0f, -2.0f + t * 4.0f);
                break;
            case 2: // Rodent Crunch
                ch.dirtPreHp.setHighpass (rate, 70.0f, 0.7f);
                ch.dirtPrePeak.setPeak (rate, 1100.0f, 0.9f, 3.0f);
                ch.dirtContour.setPeak (rate, 700.0f, 0.8f, c * 10.0f);
                ch.dirtPostTone.setLowpass (rate, 900.0f + t * 5200.0f, 0.75f);
                ch.dirtPostLp.setHighShelf (rate, 3500.0f, -6.0f + t * 8.0f);
                break;
            case 3: // Doom Fuzz
                ch.dirtPreHp.setHighpass (rate, 45.0f, 0.65f);
                ch.dirtPrePeak.setPeak (rate, 280.0f, 0.8f, 5.5f);
                ch.dirtContour.setPeak (rate, 520.0f, 0.7f, 4.0f + c * 8.0f);
                ch.dirtPostTone.setLowpass (rate, 1400.0f + t * 3800.0f, 0.7f);
                ch.dirtPostLp.setLowShelf (rate, 180.0f, 2.0f + (1.0f - t) * 3.0f);
                break;
            default: // Tight Chug
                ch.dirtPreHp.setHighpass (rate, 85.0f + gain * 0.4f, 0.8f);
                ch.dirtPrePeak.setPeak (rate, 1800.0f, 1.0f, 3.5f + t * 4.0f);
                ch.dirtContour.setPeak (rate, 650.0f, 0.9f, c * 12.0f);
                ch.dirtPostTone.setLowpass (rate, 2200.0f + t * 7000.0f, 0.75f);
                ch.dirtPostLp.setHighShelf (rate, 5000.0f, -4.0f + t * 6.0f);
                break;
        }
    };

    if (boostChanged)
    {
        applyBoost (dirtL);
        applyBoost (dirtR);
        lastBoostTight = tightHz;
        lastBoostBite = bite;
    }
    if (subChanged)
    {
        applySub (dirtL);
        applySub (dirtR);
        lastSubFilter = subHz;
    }
    if (dirtChanged)
    {
        applyDirt (dirtL);
        applyDirt (dirtR);
        lastVoicing = voicing;
        lastDirtGain = gain;
        lastDirtTone = tone;
        lastDirtContour = contour;
    }
}

float Engine::processBoost (float x, ChannelDirt& ch, const EngineParams& p, float osRateIn)
{
    juce::ignoreUnused (p, osRateIn);
    const float drive = smBoostDrive.getCurrentValue() * 0.01f;
    const float level = dbToGain (smBoostLevel.getCurrentValue());
    float y = ch.boostHp.process (x);
    y = ch.boostBite.process (y);
    const float clean = y * (1.0f + drive * 1.6f);
    const float dirty = softClip (y * (1.4f + drive * 7.5f));
    y = clean * (1.0f - drive) + dirty * drive;
    y = ch.boostLp.process (y);
    return y * level;
}

float Engine::processSubOct (float x, ChannelDirt& ch, const EngineParams& p, float osRateIn)
{
    juce::ignoreUnused (p);
    const float subAmt = smSubMinus.getCurrentValue() * 0.01f;
    const float octAmt = smOctPlus.getCurrentValue() * 0.01f;
    const float blend = smSubBlend.getCurrentValue() * 0.01f;

    if (ch.lastSample <= 0.0f && x > 0.0f)
        ch.subPhase = -ch.subPhase;
    ch.lastSample = x;

    float sub = ch.subLp.process (x * ch.subPhase);
    sub = ch.subLp.process (sub);

    ch.octEnv = follow (ch.octEnv, std::abs (x), 0.08f);
    float oct = std::abs (x) * 2.0f - ch.octEnv;
    oct = ch.octLp.processLp (oct);
    oct = ch.dc.process (oct);

    const float wet = x * (1.0f - 0.15f * (subAmt + octAmt))
                    + sub * subAmt * 1.15f
                    + oct * octAmt * 0.85f;
    juce::ignoreUnused (osRateIn);
    return x * (1.0f - blend) + wet * blend;
}

float Engine::processDirt (float x, ChannelDirt& ch, const EngineParams& p, float osRateIn)
{
    juce::ignoreUnused (osRateIn);
    const float gain = smDirtGain.getCurrentValue() * 0.01f;
    const float blend = smDirtBlend.getCurrentValue() * 0.01f;
    const float level = dbToGain (smDirtLevel.getCurrentValue());
    const int voicing = juce::jlimit (0, 3, p.dirtVoicing);

    float y = ch.dirtPreHp.process (x);
    y = ch.dirtPrePeak.process (y);

    const float dry = x;
    float sat = y;
    switch (voicing)
    {
        case 1:
            sat = hardClip (softClip (y * (2.0f + gain * 14.0f)) * 1.15f, 0.72f);
            sat = softClip (sat * 1.35f);
            break;
        case 2:
            sat = hardClip (y * (1.8f + gain * 16.0f), 0.55f + (1.0f - gain) * 0.2f);
            sat = softClip (sat * 1.6f);
            break;
        case 3:
            sat = softClip (y * (3.0f + gain * 22.0f));
            sat = softClip (sat * (1.4f + gain * 2.0f));
            break;
        default:
            sat = asymTube (y, 0.25f + gain * 0.75f);
            sat = softClip (sat * (1.1f + gain * 1.8f));
            break;
    }

    sat = ch.dirtContour.process (sat);
    sat = ch.dirtPostTone.process (sat);
    sat = ch.dirtPostLp.process (sat);
    sat *= level;

    return dry * (1.0f - blend) + sat * blend;
}

void Engine::processDirtChain (float& l, float& r, const EngineParams& p, float rate)
{
    configureDirtFilters (p, rate);

    const float boostOn = smBoostOn.getCurrentValue();
    const float subOn = smSubOn.getCurrentValue();
    const float dirtOn = smDirtOn.getCurrentValue();

    auto run = [&] (float x, ChannelDirt& ch)
    {
        const float boosted = processBoost (x, ch, p, rate);
        x = x * (1.0f - boostOn) + boosted * boostOn;
        const float subbed = processSubOct (x, ch, p, rate);
        x = x * (1.0f - subOn) + subbed * subOn;
        const float dirtied = processDirt (x, ch, p, rate);
        x = x * (1.0f - dirtOn) + dirtied * dirtOn;
        return x;
    };

    l = run (l, dirtL);
    r = run (r, dirtR);
}

void Engine::processDoubler (float& l, float& r, const EngineParams& p)
{
    juce::ignoreUnused (p);
    const float on = smDblOn.getNextValue();
    const float spreadMs = smSpread.getNextValue();
    const float detune = smDetune.getNextValue();
    const float tilt = smTilt.getNextValue();
    const float width = smWidth.getNextValue() * 0.01f;
    const float monoHz = smMonoLow.getNextValue();

    if (std::abs (monoHz - lastMonoLow) > 0.4f)
    {
        dblLowL.setLowpass (static_cast<float> (sr), monoHz, 0.707f);
        dblLowR.setLowpass (static_cast<float> (sr), monoHz, 0.707f);
        dblHighL.setHighpass (static_cast<float> (sr), monoHz, 0.707f);
        dblHighR.setHighpass (static_cast<float> (sr), monoHz, 0.707f);
        lastMonoLow = monoHz;
    }
    if (std::abs (tilt - lastTilt) > 0.2f)
    {
        const float amt = tilt * 0.01f;
        tiltL.setLowShelf (static_cast<float> (sr), 420.0f, amt * 3.5f);
        tiltR.setHighShelf (static_cast<float> (sr), 2800.0f, amt * 3.8f);
        lastTilt = tilt;
    }

    delayL.write (l);
    delayR.write (r);

    lfoPhase += 0.17f / static_cast<float> (sr);
    if (lfoPhase >= 1.0f)
        lfoPhase -= 1.0f;
    const float lfo = std::sin (lfoPhase * juce::MathConstants<float>::twoPi);
    const float centsToRatio = detune / 1200.0f;
    const float mod = 1.0f + lfo * centsToRatio * 8.0f;

    const float dL = (spreadMs * 0.001f * static_cast<float> (sr)) * (0.55f + 0.45f * mod);
    const float dR = (spreadMs * 0.001f * static_cast<float> (sr)) * (1.05f + 0.35f * (2.0f - mod));

    float wetL = delayL.read (std::max (1.0f, dL));
    float wetR = delayR.read (std::max (1.0f, dR));
    wetL = tiltL.process (wetL);
    wetR = tiltR.process (wetR);

    const float mid = 0.5f * (l + r);
    float outL = mid * (1.0f - width) + wetL * width;
    float outR = mid * (1.0f - width) + wetR * width;

    const float lowL = dblLowL.process (outL);
    const float lowR = dblLowR.process (outR);
    const float highL = dblHighL.process (outL);
    const float highR = dblHighR.process (outR);
    const float monoLow = 0.5f * (lowL + lowR);
    outL = monoLow + highL;
    outR = monoLow + highR;

    l = l * (1.0f - on) + outL * on;
    r = r * (1.0f - on) + outR * on;
}

void Engine::configureCabFilters (const EngineParams& p)
{
    const int type = juce::jlimit (0, 3, p.cabType);
    const float thump = smThump.getCurrentValue();
    const float air = smAir.getCurrentValue();
    if (type == lastCab && std::abs (thump - lastThump) < 0.2f && std::abs (air - lastAir) < 0.2f)
        return;

    const float rate = static_cast<float> (sr);
    auto setPair = [&] (Biquad& a, Biquad& b, auto fn)
    {
        fn (a);
        fn (b);
    };

    switch (type)
    {
        case 1: // Vintage
            setPair (cabHpL, cabHpR, [&] (Biquad& f) { f.setHighpass (rate, 75.0f, 0.7f); });
            setPair (cabLpL, cabLpR, [&] (Biquad& f) { f.setLowpass (rate, 5200.0f, 0.75f); });
            setPair (cabPeak1L, cabPeak1R, [&] (Biquad& f) { f.setPeak (rate, 180.0f, 0.9f, 2.5f); });
            setPair (cabPeak2L, cabPeak2R, [&] (Biquad& f) { f.setPeak (rate, 850.0f, 1.0f, 4.0f); });
            setPair (cabPeak3L, cabPeak3R, [&] (Biquad& f) { f.setPeak (rate, 2400.0f, 1.1f, 1.5f); });
            break;
        case 2: // Doom
            setPair (cabHpL, cabHpR, [&] (Biquad& f) { f.setHighpass (rate, 48.0f, 0.65f); });
            setPair (cabLpL, cabLpR, [&] (Biquad& f) { f.setLowpass (rate, 4300.0f, 0.7f); });
            setPair (cabPeak1L, cabPeak1R, [&] (Biquad& f) { f.setPeak (rate, 95.0f, 0.8f, 5.5f); });
            setPair (cabPeak2L, cabPeak2R, [&] (Biquad& f) { f.setPeak (rate, 420.0f, 0.85f, 3.0f); });
            setPair (cabPeak3L, cabPeak3R, [&] (Biquad& f) { f.setPeak (rate, 1600.0f, 1.0f, -1.5f); });
            break;
        case 3: // Industrial
            setPair (cabHpL, cabHpR, [&] (Biquad& f) { f.setHighpass (rate, 95.0f, 0.8f); });
            setPair (cabLpL, cabLpR, [&] (Biquad& f) { f.setLowpass (rate, 6100.0f, 0.8f); });
            setPair (cabPeak1L, cabPeak1R, [&] (Biquad& f) { f.setPeak (rate, 220.0f, 1.0f, -2.0f); });
            setPair (cabPeak2L, cabPeak2R, [&] (Biquad& f) { f.setPeak (rate, 1800.0f, 1.3f, 5.5f); });
            setPair (cabPeak3L, cabPeak3R, [&] (Biquad& f) { f.setPeak (rate, 3200.0f, 1.2f, 3.0f); });
            break;
        default: // Modern
            setPair (cabHpL, cabHpR, [&] (Biquad& f) { f.setHighpass (rate, 70.0f, 0.75f); });
            setPair (cabLpL, cabLpR, [&] (Biquad& f) { f.setLowpass (rate, 5600.0f, 0.78f); });
            setPair (cabPeak1L, cabPeak1R, [&] (Biquad& f) { f.setPeak (rate, 140.0f, 0.9f, 1.5f); });
            setPair (cabPeak2L, cabPeak2R, [&] (Biquad& f) { f.setPeak (rate, 480.0f, 1.1f, -4.5f); });
            setPair (cabPeak3L, cabPeak3R, [&] (Biquad& f) { f.setPeak (rate, 2200.0f, 1.15f, 4.2f); });
            break;
    }

    const float thumpDb = thump * 0.08f;
    const float airCut = -air * 0.10f;
    setPair (cabThumpL, cabThumpR, [&] (Biquad& f) { f.setPeak (rate, 105.0f, 1.0f, thumpDb); });
    setPair (cabAirL, cabAirR, [&] (Biquad& f) { f.setHighShelf (rate, 6500.0f, airCut); });

    lastCab = type;
    lastThump = thump;
    lastAir = air;
}

void Engine::processCab (float& l, float& r, const EngineParams& p)
{
    configureCabFilters (p);
    const float on = smCabOn.getNextValue();
    smThump.getNextValue();
    smAir.getNextValue();

    auto run = [&] (float x, Biquad& hp, Biquad& lp, Biquad& p1, Biquad& p2, Biquad& p3, Biquad& th, Biquad& air)
    {
        x = hp.process (x);
        x = p1.process (x);
        x = p2.process (x);
        x = p3.process (x);
        x = th.process (x);
        x = lp.process (x);
        x = air.process (x);
        return x;
    };

    const float cabL = run (l, cabHpL, cabLpL, cabPeak1L, cabPeak2L, cabPeak3L, cabThumpL, cabAirL);
    const float cabR = run (r, cabHpR, cabLpR, cabPeak1R, cabPeak2R, cabPeak3R, cabThumpR, cabAirR);
    l = l * (1.0f - on) + cabL * on;
    r = r * (1.0f - on) + cabR * on;
}

void Engine::processEq (float& l, float& r, const EngineParams& p)
{
    juce::ignoreUnused (p);
    const float on = smEqOn.getNextValue();
    const float rate = static_cast<float> (sr);
    for (int i = 0; i < kNumEqBands; ++i)
    {
        const float g = smEq[static_cast<size_t> (i)].getNextValue();
        if (std::abs (g - lastEq[static_cast<size_t> (i)]) > 0.02f)
        {
            const float q = (i == 0 || i == kNumEqBands - 1) ? 0.8f : 1.15f;
            eqL[static_cast<size_t> (i)].setPeak (rate, kEqFrequencies[static_cast<size_t> (i)], q, g);
            eqR[static_cast<size_t> (i)].setPeak (rate, kEqFrequencies[static_cast<size_t> (i)], q, g);
            lastEq[static_cast<size_t> (i)] = g;
        }
    }

    float yl = l, yr = r;
    for (int i = 0; i < kNumEqBands; ++i)
    {
        yl = eqL[static_cast<size_t> (i)].process (yl);
        yr = eqR[static_cast<size_t> (i)].process (yr);
    }
    l = l * (1.0f - on) + yl * on;
    r = r * (1.0f - on) + yr * on;
}

void Engine::processLimiter (float& l, float& r, const EngineParams& p)
{
    juce::ignoreUnused (p);
    const float on = smLimOn.getNextValue();
    const float ceiling = dbToGain (smCeiling.getNextValue());
    const float peak = std::max (std::abs (l), std::abs (r));
    limEnv = peak > limEnv ? follow (limEnv, peak, 0.55f) : follow (limEnv, peak, 0.012f);
    const float needed = limEnv > ceiling ? (ceiling / std::max (limEnv, 1.0e-6f)) : 1.0f;
    limGain = follow (limGain, needed, needed < limGain ? 0.5f : 0.02f);
    const float g = 1.0f + (limGain - 1.0f) * on;
    l *= g;
    r *= g;
    if (on > 0.5f)
    {
        l = juce::jlimit (-ceiling, ceiling, l);
        r = juce::jlimit (-ceiling, ceiling, r);
    }
    gainReductionDb.store (gainToDb (std::max (limGain, 1.0e-6f)));
}

void Engine::process (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    const int n = buffer.getNumSamples();
    const int chans = buffer.getNumChannels();
    if (n <= 0 || chans <= 0)
        return;

    if (n > maxBlock)
    {
        maxBlock = n;
        if (oversampler != nullptr)
            oversampler->initProcessing (static_cast<size_t> (maxBlock));
        dryBuffer.setSize (2, maxBlock, false, false, true);
        stereoWork.setSize (2, maxBlock, false, false, true);
    }

    updateSmoothers (params);

    float* left = stereoWork.getWritePointer (0);
    float* right = stereoWork.getWritePointer (1);
    const float* inL = buffer.getReadPointer (0);
    const float* inR = chans > 1 ? buffer.getReadPointer (1) : inL;

    for (int i = 0; i < n; ++i)
    {
        const float inGain = smInput.getNextValue();
        float l = inL[i] * inGain;
        float r = inR[i] * inGain;
        updateMeters (inputMeter, l, r, n);
        left[i] = l;
        right[i] = r;
        dryBuffer.setSample (0, i, inL[i]);
        dryBuffer.setSample (1, i, chans > 1 ? inR[i] : inL[i]);
    }

    EngineParams live = params;
    for (int i = 0; i < n; ++i)
        processGate (left[i], right[i], live);

    if (oversampler != nullptr)
    {
        juce::dsp::AudioBlock<float> block (stereoWork.getArrayOfWritePointers(), 2, static_cast<size_t> (n));
        auto osBlock = oversampler->processSamplesUp (block);
        const int osN = static_cast<int> (osBlock.getNumSamples());
        auto* osL = osBlock.getChannelPointer (0);
        auto* osR = osBlock.getChannelPointer (1);

        // Advance dirt-related smoothers at native rate once per sample, apply across OS samples.
        for (int i = 0; i < n; ++i)
        {
            smBoostOn.getNextValue();
            smSubOn.getNextValue();
            smDirtOn.getNextValue();
            smBoostDrive.getNextValue();
            smBoostTight.getNextValue();
            smBoostBite.getNextValue();
            smBoostLevel.getNextValue();
            smSubMinus.getNextValue();
            smOctPlus.getNextValue();
            smSubFilter.getNextValue();
            smSubBlend.getNextValue();
            smDirtGain.getNextValue();
            smDirtTone.getNextValue();
            smDirtContour.getNextValue();
            smDirtBlend.getNextValue();
            smDirtLevel.getNextValue();

            for (int k = 0; k < 4; ++k)
            {
                const int idx = i * 4 + k;
                if (idx < osN)
                    processDirtChain (osL[idx], osR[idx], live, osRate);
            }
        }
        oversampler->processSamplesDown (block);
    }

    for (int i = 0; i < n; ++i)
    {
        float l = left[i];
        float r = right[i];
        processDoubler (l, r, live);
        processCab (l, r, live);
        processEq (l, r, live);

        const float mix = smMix.getNextValue();
        l = dryBuffer.getSample (0, i) * (1.0f - mix) + l * mix;
        r = dryBuffer.getSample (1, i) * (1.0f - mix) + r * mix;

        const float outG = smOutput.getNextValue();
        l *= outG;
        r *= outG;
        processLimiter (l, r, live);

        if (! std::isfinite (l)) l = 0.0f;
        if (! std::isfinite (r)) r = 0.0f;
        l = juce::jlimit (-4.0f, 4.0f, l);
        r = juce::jlimit (-4.0f, 4.0f, r);

        updateMeters (outputMeter, l, r, n);
        buffer.setSample (0, i, l);
        if (chans > 1)
            buffer.setSample (1, i, r);
    }
}
} // namespace rf
