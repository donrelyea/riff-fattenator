#pragma once

#include "DspCommon.h"
#include <array>

namespace rf
{
    class CabSim
    {
    public:
        enum Type { Modern = 0, Vintage, Doom, Industrial };

        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            reset();
            thumpSm.prepare (sampleRate, 16.0f);
            airSm.prepare (sampleRate, 16.0f);
        }

        void reset()
        {
            for (auto* f : filters())
                f->reset();
        }

        void setParameters (int type, float thumpPct, float airPct)
        {
            cabType = juce::jlimit (0, 3, type);
            thumpSm.setTarget (clamp (thumpPct, 0.0f, 100.0f) * 0.01f);
            airSm.setTarget (clamp (airPct, 0.0f, 100.0f) * 0.01f);
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float thump = thumpSm.next();
                const float air = airSm.next();
                if ((i & 15) == 0)
                    updateFilters (thump, air);

                float xl = left[i], xr = right[i];
                hp.process (xl, xr);
                body.process (xl, xr);
                thumpF.process (xl, xr);
                scoop.process (xl, xr);
                bark.process (xl, xr);
                bite.process (xl, xr);
                airF.process (xl, xr);
                left[i] = xl;
                right[i] = xr;
            }
        }

    private:
        std::array<StereoBiquad*, 7> filters()
        {
            return { &hp, &body, &thumpF, &scoop, &bark, &bite, &airF };
        }

        void updateFilters (float thump, float air)
        {
            Biquad h, b, t, s, k, i, a;
            const float thumpDb = thump * 8.0f;
            const float airHz = lerp (3400.0f, 8200.0f, air);

            switch (cabType)
            {
                case Vintage:
                    h.setHighpass (sr, 74.0f, 0.72f);
                    b.setPeak (sr, 175.0f, 0.85f, 3.2f);
                    t.setPeak (sr, 105.0f, 1.15f, thumpDb);
                    s.setPeak (sr, 420.0f, 0.9f, -1.5f);
                    k.setPeak (sr, 850.0f, 0.95f, 4.4f);
                    i.setPeak (sr, 1650.0f, 1.05f, 2.2f);
                    a.setLowpass (sr, airHz * 0.86f, 0.75f);
                    break;

                case Doom:
                    h.setHighpass (sr, 52.0f, 0.7f);
                    b.setPeak (sr, 88.0f, 0.8f, 5.2f);
                    t.setPeak (sr, 108.0f, 1.05f, thumpDb + 1.5f);
                    s.setPeak (sr, 260.0f, 0.85f, 3.6f);
                    k.setPeak (sr, 720.0f, 0.9f, 1.8f);
                    i.setPeak (sr, 2100.0f, 1.0f, -1.2f);
                    a.setLowpass (sr, airHz * 0.74f, 0.72f);
                    break;

                case Industrial:
                    h.setHighpass (sr, 102.0f, 0.78f);
                    b.setPeak (sr, 190.0f, 0.9f, -1.0f);
                    t.setPeak (sr, 112.0f, 1.2f, thumpDb * 0.7f);
                    s.setPeak (sr, 360.0f, 1.05f, -4.2f);
                    k.setPeak (sr, 1850.0f, 1.15f, 5.4f);
                    i.setPeak (sr, 2850.0f, 1.25f, 4.2f);
                    a.setLowpass (sr, airHz * 1.05f, 0.78f);
                    break;

                default: // Modern
                    h.setHighpass (sr, 86.0f, 0.75f);
                    b.setPeak (sr, 125.0f, 0.9f, 1.6f);
                    t.setPeak (sr, 100.0f, 1.2f, thumpDb);
                    s.setPeak (sr, 410.0f, 1.0f, -6.2f);
                    k.setPeak (sr, 2250.0f, 1.1f, 4.6f);
                    i.setPeak (sr, 3600.0f, 1.15f, 2.4f);
                    a.setLowpass (sr, airHz, 0.76f);
                    break;
            }

            hp.copyCoeffsFrom (h);
            body.copyCoeffsFrom (b);
            thumpF.copyCoeffsFrom (t);
            scoop.copyCoeffsFrom (s);
            bark.copyCoeffsFrom (k);
            bite.copyCoeffsFrom (i);
            airF.copyCoeffsFrom (a);
        }

        float sr = 48000.0f;
        int cabType = 0;
        StereoBiquad hp, body, thumpF, scoop, bark, bite, airF;
        Smoother thumpSm, airSm;
    };
}
