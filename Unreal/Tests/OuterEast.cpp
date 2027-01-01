#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::OuterEast;

static vector<V2> travel(Game& game, int link, float start, int site, bool driving,
                         bool rain, int shoulder, bool enabled)
{
    StreetReplay replay;
    replay.begin(game,rain ? "rain" : "day");
    auto& pass = game.scene.outer;
    const bool held = link == 64203;
    pass.lane = pass.horizon = enabled || held;
    pass.study = enabled && held;
    pass.fit(game.city);
    const auto& road = game.city.streets.at(link);
    const auto f = road.along;
    auto origin = road.start+f*(start*Units);
    if (!driving) origin = origin+f.side()*((link == 87117 ? -1 : 1)*(road.width+WalkingOffset));
    int district = game.city.nearestDistrict(origin);
    if (held) assert(game.city.places.at(district).name == "Beraid");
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
            const auto& s = game.city.sites.at(site);
            if ((d.Origin.flat()-s.point).length() > .001f) continue;
            if (s.model <= 7)
            {
                const auto plan = game.city.buildings.at(site);
                const float base = game.city.meshes.at(s.model).size.Y;
                const float unit = s.h / (base + 3.2f*plan.floors + game.city.meshes.at(plan.roof()).size.Y);
                if (d.Id == plan.roof() || d.Id == plan.roof()+10)
                {
                    assert(std::abs(d.Origin.Y - unit*(base + 3.2f*(enabled ? 1 : plan.floors))) < .001f);
                    seen = true;
                }
            }
            else if ((d.Id >= TreeMeshes[MangoTree] && d.Id < TreeMeshes[MangoTree]+3) ||
                     (d.Id >= TreeMeshes[Bakul] && d.Id < TreeMeshes[Bakul]+3))
            {
                seen = true;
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
    assert(seen == (enabled || game.city.sites.at(site).model <= 7));
    return path;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    auto& city = game.city;
    auto& pass = game.scene.outer;
    game.start(argv[1]);
    const auto release = pass.shade;
    const auto low = pass.low;
    const auto sites = city.sites.size();
    const auto kinds = city.treeKind;
    const auto plans = city.buildings;
    pass.study = true;
    pass.fit(city);
    const auto all = pass.shade;
    std::map<string,std::array<int,3>> totals;
    for (const auto& place : city.places)
        if (area(place.name) != Area::Outside) totals[place.name] = {};
    assert(totals.size() == 9);
    for (int j : all)
    {
        const auto& s = city.sites.at(j);
        const auto& place = city.places.at(city.nearestDistrict(s.point));
        assert(area(place.name) == (release.contains(j) ? Area::Lane : Area::Study));
        assert((s.point-place.spawn).length() <= 800*Units);
        assert((s.model == 17 || s.model == 18) && city.treeKind[j] != Debdaru);
        const Street* r = nullptr;
        assert(!isAsphalt(city.streetHeight(s.point,&r)));
        assert(!r || (!r->divided && r->width <= .4f));
        ++totals.at(place.name)[s.model-17];
    }
    for (int j : low)
    {
        const auto& s = city.sites.at(j);
        const auto& place = city.places.at(city.nearestDistrict(s.point));
        const auto plan = city.buildings.at(j);
        assert(area(place.name) == Area::Horizon && (s.point-place.spawn).length() <= 800*Units);
        assert(s.model >= 1 && s.model <= 7 && plan.floors >= 2);
        assert(!plan.minaret() && plan.course < BuildingPlan::Construction);
        assert(!city.localStops.contains(j) && !city.apartmentGates.contains(j));
        ++totals.at(place.name)[2];
    }
    for (bool study : {false,true})
        for (bool lane : {false,true})
            for (bool horizon : {false,true})
            {
                pass.study = study;
                pass.lane = lane;
                pass.horizon = horizon;
                pass.fit(city);
                assert(horizon ? pass.low == low : pass.low.empty());
                for (int j : all) assert(pass.shade.contains(j) == (release.contains(j) ? lane : study));
                for (int j : pass.shade) assert(all.contains(j));
                const auto& shop = city.sites.at(307785);
                game.avatar.yaw = shop.yaw;
                game.avatar.center = shop.point-forward(shop.yaw)*(.5f*shop.d+.2f);
                game.actions.prompt = {};
                game.actions.offerSite(307785);
                assert(game.actions.prompt.kind == Target::Store && game.actions.prompt.id == 307785);
            }
    struct Route { int link, start, site; bool driving; };
    const Route routes[] = {
        {53204,14,27196,false}, {87117,29,307785,false},
        {53204,5,27196,true}, {86881,5,312150,true},
        {64203,8,332693,false},
    };
    for (auto route : routes)
        for (bool rain : {false,true})
            for (int shoulder : {-1,1})
            {
                auto run = [&](bool enabled)
                {
                    return travel(game,route.link,route.start,route.site,route.driving,rain,shoulder,enabled);
                };
                auto before = run(false);
                auto after = run(true);
                assert(before.size() == after.size());
                for (size_t i = 0; i < before.size(); ++i) assert((before[i]-after[i]).length() == 0);
            }
    assert(city.sites.size() == sites && city.treeKind == kinds);
    for (int j : low) assert(city.buildings.at(j).floors == plans.at(j).floors);
    std::cout << "district,mode,broadleaf,palms,lower_roofs\n";
    for (auto& [name,row] : totals)
    {
        assert(row[0]+row[1]+row[2] > 0);
        std::cout << name << (area(name) == Area::Study ? ",study" : ",release");
        for (auto n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
