#include "Banasree.h"
#include "BoundaryRoutes.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

// Compare the same objects on adjacent ticks. Ignore changes of tree and
// roof detail level. Do not count a new passer as a costume change.
struct Sample
{
    using Point = std::pair<float, float>;
    std::map<Point, int> trees;
    std::map<Point, std::pair<int, float>> roofs;
    std::map<ActorKey, std::array<unsigned, 4>> cast;

    static unsigned colour(Tint t)
    {
        return (unsigned(t.R) << 24) | (t.G << 16) | (t.B << 8) | t.A;
    }

    explicit Sample(const Scene& scene)
    {
        for (const auto& d : scene.draws)
        {
            Point key{d.Origin.X, d.Origin.Z};
            if (d.character && d.actorKey.first != Role::Player)
                cast[d.actorKey] = {unsigned(d.Id), colour(d.Cloth), colour(d.Trim), d.castAge};
            else if (d.Id >= 861 && d.Id < 881)
                roofs[key] = {(d.Id - 861) % 10, d.Origin.Y};
            else if (streetModel(d.Id) == 17 || streetModel(d.Id) == 18)
            {
                int kind = streetModel(d.Id);
                for (int id : TreeMeshes)
                    if (d.Id >= id && d.Id < id + 3) kind = id;
                trees[key] = kind;
            }
        }
    }
};

template<class T>
static bool compare(const T& before, const T& after)
{
    int common = 0, changed = 0;
    for (auto& [key, value] : before)
        if (auto it = after.find(key); it != after.end())
        {
            ++common;
            changed += it->second != value;
        }
    std::cout << ',' << before.size() << ',' << after.size() << ',' << common << ',' << changed;
    return common > 0 && !changed;
}

static bool cross(Game& game, const Boundary::Route& route, bool reverse, bool driving, bool rain)
{
    StreetReplay replay;
    replay.begin(game, rain ? "rain" : "day");
    auto& city = game.city;
    auto& road = city.streets.at(route.link);
    float start = driving ? route.driveStart : route.walkStart;
    float end = driving ? route.driveEnd : route.walkEnd;
    if (reverse) std::swap(start, end);
    auto origin = route.point(road, start, driving);
    auto target = route.point(road, end, driving);
    auto axis = road.along * (reverse ? -1.f : 1.f);
    int first = city.nearestDistrict(origin), last = city.nearestDistrict(target);
    assert(first != last && city.places[first].name == (reverse ? route.last : route.first));
    assert(city.places[last].name == (reverse ? route.first : route.last));
    game.explore(first);
    game.avatar.center = origin;
    game.avatar.yaw = axis.yaw();
    game.avatar.shoulder = reverse ? -1 : 1;
    auto& car = game.player.sedan;
    if (driving)
    {
        // As in G57, isolate the road and parked footprints from moving queues.
        game.avatar.driving = true;
        game.avatar.zoom = 1.55f;
        game.scene.screen = {1440, 900};
        game.transport.buses.clear();
        game.transport.traffic.clear();
        car = {};
        car.model = 38;
        car.dir = axis;
        car.pos = origin;
        replay.leg = StreetReplay::Drive;
    }
    Request input{1440, 900};
    input.Dt = .05f;
    input.Vertical = 1;
    V2 point = origin;
    struct Change
    {
        int from, to, tick;
        float distance;
        Sample before, after;
    };
    vector<Change> changes;
    int step = 0, current = first, off = 0;
    Sample previous(game.scene);
    while ((target - point).dot(axis) > 0 && step < 240)
    {
        ++step;
        if (driving)
        {
            game.player.drive(input);
            game.scene.drawWorld();
            replay.camera(game);
        }
        else
        {
            game.avatar.yaw = axis.yaw();
            game.tick(input);
        }
        assert((game.sim.weather.rain > .7f) == rain);
        point = driving ? car.pos : game.avatar.center;
        auto height = city.streetHeight(point);
        off += driving ? !isAsphalt(height) : height != PavingHeight;
        int district = city.nearestDistrict(point);
        Sample sample(game.scene);
        if (district != current)
        {
            float distance = (point - road.start).dot(road.along) / Units;
            changes.push_back({current, district, step, distance, std::move(previous), sample});
            current = district;
        }
        previous = std::move(sample);
    }
    // The lane on 127401 clips Agargaon. The pavement goes directly
    // between Nabisco and Kafrul. Require the full sequence both ways.
    bool via = route.link == 127401 && driving;
    float error = (point - target).length() / Units;
    bool clear = !off && error < 1 && current == last && changes.size() == (via ? 2u : 1u);
    if (clear && via) clear = city.places[changes.front().to].name == "Agargaon";
    if (changes.empty()) std::cerr << "No crossing on " << route.link << '\n';
    for (const auto& change : changes)
    {
        std::cout << route.link << ',' << city.places[change.from].name << ',' << city.places[change.to].name
                  << ',' << driving << ',' << rain << ',' << start << ',' << end << ',' << step
                  << ',' << change.tick << ',' << change.distance << ',' << error << ',' << off;
        clear &= change.tick > 1;
        clear &= compare(change.before.trees, change.after.trees);
        clear &= compare(change.before.roofs, change.after.roofs);
        clear &= compare(change.before.cast, change.after.cast);
        std::cout << ',' << clear << std::endl;
    }
    return clear;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    game.start(argv[1]);
    std::cout << "link,from,to,drive,rain,start_m,end_m,steps,cross_step,cross_m,error_m,off_surface"
                 ",trees_before,trees_after,trees_common,trees_changed,roofs_before,roofs_after,roofs_common,roofs_changed"
                 ",cast_before,cast_after,cast_common,cast_changed,pass\n";
    bool ok = true;
    for (auto& route : Boundary::routes)
        for (bool driving : {false, true})
            for (bool rain : {false, true})
                for (bool reverse : {false, true})
                    ok &= cross(game, route, reverse, driving, rain);
    return ok ? 0 : 1;
}
