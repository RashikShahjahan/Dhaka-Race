#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Northern;

static vector<V2> travel(Game& game, int link, float start, int model, bool driving,
                         bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game,rain ? "rain" : "day");
    auto& pass = game.scene.northern;
    const bool held = model == EasternHomes::Flysheet;
    pass.highway = pass.planted = enabled || held;
    pass.study = enabled && held;
    pass.fit(game.city);
    const auto& road = game.city.streets.at(link);
    const auto f = road.along;
    auto origin = road.start+f*(start*Units);
    if (!driving) origin = origin-f.side()*(road.width+WalkingOffset);
    int district = game.city.nearestDistrict(origin);
    if (held) assert(game.city.places.at(district).name == "Azampur");
    game.explore(district);
    auto& car = game.player.sedan;
    game.avatar.center = origin;
    game.avatar.shoulder = shoulder;
    game.avatar.yaw = f.yaw();
    if (driving)
    {
        game.avatar.driving = true;
        game.avatar.zoom = 1.55f;
        game.scene.screen = {1440,900};
        game.transport.buses.clear();
        game.transport.traffic.clear();
        car = {};
        car.model = 38;
        car.dir = f;
        car.pos = origin;
        replay.leg = StreetReplay::Drive;
    }
    vector<V2> path;
    bool seen = false;
    int turn = 0;
    Request input{1440,900};
    input.Dt = .05f;
    input.Vertical = 1;
    for (int i = 0; i < 800; ++i)
    {
        if (driving)
        {
            game.player.drive(input);
            assert(car.driver.velocity > 0);
            game.scene.drawWorld();
            replay.camera(game);
            auto pixel = game.scene.project(game.scene.camera.Position+at(f*4));
            assert(pixel.X > 0 && pixel.X < 1440 && pixel.Y > 0 && pixel.Y < 900);
            assert(isAsphalt(game.city.streetHeight(car.pos)));
        }
        else
        {
            game.avatar.yaw = f.yaw() + (turn ? 180 : 0);
            game.tick(input);
            assert(game.city.streetHeight(game.avatar.center) == PavingHeight);
        }
        V2 point = driving ? car.pos : game.avatar.center;
        path.push_back(point);
        assert((game.sim.weather.rain > .7f) == rain);
        for (const auto& d : game.scene.draws)
        {
            if (d.Id == model && (!held || (d.Origin.flat()-game.city.sites.at(270918).point).length() < .001f))
                seen = true;
            if (d.Id == Planter || d.Id == Barrier)
            {
                assert(d.Texture == Frontage);
                auto delta = point - d.Origin.flat();
                if (std::abs(delta.dot(d.Z.flat())) < .65f)
                    assert(std::abs(delta.dot(d.X.flat())) > .23f);
            }
        }
        float distance = (point-origin).length()/Units;
        if (driving && distance >= 85) break;
        if (!driving && !turn && distance >= 24) turn = i+1;
        if (turn && i+1 == turn*2) break;
    }
    float end = (path.back()-origin).length()/Units;
    std::cerr << link << ',' << driving << ',' << rain << ',' << shoulder << ',' << enabled
              << ',' << path.size() << ',' << end << ',' << seen << '\n';
    assert(driving ? end >= 85 : turn && end < 1);
    assert(seen == enabled);
    return path;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    auto& scene = game.scene;
    auto& pass = scene.northern;
    auto& city = game.city;
    pass.highway = pass.planted = false;
    game.start(argv[1]);
    assert(pass.covers.empty() && pass.shops.empty() && pass.medians.empty());
    for (int id : {Planter, Barrier, VanBay}) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.highway = pass.planted = true;
    pass.fit(city);
    auto release = pass.covers, shops = pass.shops;
    assert(shops.contains(275150) && release.contains(263649));
    pass.study = true;
    pass.fit(city);
    auto covers = pass.covers;
    std::map<string,std::array<int,6>> totals;
    for (const auto& place : city.places)
        if (area(place.name) != Area::Outside) totals[place.name] = {};
    for (int id : {Planter, Barrier, VanBay})
    {
        assert(id >= 200 + int(city.places.size()));
        const auto& mesh = city.meshes.at(id);
        assert(buildingModule(id) && !mesh.verts.empty() && mesh.uv.size() == mesh.verts.size());
        assert(mesh.colors.size() == mesh.verts.size() && mesh.normals.size() == mesh.verts.size());
        for (auto index : mesh.tris) assert(size_t(index) < mesh.verts.size());
        for (auto v : mesh.verts)
            assert(v.Y >= 0 && v.Y <= mesh.size.Y+.001f && std::abs(v.X) <= mesh.size.X*.5f+.001f &&
                   std::abs(v.Z) <= mesh.size.Z*.5f+.001f);
    }
    for (auto& [block,sections] : pass.medians)
        for (auto q : sections)
        {
            const auto& name = city.places.at(city.nearestDistrict(q.centre)).name;
            assert(name == (q.model == Planter ? "Uttara" : "Tongi"));
            ++totals[name][q.model == Planter ? 0 : 1];
            for (auto v : city.meshes.at(q.model).verts)
                assert(city.streetHeight(q.centre+q.axis*v.Z+q.axis.side()*v.X) == PavingHeight);
        }
    assert(totals["Uttara"][0] && totals["Tongi"][1]);
    for (int j : covers)
    {
        const auto& s = city.sites.at(j);
        const auto& name = city.places.at(city.nearestDistrict(s.point)).name;
        assert(area(name) == (release.contains(j) ? Area::Planted : Area::Study));
        assert(s.model == 19 && s.solid() && s.w > .5f);
        ++totals[name][2];
    }
    Players nobody;
    Transport street{city, game.sim, game.population, nobody};
    for (int j : shops)
    {
        const auto& s = city.sites.at(j);
        const auto& name = city.places.at(city.nearestDistrict(s.point)).name;
        assert(name == "Tongi" && s.solid() && !houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        auto& row = totals[name];
        ++row[3];
        auto f = forward(s.yaw);
        auto plan = city.buildings.at(j);
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            game.avatar.center = s.point-f*(level == 2 ? 16.f : 2.f);
            game.avatar.zoom = 1;
            scene.drawBuilding(s,plan,level,level ? 80 : 500,!level,j);
            auto shell = scene.draws.front();
            assert(shell.Id == VanBay && shell.Texture == Frontage);
            assert(streetModel(scene.draws.at(1).Id) == s.model);
            assert(scene.draws.at(2).Id == (level == 2 ? 0 : 600) + (j%2 ? 39 : 41));
            for (size_t i = 2; i < scene.draws.size(); ++i)
            {
                const auto& d = scene.draws[i];
                if (d.Id == plan.row(level,0)) break;
                for (auto v : city.meshes.at(d.Id).verts)
                {
                    V3 p = d.Origin-shell.Origin + d.X*v.X + d.Y*v.Y + d.Z*v.Z;
                    float x = p.flat().dot(f.side())/s.w, z = p.flat().dot(f)/s.d;
                    assert(x >= -7.17f/15 && x <= -.215f && z >= -.5f && z <= -.53f/15);
                    assert(p.Y < 5*shell.Y.Y);
                }
            }
        }
        for (int sign = 0; sign < int(city.stores.at(s.model).size()); ++sign)
        {
            V2 target = city.shopDoor(j,sign);
            game.avatar.center = target;
            game.avatar.yaw = s.yaw;
            game.actions.prompt = {};
            game.actions.offerSite(j);
            const auto& prompt = game.actions.prompt;
            assert(prompt.kind == Target::Store && prompt.id == j && prompt.sign == sign);
            assert(prompt.title == city.shopAt(j,sign).name);
            ++row[4];
            bool clear = false;
            for (float offset : {0.f,-.9f,.9f,-1.8f,1.8f,-2.5f,2.5f})
            {
                auto goal = target+f.side()*(offset*s.w/15);
                clear = (street.walk(goal-f*.24f,f*.24f)-goal).length() <= .1f*Units;
                if (clear) break;
                if (!offset) ++row[5];
            }
            assert(clear);
        }
    }
    for (bool study : {false,true})
        for (bool planted : {false,true})
            for (bool highway : {false,true})
            {
                pass.study = study;
                pass.planted = planted;
                pass.highway = highway;
                pass.fit(city);
                assert(highway ? pass.shops == shops : pass.shops.empty());
                for (int j : covers) assert(pass.covers.contains(j) == (release.contains(j) ? planted : study));
                int plants = 0, barriers = 0;
                for (auto& [block,sections] : pass.medians)
                    for (auto q : sections) ++(q.model == Planter ? plants : barriers);
                assert(plants == planted*totals["Uttara"][0] && barriers == highway*totals["Tongi"][1]);
            }
    assert(count == city.sites.size() && houses == city.shopHouses && gates == city.apartmentGates);
    struct Route { int link, start, model; bool driving; };
    const Route routes[] = {
        {114431,20,Planter,true}, {75618,30,Barrier,true},
        {114431,68,Planter,false}, {114393,43,VanBay,false},
        {62394,38,EasternHomes::Flysheet,false},
    };
    for (auto route : routes)
        for (bool rain : {false,true})
            for (int shoulder : {-1,1})
            {
                if (route.driving && shoulder < 0) continue;
                auto run = [&](bool enabled)
                {
                    return travel(game,route.link,route.start,route.model,route.driving,rain,shoulder,enabled);
                };
                auto before = run(false);
                auto after = run(true);
                assert(before.size() == after.size());
                for (size_t i = 0; i < before.size(); ++i) assert((before[i]-after[i]).length() == 0);
            }
    assert(totals.size() == 18);
    for (const auto& [name,row] : totals)
        if (area(name) == Area::Study) assert(row[2] > 0 && row[3] == 0);
    std::cout << "district,mode,planters,barriers,covers,bays,doors,centre_misses\n";
    for (auto& [name,row] : totals)
    {
        std::cout << name << (area(name) == Area::Study ? ",study" : ",release");
        for (auto n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
