#pragma once
#include "LifeTypes.h"

namespace Dhaka::Fleet
{
// JICA Dhaka RSTP, 2014 screen line survey, Table 3.11, total row.
// https://openjicareport.jica.go.jp/pdf/12268272_01.pdf#page=121
// Count vehicles once, irrespective of occupancy. Omit classes without
// matching bodies. Shared categories alternate artwork within their bucket.
struct Class
{
    unsigned count;
    int first, second;
};
constexpr Class light[] = {
    {135035, 21, 21}, // pedal rickshaw
    {68704, TrafficMotorcycle, TrafficMotorcycle},
    {100279, 36, 36}, // CNG / Mishuk / auto
    {145055, 38, 42}, // car
    {1053, 37, 37},   // taxi
    {62044, 39, 40},  // microbus / jeep
    {24032, 41, 41},  // pickup / small van
};
constexpr unsigned buses = 26219 + 410 + 1092 + 664; // regular, AC, staff, school
constexpr unsigned lightTotal = [] {
    unsigned total = 0;
    for (auto group : light)
        total += group.count;
    return total;
}();

inline int model(uint32_t seed, float metres)
{
    // Short routes retain the existing bus exclusion. Redistribute the
    // excluded weight proportionally. Never reroll when a driver re-enters.
    unsigned pick = seed % (lightTotal + (metres >= 400 ? buses : 0));
    for (auto group : light)
    {
        if (pick < group.count)
            return pick % 2 ? group.second : group.first;
        pick -= group.count;
    }
    return 30 + pick % 6;
}
}
