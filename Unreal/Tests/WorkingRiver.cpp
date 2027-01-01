#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::WorkingRiver;

static vector<V2> travel(Game& game, int link, float start, int model, bool driving,
                         bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game,rain ? "rain" : "day");
    auto& pass = game.scene.river;
    const bool held = model == EasternHomes::Flysheet;
    pass.landing = pass.yard = enabled || held;
    pass.study = enabled && held;
    pass.fit(game.city);
    const auto& road = game.city.streets.at(link);
    const auto f = road.along;
    auto origin = road.start+f*(start*Units);
    if (!driving) origin = origin+f.side()*((held ? -1 : 1)*(road.width+WalkingOffset));
    int district = game.city.nearestDistrict(origin);
    if (held) assert(game.city.places.at(district).name == "Postogola");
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
            if (d.Id == model && (!held || (d.Origin.flat()-game.city.sites.at(152715).point).length() < .001f))
                seen = true;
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
    auto& city = game.city;
    auto& pass = game.scene.river;
    pass.landing = pass.yard = false;
    game.start(argv[1]);
    assert(!city.meshes.contains(Pontoon) && !city.meshes.contains(Hull));
    assert(pass.berths.empty() && pass.covers.empty());
    const auto sites = city.sites.size();
    game.explore(city.home);
    pass.landing = pass.yard = true;
    pass.fit(city);
    auto release = pass.covers;
    assert(release.size() == 3 && !release.contains(125107)); // one foot over water
    assert(pass.berths.size() == 2);
    std::map<string,std::array<int,3>> totals;
    for (const auto& place : city.places)
        if (area(place.name) != Area::Outside) totals[place.name] = {};
    assert(totals.size() == 13);
    for (auto b : pass.berths)
    {
        const auto& name = city.places.at(city.nearestDistrict(b.centre)).name;
        assert(name == (b.model == Pontoon ? "Sadarghat" : "Keraniganj"));
        ++totals[name][b.model == Pontoon ? 0 : 1];
        const auto& mesh = city.meshes.at(b.model);
        assert(buildingModule(b.model) && b.model >= 200+int(city.places.size()));
        assert(!mesh.verts.empty() && mesh.verts.size() == mesh.uv.size());
        assert(mesh.verts.size() == mesh.normals.size() && mesh.colors.size() == mesh.verts.size());
        for (auto index : mesh.tris) assert(size_t(index) < mesh.verts.size());
        const auto f = forward(b.yaw);
        for (auto v : mesh.verts)
        {
            assert(v.Y >= 0 && v.Y <= mesh.size.Y+.001f && std::abs(v.X) <= mesh.size.X*.5f+.001f &&
                   std::abs(v.Z) <= mesh.size.Z*.5f+.001f);
            assert(!walkableGround(city,b.centre+f.side()*v.X+f*v.Z));
        }
        // Sample between vertices as well. Only the narrow gangway
        // occupies the inshore part of the T-shaped landing.
        for (int i = 0; i <= 100; ++i)
            for (int j = 0; j <= 100; ++j)
            {
                float x = (i/100.f-.5f)*mesh.size.X, z = (j/100.f-.5f)*mesh.size.Z;
                if (b.model == Pontoon && z < .21f && std::abs(x) > .19f) continue;
                assert(!walkableGround(city,b.centre+f.side()*x+f*z));
            }
        // The eighteen moving launches all follow parallel tracks.
        for (int i = 0; i < 18; ++i)
        {
            auto axis = V2{1100,720}.unit();
            auto delta = b.centre-ferryPosition(i,0);
            assert(std::abs(delta.dot(axis.side())) > b.radius+3);
        }
    }
    pass.study = true;
    pass.fit(city);
    const auto all = pass.covers;
    for (int j : all)
    {
        const auto& s = city.sites.at(j);
        const auto& name = city.places.at(city.nearestDistrict(s.point)).name;
        assert(area(name) == (release.contains(j) ? Area::Terminal : Area::Study));
        assert(s.solid() && s.model == 19 && s.w > .5f);
        ++totals[name][2];
        auto f = forward(s.yaw);
        for (float x : {-.46f,.46f})
            for (float z : {-.45f,.45f})
                assert(walkableGround(city,s.point+f.side()*(x*s.w)+f*(z*s.d)));
        if (!release.contains(j)) continue;
        game.avatar.center = s.point-f*(.5f*s.d+.2f);
        game.avatar.yaw = s.yaw;
        game.actions.prompt = {};
        game.actions.offerSite(j);
        assert(game.actions.prompt.kind == Target::Store && game.actions.prompt.id == j);
    }
    for (bool study : {false,true})
        for (bool landing : {false,true})
            for (bool yard : {false,true})
            {
                pass.study = study;
                pass.landing = landing;
                pass.yard = yard;
                pass.fit(city);
                assert(int(pass.berths.size()) == landing+yard);
                for (auto b : pass.berths) assert(b.model == Pontoon ? landing : yard);
                for (int j : all) assert(pass.covers.contains(j) == (release.contains(j) ? landing : study));
                for (int j : pass.covers) assert(all.contains(j));
                const auto& stand = city.sites.at(125105);
                game.avatar.yaw = stand.yaw;
                game.avatar.center = stand.point-forward(stand.yaw)*.45f;
                game.actions.prompt = {};
                game.actions.offerSite(125105);
                assert(game.actions.prompt.kind == Target::Rickshaw && game.actions.prompt.id == 125105);
            }
    assert(city.sites.size() == sites);
    struct Route { int link, start, model; bool driving; };
    const Route routes[] = {
        {107057,18,Pontoon,false}, {21658,14,Hull,false},
        {94870,5,Pontoon,true}, {21658,5,Hull,true},
        {75707,86,EasternHomes::Flysheet,false},
    };
    for (auto route : routes)
        for (bool rain : {false,true})
            for (int shoulder : {-1,1})
            {
                auto run = [&](bool enabled)
                {
                    return travel(game,route.link,route.start,route.model,route.driving,rain,shoulder,enabled);
                };
                auto before = run(false);
                auto after = run(true);
                assert(before.size() == after.size());
                for (size_t i = 0; i < before.size(); ++i) assert((before[i]-after[i]).length() == 0);
            }
    std::cout << "district,mode,pontoons,hulls,covers\n";
    for (auto& [name,row] : totals)
    {
        if (area(name) == Area::Study) assert(row[2] > 0 && row[0] == 0 && row[1] == 0);
        std::cout << name << (area(name) == Area::Study ? ",study" : ",release");
        for (auto n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
