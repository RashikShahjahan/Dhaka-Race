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

// Service ends after the last inclusive trading minute. Leave time to
// clear the counter, including during prayer and iftar breaks. Evaluate
// from city time so a pause, clock jump or reconnect has the same result.
inline float shopPower(const SimulationClock& sim)
{
    const auto day = sim.today();
    const float minute = sim.clock % 1440 + sim.fraction;
    auto ramp = [](float minutes)
    {
        float t = std::clamp(minutes / 8.f, 0.f, 1.f);
        return t * t * (3 - 2 * t);
    };
    if (minute < day.opens)
        return ramp(minute - day.opens + 8);
    if (day.pause.live(sim.clock % 1440))
        return 1 - ramp(std::min(minute - day.pause.start, day.pause.end - minute));
    return 1 - ramp(minute - (day.closes + 1));
}

inline float shopLight(const SimulationClock& sim, float night)
{
    float sky = night + (1 - night) * (.33f * sim.weather.rain + .3f * std::max(0.f, sim.weather.cloud - .6f));
    return std::lerp(.13f * night, sky, shopPower(sim));
}

// Stops relative to the project's fixed exposure. Adapt faster into a
// bright room than out onto the street. Passing headlights and lightning
// never change the meter. Keep the first view of a loaded save settled.
struct DoorwayExposure
{
    float stops = 0;
    bool ready = false;

    float update(float dt, float night, bool flat, bool shop, float power)
    {
        const float target = -night * (shop ? .34f * power : flat ? .12f : 0.f);
        const float tau = target < stops ? .19f : .36f;
        stops = ready && night > 0 ? std::lerp(stops, target, 1 - std::exp(-dt / tau)) : target;
        ready = true;
        return stops;
    }
};

// Direction is in the same Y-up frame as the emitting geometry. Only
// the outdoor cones can borrow a shadow slot. The point lights stay soft.
struct Cone
{
    V3 direction;
    float inner, outer, intensity;
};

inline Cone cone(const Fixture& light, float night)
{
    switch (light.kind)
    {
    case Fixture::Counter:
        // Cross the two beams at the exchange, just in front of the clerk.
        return {{-light.position.X * .68f, -1.55f, -.44f}, 25, 60, 5.8f};
    case Fixture::Table:
        return {{0, -1, 0}, 19, 48, 4.6f};
    case Fixture::Window:
        return {{0, -1, -.68f}, 15, 43, 2.15f};
    case Fixture::Stair:
        return {{.58f, -2, .4f}, 21, 53, 2.35f};
    case Fixture::Shop:
        // Carry the existing daytime wall bounce straight down. At night
        // tip the beam across the threshold towards the kerb.
        return {at(light.wallNormal * (.48f * night), -1), 52 - 24 * night,
                79 - 11 * night, 2.15f + 1.3f * night};
    default:
        return {{0, -1, 0}, 26, 61, 3.65f};
    }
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

// The street, distant geometry and painted sky share one horizon.
// Start distance is in Unreal centimetres (eight per map metre).
struct DistanceLight
{
    V3 horizon, haze;
    float dusk, start, density, falloff, opacity;
};

inline DistanceLight distanceLight(float day, float twilight, const StreetLight& light, const Weather& w)
{
    auto mix = [](V3 a, V3 b, float t) { return a + (b - a) * t; };
    const float dusk = std::min(1.f, .86f * twilight + .49f * light.lowSun);
    const float mist = std::max(w.fog, w.haze);
    const float rain = std::max(w.rain, w.storm);
    V3 horizon = mix({.56f,.79f,.96f}, {.32f,.46f,.64f}, .32f*w.cloud + .68f*rain);
    horizon = mix({.044f,.064f,.128f}, horizon, day);
    horizon = mix(horizon, {.95f,.47f,.29f}, dusk * (1 - .78f*w.cloud) * (1 - rain));
    horizon = mix(horizon, {.79f,.74f,.70f}, w.fog * day);
    horizon = horizon + V3{.20f,.28f,.40f} * w.flash;
    // The buildings scatter less light than the open sky. Carry some
    // cool shade through the warmest hour so the roofline stays distinct.
    const V3 haze = mix(horizon, {.15f,.21f,.33f}, (.24f*day + .35f*dusk) * (1 - w.fog));
    return {horizon, haze, dusk, 310 - 126 * mist,
            .14f + .054f * twilight + .16f * w.haze + .085f * rain + .47f * w.fog,
            .20f + .61f * w.fog, .61f + .064f * twilight + .19f * mist + .09f * w.fog};
}

inline float runoff(const Weather& w)
{
    return w.wetness * (.78f * w.rain + .22f * w.puddles);
}
}
