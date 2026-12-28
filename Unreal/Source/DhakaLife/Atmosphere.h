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

inline float runoff(const Weather& w)
{
    return w.wetness * (.78f * w.rain + .22f * w.puddles);
}
}
