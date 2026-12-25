#pragma once

#include "DspCommon.h"

namespace rf
{
    class PeakLimiter
    {
    public:
        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            env = 0.0f;
            gain = 1.0f;
            grDb = 0.0f;
            attack = 1.0f - std::exp (-1.0f / (sr * 0.0004f));
            release = 1.0f - std::exp (-1.0f / (sr * 0.055f));
            ceilingSm.prepare (sampleRate, 8.0f);
            ceilingSm.setImmediate (dbToGain (-0.3f));
        }

        void reset()
        {
            env = 0.0f;
            gain = 1.0f;
            grDb = 0.0f;
        }

        void setCeilingDb (float db)
        {
            ceilingSm.setTarget (dbToGain (clamp (db, -12.0f, -0.1f)));
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            float minGain = 1.0f;
            for (int i = 0; i < numSamples; ++i)
            {
                const float ceiling = ceilingSm.next();
                const float peak = std::max (std::abs (left[i]), std::abs (right[i]));
                if (peak > env)
                    env += attack * (peak - env);
                else
                    env += release * (peak - env);

                float target = 1.0f;
                if (env > ceiling)
                    target = ceiling / std::max (env, 1.0e-8f);

                if (target < gain)
                    gain += attack * (target - gain);
                else
                    gain += release * (target - gain);

                left[i]  *= gain;
                right[i] *= gain;

                // Safety clamp so the ceiling is never exceeded after smoothing lag
                left[i]  = clamp (left[i],  -ceiling, ceiling);
                right[i] = clamp (right[i], -ceiling, ceiling);

                minGain = std::min (minGain, gain);
            }

            grDb = -gainToDb (minGain);
        }

        float getGainReductionDb() const noexcept { return grDb; }

    private:
        float sr = 48000.0f;
        float env = 0.0f;
        float gain = 1.0f;
        float grDb = 0.0f;
        float attack = 0.2f;
        float release = 0.01f;
        Smoother ceilingSm;
    };
}
