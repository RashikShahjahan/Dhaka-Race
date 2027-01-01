#pragma once
#include "Simulation.h"

namespace Dhaka::Southeast
{
enum class Area { Outside, Offices, Interchange, Station, Study };

inline Area area(const string& name)
{
    if (name == "Motijheel") return Area::Offices;
    if (name == "Jatrabari") return Area::Interchange;
    if (name == "Kamalapur") return Area::Station;
    for (auto other : {"Paltan", "Arambagh", "Shahjahanpur", "Kakrail", "Shantinagar", "Malibagh",
                       "Gulistan", "Sayedabad", "Dholairpar", "Shanir Akhra", "Rayerbag", "Matuail"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Pass
{
    bool offices = true, interchange = true, study = false;
    int landmark = -1;
    std::unordered_set<int> lanes, bays;
    std::unordered_set<const Overpass*> decks;
    void fit(City& city);
};
}
