#pragma once
#include <cmath>

namespace Dhaka
{
// Track missed 40 Hz frames across the whole street, including a change
// from driving to walking. A single cut or loading hitch is not a trend.
struct StreetLoad
{
    int pressure = 0;
    bool busy = false;

    void sample(double seconds)
    {
        if (!(seconds > 0) || seconds > .5)
        {
            *this = {};
            return;
        }
        // Demand several misses before reducing passes. Once there, require
        // sustained spare time before putting the second view back. Otherwise
        // the improvement itself would keep toggling the expensive passes.
        if (busy)
        {
            if (seconds > .025)
                pressure = pressure < 104 ? pressure + 16 : 120;
            else if (seconds <= .020 && --pressure == 0)
                busy = false;
        }
        else if (seconds > .025)
        {
            pressure += 4;
            if (pressure >= 16)
            {
                busy = true;
                pressure = 120;
            }
        }
        else if (pressure > 0)
            --pressure;
    }
};

// Presentation time governs how long a repeated image is visible. A simulation
// step can be longer (e.g. .1 s on foot), so also guard against clock jumps.
inline bool reuseStreetFrame(double frameSeconds, float simulationSeconds)
{
    return frameSeconds > 0 && frameSeconds <= 1. / 15 &&
           simulationSeconds >= 0 && simulationSeconds <= .101f;
}

inline bool deferWalkerPose(double frameSeconds, float simulationSeconds, float strideDelta,
                            float projectedHeight, bool busy = false)
{
    // At most one displayed frame. Keep the tighter stride limit for
    // larger silhouettes and refresh promptly after a long frame.
    const float limit = busy && projectedHeight < 112 && frameSeconds <= .04 ? .25f : .125f;
    return simulationSeconds > 0 && reuseStreetFrame(frameSeconds, simulationSeconds) &&
           projectedHeight < (busy ? 144 : 72) && std::abs(std::remainder(strideDelta, 1.f)) <= limit;
}
} // namespace Dhaka
