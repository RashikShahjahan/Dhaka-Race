#include "Banasree.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::EasternHomes;

// Walk from the held-out spawn, face the first side gate, then retrace
// the approach. Compare both shoulders against the regular playable scene.
static vector<V2> walk(Game& game, bool rain, int shoulder, bool study)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    game.scene.eastern.study = study;
    game.scene.eastern.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [](const Place& p) { return p.name == "Khilgaon"; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    game.avatar.shoulder = shoulder;
    Request input{1440,900};
    input.Dt = .05f;
    vector<V2> path;
    bool seen = false;
    // Standing water slows the simulated walk. Turn at the same
    // distance and keep the number of return steps equal in each take.
    int steps = 0;
    for (int i = 0; i < 600; ++i)
    {
        if (!steps && (game.avatar.center - place->spawn).length() >= 19.8f*Units) steps = i;
        if (steps && i == 2*steps+40) break;
        bool turn = steps && i < steps + 40;
        input.Vertical = turn ? 0 : 1;
        game.avatar.yaw = !steps ? place->yaw : turn ? 92 : place->yaw + 180;
        game.tick(input);
        path.push_back(game.avatar.center);
        assert((game.sim.weather.rain > .7f) == rain);
        for (const auto& d : game.scene.draws)
            if (d.Id >= FirstGate && d.Id < BalconyCage &&
                (d.Origin.flat() - V2{2417.959f,5457.368f}*Units).length() < .01f)
                seen = true;
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-place->spawn).length()/Units;
    float back = (path.back()-place->spawn).length()/Units;
    std::cerr << "Khilgaon " << (rain ? "rain" : "day") << " shoulder " << shoulder << " study " << study
              << " steps " << steps << " walk " << out << " m return error " << back << " m gate submitted " << seen << '\n';
    assert(out >= 19.8f && back < 1 && seen == study);
    return path;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    game.start(argv[1]);
    const auto& city = game.city;
    assert(!city.meshes.count(Vent) && !city.meshes.count(Flysheet));
    auto& scene = game.scene;
    auto& pass = scene.eastern;
    const auto released = pass.lots;
    const auto sites = city.sites.size(), gates = city.apartmentGates.size();
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.lots;
    using Counts = std::array<int, 7>;
    std::map<string, Counts> totals;
    for (auto& [j, d] : candidates)
    {
        const auto& s = city.sites.at(j);
        const auto& name = city.places.at(city.nearestDistrict(s.point)).name;
        assert(area(name) != Area::Outside);
        assert(released.contains(j) == (area(name) != Area::Study));
        assert(!city.localStops.contains(j) && !city.shopHouses.contains(j));
        auto& row = totals[name];
        ++row[0];
        row[1] += d.gate != 0;
        row[2] += d.vent;
        row[3] += d.screen;
        row[4] += d.cloth;
        row[5] += d.cover;
        row[6] += int(d.weeds.size());
        if (d.cover) assert(s.model == 19 && !d.weeds.empty());
        for (V2 p : d.weeds)
        {
            assert(bare(city, p));
            const auto& m = city.meshes.at(Verge);
            for (auto v : m.verts)
                assert(v.flat().length() * .238f < .23f);
        }
        if (s.model > 16) continue;
        const auto plan = city.buildings.at(j);
        if (d.screen || d.cloth) assert(plan.floors >= 2);
        if (d.gate)
        {
            assert(!city.apartmentGates.count(j) && s.model == 7 && laneGate(city, s) == d.gate);
            assert((d.gate - FirstGate) % 4 && plan.course < BuildingPlan::Construction);
        }
        for (int level : {0, 1, 2})
        {
            scene.draws.clear();
            scene.drawBuilding(s, plan, level, level ? 80 : 500, !level, j);
            if (d.gate)
            {
                assert(scene.draws.front().Id == d.gate);
                auto& shop = scene.draws.at(1);
                assert(streetModel(shop.Id) == s.model && shop.Texture == s.model);
                assert(std::abs((shop.Origin.flat() - city.shopDoor(j, 0)).dot(forward(s.yaw).side())) < .001f);
            }
            int vents = 0;
            for (const Draw& draw : scene.draws)
                if (draw.Id == Vent)
                {
                    ++vents;
                    for (auto v : city.meshes.at(Vent).verts)
                    {
                        auto p = (draw.Origin + draw.X*v.X + draw.Y*v.Y + draw.Z*v.Z).flat() - s.point;
                        assert(std::abs(p.dot(forward(s.yaw))) <= .5f*s.d);
                        assert(std::abs(p.dot(forward(s.yaw).side())) <= .5f*s.w);
                    }
                }
            assert(vents == int(d.vent && !level));
        }
    }
    assert(totals.size() == 13 && totals.at("Banasree")[2] && totals.at("Aftabnagar")[1] &&
           totals.at("Aftabnagar")[5] && totals.at("Aftabnagar")[6]);
    for (bool homes : {false,true})
        for (bool plots : {false,true})
        {
            pass.homes = homes;
            pass.plots = plots;
            pass.fit(city);
            for (auto& [j,d] : candidates)
            {
                const bool fitted = (homes && (d.vent || d.screen || d.cloth)) || (plots && !d.weeds.empty());
                assert(pass.lots.contains(j) == fitted);
                if (!fitted) continue;
                const auto& now = pass.lots.at(j);
                assert(now.gate == (homes ? d.gate : 0) && now.cover == (plots && d.cover));
                assert(now.weeds.size() == (plots ? d.weeds.size() : 0));
                for (size_t k = 0; k < now.weeds.size(); ++k)
                    assert((now.weeds[k] - d.weeds[k]).length() == 0);
            }
        }
    assert(city.sites.size() == sites && city.apartmentGates.size() == gates);
    for (bool rain : {false,true})
        for (int shoulder : {-1,1})
        {
            auto original = walk(game, rain, shoulder, false);
            auto study = walk(game, rain, shoulder, true);
            assert(original.size() == study.size());
            for (size_t i = 0; i < original.size(); ++i)
                assert((original[i] - study[i]).length() == 0);
        }
    std::cout << "district,mode,sites,lane_gates,vents,screens,lines,covers,clumps\n";
    for (auto& [name, row] : totals)
    {
        std::cout << name << (area(name) == Area::Study ? ",study" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
