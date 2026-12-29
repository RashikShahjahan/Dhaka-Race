#pragma once
#include "LifeTypes.h"

namespace Dhaka::Transit
{
// Stable per-world fleet numbers. These also identify the three bodies
// in a street packet, outside the ambient corridor and public line ranges.
enum VehicleId : uint8_t { Foot, Sedan, Cycle, Express };
enum Action : uint8_t { Drive, Join, Depart, Park, Exit, Hire, Board };
constexpr int Road = 1, Lake = 2, StreetBase = 400000;
constexpr int LegSeconds = 720, TerminalSeconds = 120;
inline string name(int stop) { return stop == Road ? "Road 5" : "Hatirjheel"; }
inline float along(float length, float distance) { return 50 + distance * ((length - 75) / length); }

struct Report
{
    V2 platform{};
    int nearest = 0, stop = 0, car = 0, cycle = 0, bus = 0;
    int fare = 0, hire = 0, free = 0, residents = 0, seconds = 0;
    int driver = 0, passenger = 0, destination = 0, remaining = 0;
    bool mine = false, claimed = false, moving = false, arrived = false;
};
}
