// The engine's end of the editor's scope: collects its signals for the page while the scope is open. One writer, the audio
// thread, and one reader. What finds no room is not shown.
#pragma once

#include "scope.h"

#include <atomic>
#include <cstring>
#include <vector>

class Monique_Ui_AmpPainter
{
    using enum monique_sync::ScopeSignal;

public:
    static constexpr int capacity = 1 << 14;

    Monique_Ui_AmpPainter() : samples ((size_t) capacity * numSignals) {}

    bool is_open() const noexcept { return open; }

    // Main thread
    void setOpen (bool shouldBeOpen) noexcept
    {
        if (shouldBeOpen && ! open)
            readPosition = writePosition.load();
        open = shouldBeOpen;
    }
    bool wasCleared() noexcept { return cleared.exchange (false); }
    int getNumReady() const noexcept { return (int) (writePosition.load() - readPosition.load()); }
    void read (int numSamples, float* destination) // one signal after the other
    {
        const auto start = readPosition.load();
        for (int signal = 0; signal < numSignals; ++signal)
            for (int i = 0; i < numSamples; ++i)
                *destination++ = at (signal, start + (uint32_t) i);
        readPosition = start + (uint32_t) numSamples;
    }

    // Audio thread
    void calc_new_cycle() noexcept { finish(); }
    /** The end of what was rendered: the next cycle may be long in coming. */
    void finish() noexcept
    {
        if (chunk > 0)
        {
            for (int signal = 0; signal < numSignals; ++signal)
                if ((written & (1u << signal)) == 0)
                    for (int i = 0; i < chunk; ++i)
                        at (signal, writePosition.load() + (uint32_t) i) = 0.0f;
            writePosition = writePosition.load() + (uint32_t) chunk;
        }
        chunk = 0;
        written = 0;
    }
    void add_filter_env (int id, const float* values, int n) noexcept { add (filterEnv1 + id, values, n); }
    void add_filter (int id, const float* left, const float* right, int n) noexcept
    {
        add (filter1Left + id, left, n);
        add (filter1Right + id, right, n);
    }
    void add_eq (const float* values, int n) noexcept { add (eq, values, n); }
    void add_out_env (const float* values, int n) noexcept { add (outEnv, values, n); }
    void add_out (const float* left, const float* right, int n) noexcept
    {
        add (outLeft, left, n);
        add (outRight, right, n);
    }
    void add_master_osc (const float* values, const float* switches, int n) noexcept
    {
        add (masterOsc, values, n);
        add (masterSwitch, switches, n);
    }
    void add_osc (int id, const float* values, int n) noexcept { add (osc2 + id - 1, values, n); }
    void clear_and_keep_minimum() noexcept { cleared = true; }

private:
    float& at (int signal, uint32_t position) noexcept { return samples[(size_t) signal * capacity + (position & (capacity - 1))]; }

    void add (int signal, const float* values, int n) noexcept
    {
        if (! open || capacity - getNumReady() < n)
            return;
        for (int i = 0; i < n; ++i)
            at (signal, writePosition.load() + (uint32_t) i) = values[i];
        written |= 1u << signal;
        chunk = n;
    }

    std::vector<float> samples;
    std::atomic<uint32_t> writePosition { 0 }, readPosition { 0 };
    std::atomic<bool> open { false }, cleared { false };
    uint32_t written = 0;
    int chunk = 0;
};
