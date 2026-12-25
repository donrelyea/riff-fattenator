#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <algorithm>

namespace rf
{
    inline constexpr float kPi = 3.14159265358979323846f;

    inline float dbToGain (float db) noexcept
    {
        return std::pow (10.0f, db * 0.05f);
    }

    inline float gainToDb (float g) noexcept
    {
        return 20.0f * std::log10 (std::max (g, 1.0e-8f));
    }

    inline float clamp (float x, float lo, float hi) noexcept
    {
        return std::min (hi, std::max (lo, x));
    }

    inline float lerp (float a, float b, float t) noexcept
    {
        return a + (b - a) * t;
    }

    inline float flushDenorm (float x) noexcept
    {
        return (std::abs (x) < 1.0e-15f) ? 0.0f : x;
    }

    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1 = 0, z2 = 0;

        void reset() noexcept { z1 = z2 = 0; }

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return flushDenorm (y);
        }

        void setIdentity() noexcept
        {
            b0 = 1; b1 = b2 = a1 = a2 = 0;
        }

        void setLowpass (float sr, float freq, float q = 0.7071f) noexcept
        {
            freq = clamp (freq, 10.0f, sr * 0.45f);
            const float w0 = 2.0f * kPi * freq / sr;
            const float cw = std::cos (w0), sw = std::sin (w0);
            const float alpha = sw / (2.0f * std::max (q, 0.05f));
            const float a0 = 1.0f + alpha;
            b0 = ((1.0f - cw) * 0.5f) / a0;
            b1 = (1.0f - cw) / a0;
            b2 = b0;
            a1 = (-2.0f * cw) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void setHighpass (float sr, float freq, float q = 0.7071f) noexcept
        {
            freq = clamp (freq, 10.0f, sr * 0.45f);
            const float w0 = 2.0f * kPi * freq / sr;
            const float cw = std::cos (w0), sw = std::sin (w0);
            const float alpha = sw / (2.0f * std::max (q, 0.05f));
            const float a0 = 1.0f + alpha;
            b0 = ((1.0f + cw) * 0.5f) / a0;
            b1 = -(1.0f + cw) / a0;
            b2 = b0;
            a1 = (-2.0f * cw) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void setPeak (float sr, float freq, float q, float gainDb) noexcept
        {
            freq = clamp (freq, 10.0f, sr * 0.45f);
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * kPi * freq / sr;
            const float cw = std::cos (w0), sw = std::sin (w0);
            const float alpha = sw / (2.0f * std::max (q, 0.05f));
            const float a0 = 1.0f + alpha / A;
            b0 = (1.0f + alpha * A) / a0;
            b1 = (-2.0f * cw) / a0;
            b2 = (1.0f - alpha * A) / a0;
            a1 = (-2.0f * cw) / a0;
            a2 = (1.0f - alpha / A) / a0;
        }

        void setLowShelf (float sr, float freq, float gainDb) noexcept
        {
            freq = clamp (freq, 10.0f, sr * 0.45f);
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * kPi * freq / sr;
            const float cw = std::cos (w0), sw = std::sin (w0);
            const float alpha = sw / 2.0f * std::sqrt (2.0f);
            const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
            const float a0 = (A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha;
            b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha)) / a0;
            b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) / a0;
            b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha)) / a0;
            a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) / a0;
            a2 = ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha) / a0;
        }

        void setHighShelf (float sr, float freq, float gainDb) noexcept
        {
            freq = clamp (freq, 10.0f, sr * 0.45f);
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * kPi * freq / sr;
            const float cw = std::cos (w0), sw = std::sin (w0);
            const float alpha = sw / 2.0f * std::sqrt (2.0f);
            const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
            const float a0 = (A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha;
            b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha)) / a0;
            b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) / a0;
            b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha)) / a0;
            a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) / a0;
            a2 = ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha) / a0;
        }
    };

    struct StereoBiquad
    {
        Biquad l, r;
        void reset() noexcept { l.reset(); r.reset(); }
        void copyCoeffsFrom (const Biquad& src) noexcept
        {
            l.b0 = r.b0 = src.b0; l.b1 = r.b1 = src.b1; l.b2 = r.b2 = src.b2;
            l.a1 = r.a1 = src.a1; l.a2 = r.a2 = src.a2;
        }
        void process (float& xl, float& xr) noexcept
        {
            xl = l.process (xl);
            xr = r.process (xr);
        }
    };

    struct OnePole
    {
        float z = 0, a = 0;
        void reset() noexcept { z = 0; }
        void setLowpass (float sr, float hz) noexcept
        {
            hz = clamp (hz, 5.0f, sr * 0.45f);
            a = std::exp (-2.0f * kPi * hz / sr);
        }
        float processLP (float x) noexcept
        {
            z = x + a * (z - x);
            return flushDenorm (z);
        }
        float processHP (float x) noexcept
        {
            return x - processLP (x);
        }
    };

    struct DelayLine
    {
        std::vector<float> buf;
        int w = 0;

        void prepare (int maxSamples)
        {
            buf.assign ((size_t) std::max (4, maxSamples + 4), 0.0f);
            w = 0;
        }

        void reset()
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            w = 0;
        }

        void write (float x) noexcept
        {
            buf[(size_t) w] = x;
            if (++w >= (int) buf.size())
                w = 0;
        }

        float read (float delaySamples) const noexcept
        {
            const int n = (int) buf.size();
            delaySamples = clamp (delaySamples, 0.0f, (float) (n - 2));
            float rp = (float) w - delaySamples - 1.0f;
            while (rp < 0.0f) rp += (float) n;
            const int i0 = (int) rp;
            const int i1 = (i0 + 1) % n;
            const float frac = rp - (float) i0;
            return buf[(size_t) i0] + frac * (buf[(size_t) i1] - buf[(size_t) i0]);
        }

        float process (float x, float delaySamples) noexcept
        {
            write (x);
            return read (delaySamples);
        }
    };

    struct PitchShifter
    {
        DelayLine delay;
        float phase = 0.0f;
        float window = 1024.0f;

        void prepare (double sr)
        {
            window = (float) std::max (256.0, sr * 0.028);
            delay.prepare ((int) window + 8);
            phase = 0.0f;
        }

        void reset()
        {
            delay.reset();
            phase = 0.0f;
        }

        float process (float x, float cents) noexcept
        {
            delay.write (x);
            if (std::abs (cents) < 0.01f)
                return delay.read (2.0f);

            const float ratio = std::pow (2.0f, cents / 1200.0f);
            phase += (1.0f - ratio) / window;
            if (phase >= 1.0f) phase -= 1.0f;
            if (phase < 0.0f)  phase += 1.0f;

            const float phase2 = phase + 0.5f >= 1.0f ? phase - 0.5f : phase + 0.5f;
            const float d1 = 2.0f + phase * window;
            const float d2 = 2.0f + phase2 * window;
            const float w1 = 0.5f - 0.5f * std::cos (2.0f * kPi * phase);
            const float w2 = 1.0f - w1;
            return delay.read (d1) * w1 + delay.read (d2) * w2;
        }
    };

    struct Smoother
    {
        float current = 0, target = 0, coeff = 0.01f;

        void prepare (double sr, float timeMs)
        {
            const float t = std::max (0.05f, timeMs) * 0.001f;
            coeff = 1.0f - std::exp (-1.0f / (float) (sr * t));
        }

        void setImmediate (float v) noexcept { current = target = v; }
        void setTarget (float v) noexcept { target = v; }

        float next() noexcept
        {
            current += coeff * (target - current);
            return current;
        }

        float get() const noexcept { return current; }
    };

    inline float softClip (float x) noexcept
    {
        return std::tanh (x);
    }

    inline float asymClip (float x, float bias = 0.12f) noexcept
    {
        const float y = x + bias;
        return std::tanh (y) - std::tanh (bias);
    }

    inline float hardClip (float x, float thresh = 1.0f) noexcept
    {
        return clamp (x, -thresh, thresh);
    }
}
