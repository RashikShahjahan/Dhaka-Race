#pragma once
#include "LifeTypes.h"

namespace Dhaka::Rickshaw
{
// Local origins for the shared Pedal and Sit clips on the cycle chassis.
// The front crank is at (.109, .100), the rear footboard at height .166.
constexpr float Scale = .722f, RiderScale = .195f;
constexpr V3 Saddle{0, .112f, .042f}, Bench{0, .16f, -.205f};

inline V3 mount(const Draw& chassis, V3 seat)
{
    return chassis.Origin + chassis.Y * seat.Y + chassis.Z * seat.Z;
}
}
