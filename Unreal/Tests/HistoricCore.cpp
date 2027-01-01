#include "Banasree.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;
using namespace Dhaka::HistoricCore;

// Walk along the held-out link, face the shop, then retrace
// the approach. Compare both shoulders against the regular playable scene.
static vector<V2> walk(Game& game, bool rain, int shoulder, bool study)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    game.scene.historic.study = study;
    game.scene.historic.fit(game.city);
    auto& places = game.city.places;
    auto place = std::find_if(places.begin(), places.end(), [](const Place& p) { return p.name == "Wari"; });
    assert(place != places.end());
    game.explore(int(place - places.begin()));
    const V2 start = V2{1596,9076.52f}*Units;
    constexpr float along = 93.72f;
    game.avatar.center = start;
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
        if (!steps && (game.avatar.center - start).length() >= 19.9f*Units) steps = i;
        if (steps && i == 2*steps+40) break;
        bool turn = steps && i < steps + 40;
        input.Vertical = turn ? 0 : 1;
        game.avatar.yaw = !steps ? along : turn ? 3.72f : along + 180;
        game.tick(input);
        path.push_back(game.avatar.center);
        assert((game.sim.weather.rain > .7f) == rain);
        for (const auto& d : game.scene.draws)
            if (d.Id == Rail &&
                (d.Origin.flat() - game.city.sites.at(124533).point).length() < .01f)
                seen = true;
    }
    assert(steps && int(path.size()) == 2*steps+40);
    float out = (path[steps-1]-start).length()/Units;
    float back = (path.back()-start).length()/Units;
    std::cerr << "Wari " << (rain ? "rain" : "day") << " shoulder " << shoulder << " study " << study
              << " steps " << steps << " walk " << out << " m return error " << back << " m shop submitted " << seen << '\n';
    assert(out >= 19.9f && back < 1 && seen == study);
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
    auto& pass = scene.historic;
    auto& city = game.city;
    pass.lanes = pass.workshops = false;
    game.start(argv[1]);
    assert(pass.fronts.empty());
    for (int id = Tray; id <= Rack; ++id) assert(!city.meshes.contains(id));
    game.explore(city.home);
    const auto count = city.sites.size();
    const auto houses = city.shopHouses, gates = city.apartmentGates;
    pass.lanes = pass.workshops = true;
    pass.fit(city);
    const auto released = pass.fronts;
    // The renderer can drop the G37 source vertices on first upload.
    // The variants must already contain the entire ground floor then.
    for (int id = Tray; id <= Rack; ++id)
    {
        const auto& m = city.meshes.at(id);
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.colors.size() &&
               m.verts.size() == m.normals.size());
        if (id == Tray || id == Rail)
        {
            const auto& shell = city.meshes.at(id == Tray ? LaneShutter : LaneFold);
            assert(!shell.verts.empty() && m.verts.size() > shell.verts.size());
            for (size_t k = 0; k < shell.verts.size(); ++k)
                assert((m.verts[k] - shell.verts[k]).flat().length() == 0 && m.verts[k].Y == shell.verts[k].Y);
        }
        assert(!m.tris.empty() && m.tris.size()%3 == 0);
        for (int index : m.tris) assert(size_t(index) < m.verts.size());
    }
    pass.study = true;
    pass.fit(city);
    const auto candidates = pass.fronts;
    Players nobody;
    Transport street{city, game.sim, game.population, nobody};
    std::map<std::pair<int,int>, std::array<float,2>> approaches;
    std::map<string, std::array<int, 10>> totals;
    for (const auto& [j, id] : candidates)
    {
        const auto& lot = city.sites.at(j);
        const auto& district = city.places.at(city.nearestDistrict(lot.point)).name;
        assert(area(district) != Area::Outside);
        assert(released.contains(j) == (area(district) != Area::Study));
        if (released.contains(j)) assert(released.at(j) == id);
        assert(!houses.contains(j) && !gates.contains(j) && !city.localStops.contains(j));
        const auto* road = frontage(city, lot);
        assert(road && lot.model >= 1 && lot.model <= 4);
        assert(std::any_of(candidates.begin(), candidates.end(), [&](auto pair) {
            const auto& other = city.sites.at(pair.first);
            return pair.first != j && std::abs((other.point-lot.point).dot(road->along)) < 44*Units &&
                   frontage(city, other) == road && city.nearestDistrict(other.point) == city.nearestDistrict(lot.point);
        }));
        auto& row = totals[district];
        ++row[0];
        ++row.at(id >= Tray ? id-Tray+1 : id-LaneShutter+5);
        const auto plan = city.buildings.at(j);
        assert(plan.floors && !plan.minaret() && plan.course < BuildingPlan::Construction);
        for (int level : {0,1,2})
        {
            scene.draws.clear();
            scene.drawBuilding(lot, plan, level, level ? 80 : 500, !level, j);
            const auto& shell = scene.draws.front();
            const auto& sign = scene.draws.at(1);
            assert(shell.Id == id && shell.Texture == Frontage && buildingModule(id));
            assert(sign.Id == FirstMarketSign + lot.model - 1 && sign.Texture == lot.model);
            if (id == Bench || id == Rack || id == MarketApproach)
                assert(scene.draws.at(2).Id == plan.row(level, 0));
            for (auto& draw : scene.draws)
                assert(!districtFitting(draw.Id) && !tradeWindow(draw.Id));
            const auto f = forward(lot.yaw);
            for (const auto& part : {shell, sign})
                for (auto v : city.meshes.at(part.Id).verts)
                {
                    V2 delta = (part.X*v.X + part.Y*v.Y + part.Z*v.Z).flat();
                    assert(std::abs(delta.dot(f)) <= .5001f*lot.d);
                    assert(std::abs(delta.dot(f.side())) <= .5001f*lot.w);
                }
            for (int k : {0,1})
            {
                V2 door = city.shopDoor(j,k) - lot.point;
                assert(std::abs(door.dot(f)+.5f*lot.d+.18f) < .001f);
                float x = door.dot(f.side()) * 15 / lot.w;
                assert(std::abs(x - (k ? 4.51f : -4.51f)) < 15*.19f);
                if (level) continue;
                // Stand at the visible counter, away from the centre gate.
                game.avatar.center = lot.point - f*(.5f*lot.d+.18f) + f.side()*((k ? 4.51f : -4.51f)*lot.w/15);
                game.avatar.yaw = lot.yaw;
                game.actions.prompt = {};
                game.actions.offerSite(j);
                const auto& prompt = game.actions.prompt;
                assert(prompt.kind == Target::Store && prompt.id == j && prompt.sign == k);
                assert(prompt.title == city.shopAt(j,k).name);
                const auto result = approach(street, city.shopDoor(j,k), lot);
                approaches[{j,k}] = result;
                row[8] += result[0] > .1f;
                row[9] += result[1] > .1f;
                if (released.contains(j)) assert(result[1] <= .1f);
            }
        }
    }
    assert(totals.size() == 16 && totals.at("Shankhari Bazar")[1] && totals.at("Nawabpur")[3]);
    for (bool study : {false,true})
        for (bool lanes : {false,true})
            for (bool workshops : {false,true})
            {
                pass.study = study;
                pass.lanes = lanes;
                pass.workshops = workshops;
                pass.fit(city);
                if (!lanes && !workshops)
                    for (const auto& [address, result] : approaches)
                    {
                        const auto [j,k] = address;
                        assert(approach(street, city.shopDoor(j,k), city.sites.at(j)) == result);
                    }
                size_t expected = 0;
                for (const auto& [j, id] : candidates)
                {
                    bool enabled = (id == Bench || id == Rack) ? workshops : lanes;
                    if (!enabled || (!study && !released.contains(j))) continue;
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
    std::cout << "district,mode,sites,trays,rails,benches,racks,shutters,folds,wide,centre_misses,all_seven_miss\n";
    for (const auto& [district, row] : totals)
    {
        std::cout << district << (area(district) == Area::Study ? ",study" : ",release");
        for (int n : row) std::cout << ',' << n;
        std::cout << '\n';
    }
}
