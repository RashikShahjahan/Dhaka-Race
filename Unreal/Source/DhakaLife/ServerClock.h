#pragma once
#include <cstdint>

namespace Dhaka
{
// Match the ordinary outdoor speed (7.5 game seconds per real second).
// Both the time quantum and the game-minute fraction are exact in binary.
struct ServerClock
{
    static constexpr int Rate = 16;
    static constexpr int TicksPerMinute = Rate * 8;
    static constexpr double Step = 1.0 / Rate;
    double pending = 0;
    int64_t completed = 0;

    template <typename Advance>
    void update(double elapsed, Advance advance)
    {
        pending += elapsed;
        // Keep a stalled frame from starving the network. Carry the debt forward.
        for (int n = 0; n < 8 && pending >= Step; ++n)
        {
            advance(1.f / TicksPerMinute);
            pending -= Step;
            ++completed;
        }
    }
};
} // namespace Dhaka
