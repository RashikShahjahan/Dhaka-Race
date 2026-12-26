#pragma once
#include "Home.h"

namespace Dhaka::Stairs
{
// Local apartment metres. The walkable ramp still drives the camera and
// movement. Draw the steps and place the soles from the same dimensions.
constexpr int Count = 18;
constexpr float Top = 8, Bottom = 13, Depth = (Bottom - Top) / Count, Rise = -HomeWalk::ground / Count;
constexpr float height(int i) { return -Rise * std::clamp(i + 1, 0, Count); }
constexpr float edge(int i) { return Top + i * Depth; }

inline float smooth(float u)
{
    u = std::clamp(u, 0.f, 1.f);
    return u * u * (3 - 2 * u);
}

inline float weight(V3 p)
{
    if (p.X >= 1.05f || p.X < -.95f)
        return 0; // lift and side landing
    return smooth(1 + std::min(p.Z - Top, Bottom - p.Z) / .65f);
}

// At the normal 1.65 m/s pace a full stride covers four treads. Offset
// the change of support towards the lower tread to avoid overextending
// the downhill knee. Running this curve backwards also gives the ascent.
inline float cycle(float z) { return ((z - Top) / Depth - .94f) * .25f; }
inline float alignment(float direction) { return smooth((std::abs(direction) - .4f) / .3f); }

struct Step
{
    V3 sole;
    bool planted;
};

inline Step foot(V3 p, float yaw, float walking, int side)
{
    const V2 back = forward(yaw);
    const float span = side ? .093f : -.093f;
    const V3 neutral = p + at(back.side() * span);
    const int nearest = int(std::floor((neutral.Z - Top) / Depth));
    const float phase = cycle(p.Z) - .5f * side + .25f;
    const int index = 4 * int(std::floor(phase)) + 2 * side;
    const float swing = std::max(0.f, 2 * (phase - std::floor(phase)) - 1);
    const float travel = smooth(swing);
    // Get the whole shoe above the next riser before crossing its edge.
    const float clearance = .185f * smooth(swing / .30f) * smooth((1 - swing) / .30f);
    const float ramp = std::min(0.f, -Rise * (index + 1 + 4 * travel));
    const float h = std::max(ramp, std::lerp(height(index), height(index + 4), travel)) + clearance;
    // Finish the horizontal swing early. On descent the heel must clear
    // the upper step before lowering. On ascent the toe lifts first.
    const float z = edge(index) + Depth * (.5f + 4 * smooth((swing - .065f) / .76f));
    // When coming to a stop keep the supporting shoe on its tread and
    // bring the free foot alongside. Turning across the flight releases it.
    const float along = alignment(back.Y);
    const int support = swing == 0 ? index : index + 2;
    const float rest = std::lerp(edge(nearest), edge(support), along) + Depth * .5f;
    const float restHeight = std::lerp(height(nearest), height(support), along);
    const float stride = walking * along;
    const float centre = std::lerp(rest, z, stride);
    const float settle = swing > 0 ? Rise * 4 * stride * (1 - stride) : 0;
    // Follow a diagonal approach along its line. Avoid stretching the
    // trailing leg sideways when turning across the flight.
    const float slope = std::abs(back.Y) > .4f ? back.X / back.Y : 0;
    const float x = neutral.X - (centre - neutral.Z) * std::clamp(slope, -1.f, 1.f) * along;
    return {{std::clamp(x, -.74f, .88f), std::lerp(restHeight, h, stride) + settle, centre},
            swing == 0 || stride == 0};
}
}
