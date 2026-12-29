#include "ServerClock.h"
#include "Simulation.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 2);
    CitySimulation world;
    world.sim.clock = 1439;
    world.start(argv[1]);
    assert(world.roster().empty() && !world.population.people.empty());
    auto schedule = [&]()
    {
        vector<int> result;
        for (const auto& person : world.population.people)
            result.push_back(person.wake);
        return result;
    };
    auto yesterday = schedule();
    auto& route = world.city.suppliers[world.city.nearestDistrict(world.city.places[world.city.home].spawn)];
    world.shops.sold[{route.kitchen.id, route.kitchen.sign, route.meal}] = 1;
    ServerClock clock;
    auto advance = [&](float minutes)
    {
        assert(minutes == 1.f / ServerClock::TicksPerMinute);
        world.advance(minutes);
    };
    // One delayed frame, followed by normal frames. Keep all the elapsed time.
    clock.update(1, advance);
    assert(clock.completed == 8 && clock.pending == .5);
    clock.update(0, advance);
    assert(clock.completed == 16 && clock.pending == 0);
    for (int frame = 0; frame < 223; ++frame)
        clock.update(ServerClock::Step / 2, advance);
    assert(clock.completed == 127 && world.sim.clock == 1439 && !world.shops.sold.empty());
    clock.update(ServerClock::Step / 2, advance);
    assert(clock.completed == 128 && world.sim.clock == 1440 && world.sim.fraction == 0);
    assert(world.completedDays == 1 && world.shops.sold.empty() && yesterday != schedule());
    assert(world.population.scheduleMinute == 1440 && world.roster().empty());

    auto people = world.population.people.data();
    {
        PlayerState connection(world);
        assert(world.roster().size() == 1);
        clock.update(.25, advance);
    }
    clock.update(.25, advance);
    assert(clock.completed == 136 && world.sim.fraction == .0625f && world.roster().empty());
    assert(world.completedDays == 1 && world.population.people.data() == people);
    std::cout << "M2 passed fixed steps, stall recovery, unattended midnight and connection lifetime\n";
}
