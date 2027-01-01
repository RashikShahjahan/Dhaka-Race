#include "Banasree.h"
#include "ShopActivity.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

static void fit(const City& city)
{
    int shops = 0, gaps = 0, resting = 0, windows = 0, counters = 0;
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const Site& s = city.sites[j];
        if (!s.awning() || !(s.shopSeed() % 4))
            continue;
        ++shops;
        if (ShopActivity::quiet(s))
        {
            ++gaps;
            continue;
        }
        V2 p;
        if (s.shopSeed() % 3 != 1 || !ShopActivity::shade(city, j, p))
            continue;
        ++resting;
        V2 f = forward(s.yaw);
        assert(!city.apartmentGates.count(j) && !city.localStops.count(j));
        assert(s.shelters(p, f) && s.shelters(s.shopSpot(), f));
        assert((p - s.shopSpot()).length() >= .24f);
        for (V2 point : {s.shopSpot(), p})
        {
            assert(city.streetHeight(point) == PavingHeight);
            for (size_t k = 0; k < city.stores[s.model].size(); ++k)
                assert(std::abs((point - city.shopDoor(j, int(k))).dot(f.side())) >= .18f);
        }
    }
    for (const auto& [id, stops] : city.localStops)
        for (const auto& stop : stops)
        {
            counters += stop.staffed && !stop.tea;
            if (!ShopActivity::window(city, id, stop))
                continue;
            ++windows;
            assert(stop.staffed && !stop.tea);
            V2 along = forward(city.sites[id].yaw).side();
            for (int i = 0; i <= 140; ++i)
            {
                V2 p = stop.buyer + along * ShopActivity::visit(i * .05f).distance;
                assert(city.streetHeight(p) == PavingHeight && (p - stop.seller).length() > .21f);
            }
        }
    assert(gaps && gaps < shops && resting && windows && windows < counters);
    std::cout << shops << " ordinary candidates, " << gaps << " quiet, " << resting << " shaded pairs, "
              << windows << " window walks at " << counters << " staffed meal counters" << std::endl;
}

static void transaction(Game& g, int minute)
{
    g.explore(g.city.home);
    g.sim.clock = minute;
    g.sim.weather = weatherAt(minute);
    g.sim.speed = 1;
    g.sim.fraction = 0;
    g.population.planDay();
    g.population.updatePeople();
    auto& scene = g.scene;
    constexpr int district = 134;
    assert(g.city.places[district].name == "Dasherkandi");
    const int id = g.city.guideDoor({district, false}).id;
    const auto* counter = g.shops.busyStop(id, g.sim);
    assert(counter && ShopActivity::window(g.city, id, *counter));
    V2 f = forward(g.city.sites[id].yaw);
    g.avatar.center = counter->handoff - f * 1.1f;
    g.avatar.yaw = f.yaw();
    g.avatar.zoom = .4f;
    const ActorKey seller{Role::Shop, 2 * id}, buyer{Role::Shop, 2 * id + 1};
    const auto stock = g.shops.sold;
    int contacts = 0, pauses = 0, departures = 0, approaches = 0;
    Footwork previous{};
    scene.seconds = 17.15f - id % 11;
    Request input{1440, 900};
    input.Dt = .05f;
    for (int frame = 0; frame < 144; ++frame)
    {
        g.tick(input);
        const auto& a = scene.animations.at(buyer);
        const auto& b = scene.animations.at(seller);
        float beat = handoffBeat(scene.seconds, id);
        float distance = (a.origin.flat() - counter->buyer).length();
        assert((b.origin.flat() - counter->seller).length() < .001f);
        assert(a.bag && !b.bag);
        if (a.clip != Clip::Walk)
        {
            assert(a.footing.active);
            for (int side : {0, 1})
                if (previous.active && !previous.feet[side].airborne && !a.footing.feet[side].airborne)
                    assert((a.footing.feet[side].point - previous.feet[side].point).length() == 0);
        }
        previous = a.footing;
        int bags = 0, boxes = 0;
        for (const Draw& d : scene.draws)
        {
            bags += d.Id == GroceryBag && d.actorKey == buyer;
            boxes += d.Id == FoodBox && d.actorKey == seller;
        }
        assert(bags == 1 && boxes == (Serving::visible(beat) > 0));
        if (beat >= Serving::Meet && beat <= Serving::Release)
        {
            assert(a.reach == 1 && b.reach == 1 && boxes && distance < .001f);
            ++contacts;
        }
        if (a.clip == Clip::Walk)
        {
            assert(!boxes && beat >= 2.4f && beat < 6.65f);
            if (beat < 4)
            {
                assert(std::abs(distance - .45f * (beat - 2.4f) / 1.55f) < .001f);
                ++departures;
            }
            else
            {
                assert(std::abs(distance - .45f * (6.65f - beat) / 1.55f) < .001f);
                ++approaches;
            }
        }
        else if (a.clip == Clip::Browse)
        {
            assert(std::abs(distance - .45f) < .001f);
            ++pauses;
        }
        else
            assert(a.clip == Clip::StandTalk && distance < .001f);
    }
    const auto paused = scene.animations.at(buyer);
    float now = scene.seconds;
    g.sim.speed = 0;
    for (int i = 0; i < 5; ++i)
    {
        g.tick(input);
        const auto& frozen = scene.animations.at(buyer);
        assert(scene.seconds == now && frozen.phase == paused.phase && frozen.yaw == paused.yaw);
        assert((frozen.origin.flat() - paused.origin.flat()).length() == 0);
    }
    g.sim.speed = 1;
    g.tick(input);
    assert((scene.animations.at(buyer).origin.flat() - paused.origin.flat()).length() > .01f);
    assert(contacts >= 6 && pauses >= 22 && departures >= 30 && approaches >= 30);
    assert(g.shops.sold == stock && g.sim.clock == minute);
    std::cout << minute << " shared grips " << contacts << ", browse " << pauses << ", approach " << approaches
              << ", departure " << departures << std::endl;
}

static void waiting(Game& g)
{
    g.explore(g.city.home);
    auto& scene = g.scene;
    scene.fitStops();
    assert(!scene.stopGroups.empty());
    const auto& pair = scene.stopGroups.front();
    const int index = int(scene.streetGroups.size());
    g.avatar.center = pair.centre + pair.along * 1.1f;
    g.sim.clock = 480;
    g.sim.weather = {};
    scene.animationDt = .05f;
    V2 feet[2]{};
    float yaw[2]{}, scan[2]{};
    for (int frame = 0; frame < 140; ++frame)
    {
        scene.seconds = frame * .05f;
        scene.draws.clear();
        vector<V2> occupied;
        vector<PavementObstacle> obstacles;
        scene.drawGroup(index, occupied, obstacles, 2);
        assert(occupied.size() == 2);
        for (int i : {0, 1})
        {
            const auto& a = scene.animations.at({Role::StreetLife, 2 * index + i});
            if (!frame)
            {
                feet[i] = a.origin.flat();
                yaw[i] = a.yaw;
            }
            assert(a.clip == Clip::Idle && a.yaw == yaw[i] && (feet[i] - a.origin.flat()).length() == 0);
            scan[i] = std::max(scan[i], std::abs(a.headYaw));
        }
    }
    assert(scan[0] > .3f && scan[1] > .2f);
    std::cout << "Stop head turns with fixed feet " << scan[0] << " and " << scan[1] << " radians\n";
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game g;
    g.start(argv[1]);
    StreetReplay replay;
    replay.begin(g, "day");
    fit(g.city);
    transaction(g, 805);
    transaction(g, 51205);
    waiting(g);
}
