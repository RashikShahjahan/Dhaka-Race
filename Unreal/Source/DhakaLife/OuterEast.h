#pragma once
#include "Simulation.h"

namespace Dhaka::OuterEast
{
enum class Area { Outside, Lane, Horizon, Study };

inline Area area(const string& name)
{
    if (name == "Demra") return Area::Lane;
    if (name == "Purbachal") return Area::Horizon;
    for (auto other : {"Sarulia", "Tarabo", "Shiddhirganj", "Amulia", "Dumni", "Beraid", "Satarkul"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool lane = true, horizon = true, study = false;
    std::unordered_set<int> shade, low;
    void fit(const City& city);
};
}
