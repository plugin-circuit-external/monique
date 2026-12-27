// The engine's end of the editor's level meter: the loudest sample since the last look.
#pragma once

#include <atomic>
#include <cmath>

class Monique_Ui_SegmentedMeter
{
public:
    void process (const float* samples, int numSamples) noexcept
    {
        auto loudest = level.load();
        for (int i = 0; i < numSamples; ++i)
            loudest = std::fmax (loudest, std::fabs (samples[i]));
        level = loudest;
    }

    float take() noexcept { return level.exchange (0.0f); }

private:
    std::atomic<float> level { 0.0f };
};
