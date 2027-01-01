#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::Northwest;

// Walk along the held-out link, look across at the deck, then retrace
// the approach. Compare both shoulders against the regular playable scene.
static vector<V2> walk(Game& game, bool rain, int shoulder, bool study)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    game.scene.northwest.study = study;
    game.scene.northwest.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [](const Place& p) { return p.name == "Shewrapara"; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    const auto& road = game.city.streets.at(950);
    const auto start = road.start + road.along*(21*Units) - road.along.side()*(road.width+WalkingOffset);
    const float along = road.along.yaw();
    assert(game.city.nearestDistrict(start) == int(place-places.begin()));
    game.avatar.center = start;
    game.avatar.shoulder = shoulder;
    Request input{1440,900};
    input.Dt = .05f;
    vector<V2> path;
    bool seen = false;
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
        assert(game.scene.camera.Position.Y < DeckHeight);
        for (const auto& d : game.scene.draws)
            if (d.Id == Soffit && game.city.nearestDistrict(d.Origin.flat()) == int(place-places.begin()))
                seen = true;
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "Shewrapara " << (rain ? "rain" : "day") << " shoulder " << shoulder << " study " << study
              << " steps " << steps << " walk " << out << " m return error " << back << " m deck detail submitted " << seen << '\n';
    assert(out >= 19.9f && back < 1 && seen == study);
    return path;
}

static void verifyYard(const City& city)
{
    assert(clearPad(city,{Yard,0,Apron,1,Apron,Transformer}));
    for (int x = -45; x <= 45; ++x)
        for (int y = -45; y <= 45; ++y)
        {
            const V2 p = Yard + V2{.1f*x,.1f*y};
            assert(city.streetHeight(p) == TerrainHeight && walkableGround(city,p));
        }
    for (int row : {-1,1})
        for (int i = 0; i < 6; ++i)
        {
            const V2 offset = bay(row,i) - Yard;
            auto size = city.meshes.at(30+i).size;
            assert(size.X < .8f && std::abs(offset.X)+size.X/2 < Apron/2);
            assert(std::abs(offset.Y)+size.Z/2 < Apron/2 && std::abs(offset.Y)-size.Z/2 > 1.7f);
        }
    for (auto v : city.meshes.at(ApronMesh).verts)
        if (v.Y > .01f) assert(std::abs(v.Z) > 1.3f && std::abs(v.Z) < 1.7f);
}

