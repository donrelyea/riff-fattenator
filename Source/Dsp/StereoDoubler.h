#pragma once

#include "DspCommon.h"

namespace rf
{
    class StereoDoubler
    {
    public:
        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            const int maxDelay = (int) (sr * 0.040f) + 8;
            delayL.prepare (maxDelay);
            delayR.prepare (maxDelay);
            pitchL.prepare (sampleRate);
            pitchR.prepare (sampleRate);
            reset();
            spreadSm.prepare (sampleRate, 18.0f);
            detuneSm.prepare (sampleRate, 20.0f);
            tiltSm.prepare (sampleRate, 18.0f);
            widthSm.prepare (sampleRate, 14.0f);
            monoSm.prepare (sampleRate, 18.0f);
        }

        void reset()
        {
            delayL.reset(); delayR.reset();
            pitchL.reset(); pitchR.reset();
            tiltLowL.reset(); tiltHighL.reset();
            tiltLowR.reset(); tiltHighR.reset();
            monoLpL.reset(); monoLpR.reset();
        }

        void setParameters (float spreadMs, float detuneCents, float tiltPct, float widthPct, float monoLowHz)
        {
            spreadSm.setTarget (clamp (spreadMs, 0.0f, 28.0f));
            detuneSm.setTarget (clamp (detuneCents, 0.0f, 18.0f));
            tiltSm.setTarget (clamp (tiltPct, 0.0f, 100.0f) * 0.01f);
            widthSm.setTarget (clamp (widthPct, 0.0f, 100.0f) * 0.01f);
            monoSm.setTarget (clamp (monoLowHz, 80.0f, 250.0f));
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float spreadMs = spreadSm.next();
                const float detune = detuneSm.next();
                const float tilt = tiltSm.next();
                const float width = widthSm.next();
                const float monoHz = monoSm.next();

                if ((i & 15) == 0)
                {
                    Biquad lsL, hsL, lsR, hsR, lp;
                    lsL.setLowShelf (sr, 280.0f, tilt * 3.4f);
                    hsL.setHighShelf (sr, 3200.0f, -tilt * 3.8f);
                    lsR.setLowShelf (sr, 280.0f, -tilt * 2.6f);
                    hsR.setHighShelf (sr, 3200.0f, tilt * 4.2f);
                    lp.setLowpass (sr, monoHz, 0.7071f);
                    tiltLowL.copyCoeffsFrom (lsL);
                    tiltHighL.copyCoeffsFrom (hsL);
                    tiltLowR.copyCoeffsFrom (lsR);
                    tiltHighR.copyCoeffsFrom (hsR);
                    monoLpL.copyCoeffsFrom (lp);
                    monoLpR.copyCoeffsFrom (lp);
                }

                const float inL = left[i];
                const float inR = right[i];
                const float mid = 0.5f * (inL + inR);

                const float dL = spreadMs * 0.38f * 0.001f * sr;
                const float dR = spreadMs * 0.001f * sr;

                float wetL = delayL.process (inL, std::max (1.0f, dL));
                float wetR = delayR.process (mid, std::max (1.0f, dR));

                wetL = pitchL.process (wetL, -detune);
                wetR = pitchR.process (wetR,  detune);

                wetL = tiltHighL.l.process (tiltLowL.l.process (wetL));
                wetR = tiltHighR.r.process (tiltLowR.r.process (wetR));

                // Width via mid/side
                float m = 0.5f * (wetL + wetR);
                float s = 0.5f * (wetL - wetR) * width;
                wetL = m + s;
                wetR = m - s;

                // Keep palm-mute lows mono-coherent
                const float lowL = monoLpL.l.process (wetL);
                const float lowR = monoLpR.r.process (wetR);
                const float lowMono = 0.5f * (lowL + lowR);
                wetL = lowMono + (wetL - lowL);
                wetR = lowMono + (wetR - lowR);

                left[i]  = wetL;
                right[i] = wetR;
            }
        }

    private:
        float sr = 48000.0f;
        DelayLine delayL, delayR;
        PitchShifter pitchL, pitchR;
        StereoBiquad tiltLowL, tiltHighL, tiltLowR, tiltHighR, monoLpL, monoLpR;
        Smoother spreadSm, detuneSm, tiltSm, widthSm, monoSm;
    };
}
