#pragma once
#include "Pavement.h"

namespace Dhaka::EasternHomes
{
// Only attach to the uses already present in the city. Study-only areas
// keep their old fronts until there is street evidence for the change.
enum class Area { Outside, Settled, Open, Screens, Laundry, Study };
inline Area area(const string& name)
{
    if (name == "Banasree") return Area::Settled;
    if (name == "Aftabnagar") return Area::Open;
    if (name == "Sabujbagh") return Area::Laundry;
    if (name == "Merul Badda" || name == "Mugda") return Area::Screens;
    for (auto other : {"Rampura", "Khilgaon", "Badda", "Dakkhingaon", "Maniknagar",
                       "Nasirabad", "Dasherkandi", "Trimohani"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Detail
{
    int gate = 0;
    bool vent = false, screen = false, cloth = false, cover = false;
    vector<V2> weeds{};
};

struct Pass
{
    bool homes = true, plots = true, study = false;
    std::unordered_map<int, Detail> lots{};
    void fit(const City& city);
};

// Look for a lane beside or behind the shop. Leave the trading face,
// guide stops, divided roads and junction mouths alone.
inline int laneGate(const City& city, const Site& lot)
{
    for (int turn : {2, 1, 3})
    {
        V2 inward = forward(lot.yaw - 90.f * turn);
        float depth = turn == 2 ? lot.d : lot.w;
        V2 wall = lot.point - inward * (.5f * depth);
        for (float gap : {.17f, .38f, .59f, .8f})
        {
            const Street* road = nullptr;
            float height = city.streetHeight(wall - inward * gap, &road);
            if (height == TerrainHeight) continue;
            if (!road || height != PavingHeight || road->divided || road->width > .48f ||
                std::abs(road->along.dot(inward)) > .22f) break;
            float t = (wall - road->start).dot(road->along);
            if (t < road->setback[0] + .5f || t > road->length - road->setback[1] - .5f) break;
            if (clearPad(city, {wall - inward * .24f, inward.yaw(), .43f, .4f, .36f, DrainCovers}))
                return FirstGate + 4 * int(lot.treeSeed() % 3) + turn;
            break;
        }
    }
    return 0;
}

inline bool bare(const City& city, V2 p)
{
    // Reserve the whole clump as if solid, including the approach to
    // other shops. Nothing is added to the collision or pavement tables.
    for (float x : {-.23f, 0.f, .23f})
        for (float z : {-.23f, 0.f, .23f})
        {
            auto q = p + V2{x,z};
            if (city.streetHeight(q) != TerrainHeight || !walkableGround(city, q)) return false;
        }
    return clearPad(city, {p, 0, .46f, .3f, .46f, CourtyardPots});
}
}
