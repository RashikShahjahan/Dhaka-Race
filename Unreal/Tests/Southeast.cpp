#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Southeast;

// Move along the pavement, turn toward the subject for two seconds,
// then return over the same number of ticks with the other camera yaw.
struct StreetWalk
{
    string district;
    int link, side, site, module;
    float start, distance;
    bool study, reverse = false;
};

static vector<V2> walk(Game& game, StreetWalk route, bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    auto& pass = game.scene.southeast;
    pass.offices = pass.interchange = enabled || route.study;
    pass.study = enabled && route.study;
    pass.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [&](const Place& p) { return p.name == route.district; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    const auto& road = game.city.streets.at(route.link);
    const auto start = road.start + road.along*(route.start*Units) + road.along.side()*(route.side*(road.width+(route.module == Stand ? .15f : WalkingOffset)));
    const auto target = route.site < 0 ? V2{2685,7592}*Units : game.city.sites.at(route.site).point;
    assert(game.city.nearestDistrict(start) == int(place-places.begin()));
    assert(game.city.nearestDistrict(target) == int(place-places.begin()));
    if (route.module == Shutters || route.module == Stand)
        assert(HistoricCore::frontage(game.city, game.city.sites.at(route.site)) == &road);
    const float yaw = road.along.yaw() + (route.reverse ? 180 : 0);
    game.avatar.center = start;
    game.avatar.shoulder = shoulder;
    Request input{1440,900};
    input.Dt = .05f;
    vector<V2> path;
    bool seen = false;
    int steps = 0;
    for (int i = 0; i < 1000; ++i)
    {
        if (!steps && (game.avatar.center - start).length() >= route.distance*Units) steps = i;
        if (steps && i == 2*steps+40) break;
        bool turn = steps && i < steps+40;
        input.Vertical = turn ? 0 : 1;
        game.avatar.yaw = turn ? (target-game.avatar.center).yaw() : yaw + (steps ? 180 : 0);
        game.tick(input);
        path.push_back(game.avatar.center);
        assert((game.sim.weather.rain > .7f) == rain);
        assert(game.city.streetHeight(game.avatar.center) == PavingHeight);
        for (const auto& d : game.scene.draws)
            if (d.Id == route.module && (d.Origin.flat()-target).length() < .01f) seen = true;
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "walk," << route.district << ',' << route.link << ',' << (rain ? "rain" : "day") << ',' << shoulder << ','
              << enabled << ',' << steps << ',' << out << ',' << back << ',' << seen << '\n';
    assert(out >= route.distance && back < 1 && (!route.module || seen == enabled));
    return path;
}

// Fixed obstacles only. Test a three-metre approach, then six more
// points inside the shop's actual interaction span if the centre is busy.
static std::array<float,2> approach(Transport& street, V2 door, const Site& lot)
{
    const auto f = forward(lot.yaw);
    float centre = 0, best = 100;
    for (float offset : {0.f,-.9f,.9f,-1.8f,1.8f,-2.5f,2.5f})
    {
        V2 goal = door + f.side()*(offset*lot.w/15);
        V2 end = street.walk(goal - f*.24f, f*.24f);
        float distance = (end-goal).length()/Units;
        if (!offset) centre = distance;
        best = std::min(best, distance);
        if (best <= .1f) break;
    }
    return {centre,best};
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    auto& scene = game.scene;
    auto& pass = scene.southeast;
    auto& city = game.city;
    pass.offices = pass.interchange = false;
    game.start(argv[1]);
    assert(pass.lanes.empty() && pass.bays.empty() && pass.landmark == -1 && pass.decks.empty());
    for (int id : {Glass, Shutters, Stand, Shade}) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.offices = pass.interchange = true;
    pass.fit(city);
    const auto released = pass.lanes;
    const auto decks = pass.decks;
    const auto bays = pass.bays;
    assert(!released.empty() && pass.landmark == 75739 && bays.contains(38576) && !decks.empty());
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.lanes;
    for (int id : {Glass, Shutters, Stand, Shade})
    {
        assert(buildingModule(id));
        const auto& m = city.meshes.at(id);
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.colors.size() &&
               m.verts.size() == m.normals.size());
        assert(!m.tris.empty() && m.tris.size()%3 == 0);
        for (int index : m.tris) assert(size_t(index) < m.verts.size());
        for (auto v : m.verts)
            if (id == Shade) assert(v.Y >= 0 && v.Y <= .13f && std::abs(v.Z) <= .5f && std::abs(v.X) < .25f);
            else assert(v.Y >= 0 && v.Y <= m.size.Y+.001f && std::abs(v.Z) <= 7.501f && std::abs(v.X) <= 7.501f);
    }
    Players nobody;
    Transport street{city, game.sim, game.population, nobody};
    std::map<std::pair<int,int>, std::array<float,2>> approaches;
    std::map<string, std::array<int, 7>> totals;
    for (const auto& p : city.places)
        if (area(p.name) != Area::Outside) totals[p.name] = {};
    for (auto part : decks)
    {
        assert(part->model == FlyoverDeck && part->origin.Y == DeckHeight);
        const auto& name = city.places.at(city.nearestDistrict(part->origin.flat())).name;
        assert(name == "Jatrabari");
        ++totals[name][3];
    }
    std::map<int,int> fronts;
    fronts[pass.landmark] = Glass;
    for (int j : candidates) fronts[j] = Shutters;
    for (int j : bays) fronts[j] = Stand;
    assert(fronts.size() == candidates.size()+bays.size()+1);
    for (auto [j,id] : fronts)
    {
        const auto& lot = city.sites.at(j);
        const auto& district = city.places.at(city.nearestDistrict(lot.point)).name;
        const auto use = area(district);
        assert(use != Area::Outside && use != Area::Station);
        assert(!houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        const auto* road = HistoricCore::frontage(city, lot);
        assert(road && !city.stores.at(lot.model).empty());
        const auto plan = city.buildings.at(j);
        assert(plan.floors && !plan.minaret() && plan.course != BuildingPlan::Construction);
        const auto f = forward(lot.yaw);
        if (id == Glass) assert(use == Area::Offices && road->width >= .48f && plan.floors >= 12);
        if (id == Stand) assert(use == Area::Interchange && road->width >= .9f);
        if (id == Shutters) assert(road->width < .48f && (released.contains(j) ? use == Area::Offices : use == Area::Study));
        auto& row = totals[district];
        ++row[id == Glass ? 0 : id == Shutters ? 1 : 2];
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            game.avatar.center = lot.point-f*2;
            game.avatar.zoom = 1;
            scene.drawBuilding(lot, plan, level, level ? 80 : 500, !level, j);
            const auto& shell = scene.draws.front();
            if (id == Glass)
            {
                assert(streetModel(shell.Id) == lot.model);
                int floors = 0;
                for (const auto& d : scene.draws)
                    if (d.Id == Glass)
                    {
                        assert((d.Origin.flat()-lot.point).length() < .001f);
                        assert(d.X.flat().length()*15 <= lot.w+.001f && d.Z.flat().length()*15 <= lot.d+.001f);
                        ++floors;
                    }
                assert(floors == plan.floors);
                continue;
            }
            const auto& door = scene.draws.at(1);
            assert(shell.Id == id && shell.Texture == Frontage);
            assert(streetModel(door.Id) == lot.model && door.Texture == lot.model);
            int buses = 0, cycles = 0;
            for (const auto& part : scene.draws)
            {
                if (part.Id == plan.row(level,0)) break;
                buses += part.Id == 632;
                cycles += part.Id == 621;
                for (auto v : city.meshes.at(part.Id).verts)
                {
                    V3 delta = part.Origin-shell.Origin + part.X*v.X + part.Y*v.Y + part.Z*v.Z;
                    assert(std::abs(delta.flat().dot(f)) <= .5001f*lot.d);
                    assert(std::abs(delta.flat().dot(f.side())) <= .5001f*lot.w);
                    if (part.Id == 632 || part.Id == 621) assert(delta.Y < shell.Y.Y*3.5f);
                }
            }
            assert(buses == (id == Stand) && cycles == 2*buses);
        }
        for (int sign = 0; sign < int(city.stores.at(lot.model).size()); ++sign)
        {
            const auto target = city.shopDoor(j,sign);
            game.avatar.center = target;
            game.avatar.yaw = lot.yaw;
            game.actions.prompt = {};
            game.actions.offerSite(j);
            const auto& prompt = game.actions.prompt;
            assert(prompt.kind == Target::Store && prompt.id == j && prompt.sign == sign);
            assert(prompt.title == city.shopAt(j,sign).name);
            auto result = approach(street, target, lot);
            approaches[{j,sign}] = result;
            assert(result[1] <= .1f);
            ++row[4];
            row[5] += result[0] > .1f;
            row[6] += result[1] > .1f;
            if (result[0] > .1f)
                std::cerr << district << ',' << j << ',' << sign << ',' << result[0] << ',' << result[1] << '\n';
        }
    }
    assert(totals.size() == 15);
    for (bool study : {false,true})
        for (bool offices : {false,true})
            for (bool interchange : {false,true})
            {
                pass.study = study;
                pass.offices = offices;
                pass.interchange = interchange;
                pass.fit(city);
                assert(pass.landmark == (offices ? 75739 : -1));
                assert(interchange ? pass.decks == decks && pass.bays == bays : pass.decks.empty() && pass.bays.empty());
                for (int j : candidates) assert(pass.lanes.contains(j) == (released.contains(j) ? offices : study));
                if (!offices && !interchange && !study)
                    for (const auto& [key, result] : approaches)
                        assert(approach(street, city.shopDoor(key.first,key.second), city.sites.at(key.first)) == result);
            }
    assert(count == city.sites.size() && houses == city.shopHouses && gates == city.apartmentGates);
    const StreetWalk routes[] = {
        {"Motijheel", 9046, 1, 75739, Glass, 55, 39, false, true},
        {"Motijheel", 9044, 1, 75709, Shutters, 8, 16, false},
        {"Jatrabari", 39459, -1, 38576, Stand, 10, 26, false},
        {"Paltan", 48597, -1, 83353, Shutters, 90, 24, true},
        {"Kamalapur", 59644, 1, -1, 0, 19, 36, false},
    };
    for (const auto& route : routes)
        for (bool rain : {false,true})
            for (int shoulder : {-1,1})
            {
                auto before = walk(game, route, rain, shoulder, false);
                auto after = walk(game, route, rain, shoulder, true);
                assert(before.size() == after.size());
                for (size_t i = 0; i < before.size(); ++i)
                    assert((before[i]-after[i]).length() == 0);
            }
    std::cout << "district,mode,towers,shutters,bays,decks,doors,centre_misses,all_seven_miss\n";
    for (const auto& [district, row] : totals)
    {
        const auto use = area(district);
        std::cout << district << (use == Area::Study ? ",study" : use == Area::Station ? ",control" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
