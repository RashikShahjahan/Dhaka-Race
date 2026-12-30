#pragma once
#include "Simulation.h"

namespace Dhaka::Atmosphere
{
// May 1 is day zero. Fade the flower tile back to foliage across the
// shoulders of the season, including when the calendar skips overnight.
inline float flowers(const SimulationClock& sim)
{
    float date = (sim.clock / 1440 + 120) % 365 + (sim.clock % 1440 + sim.fraction) / 1440.f;
    return std::clamp(std::min((date - 72) / 31, (205 - date) / 54), 0.f, 1.f);
}

inline bool perched(const Site& s, const SimulationClock& sim)
{
    if (s.model != LakeRail && s.model != CourtyardPots)
        return false;
    const auto& w = sim.weather;
    int minute = sim.clock % 1440;
    return minute >= w.sunrise && minute < w.sunset && w.rain < .4f &&
           s.treeSeed() % (s.model == LakeRail ? 4 : 6) == 3;
}

inline float shopLight(const SimulationClock& sim, float night)
{
    float sky = night + (1 - night) * (.33f * sim.weather.rain + .3f * std::max(0.f, sim.weather.cloud - .6f));
    return sim.openNow() ? sky : .13f * night;
}

// Outdoor grading follows solar elevation, including seasonal changes in
// day length. Overcast skies suppress amber light but still light the walls.
struct StreetLight
{
    float sun, lowSun, blueHour, bounce;

    float reflected(V2 outward, V2 toSun) const
    {
        // Keep the horizontal projection of the sun unnormalised. At
        // noon even a south-facing wall receives mostly skylight.
        return bounce * (.36f + .64f * std::max(0.f, outward.dot(toSun)));
    }
};

inline StreetLight streetLight(float day, float high, const Weather& w)
{
    const float clear = (1 - .78f * w.cloud) * (1 - .75f * w.rain) * (1 - .65f * w.fog);
    const float sun = day * clear;
    return {sun, sun * (1 - high), 4 * day * (1 - day) * (1 - .6f * w.rain),
            day * (.18f + .65f * clear)};
}

inline float runoff(const Weather& w)
{
    return w.wetness * (.78f * w.rain + .22f * w.puddles);
}
}
