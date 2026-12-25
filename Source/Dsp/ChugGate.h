#pragma once

#include "DspCommon.h"

namespace rf
{
    class ChugGate
    {
    public:
        void prepare (double sampleRate)
        {
            sr = (float) sampleRate;
            env = 0.0f;
            gain = 1.0f;
            holdSamplesLeft = 0;
            open = true;
            attackCoeff = 1.0f - std::exp (-1.0f / (sr * 0.00035f));
            gainSmooth.prepare (sampleRate, 1.2f);
            gainSmooth.setImmediate (1.0f);
        }

        void reset()
        {
            env = 0.0f;
            gain = 1.0f;
            holdSamplesLeft = 0;
            open = true;
            gainSmooth.setImmediate (1.0f);
        }

        void setParameters (float thresholdDb, float tightPct, float rangePct)
        {
            threshold = dbToGain (thresholdDb);
            hysteresis = dbToGain (thresholdDb - 3.0f);
            const float t = clamp (tightPct, 0.0f, 100.0f) * 0.01f;
            holdMs = lerp (90.0f, 3.5f, t);
            releaseMs = lerp (220.0f, 10.0f, t);
            releaseCoeff = 1.0f - std::exp (-1.0f / (sr * std::max (0.001f, releaseMs * 0.001f)));
            const float r = clamp (rangePct, 0.0f, 100.0f) * 0.01f;
            closedGain = dbToGain (-r * 80.0f);
        }

        void process (float* left, float* right, int numSamples) noexcept
        {
            const int holdSamples = (int) (sr * holdMs * 0.001f);

            for (int i = 0; i < numSamples; ++i)
            {
                const float peak = std::max (std::abs (left[i]), std::abs (right[i]));
                if (peak > env)
                    env += attackCoeff * (peak - env);
                else
                    env += releaseCoeff * (peak - env);

                if (open)
                {
                    if (env < hysteresis)
                    {
                        if (holdSamplesLeft <= 0)
                            holdSamplesLeft = holdSamples;
                        --holdSamplesLeft;
                        if (holdSamplesLeft <= 0)
                            open = false;
                    }
                    else
                    {
                        holdSamplesLeft = holdSamples;
                    }
                }
                else if (env > threshold)
                {
                    open = true;
                    holdSamplesLeft = holdSamples;
                }

                gainSmooth.setTarget (open ? 1.0f : closedGain);
                gain = gainSmooth.next();
                left[i]  *= gain;
                right[i] *= gain;
            }
        }

        bool isOpen() const noexcept { return open; }
        float getGain() const noexcept { return gain; }

    private:
        float sr = 48000.0f;
        float env = 0.0f;
        float gain = 1.0f;
        float threshold = 0.01f;
        float hysteresis = 0.007f;
        float closedGain = 0.001f;
        float holdMs = 20.0f;
        float releaseMs = 40.0f;
        float attackCoeff = 0.2f;
        float releaseCoeff = 0.01f;
        int holdSamplesLeft = 0;
        bool open = true;
        Smoother gainSmooth;
    };
}
