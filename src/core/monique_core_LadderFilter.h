// Written anew from a specification for this port.
#pragma once

#include <algorithm>
#include <cmath>

// Four-stage resonant ladder low-pass after T. Stilson and J. O. Smith, "Analyzing the Moog VCF with
// considerations for digital implementation", ICMC 1996.
namespace monique_ladder
{

struct Coefficients
{
    float g = 1.0f; // feed-forward gain of each one-pole stage
    float a = 1.0f; // feedback of each one-pole stage
    float r = 1.0f; // feedback around the whole ladder

    void set (float cutoffHz, double sampleRate, float resonance) noexcept
    {
        const float f = std::min (static_cast<float> (static_cast<double> (cutoffHz) / sampleRate), 1.0f);

        g = f * (1.8f - 0.8f * f);
        a = 2.0f * g - 1.0f;

        // The ladder loses gain at its corner as the cutoff falls, so the feedback has to grow. The rounded 2 ln 2 is part of
        // the sound close to self-oscillation.
        r = resonance * approximateExp (1.386249f * (1.0f - g));
    }

private:
    // Padé approximant [2/2]. Its difference from std::exp is audible close to self-oscillation, so it has to stay.
    static float approximateExp (float t) noexcept
    {
        return (12.0f + t * (6.0f + t)) / (12.0f + t * (t - 6.0f));
    }
};

struct State
{
    float v0 = 0.0f, v1 = 0.0f, v2 = 0.0f, v3 = 0.0f, v4 = 0.0f; // the previous sample's signals between the stages
    int restingSamples = 0;

    void clear() noexcept { *this = State {}; }
};

struct Output
{
    float stage3 = 0.0f;
    float stage4 = 0.0f;
    float high = 0.0f;
};

class Filter
{
public:
    Coefficients coefficients;
    State state;

    Output process (float input) noexcept
    {
        const auto [g, a, r] = coefficients;
        const float x = withoutTinyOrNaN (input);

        if (x == 0.0f && state.v4 == 0.0f)
        {
            // The count stops at the limit, so it can't overflow in a long silence.
            state.restingSamples = std::min (state.restingSamples + 1, samplesUntilRest);
            if (state.restingSamples == samplesUntilRest)
                return {};
        }
        else
        {
            state.restingSamples = 0;
        }

        const float v0 = withoutTinyOrNaN (x - r * state.v4);
        const float v1 = g * (v0 + state.v0) - a * state.v1;
        const float v2 = g * (v1 + state.v1) - a * state.v2;
        const float v3 = g * (v2 + state.v2) - a * state.v3;
        const float w = g * (v3 + state.v3) - a * state.v4;
        const float saturated = w - w * w * w / 6.0f;

        // Beyond its bend the cubic grows without limit. Whatever is not finite in an earlier stage arrives here as infinity
        // or NaN, so this one comparison covers all of them. It has to come before NaN is turned into 0.
        if (! (std::abs (saturated) <= runawayLevel))
        {
            state.clear();
            return {};
        }

        const float v4 = withoutTinyOrNaN (saturated);

        state.v0 = v0;
        state.v1 = v1;
        state.v2 = v2;
        state.v3 = v3;
        state.v4 = v4;
        return { v3, v4, v0 - v4 };
    }

private:
    static constexpr float tiny = 1.0e-8f;
    static constexpr float runawayLevel = 50.0f;
    static constexpr int samplesUntilRest = 50;

    // The comparison is false for NaN as well.
    static float withoutTinyOrNaN (float value) noexcept { return std::abs (value) > tiny ? value : 0.0f; }
};

} // namespace monique_ladder
