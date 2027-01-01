#pragma once
#include "Simulation.h"

namespace Dhaka::Lakeside
{
enum class Area { Outside, Mixed, Offices, Lake, Study };

inline Area area(const string& name)
{
    if (name == "Gulshan" || name == "Banani") return Area::Mixed;
    if (name == "Gulshan 1") return Area::Offices;
    if (name == "Hatirjheel") return Area::Lake;
    for (auto other : {"Banani 11", "Baridhara", "Mohakhali", "Niketan", "Bhatara", "Shahjadpur",
                       "Notun Bazar", "Bashundhara", "Kuril", "Nikunja", "Joar Sahara", "Khilkhet", "Cantonment"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool entrances = true, rail = true, study = false;
    std::unordered_map<int, int> fronts;
    void fit(City& city);
};
}
