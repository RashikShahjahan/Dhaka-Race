#pragma once
#include "Simulation.h"

namespace Dhaka::Western
{
// Never infer the use from a neighbouring district. Even in the study,
// only an existing unfinished market can receive the open slab.
enum class Area { Outside, Garden, Trade, Frame, Study };
inline Area area(const string& name)
{
    if (name == "Dhanmondi") return Area::Garden;
    if (name == "Mohammadpur") return Area::Trade;
    if (name == "Bosila") return Area::Frame;
    for (auto other : {"Kalabagan", "Lalmatia", "Adabar", "Asad Gate", "Shankar",
                       "Rayer Bazar", "Hazaribagh", "Dhaka Uddyan", "Ghatarchar"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool gardens = true, trading = true, study = false;
    std::unordered_map<int, int> fronts;
    void fit(City& city);
};
}
