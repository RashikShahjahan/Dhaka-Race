#pragma once
#include "Simulation.h"

namespace Dhaka::Central
{
enum class Area { Outside, Nilkhet, Wholesale, Workshop, Study };

inline Area area(const string& name)
{
    if (name == "New Market") return Area::Nilkhet;
    if (name == "Karwan Bazar") return Area::Wholesale;
    if (name == "Tejgaon" || name == "Tejgaon Industrial Area" || name == "Nabisco") return Area::Workshop;
    for (auto other : {"Shahbagh", "Ramna", "Elephant Road", "Katabon", "Hatirpul", "Panthapath",
                       "Farmgate", "Indira Road", "Monipuripara", "Banglamotor", "Eskaton", "Moghbazar"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool shopping = true, freight = true, study = false;
    std::unordered_map<int, int> fronts;
    void fit(City& city);
};
}