// A parked study coach must never enter the public fleet or offer a ride.
// Count the actual submissions as well as checking the empty parcel.
static void verifyDepartures(Game& game)
{
    auto& scene = game.scene;
    auto& pass = scene.northwest;
    const size_t fleet = game.transport.buses.size();
    game.avatar.center = Yard - V2{5.5f,0};
    game.avatar.yaw = 90;
    game.avatar.zoom = 2.55f;
    scene.screen = {1440,900};
    for (bool preview : {false,true,false})
    {
        pass.study = preview;
        pass.fit(game.city);
        scene.drawWorld();
        int coaches = 0, aprons = 0;
        for (auto& d : scene.draws)
        {
            if (d.Id == ApronMesh) ++aprons;
            if (d.Id < 630 || d.Id > 635 || (d.Origin.flat()-Yard).length() > 4.5f) continue;
            ++coaches;
            assert(d.Texture == 30);
            auto pos = d.Origin.flat();
            int row = pos.Y > Yard.Y ? 1 : -1;
            int column = int(std::round((pos.X-Yard.X)/1.19f + 2.5f));
            assert(column >= 0 && column < 6 && (pos-bay(row,column)).length() < .001f);
        }
        assert(aprons == int(preview) && coaches == (preview ? 10 : 0));
        assert(game.transport.buses.size() == fleet && game.actions.prompt.kind != Target::Bus);
    }
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    auto& scene = game.scene;
    auto& city = game.city;
    auto& pass = scene.northwest;
    pass.balconies = pass.spans = false;
    game.start(argv[1]);
    game.explore(city.home);
    const auto sites = city.sites.size(), roads = city.streets.size();
    const auto original = pass;
    for (int id : {Screen,Soffit,StairRoof,ApronMesh})
        assert(!city.meshes.contains(id) && buildingModule(id));
    pass.balconies = pass.spans = true;
    pass.fit(city);
    const auto release = pass;
    assert(!pass.yard && pass.stairs.empty() && !pass.beams.empty() && !pass.screened.empty());
    pass.study = true;
    pass.fit(city);
    const auto study = pass;
    assert(pass.yard && pass.stairs.size() == 2);
    verifyYard(city);
    for (int id : {Screen,Soffit,StairRoof,ApronMesh})
    {
        const auto& m = city.meshes.at(id);
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.normals.size() &&
               m.verts.size() == m.colors.size() && !m.tris.empty());
        for (auto index : m.tris) assert(size_t(index) < m.verts.size());
    }
    std::map<string, std::array<int,4>> counts;
    for (const auto& p : city.places)
        if (area(p.name) != Area::Outside) counts[p.name] = {};
    assert(counts.size() == 20);
    auto district = [&](V2 p) { return city.places.at(city.nearestDistrict(p)).name; };
    float tallest = 0;
    for (int id = 30; id <= 42; ++id)
        tallest = std::max(tallest, city.meshes.at(id).size.Y*Vehicle::scaleFor(id));
    for (auto beam : study.beams)
    {
        auto name = district(beam->origin.flat());
        assert(beam->model == MetroDeck && beam->origin.Y == DeckHeight);
        assert(release.beams.contains(beam) == (name == "Mirpur" || name == "Kazipara"));
        ++counts.at(name)[2];
        const auto deck = city.meshes.at(MetroDeck).size;
        for (auto p : city.meshes.at(Soffit).verts)
        {
            assert(p.Y >= 0 && p.Y <= deck.Y && std::abs(p.X) <= deck.X/2 && std::abs(p.Z) <= .5f);
            assert(beam->origin.Y + p.Y > PavingHeight + tallest);
        }
    }
    for (int j : study.stairs)
    {
        const auto& s = city.sites.at(j);
        assert(s.model == BridgeStairs && district(s.point) == "Kafrul");
        ++counts.at("Kafrul")[3];
        auto pivot = city.meshes.at(BridgeStairs).pivot;
        for (auto p : city.meshes.at(StairRoof).verts)
        {
            // Keep the full cover over paving, outside the .32 walking line.
            assert(std::abs(p.Z-pivot.Z) < s.d/2 && std::abs(p.X) < .61f-WalkingOffset-.08f);
            V2 f = forward(s.yaw);
            assert(city.streetHeight(s.point + f*(p.Z-pivot.Z) + f.side()*p.X) == PavingHeight);
        }
    }
    float low = 10;
    for (int i : study.screened)
    {
        const auto& s = city.sites.at(i);
        auto name = district(s.point);
        assert(release.screened.contains(i) == (name == "Mirpur 11" || name == "Mirpur"));
        assert(!city.localStops.count(i) && !city.apartmentGates.count(i) && !city.shopHouses.count(i));
        auto plan = city.buildings.at(i);
        assert(!plan.minaret() && plan.floors >= 2 && plan.course < BuildingPlan::Construction);
        ++counts.at(name)[0];
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            scene.drawBuilding(s,plan,level,level==0 ? 500 : level==1 ? 160 : 80,!level,i);
            int screens = 0;
            for (const auto& d : scene.draws)
                if (d.Id == Screen || d.Id == BalconyCloth)
                {
                    screens += d.Id == Screen;
                    counts.at(name)[1] += !level && d.Id == BalconyCloth;
                    for (auto vertex : city.meshes.at(d.Id).verts)
                    {
                        auto v = d.Origin + d.X*vertex.X + d.Y*vertex.Y + d.Z*vertex.Z;
                        auto delta = v.flat()-s.point;
                        auto f = forward(s.yaw);
                        assert(std::abs(delta.dot(f.side())) <= .5001f*s.w+.001f);
                        assert(-delta.dot(f) < .63f*s.d+.001f);
                        assert(v.Y > PavingHeight + tallest && v.Y < s.h);
                        low = std::min(low,v.Y);
                    }
                }
            assert(screens == (level != 2));
        }
    }
    for (bool preview : {false,true})
        for (bool balconies : {false,true})
            for (bool spans : {false,true})
            {
                pass.study = preview;
                pass.balconies = balconies;
                pass.spans = spans;
                pass.fit(city);
                const auto& expected = preview ? study : release;
                assert(pass.screened == (balconies ? expected.screened : original.screened));
                assert(pass.beams == (spans ? expected.beams : original.beams));
                assert(pass.stairs == (spans ? expected.stairs : original.stairs));
                assert(pass.yard == (spans && preview));
                assert(city.sites.size() == sites && city.streets.size() == roads);
            }
    verifyDepartures(game);
    for (bool rain : {false,true})
        for (int shoulder : {-1,1})
        {
            auto original = walk(game, rain, shoulder, false);
            auto study = walk(game, rain, shoulder, true);
            assert(original.size() == study.size());
            for (size_t i = 0; i < original.size(); ++i)
                assert((original[i] - study[i]).length() == 0);
        }
    std::cerr << "lowest balcony " << low << " tallest vehicle " << tallest << '\n';
    std::cout << "district,screens,laundry,soffits,stair_roofs\n";
    for (const auto& [name, totals] : counts)
    {
        std::cout << name;
        for (int n : totals) std::cout << ',' << n;
        std::cout << '\n';
    }
}
