#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Western;

// Walk along the held-out link, look across at the slab, then retrace
// the approach. Compare both shoulders against the regular playable scene.
static vector<V2> walk(Game& game, bool rain, int shoulder, bool study)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    game.scene.western.study = study;
    game.scene.western.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [](const Place& p) { return p.name == "Adabar"; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    const auto& road = game.city.streets.at(4084);
    const auto start = road.start + road.along*(19.5f*Units) + road.along.side()*(road.width+WalkingOffset);
    const float along = road.along.yaw();
    assert(game.city.nearestDistrict(start) == int(place-places.begin()));
    game.avatar.center = start;
    game.avatar.shoulder = shoulder;
    Request input{1440,900};
    input.Dt = .05f;
    vector<V2> path;
    const auto& lot = game.city.sites.at(349);
    const auto f = forward(lot.yaw);
    assert(game.city.nearestDistrict(lot.point) == int(place-places.begin()));
    bool seen = false, staffed = false;
    // Turn at the same distance and retrace the same number of steps.
    int steps = 0;
    for (int i = 0; i < 600; ++i)
    {
        if (!steps && (game.avatar.center - start).length() >= 19.9f*Units) steps = i;
        if (steps && i == 2*steps+40) break;
        bool turn = steps && i < steps + 40;
        input.Vertical = turn ? 0 : 1;
        game.avatar.yaw = !steps ? along : turn ? along + 90 : along + 180;
        game.tick(input);
        path.push_back(game.avatar.center);
        assert((game.sim.weather.rain > .7f) == rain);
        assert(game.city.streetHeight(game.avatar.center) == PavingHeight);
        for (const auto& d : game.scene.draws)
        {
            const auto delta = d.Origin.flat()-lot.point;
            if (d.Id == OpenSlab && delta.length() < .01f)
                seen = true;
            if (d.character && d.actorKey.first == Role::Shop &&
                std::abs(delta.dot(f.side())) < .5f*lot.w && std::abs(delta.dot(f)) < .5f*lot.d)
            {
                // The seller stands in the gap behind the trays, ahead
                // of the original recessed counter, inside this lot.
                float z = delta.dot(f)*15/lot.d;
                assert(z > -5.91f && z < -4.f);
                staffed = true;
            }
        }
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "Adabar " << (rain ? "rain" : "day") << " shoulder " << shoulder << " study " << study
              << " steps " << steps << " walk " << out << " m return error " << back << " m slab detail submitted " << seen << '\n';
    assert(out >= 19.9f && back < 1 && seen == study && staffed == study);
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
    auto& pass = scene.western;
    auto& city = game.city;
    pass.gardens = pass.trading = false;
    game.start(argv[1]);
    assert(pass.fronts.empty());
    for (int id = GardenWall; id <= OpenSlab; ++id) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.gardens = pass.trading = true;
    pass.fit(city);
    const auto released = pass.fronts;
    assert(!released.empty() && !city.meshes.contains(OpenSlab));
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.fronts;
    for (int id = GardenWall; id <= OpenSlab; ++id)
    {
        const auto& m = city.meshes.at(id);
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.colors.size() &&
               m.verts.size() == m.normals.size());
        assert(!m.tris.empty() && m.tris.size()%3 == 0);
        for (int index : m.tris) assert(size_t(index) < m.verts.size());
        for (auto v : m.verts) assert(v.Y >= 0 && v.Y <= 3.651f);
    }
    Players nobody;
    Transport street{city, game.sim, game.population, nobody};
    std::map<int, std::array<float,2>> approaches;
    std::map<string, std::array<int, 5>> totals;
    for (const auto& [j, id] : candidates)
    {
        const auto& lot = city.sites.at(j);
        const auto& district = city.places.at(city.nearestDistrict(lot.point)).name;
        const auto use = area(district);
        assert(use != Area::Outside);
        assert(released.contains(j) == (use == Area::Garden || use == Area::Trade));
        if (released.contains(j)) assert(released.at(j) == id);
        assert(!houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        const auto* road = HistoricCore::frontage(city, lot);
        assert(road && city.stores.at(lot.model).size() == 1);
        const auto plan = city.buildings.at(j);
        assert(plan.floors && !plan.minaret());
        const auto f = forward(lot.yaw);
        if (id == GardenWall)
            assert(lot.model >= 11 && lot.model <= 13 && !road->divided && road->width <= .48f);
        else if (id == CornerShop)
        {
            const float t = (lot.point-f*(lot.d*.5f)-road->start).dot(road->along);
            if (released.contains(j)) assert(road->setback[t > road->length*.5f] > 0);
            assert((lot.model == 5 || (lot.model == 6 && !released.contains(j))) &&
                   std::min(t,road->length-t) <= 24*Units);
        }
        else
            assert(id == OpenSlab && !released.contains(j) && lot.model == 7 &&
                   plan.course == BuildingPlan::Construction);
        auto& row = totals[district];
        ++row.at(id-GardenWall);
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
        const auto target = city.shopDoor(j,0);
        assert(std::abs((target-lot.point).dot(f.side())) < lot.w*.15f);
        game.avatar.center = target;
        game.avatar.yaw = lot.yaw;
        game.actions.prompt = {};
        game.actions.offerSite(j);
        const auto& prompt = game.actions.prompt;
        assert(prompt.kind == Target::Store && prompt.id == j && prompt.sign == 0);
        assert(prompt.title == city.shopAt(j,0).name);
        auto result = approach(street, target, lot);
        approaches[j] = result;
        if (released.contains(j)) assert(result[1] <= .1f);
        row[3] += result[0] > .1f;
        row[4] += result[1] > .1f;
        if (result[0] > .1f)
            std::cerr << district << ',' << j << ',' << result[0] << ',' << result[1] << '\n';
    }
    assert(totals.size() == 12 && totals.at("Dhanmondi")[0] && totals.at("Mohammadpur")[1] &&
           totals.at("Bosila")[2]);
    for (bool study : {false,true})
        for (bool gardens : {false,true})
            for (bool trading : {false,true})
            {
                pass.study = study;
                pass.gardens = gardens;
                pass.trading = trading;
                pass.fit(city);
                if (!gardens && !trading)
                    for (const auto& [j, result] : approaches)
                        assert(approach(street, city.shopDoor(j,0), city.sites.at(j)) == result);
                size_t expected = 0;
                for (const auto& [j, id] : candidates)
                {
                    if (!(id == GardenWall ? gardens : trading) || (!study && !released.contains(j))) continue;
                    assert(pass.fronts.at(j) == id);
                    ++expected;
                }
                assert(expected == pass.fronts.size());
            }
    assert(count == city.sites.size() && houses == city.shopHouses && gates == city.apartmentGates);
    for (bool rain : {false,true})
        for (int shoulder : {-1,1})
        {
            auto original = walk(game, rain, shoulder, false);
            auto study = walk(game, rain, shoulder, true);
            assert(original.size() == study.size());
            for (size_t i = 0; i < original.size(); ++i)
                assert((original[i] - study[i]).length() == 0);
        }
    std::cout << "district,mode,walls,corners,slabs,centre_misses,all_seven_miss\n";
    for (const auto& [district, row] : totals)
    {
        const auto use = area(district);
        std::cout << district << (use == Area::Study || use == Area::Frame ? ",study" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
