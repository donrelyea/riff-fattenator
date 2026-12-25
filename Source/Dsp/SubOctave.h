#pragma once

#include "DspCommon.h"

namespace rf
{
    class SubOctave
    {
    public:
        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            reset();
            subSm.prepare (sampleRate, 14.0f);
            octSm.prepare (sampleRate, 14.0f);
            filtSm.prepare (sampleRate, 18.0f);
            blendSm.prepare (sampleRate, 12.0f);
        }

        void reset()
        {
            trackL.reset(); trackR.reset();
            subLpL.reset(); subLpR.reset();
            octHpL.reset(); octHpR.reset();
            dcL.reset(); dcR.reset();
            trackL.setLowpass (sr, 420.0f);
            trackR.setLowpass (sr, 420.0f);
            dcL.setLowpass (sr, 18.0f);
            dcR.setLowpass (sr, 18.0f);
            flipL = flipR = 1.0f;
            prevL = prevR = 0.0f;
            schmittL = schmittR = false;
        }

        void setParameters (float subPct, float octPct, float subFilterHz, float blendPct)
        {
            subSm.setTarget (clamp (subPct, 0.0f, 100.0f) * 0.01f);
            octSm.setTarget (clamp (octPct, 0.0f, 100.0f) * 0.01f);
            filtSm.setTarget (clamp (subFilterHz, 60.0f, 280.0f));
            blendSm.setTarget (clamp (blendPct, 0.0f, 100.0f) * 0.01f);
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float subAmt = subSm.next();
                const float octAmt = octSm.next();
                const float filtHz = filtSm.next();
                const float blend = blendSm.next();

                if ((i & 15) == 0)
                {
                    Biquad lp, hp;
                    lp.setLowpass (sr, filtHz, 0.8f);
                    hp.setHighpass (sr, 180.0f, 0.7f);
                    subLpL.copyCoeffsFrom (lp);
                    octHpL.copyCoeffsFrom (hp);
                    subLpR.copyCoeffsFrom (lp);
                    octHpR.copyCoeffsFrom (hp);
                }

                const float dryL = left[i];
                const float dryR = right[i];

                const float subL = makeSub (dryL, trackL, prevL, schmittL, flipL, subLpL.l);
                const float subR = makeSub (dryR, trackR, prevR, schmittR, flipR, subLpR.r);

                float octL = std::abs (dryL);
                float octR = std::abs (dryR);
                octL = octHpL.l.process (octL - dcL.processLP (octL));
                octR = octHpR.r.process (octR - dcR.processLP (octR));
                octL = softClip (octL * 2.4f);
                octR = softClip (octR * 2.4f);

                const float wetL = dryL + subL * subAmt * 1.15f + octL * octAmt * 0.85f;
                const float wetR = dryR + subR * subAmt * 1.15f + octR * octAmt * 0.85f;

                left[i]  = lerp (dryL, wetL, blend);
                right[i] = lerp (dryR, wetR, blend);
            }
        }

    private:
        static float makeSub (float x, OnePole& track, float& prev, bool& schmitt, float& flip, Biquad& lp) noexcept
        {
            const float t = track.processLP (x);
            if (! schmitt && t > 0.012f) { schmitt = true; flip = -flip; }
            else if (schmitt && t < -0.012f) { schmitt = false; }

            const float env = std::min (1.0f, std::abs (t) * 6.0f);
            const float sq = flip * env;
            prev = t;
            return lp.process (sq);
        }

        float sr = 48000.0f;
        OnePole trackL, trackR, dcL, dcR;
        StereoBiquad subLpL, octHpL, subLpR, octHpR;
        float flipL = 1.0f, flipR = 1.0f;
        float prevL = 0.0f, prevR = 0.0f;
        bool schmittL = false, schmittR = false;
        Smoother subSm, octSm, filtSm, blendSm;
    };
}
