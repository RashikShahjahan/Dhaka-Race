#pragma once
#include "Simulation.h"

namespace Dhaka::HistoricCore
{
// The search area describes the evidence, never a change of business.
// Keep unverified applications exclusive to the camera study.
enum class Area { Outside, Display, Workshop, Folding, Shutter, Study };
inline Area area(const string& name)
{
    if (name == "Shankhari Bazar") return Area::Display;
    if (name == "Nawabpur") return Area::Workshop;
    if (name == "Old Dhaka") return Area::Folding;
    if (name == "Bangshal") return Area::Shutter;
    for (auto other : {"Chawkbazar", "Kotwali", "Lalbagh", "Sutrapur", "Wari", "Islampur",
                       "Armanitola", "Bakshibazar", "Dholaikhal", "Tikatuli", "Gandaria", "Azimpur"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool lanes = true, workshops = true, study = false;
    std::unordered_map<int, int> fronts{};
    void fit(City& city);
};

// Pair existing shops along a common street. Ignore the ends where a
// crossing or a return wall could be mistaken for the trading face.
inline const Street* frontage(const City& city, const Site& s)
{
    const V2 f = forward(s.yaw), face = s.point - f*(.5f*s.d);
    for (float gap : {.12f, .26f, .4f, .54f})
    {
        const Street* road = nullptr;
        if (city.streetHeight(face - f*gap, &road) == TerrainHeight) continue;
        if (!road || std::abs(f.dot(road->along)) > .2f) return nullptr;
        float t = (face - road->start).dot(road->along);
        return t > .4f && t < road->length - .4f ? road : nullptr;
    }
    return nullptr;
}
}
