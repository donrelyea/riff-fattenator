#pragma once

#include "DspCommon.h"

namespace rf
{
    class HeavyDirt
    {
    public:
        enum Voicing { TightChug = 0, Chainsaw, RodentCrunch, DoomFuzz };

        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            reset();
            gainSm.prepare (sampleRate, 14.0f);
            toneSm.prepare (sampleRate, 16.0f);
            contourSm.prepare (sampleRate, 16.0f);
            blendSm.prepare (sampleRate, 12.0f);
            levelSm.prepare (sampleRate, 12.0f);
        }

        void reset()
        {
            preHp.reset(); bite.reset(); peakA.reset(); peakB.reset();
            contourF.reset(); toneF.reset(); postLp.reset();
            dcL.reset(); dcR.reset();
            dcL.setLowpass (sr, 14.0f);
            dcR.setLowpass (sr, 14.0f);
        }

        void setParameters (int voicing, float gainPct, float tonePct, float contourPct, float blendPct, float levelDb)
        {
            voice = juce::jlimit (0, 3, voicing);
            gainSm.setTarget (clamp (gainPct, 0.0f, 100.0f) * 0.01f);
            toneSm.setTarget (clamp (tonePct, 0.0f, 100.0f) * 0.01f);
            contourSm.setTarget (clamp (contourPct, 0.0f, 100.0f) * 0.01f);
            blendSm.setTarget (clamp (blendPct, 0.0f, 100.0f) * 0.01f);
            levelSm.setTarget (dbToGain (levelDb));
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float gain = gainSm.next();
                const float tone = toneSm.next();
                const float contour = contourSm.next();
                const float blend = blendSm.next();
                const float level = levelSm.next();

                if ((i & 15) == 0)
                    updateFilters (gain, tone, contour);

                const float dryL = left[i];
                const float dryR = right[i];
                float xl = dryL, xr = dryR;

                preHp.process (xl, xr);
                bite.process (xl, xr);
                peakA.process (xl, xr);
                peakB.process (xl, xr);

                const float drive = 1.4f + gain * driveScale();
                xl *= drive;
                xr *= drive;
                xl = saturate (xl);
                xr = saturate (xr);

                contourF.process (xl, xr);
                toneF.process (xl, xr);
                postLp.process (xl, xr);

                xl -= dcL.processLP (xl);
                xr -= dcR.processLP (xr);

                const float makeup = 0.72f / (0.45f + gain * 0.7f);
                xl *= makeup * level;
                xr *= makeup * level;

                left[i]  = lerp (dryL, xl, blend);
                right[i] = lerp (dryR, xr, blend);
            }
        }

    private:
        float driveScale() const noexcept
        {
            switch (voice)
            {
                case Chainsaw:     return 18.0f;
                case RodentCrunch: return 16.0f;
                case DoomFuzz:     return 22.0f;
                default:           return 14.0f;
            }
        }

        float saturate (float x) const noexcept
        {
            switch (voice)
            {
                case Chainsaw:
                    return hardClip (softClip (x * 1.15f) * 1.35f, 0.92f);
                case RodentCrunch:
                    return hardClip (x * 1.05f, 0.78f);
                case DoomFuzz:
                    return softClip (hardClip (x * 0.85f, 1.6f) + 0.18f * x);
                default:
                    return asymClip (x, 0.16f);
            }
        }

        void updateFilters (float gain, float tone, float contour)
        {
            Biquad hp, bt, a, b, ct, tn, lp;
            const float scoop = (contour - 0.5f) * 2.0f; // -1 bark .. +1 scoop

            switch (voice)
            {
                case Chainsaw:
                    hp.setHighpass (sr, 70.0f + gain * 20.0f, 0.75f);
                    bt.setPeak (sr, 2800.0f, 1.1f, 3.0f);
                    a.setPeak (sr, 480.0f, 1.6f, 7.5f);
                    b.setPeak (sr, 2400.0f, 1.8f, 8.0f);
                    ct.setPeak (sr, 750.0f, 0.9f, -scoop * 8.0f);
                    tn.setLowpass (sr, lerp (1800.0f, 7200.0f, tone), 0.75f);
                    lp.setLowpass (sr, 9000.0f, 0.7f);
                    break;

                case RodentCrunch:
                    hp.setHighpass (sr, 60.0f, 0.7f);
                    bt.setPeak (sr, 1100.0f, 0.9f, 2.0f);
                    a.setPeak (sr, 900.0f, 0.8f, 1.5f);
                    b.setIdentity();
                    ct.setPeak (sr, 800.0f, 0.85f, -scoop * 7.0f);
                    // Reverse-sweep tone: clockwise darkens
                    tn.setLowpass (sr, lerp (6800.0f, 900.0f, tone), 0.8f);
                    lp.setLowpass (sr, 10000.0f, 0.7f);
                    break;

                case DoomFuzz:
                    hp.setHighpass (sr, 45.0f, 0.7f);
                    bt.setLowShelf (sr, 180.0f, 3.5f);
                    a.setPeak (sr, 320.0f, 0.9f, 6.5f);
                    b.setPeak (sr, 700.0f, 0.8f, 2.0f);
                    ct.setPeak (sr, 500.0f, 0.8f, -scoop * 6.0f + 2.0f);
                    tn.setLowpass (sr, lerp (1400.0f, 5200.0f, tone), 0.72f);
                    lp.setLowpass (sr, 7500.0f, 0.7f);
                    break;

                default: // Tight Chug
                    hp.setHighpass (sr, 90.0f + gain * 40.0f, 0.78f);
                    bt.setPeak (sr, 3200.0f, 1.0f, 4.5f);
                    a.setPeak (sr, 220.0f, 0.9f, -2.5f);
                    b.setPeak (sr, 1800.0f, 1.0f, 2.0f);
                    ct.setPeak (sr, 650.0f, 0.95f, -scoop * 9.0f);
                    tn.setLowpass (sr, lerp (2200.0f, 7800.0f, tone), 0.75f);
                    lp.setLowpass (sr, 11000.0f, 0.7f);
                    break;
            }

            preHp.copyCoeffsFrom (hp);
            bite.copyCoeffsFrom (bt);
            peakA.copyCoeffsFrom (a);
            peakB.copyCoeffsFrom (b);
            contourF.copyCoeffsFrom (ct);
            toneF.copyCoeffsFrom (tn);
            postLp.copyCoeffsFrom (lp);
        }

        float sr = 48000.0f;
        int voice = 0;
        StereoBiquad preHp, bite, peakA, peakB, contourF, toneF, postLp;
        OnePole dcL, dcR;
        Smoother gainSm, toneSm, contourSm, blendSm, levelSm;
    };
}
