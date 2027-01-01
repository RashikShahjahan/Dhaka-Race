#pragma once
#include "Atmosphere.h"

namespace Dhaka::Monsoon
{
// Local to the view. A drop and the ring it makes share a landing point,
// including when the wind carries it across the kerb.
struct Runoff
{
    V3 lip, ground;
    float flow, depth, phase;
    int seed;

    V3 drop(float t) const
    {
        V3 p = lip + (ground - lip) * (t * t);
        p.Y = std::lerp(lip.Y, ground.Y, t * (.22f + .78f * t));
        return p;
    }
};

inline void collect(vector<Runoff>& streams, const City& city, const Weather& w, V2 eye,
                    V3 lip, V2 out, float time, int seed, float share = 1)
{
    const float flow = Atmosphere::runoff(w) * share;
    if (flow < .035f || (lip.flat() - eye).length() > 5)
        return;
    // Keep the outlet clear of the wall even in a headwind.
    V2 drift = w.wind * std::min(.31f, .16f * lip.Y);
    drift = drift + out * (.055f - std::min(0.f, drift.dot(out)));
    V2 p = lip.flat() + drift;
    const Street* tile;
    float floor = city.streetHeight(p, &tile);
    if (lip.Y < floor + .06f)
        return;
    float depth = tile ? tile->waterDepth(p, w) : 0;
    float phase = time * 3.2f + (weatherSeed(seed) % 1024) / 1024.f;
    streams.push_back({lip, at(p, floor), flow, depth, phase - std::floor(phase), seed});
}

// A held weight shift and a smaller forward hunch. Pick the side and
// timing by actor so sheltering neighbours do not move in unison.
inline void shelterPose(Animation& pose, int seed, float seconds, float rain)
{
    const auto choice = weatherSeed(seed);
    const float cycle = 5.7f + .37f * (choice % 7);
    const float beat = std::fmod(seconds + ((choice >> 6) % 41) * .19f, cycle);
    const float hold = std::sin(3.14159265f * beat / cycle);
    const float intensity = std::clamp((rain - .40f) / .40f, 0.f, 1.f);
    const float side = choice & 16 ? -1.f : 1.f;
    pose.acting.shift = std::lerp(pose.acting.shift, side * (.30f + .48f * hold), intensity);
    pose.acting.lean += intensity * (choice & 32 ? .06f + .12f * hold : .045f);
}

struct Splash
{
    V3 ground;
    float strength, age;
    int seed;
    static constexpr float Life = .34f;
};

// The planted ankle is available for walks. Faster clips drop the IK
// constraint, but still cross the same two support phases per stride.
inline int landing(float before, float after)
{
    // A long frame can cross both the phase wrap and a heel strike.
    // Use the most recent contact if both land during one update.
    if (after < before)
        before -= 1;
    if (before < .75f && after >= .75f) return 0;
    if (before < .25f && after >= .25f) return 1;
    if (before < -.25f) return 0;
    return -1;
}

inline void strike(vector<Splash>& splashes, const City& city, const Weather& w, const Animation& pose,
                   float previous, float scale, int seed)
{
    int side = landing(previous, pose.phase);
    if (side < 0 || splashes.size() >= 32)
        return;
    const auto& foot = pose.footing.feet[side];
    V2 back = forward(pose.yaw);
    V2 sole = pose.footing.active ? foot.point - forward(foot.yaw) * (.045f * scale)
                : pose.origin.flat() + (back.side() * (side ? .093f : -.093f) - back * .32f) * scale;
    const Street* tile;
    float floor = city.streetHeight(sole, &tile);
    if (!tile)
        return;
    float depth = tile->waterDepth(sole, w);
    float film = .24f * w.wetness * (.55f + .45f * w.rain);
    if (depth < .1f && (film < .03f || city.underAwning(sole)))
        return;
    float strength = std::min(1.f, (film + depth / 12) * (1 + .46f * pose.jog + .32f * pose.sprint));
    splashes.push_back({at(sole, floor), strength, 0, seed + side});
}
} // namespace Dhaka::Monsoon
