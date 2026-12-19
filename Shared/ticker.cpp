#pragma once
#include <chrono>

struct Ticker {
    double interval;                 // seconds between ticks
    double acc = 0.0;
    std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();

    // Call every loop. Returns true once each time `interval` has passed.
    bool tick()
    {
        auto now = std::chrono::steady_clock::now();
        acc += std::chrono::duration<double>(now - last).count();
        last = now;

        if (acc < interval) return false;

        acc -= interval;
        if (acc > interval) acc = 0.0;   // we fell far behind, skip the catch-up
        return true;
    }
};
