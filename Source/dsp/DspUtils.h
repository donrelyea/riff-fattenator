#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace rf
{
inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float g) noexcept
{
    return 20.0f * std::log10 (std::max (g, 1.0e-12f));
}

inline float clamp01 (float v) noexcept
{
    return juce::jlimit (0.0f, 1.0f, v);
}

inline float flushDenorm (float x) noexcept
{
    return std::abs (x) < 1.0e-20f ? 0.0f : x;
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

    void setLowpass (float sr, float hz, float q = 0.707f) noexcept
    {
        hz = juce::jlimit (20.0f, sr * 0.45f, hz);
        const float w = 2.0f * juce::MathConstants<float>::pi * hz / sr;
        const float c = std::cos (w);
        const float s = std::sin (w);
        const float alpha = s / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f - c) * 0.5f) / a0;
        b1 = (1.0f - c) / a0;
        b2 = b0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setHighpass (float sr, float hz, float q = 0.707f) noexcept
    {
        hz = juce::jlimit (20.0f, sr * 0.45f, hz);
        const float w = 2.0f * juce::MathConstants<float>::pi * hz / sr;
        const float c = std::cos (w);
        const float s = std::sin (w);
        const float alpha = s / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f + c) * 0.5f) / a0;
        b1 = -(1.0f + c) / a0;
        b2 = b0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setPeak (float sr, float hz, float q, float gainDb) noexcept
    {
        hz = juce::jlimit (20.0f, sr * 0.45f, hz);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * juce::MathConstants<float>::pi * hz / sr;
        const float c = std::cos (w);
        const float s = std::sin (w);
        const float alpha = s / (2.0f * std::max (0.05f, q));
        const float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * c) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * c) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    void setLowShelf (float sr, float hz, float gainDb) noexcept
    {
        hz = juce::jlimit (20.0f, sr * 0.45f, hz);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * juce::MathConstants<float>::pi * hz / sr;
        const float c = std::cos (w);
        const float s = std::sin (w);
        const float alpha = s / 2.0f * std::sqrt (2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
        const float a0 = (A + 1.0f) + (A - 1.0f) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0f) - (A - 1.0f) * c + twoSqrtAAlpha)) / a0;
        b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
        b2 = (A * ((A + 1.0f) - (A - 1.0f) * c - twoSqrtAAlpha)) / a0;
        a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
        a2 = ((A + 1.0f) + (A - 1.0f) * c - twoSqrtAAlpha) / a0;
    }

    void setHighShelf (float sr, float hz, float gainDb) noexcept
    {
        hz = juce::jlimit (20.0f, sr * 0.45f, hz);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * juce::MathConstants<float>::pi * hz / sr;
        const float c = std::cos (w);
        const float s = std::sin (w);
        const float alpha = s / 2.0f * std::sqrt (2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
        const float a0 = (A + 1.0f) - (A - 1.0f) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * c + twoSqrtAAlpha)) / a0;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * c - twoSqrtAAlpha)) / a0;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
        a2 = ((A + 1.0f) - (A - 1.0f) * c - twoSqrtAAlpha) / a0;
    }
};

struct OnePole
{
    float z = 0;
    float a = 0;

    void reset() noexcept { z = 0; }

    void setLowpass (float sr, float hz) noexcept
    {
        hz = juce::jlimit (10.0f, sr * 0.45f, hz);
        a = std::exp (-2.0f * juce::MathConstants<float>::pi * hz / sr);
    }

    float processLp (float x) noexcept
    {
        z = (1.0f - a) * x + a * z;
        return flushDenorm (z);
    }
};

struct DcBlocker
{
    float x1 = 0, y1 = 0;
    void reset() noexcept { x1 = y1 = 0; }
    float process (float x) noexcept
    {
        const float y = x - x1 + 0.995f * y1;
        x1 = x;
        y1 = flushDenorm (y);
        return y1;
    }
};

struct DelayLine
{
    std::vector<float> buf;
    int w = 0;

    void prepare (int maxSamples)
    {
        buf.assign (static_cast<size_t> (std::max (4, maxSamples)), 0.0f);
        w = 0;
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0;
    }

    void write (float x) noexcept
    {
        if (buf.empty())
            return;
        buf[static_cast<size_t> (w)] = x;
        w = (w + 1) % static_cast<int> (buf.size());
    }

    float read (float delaySamples) const noexcept
    {
        if (buf.empty())
            return 0.0f;
        const int n = static_cast<int> (buf.size());
        delaySamples = juce::jlimit (0.0f, static_cast<float> (n - 2), delaySamples);
        float rp = static_cast<float> (w) - delaySamples;
        while (rp < 0.0f)
            rp += static_cast<float> (n);
        const int i0 = static_cast<int> (rp) % n;
        const int i1 = (i0 + 1) % n;
        const float frac = rp - std::floor (rp);
        return buf[static_cast<size_t> (i0)] * (1.0f - frac) + buf[static_cast<size_t> (i1)] * frac;
    }
};

inline float softClip (float x) noexcept
{
    return std::tanh (x);
}

inline float hardClip (float x, float t = 1.0f) noexcept
{
    return juce::jlimit (-t, t, x);
}

inline float asymTube (float x, float drive) noexcept
{
    const float g = 1.0f + drive * 8.0f;
    float y = x * g;
    if (y >= 0.0f)
        y = std::tanh (y * 1.15f);
    else
        y = std::tanh (y * 0.82f) * 0.92f;
    return y;
}
} // namespace rf
