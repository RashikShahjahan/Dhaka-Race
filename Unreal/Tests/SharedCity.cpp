#include "Life.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace Dhaka;

static int district(const City& city, const string& name)
{
    auto it = std::find_if(city.places.begin(), city.places.end(), [&](const Place& place)
                           { return place.name == name && place.kind == "district"; });
    assert(it != city.places.end());
    return int(it - city.places.begin());
}

static void checkTraffic(const CitySimulation& world, V2 location)
{
    std::set<int> drivers;
    bool found = false;
    for (const auto& car : world.transport.traffic)
    {
        assert(drivers.insert(car.route).second);
        found |= (car.pos - location).length() < 48;
    }
    assert(found);
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    CitySimulation world;
    world.start(argv[1]);
    auto& clock = world.sim;
    auto& transit = world.transport;
    assert(world.roster().empty() && !world.population.people.empty());
    assert(!transit.buses.empty() && transit.buses.front().publicLine);
    auto start = transit.buses.front().distance;
    world.advance(2);
    assert(clock.clock == 482 && transit.buses.front().distance != start);
    assert(world.population.scheduleMinute == 482 && world.shops.supply.size() == world.city.suppliers.size());

    int banasree = district(world.city, "Banasree");
    int gulshan = district(world.city, "Gulshan");
    PlayerId departed = 0;
    {
        Game a(world);
        a.explore(banasree);
        auto& home = a.household;
        home.profile.district = banasree;
        float food = home.family[0].food;
        world.advance(.5f);
        assert(world.roster().size() == 1 && clock.fraction == .5f);
        checkTraffic(world, a.avatar.location());
        {
            Game b(world);
            b.explore(banasree);
            b.household.profile.district = gulshan;
            departed = b.player.actorId;
            assert(world.roster().size() == 2 && departed != a.player.actorId);
            assert(&a.city == &b.city && &a.population.people == &b.population.people && &a.shops == &b.shops);
            assert(&a.household.supply == &b.household.supply && &a.household != &b.household);
            assert(!a.save() && !b.restore());
            world.advance(.5f);
            assert(clock.clock == 483 && clock.fraction == 0);
            assert(std::abs(home.family[0].food - (food - .1f)) < .001f);
            checkTraffic(world, b.avatar.location());

            // Two independently rendered views must see the same road on their first frame.
            Request frame{1280, 720};
            frame.Dt = .1f;
            a.tick(frame);
            b.tick(frame);
            auto road = [](const Game& g)
            {
                for (const auto& draw : g.scene.draws)
                    if (draw.Id >= 1000 && draw.Id < g.city.nextRoad)
                        return draw.Id;
                return -1;
            };
            assert(road(a) >= 1000 && road(a) == road(b));
            assert(clock.clock == 483 && clock.fraction == 0);

            auto item = std::find_if(a.city.catalog.begin(), a.city.catalog.end(),
                                     [](const Item& value) { return value.category == "apparel"; });
            assert(item != a.city.catalog.end());
            int shirt = int(item - a.city.catalog.begin());
            home.bag = {shirt};
            b.household.bag = {shirt};
            V2 before = b.avatar.center;
            b.avatar.velocity = {.5f, .25f};
            b.menus.waypointName = "Gulshan";
            a.event({1280, 720, 1, 15});
            assert(a.menus.panel == Panel::Bag && a.actions.menu.actions.front().verb == Verb::Wear);
            a.actions.choose(0);
            assert(home.outfit[0] == shirt && home.bag.empty() && !a.player.wear(0));
            assert(b.household.outfit[0] == -1 && b.household.bag == vector<int>{shirt});
            a.menus.open(Panel::None);
            V2 feet = a.avatar.location();
            a.cityView();
            a.event({1280, 720, 1, 13});
            a.tick(frame);
            assert(a.avatar.previewing && (a.avatar.location() - feet).length() == 0);
            assert((before - b.avatar.center).length() == 0 && b.avatar.velocity.X == .5f);
            assert(b.menus.panel == Panel::None && b.menus.waypointName == "Gulshan");
            assert(clock.speed == 1 && clock.clock == 483 && clock.fraction == 0);
            frame.Vertical = 1;
            b.tick(frame);
            assert(b.avatar.walking && (before - b.avatar.center).length() > 0);
            assert(a.avatar.previewing && (a.avatar.location() - feet).length() == 0);

            // Moving the second player away must keep both streets active, even with the map open.
            b.explore(gulshan);
            world.advance(.125f);
            checkTraffic(world, feet);
            checkTraffic(world, b.avatar.location());
            auto trafficCount = transit.traffic.size();
            auto residentCount = world.population.nearby.size();
            a.skipMinutes(20, 0, 20);
            assert(clock.clock == 483 && clock.fraction == .125f);
            assert(transit.traffic.size() == trafficCount && world.population.nearby.size() == residentCount);
            const auto& door = a.city.guideDoor({banasree, true});
            int tea = a.city.suppliers[banasree].drink;
            int stock = a.shops.remainingStock(door, tea);
            a.player.recordPurchase(0, door, tea, 0);
            assert(b.shops.remainingStock(door, tea) == stock - 1 && b.player.customers.empty());
            a.player.greetResident(0);
            assert(!a.player.met.empty() && b.player.met.empty());
            a.player.dinner.guest = 0;
            assert(b.player.dinnerTime(0, b.avatar.center) == -1);
            a.player.dinner = {};
            a.avatar.riding = b.avatar.riding = a.avatar.bus = b.avatar.bus = 0;
            assert(transit.passengers(0) == 2);
            a.avatar.riding = b.avatar.riding = a.avatar.bus = b.avatar.bus = -1;

            // A private bus pays only its owner. Another player's line selection cannot retire it.
            a.player.preview = a.city.path(a.city.closest(feet * (1 / Units)),
                                           a.city.closest(b.avatar.center * (1 / Units)));
            assert(!a.player.preview.nodes.empty() && a.player.preview.length() > 300);
            home.budget.funds = a.player.launchFee() + 500;
            assert(a.player.launch());
            b.player.line = a.player.line;
            b.player.retire();
            assert(a.player.ownedLines() == 1 && b.player.ownedLines() == 0);
            auto& bus = transit.buses.back();
            bus.milliTaka = 1000;
            transit.arrive(bus);
            assert(home.budget.funds == 501 && b.household.budget.funds == 2500);
            a.player.retire();
            assert(transit.buses.size() == 1 && b.player.line == 0);
        }
        assert(!world.roster().contains(departed) && world.roster().size() == 1);
        world.advance(.875f);
        assert(clock.clock == 484 && clock.fraction == 0);
    }
    assert(world.roster().empty());
    world.advance(1);
    assert(clock.clock == 485 && transit.traffic.empty() && world.population.nearby.empty());
    // A player may also participate with no Game, camera or UI attached.
    {
        PlayerState actor(world);
        assert(actor.actorId > departed && actor.household.solo());
        actor.household.bag = {world.city.suppliers[banasree].drink};
        assert(!actor.wear(0) && actor.household.bag.size() == 1);
        world.advance(1);
        assert(clock.clock == 486);
    }
    assert(world.roster().empty());
    clock.clock = 1439;
    world.advance(1);
    assert(clock.clock == 1440 && world.shops.sold.empty() && world.population.scheduleMinute == 1440);
    std::cout << "M1 passed: 0/1/2/1/0 players, private controls and belongings, shared streets, stock and midnight\n";
}
