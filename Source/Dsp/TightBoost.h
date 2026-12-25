#pragma once

#include "DspCommon.h"

namespace rf
{
    class TightBoost
    {
    public:
        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            reset();
            driveSm.prepare (sampleRate, 12.0f);
            tightSm.prepare (sampleRate, 18.0f);
            biteSm.prepare (sampleRate, 18.0f);
            levelSm.prepare (sampleRate, 12.0f);
        }

        void reset()
        {
            hp.reset();
            biteFilter.reset();
            dcL.reset(); dcR.reset();
            dcL.setLowpass (sr, 12.0f);
            dcR.setLowpass (sr, 12.0f);
        }

        void setParameters (float drivePct, float tightHz, float bitePct, float levelDb)
        {
            driveSm.setTarget (clamp (drivePct, 0.0f, 100.0f) * 0.01f);
            tightSm.setTarget (clamp (tightHz, 60.0f, 240.0f));
            biteSm.setTarget (clamp (bitePct, 0.0f, 100.0f) * 0.01f);
            levelSm.setTarget (dbToGain (levelDb));
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float drive = driveSm.next();
                const float tightHz = tightSm.next();
                const float biteAmt = biteSm.next();
                const float level = levelSm.next();

                if ((i & 15) == 0)
                {
                    Biquad hpC, pk;
                    hpC.setHighpass (sr, tightHz, 0.72f);
                    pk.setPeak (sr, 1000.0f, 0.85f, biteAmt * 9.5f);
                    hp.copyCoeffsFrom (hpC);
                    biteFilter.copyCoeffsFrom (pk);
                }

                float xl = left[i], xr = right[i];
                hp.process (xl, xr);
                biteFilter.process (xl, xr);

                const float pre = 1.0f + drive * 7.5f;
                xl *= pre;
                xr *= pre;

                if (drive > 0.001f)
                {
                    xl = asymClip (xl, 0.08f + drive * 0.1f);
                    xr = asymClip (xr, 0.08f + drive * 0.1f);
                    const float makeup = 1.0f / (0.55f + drive * 0.55f);
                    xl *= makeup;
                    xr *= makeup;
                }

                xl -= dcL.processLP (xl);
                xr -= dcR.processLP (xr);

                left[i]  = xl * level;
                right[i] = xr * level;
            }
        }

    private:
        float sr = 48000.0f;
        StereoBiquad hp, biteFilter;
        OnePole dcL, dcR;
        Smoother driveSm, tightSm, biteSm, levelSm;
    };
}
