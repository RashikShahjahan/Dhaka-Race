#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Lakeside;

// Move along the pavement, turn toward the lobby for two seconds,
// then return over the same number of ticks with the other camera yaw.
struct LobbyWalk
{
    string district;
    int link, side, site, module;
    float start, distance;
    bool study;
};

static vector<V2> walk(Game& game, LobbyWalk route, bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    auto& pass = game.scene.lakeside;
    pass.entrances = pass.rail = enabled || route.study;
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
    bool seen = false;
    int steps = 0;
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
        for (const auto& d : game.scene.draws)
            if (d.Id == route.module && (d.Origin.flat()-lot.point).length() < .01f) seen = true;
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "walk," << route.district << ',' << route.link << ',' << (rain ? "rain" : "day") << ',' << shoulder << ','
              << enabled << ',' << steps << ',' << out << ',' << back << ',' << seen << '\n';
    assert(out >= route.distance && back < 1 && seen == enabled);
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

// The near rail and opposite bank reuse the G18 camera targets. Check
// the submitted rail separately from the projected water mask.
static void checkLake(Game& game)
{
    struct View { V2 point; float height, yaw, pitch, size; };
    const View views[] = {
        {{1129.47f,3881.97f},.27f,89,5,.33f},
        {{1189.35f,3944.56f},.46f,-116,4,.8f},
        {{1214.98f,3890.94f},.38f,-132,7,.73f},
    };
    auto& scene = game.scene;
    for (const auto& v : views)
        for (bool enabled : {false,true})
        {
            StreetReplay replay;
            replay.begin(game,"night");
            game.explore(game.city.home);
            scene.lakeside.rail = enabled;
            const auto target = v.point*Units;
            game.avatar.center = target - forward(v.yaw)*(v.size*2.5f+.32f);
            game.avatar.yaw = v.yaw;
            game.sim.clock = 1350;
            Request input{1440,900};
            input.Dt = .05f;
            game.tick(input);
            scene.view(at(target,v.height),v.yaw,v.pitch,v.size,false);
            assert(scene.waterInView());
            int rails = 0;
            for (const auto& d : scene.draws)
                if (d.Id == LakeRail || d.Id == Reflectors)
                {
                    assert(d.Id == (enabled ? int(Reflectors) : LakeRail));
                    ++rails;
                }
            assert(rails > 0);
        }
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    auto& scene = game.scene;
    auto& pass = scene.lakeside;
    auto& city = game.city;
    pass.entrances = pass.rail = false;
    game.start(argv[1]);
    assert(pass.fronts.empty());
    for (int id = Tower; id <= Reflectors; ++id) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.entrances = pass.rail = true;
    pass.fit(city);
    const auto released = pass.fronts;
    assert(!released.empty() && city.meshes.contains(Reflectors));
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.fronts;
    const auto& rail = city.meshes.at(LakeRail);
    const auto& edge = city.meshes.at(Reflectors);
    assert(rail.tris == edge.tris && rail.verts.size() == edge.verts.size());
    int painted = 0;
    for (size_t i = 0; i < rail.verts.size(); ++i)
    {
        auto delta = rail.verts[i]-edge.verts[i];
        assert(delta.dot(delta) == 0);
        auto c = edge.colors[i], old = rail.colors[i];
        if (c.R == old.R && c.G == old.G && c.B == old.B && c.A == old.A) continue;
        assert(edge.verts[i].Y >= .98f && c.A == 0);
        ++painted;
    }
    assert(painted && painted < int(rail.verts.size())/4);
    for (int id = Tower; id <= Reflectors; ++id)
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
    std::map<string, std::array<int, 6>> totals;
    for (const auto& s : city.sites)
        if (s.model == LakeRail && city.places.at(city.nearestDistrict(s.point)).name == "Hatirjheel")
            ++totals["Hatirjheel"][2];
    for (const auto& [j, id] : candidates)
    {
        const auto& lot = city.sites.at(j);
        const auto& district = city.places.at(city.nearestDistrict(lot.point)).name;
        const auto use = area(district);
        assert(use != Area::Outside);
        assert(released.contains(j) == (use == Area::Mixed || use == Area::Offices));
        if (released.contains(j)) assert(released.at(j) == id);
        assert(!houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        const auto* road = HistoricCore::frontage(city, lot);
        assert(road && !city.stores.at(lot.model).empty());
        const auto plan = city.buildings.at(j);
        assert(plan.floors && !plan.minaret());
        const auto f = forward(lot.yaw);
        if (id == Tower)
            assert(plan.floors >= 6 && road->width >= .48f &&
                   (lot.model == 8 || lot.model == 9 || (lot.model >= 11 && lot.model <= 13)));
        else
            assert(id == Court && plan.floors <= 6 && road->width < .48f &&
                   ((lot.model == 6 && use == Area::Study) || (lot.model >= 11 && lot.model <= 13)));
        auto& row = totals[district];
        ++row.at(id-Tower);
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            scene.drawBuilding(lot, plan, level, level ? 80 : 500, !level, j);
            const auto& shell = scene.draws.front();
            const auto& door = scene.draws.at(1);
            assert(shell.Id == id && shell.Texture == Frontage && buildingModule(id));
            assert(streetModel(door.Id) == lot.model && door.Texture == lot.model);
            assert(scene.draws.at(2).Id == plan.row(level, 0));
            size_t next = 2;
            for (int i = 0; i < plan.floors; ++i)
            {
                if (scene.draws.at(next).Id == SetbackSlab) ++next;
                const auto& floor = scene.draws.at(next++);
                assert(floor.Id == plan.row(level,i));
                float shift = (floor.Origin-shell.Origin).flat().dot(f);
                if (id == Court || !i) assert(shift == 0);
                if (id == Tower && i >= 2) assert(shift >= lot.d*.079f && shift <= lot.d*.136f);
                assert(shift + floor.Z.flat().length()*7.5f <= lot.d*.501f);
            }
            assert(scene.draws.at(next).Id == plan.roof() + (level == 2 ? 10 : 0));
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
            ++row[3];
            row[4] += result[0] > .1f;
            row[5] += result[1] > .1f;
            if (result[0] > .1f)
                std::cerr << district << ',' << j << ',' << sign << ',' << result[0] << ',' << result[1] << '\n';
        }
    }
    assert(totals.size() == 17 && totals.at("Gulshan")[0] && totals.at("Gulshan 1")[0] &&
           totals.at("Banani")[1] && totals.at("Hatirjheel")[2]);
    for (bool study : {false,true})
        for (bool entrances : {false,true})
            for (bool rail : {false,true})
            {
                pass.study = study;
                pass.entrances = entrances;
                pass.rail = rail;
                pass.fit(city);
                if (!entrances && !rail)
                    for (const auto& [key, result] : approaches)
                        assert(approach(street, city.shopDoor(key.first,key.second), city.sites.at(key.first)) == result);
                size_t expected = 0;
                for (const auto& [j, id] : candidates)
                {
                    if (!entrances || (!study && !released.contains(j))) continue;
                    assert(pass.fronts.at(j) == id);
                    ++expected;
                }
                assert(expected == pass.fronts.size());
            }
    assert(count == city.sites.size() && houses == city.shopHouses && gates == city.apartmentGates);
    checkLake(game);
    const LobbyWalk routes[] = {
        {"Gulshan", 12276, -1, 34041, Tower, 27, 33, false},
        {"Banani", 37711, -1, 3949, Court, 15, 22, false},
        {"Banani", 6128, -1, 4105, Court, 70, 36, false},
        {"Gulshan 1", 908, -1, 238476, Tower, 11, 12, false},
        {"Niketan", 10666, 1, 240062, Court, 19.5f, 24, true},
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
    std::cout << "district,mode,towers,courts,rails,doors,centre_misses,all_seven_miss\n";
    for (const auto& [district, row] : totals)
    {
        const auto use = area(district);
        std::cout << district << (use == Area::Study ? ",study" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
