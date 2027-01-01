#pragma once
#include "Simulation.h"

namespace Dhaka::WorkingRiver
{
enum class Area { Outside, Terminal, Yard, Study };

inline Area area(const string& name)
{
    if (name == "Sadarghat") return Area::Terminal;
    if (name == "Keraniganj") return Area::Yard;
    for (auto other : {"Babubazar", "Kamrangirchar", "Zinjira", "South Keraniganj", "Shuvadda",
                       "Jhilmil Residential", "Postogola", "Jurain", "Shyampur", "Kadamtali", "Fatullah"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Berth
{
    V2 centre;
    float yaw, radius;
    int model;
};

struct Pass
{
    bool landing = true, yard = true, study = false;
    std::unordered_set<int> covers;
    vector<Berth> berths;
    void fit(City& city);
};
}
