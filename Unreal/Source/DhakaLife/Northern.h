#pragma once
#include "Simulation.h"

namespace Dhaka::Northern
{
enum class Area { Outside, Planted, Highway, Study };

inline Area area(const string& name)
{
    if (name == "Uttara") return Area::Planted;
    if (name == "Tongi") return Area::Highway;
    for (auto other : {"Uttara East", "Uttara West", "Diabari", "Azampur", "Abdullahpur", "Tongi Bazar",
                       "Bimanbandar", "Ashkona", "Kawla", "Dakshinkhan", "Uttarkhan", "Kanchkura",
                       "Turag", "Dhour", "Ashulia", "Birulia"})
        if (name == other) return Area::Study;
    return Area::Outside;
}

struct Section
{
    V2 centre, axis;
    int model;
};

struct Pass
{
    bool planted = true, highway = true, study = false;
    std::unordered_set<int> covers, shops;
    std::map<const Block*, vector<Section>> medians;
    void fit(City& city);
};
}
