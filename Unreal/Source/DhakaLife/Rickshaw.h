#pragma once
#include "Life.h"

namespace Dhaka::Rickshaw
{
// Local origins for the shared Pedal and Sit clips on the cycle chassis.
// The front crank is at (.109, .100), the rear footboard at height .166.
constexpr float Scale = .722f, RiderScale = .195f;
constexpr V3 Saddle{0, .112f, .042f}, Bench{0, .16f, -.205f};
constexpr int HireDriver = 5;

inline V3 mount(const Draw& chassis, V3 point)
{
    return chassis.Origin + chassis.X * point.X + chassis.Y * point.Y + chassis.Z * point.Z;
}

// A character faces local -Z, the cycle faces +Z. Inherit pitch and bank
// as well as heading so the feet and hips stay fixed relative to the frame.
inline Draw& rider(Scene& scene, size_t body, ActorKey key, int design, Clip clip, int who = -1)
{
    const auto seat = mount(scene.draws[body], key.first == Role::Rider ? Saddle : Bench);
    const float yaw = scene.draws[body].Z.flat().yaw() + 180;
    auto& person = scene.actor(key, design, seat, yaw, RiderScale, clip, who);
    const auto& chassis = scene.draws[body]; // actor may have reallocated draws
    person.X = chassis.X * (-RiderScale / Scale);
    person.Y = chassis.Y * (RiderScale / Scale);
    person.Z = chassis.Z * (-RiderScale / Scale);
    return person;
}
}
