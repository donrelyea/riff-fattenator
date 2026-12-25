#pragma once

#include "DspCommon.h"

namespace rf
{
    class GraphicEq
    {
    public:
        static constexpr int kBands = 7;
        static constexpr float kFreqs[kBands] = { 80.0f, 160.0f, 400.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f };

        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            reset();
            for (auto& s : gainSm)
                s.prepare (sampleRate, 14.0f);
        }

        void reset()
        {
            for (auto& b : bands)
                b.reset();
        }

        void setBandGains (const float* gainsDb)
        {
            for (int i = 0; i < kBands; ++i)
                gainSm[i].setTarget (clamp (gainsDb[i], -12.0f, 12.0f));
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            for (int n = 0; n < numSamples; ++n)
            {
                if ((n & 15) == 0)
                {
                    for (int i = 0; i < kBands; ++i)
                    {
                        Biquad pk;
                        pk.setPeak (sr, kFreqs[i], 1.35f, gainSm[i].next());
                        bands[i].copyCoeffsFrom (pk);
                    }
                }
                else
                {
                    for (int i = 0; i < kBands; ++i)
                        gainSm[i].next();
                }

                float xl = left[n], xr = right[n];
                for (int i = 0; i < kBands; ++i)
                    bands[i].process (xl, xr);
                left[n] = xl;
                right[n] = xr;
            }
        }

    private:
        float sr = 48000.0f;
        StereoBiquad bands[kBands];
        Smoother gainSm[kBands];
    };
}
