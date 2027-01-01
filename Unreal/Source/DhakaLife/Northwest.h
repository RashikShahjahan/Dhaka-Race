#pragma once
#include "Simulation.h"

namespace Dhaka::Northwest
{
// Study is confined to the isolated G50 camera pass. District names
// refer to nearest game centres, including along Begum Rokeya Sharani.
enum class Area { Outside, Lane, Junction, Rail, Study, Yard };
inline Area area(const string& name)
{
    if (name == "Mirpur 11") return Area::Lane;
    if (name == "Mirpur") return Area::Junction;
    if (name == "Kazipara") return Area::Rail;
    if (name == "Gabtoli") return Area::Yard;
    for (auto other : {"Mirpur 1", "Mirpur 2", "Mirpur 12", "Mirpur DOHS", "Pallabi",
                       "Rupnagar", "Shah Ali", "Darus Salam", "Bhashantek", "Kafrul",
                       "Shewrapara", "Agargaon", "Sher-e-Bangla Nagar", "Kallyanpur",
                       "Shyamoli", "Aminbazar"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

inline const V2 Yard = V2{-5575, 2125} * Units;
constexpr float Apron = 9;
inline V2 bay(int row, int column)
{
    return Yard + V2{(column - 2.5f) * 1.19f, row * 2.83f};
}

struct Pass
{
    bool balconies = true, spans = true, study = false;
    std::unordered_set<int> screened, stairs;
    std::unordered_set<const Overpass*> beams;
    bool yard = false;
    void fit(City& city);
};
}
