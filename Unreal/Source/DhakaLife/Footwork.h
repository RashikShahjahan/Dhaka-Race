#pragma once
#include "LifeTypes.h"

namespace Dhaka::Steps
{
constexpr float Stride = 1.32f;

inline void liftOff(FootPlant& foot)
{
    foot.launch = foot.point;
    foot.heading = foot.yaw;
    foot.startLift = foot.lift;
    foot.airborne = true;
}

inline void start(Animation& state, float scale)
{
    // Start from double support. On a quick restart continue the
    // closing foot's arc instead of lifting the other foot too.
    auto& feet = state.footing;
    const int free = feet.closing >= 0 ? feet.closing : int(state.phase < .5f);
    state.phase = free ? 0.f : .5f;
    feet.firstStep = true;
    feet.closing = -1;
    if (!feet.active)
    {
        for (int side : {0, 1})
        {
            auto& foot = feet.feet[side];
            foot.point = state.origin.flat() + forward(state.yaw).side() * (scale * (side ? .093f : -.093f));
            foot.yaw = state.yaw;
        }
        feet.active = true;
    }
    liftOff(feet.feet[free]);
}

inline void swing(FootPlant& foot, V2 target, float yaw, float t, float height)
{
    const float u = t * t * (3 - 2 * t);
    foot.point = foot.launch + (target - foot.launch) * u;
    foot.yaw = foot.heading + std::remainder(yaw - foot.heading, 360.f) * u;
    const float arc = 4 * t * (1 - t);
    foot.lift = foot.startLift * (1 - u) + std::max(0.f, height - .5f * foot.startLift) * arc * arc;
    foot.airborne = t < 1;
}

// Track the support ankle in the same plane as the simulated path. The
// authored stride still drives the arms and hips. Runs, transfers and the
// middle of the stair flight have their own contact timing.
inline void update(Animation& pose, float scale, float distance, float rotation, float dt, bool transfer,
                   float stride = Stride, bool browsing = false)
{
    auto& track = pose.footing;
    const bool walking = pose.clip == Clip::Walk;
    if ((!walking && !browsing && pose.clip != Clip::Idle && pose.clip != Clip::StandTalk) ||
        transfer || pose.stairs == 1 || pose.jog > .99f || distance > .39f || (walking && distance > 3.2f * dt))
    {
        track = {};
        return;
    }
    if (dt <= 0)
        return;
    const V2 back = forward(pose.yaw);
    const V2 origin = pose.origin.flat();
    auto rest = [&](int side) { return origin + back.side() * (scale * (side ? .093f : -.093f)); };
    const float pace = walking ? std::min(1.f, distance / (dt * 1.65f)) : 0;
    const float response = 1 - std::exp(-10 * dt);
    track.drive += (pace - track.pace - track.drive) * response;
    track.pace += (pace - track.pace) * response;
    const float turn = std::clamp(rotation / (180 * dt), -1.f, 1.f);
    track.bank += (turn * pace - track.bank) * response;
    for (int side : {0, 1})
    {
        auto& foot = track.feet[side];
        if (!track.active)
        {
            foot.point = rest(side);
            foot.yaw = pose.yaw;
        }
        if (!walking)
            continue;
        // Phase zero is mid-stance on the left. Predict the next heel
        // strike from remaining swing distance, updating it through a bend.
        float t = pose.phase + .25f + side * .5f;
        t -= std::floor(t);
        // Reset on a position correction or an accelerated route that
        // outruns the rate-limited animation clock.
        if (t <= .5f && track.active && !foot.airborne && (foot.point - rest(side)).length() > .46f * scale)
        {
            track = {};
            return;
        }
        const V2 landing = rest(side) - back * (stride * scale * (1.25f - t));
        if (t > .5f)
        {
            if (!foot.airborne)
                liftOff(foot);
            const float u = track.firstStep ? std::max(0.f, 4 * t - 3) : 2 * t - 1;
            swing(foot, landing, pose.yaw, u, track.firstStep ? .072f : .115f);
        }
        else if (foot.airborne || !track.active)
        {
            foot.point = rest(side) + back * (stride * scale * (t - .25f));
            foot.yaw = pose.yaw;
            foot.lift = 0;
            if (foot.airborne)
                track.firstStep = false;
            foot.airborne = false;
        }
    }
    track.active = true;
    if (walking)
        return;

    // Finish the free foot first. Close the stance or follow a turn one
    // shoe at a time, without spinning the supporting sole in place.
    if (track.closing < 0)
    {
        float largest = .012f;
        for (int side : {0, 1})
        {
            auto& foot = track.feet[side];
            const float error = foot.airborne ? 1.f : (foot.point - rest(side)).length() / scale;
            if (error > largest)
            {
                largest = error;
                track.closing = side;
            }
        }
        if (track.closing < 0)
            return;
        liftOff(track.feet[track.closing]);
        track.progress = 0;
    }
    auto& foot = track.feet[track.closing];
    track.progress = std::min(1.f, track.progress + dt / .18f);
    const float height = std::clamp((foot.launch - rest(track.closing)).length() / scale * .32f, .022f, .072f);
    swing(foot, rest(track.closing), pose.yaw, track.progress, height);
    if (!foot.airborne)
        track.closing = -1;
}
}
