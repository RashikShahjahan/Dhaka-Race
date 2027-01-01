#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Central;

// Move along the pavement, turn toward the display for two seconds,
// then return over the same number of ticks with the other camera yaw.
struct FrontWalk
{
    string district;
    int link, side, site, module;
    float start, distance;
    bool study;
};

static vector<V2> walk(Game& game, FrontWalk route, bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    auto& pass = game.scene.central;
    pass.shopping = pass.freight = enabled || route.study;
    pass.study = enabled && route.study;
    pass.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [&](const Place& p) { return p.name == route.district; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    const auto& road = game.city.streets.at(route.link);
    const auto start = road.start + road.along*(route.start*Units) + road.along.side()*(route.side*(road.width+WalkingOffset));
    const auto& lot = game.city.sites.at(route.site);
    assert(game.city.nearestDistrict(start) == int(place-places.begin()));
    assert(game.city.nearestDistrict(lot.point) == int(place-places.begin()));
    assert(HistoricCore::frontage(game.city, lot) == &road);
    game.avatar.center = start;
    game.avatar.shoulder = shoulder;
    Request input{1440,900};
    input.Dt = .05f;
    vector<V2> path;
    bool seen = false, fence = false;
    int steps = 0, browsers = 0;
    for (int i = 0; i < 1000; ++i)
    {
        if (!steps && (game.avatar.center - start).length() >= route.distance*Units) steps = i;
        if (steps && i == 2*steps+40) break;
        bool turn = steps && i < steps+40;
        input.Vertical = turn ? 0 : 1;
        game.avatar.yaw = turn ? lot.yaw : road.along.yaw() + (steps ? 180 : 0);
        game.tick(input);
        path.push_back(game.avatar.center);
        assert((game.sim.weather.rain > .7f) == rain);
        assert(game.city.streetHeight(game.avatar.center) == PavingHeight);
        int group = 0;
        for (const auto& d : game.scene.draws)
        {
            V2 delta = d.Origin.flat()-lot.point;
            if (d.Id == route.module && delta.length() < .01f) seen = true;
            if (d.Id == Fence) fence = true;
            int index = d.actorKey.second - 2*int(game.city.sites.size()) - 3*route.site;
            if (d.character && d.actorKey.first == Role::Shop && index >= 0 && index < 3)
            {
                const auto f = forward(lot.yaw);
                assert(std::abs(delta.dot(f.side())) < .30f*lot.w);
                assert(std::abs(delta.dot(f)+lot.d*.42f) < .01f);
                ++group;
            }
        }
        browsers = std::max(browsers,group);
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "walk," << route.district << ',' << route.link << ',' << (rain ? "rain" : "day") << ',' << shoulder << ','
              << enabled << ',' << steps << ',' << out << ',' << back << ',' << seen << ',' << fence << ',' << browsers << '\n';
    assert(out >= route.distance && back < 1 && seen == enabled);
    if (route.district == "New Market") assert(fence == enabled && browsers == (enabled ? 3 : 0));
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
    auto& pass = scene.central;
    auto& city = game.city;
    pass.shopping = pass.freight = false;
    game.start(argv[1]);
    assert(pass.fronts.empty());
    for (int id = Fence; id <= Repair; ++id) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.shopping = pass.freight = true;
    pass.fit(city);
    const auto released = pass.fronts;
    assert(!released.empty() && !city.meshes.contains(Repair));
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.fronts;
    for (int id = Fence; id <= Repair; ++id)
    {
        const auto& m = city.meshes.at(id);
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.colors.size() &&
               m.verts.size() == m.normals.size());
        assert(!m.tris.empty() && m.tris.size()%3 == 0);
        for (int index : m.tris) assert(size_t(index) < m.verts.size());
        for (auto v : m.verts) assert(v.Y >= 0 && v.Y <= m.size.Y+.001f);
    }
    Players nobody;
    Transport street{city, game.sim, game.population, nobody};
    std::map<std::pair<int,int>, std::array<float,2>> approaches;
    std::map<string, std::array<int, 7>> totals;
    for (const auto& [j, id] : candidates)
    {
        const auto& lot = city.sites.at(j);
        const auto& district = city.places.at(city.nearestDistrict(lot.point)).name;
        const auto use = area(district);
        assert(use != Area::Outside);
        assert(released.contains(j) == (use == Area::Nilkhet || use == Area::Wholesale));
        if (released.contains(j)) assert(released.at(j) == id);
        assert(!houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        const auto* road = HistoricCore::frontage(city, lot);
        assert(road && !city.stores.at(lot.model).empty());
        const auto plan = city.buildings.at(j);
        assert(plan.floors && !plan.minaret());
        const auto f = forward(lot.yaw);
        if (id == Fence)
            assert(released.contains(j) ? j == 78229 && lot.model == 5 :
                   lot.model == 9 || (lot.model >= 11 && lot.model <= 13));
        else if (id == Fabrics)
            assert(lot.model == 4 && city.stores.at(4).size() == 2);
        else if (id == Loading)
            assert(lot.model == 7);
        else
            assert(id == Repair && !released.contains(j) && use == Area::Workshop &&
                   lot.model >= 14 && lot.model <= 16);
        auto& row = totals[district];
        ++row.at(id-Fence);
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            scene.drawBuilding(lot, plan, level, level ? 80 : 500, !level, j);
            const auto& shell = scene.draws.front();
            const auto& door = scene.draws.at(1);
            assert(shell.Id == id && shell.Texture == Frontage && buildingModule(id));
            assert(streetModel(door.Id) == lot.model && door.Texture == lot.model);
            assert(scene.draws.at(2).Id == plan.row(level, 0));
            for (const auto& part : {shell, door})
                for (auto v : city.meshes.at(part.Id).verts)
                {
                    V2 delta = (part.Origin-shell.Origin + part.X*v.X + part.Y*v.Y + part.Z*v.Z).flat();
                    assert(std::abs(delta.dot(f)) <= .5001f*lot.d);
                    assert(std::abs(delta.dot(f.side())) <= .5001f*lot.w);
                }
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
            if (released.contains(j)) assert(result[1] <= .1f);
            ++row[4];
            row[5] += result[0] > .1f;
            row[6] += result[1] > .1f;
            if (result[0] > .1f)
                std::cerr << district << ',' << j << ',' << sign << ',' << result[0] << ',' << result[1] << '\n';
        }
    }
    assert(totals.size() == 17 && totals.at("New Market")[0] && totals.at("New Market")[1] &&
           totals.at("Karwan Bazar")[2] && totals.at("Tejgaon")[3] && totals.at("Tejgaon Industrial Area")[3]);
    for (bool study : {false,true})
        for (bool shopping : {false,true})
            for (bool freight : {false,true})
            {
                pass.study = study;
                pass.shopping = shopping;
                pass.freight = freight;
                pass.fit(city);
                if (!shopping && !freight)
                    for (const auto& [key, result] : approaches)
                        assert(approach(street, city.shopDoor(key.first,key.second), city.sites.at(key.first)) == result);
                size_t expected = 0;
                for (const auto& [j, id] : candidates)
                {
                    if (!(id <= Fabrics ? shopping : freight) || (!study && !released.contains(j))) continue;
                    assert(pass.fronts.at(j) == id);
                    ++expected;
                }
                assert(expected == pass.fronts.size());
            }
    assert(count == city.sites.size() && houses == city.shopHouses && gates == city.apartmentGates);
    const FrontWalk routes[] = {
        {"New Market", 1310, -1, 78230, Fabrics, 13, 36, false},
        {"Karwan Bazar", 43360, -1, 184096, Loading, 44, 14, false},
        {"Karwan Bazar", 6273, -1, 183739, Loading, 29, 21, false},
        {"Indira Road", 18752, -1, 194799, Loading, 29.8f, 20, true},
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
    std::cout << "district,mode,fences,fabrics,loading,repair,doors,centre_misses,all_seven_miss\n";
    for (const auto& [district, row] : totals)
    {
        const auto use = area(district);
        std::cout << district << (use == Area::Study || use == Area::Workshop ? ",study" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
