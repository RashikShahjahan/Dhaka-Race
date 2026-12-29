#include "OnlineStore.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

static string ticket()
{
    string result;
    std::cin >> result;
    assert(result.size() == 64);
    return result;
}

int main(int argc, char** argv)
{
    assert(argc == 7);
    const string mode = argv[1], data = argv[2], a = argv[3], b = argv[4];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "m3-native", data);
    const string order(32, '1'), second(32, '2');
    auto verify = [&](const string& id, const string& name, const string& home, int design, int funds, int count)
    {
        const auto& actor = store.player(id);
        const auto& h = actor.household;
        const auto& place = city.city.places.at(h.profile.district);
        assert(h.profile.name == name && h.looks[0].design == design);
        assert(place.name == home && (actor.avatar.center - place.spawn).length() == 0);
        assert(h.budget.funds == funds && int(h.bag.size()) == count);
        for (int item : h.bag)
            assert(city.city.catalog.at(item).id == "milk-tea");
        std::cout << name << " at " << home << " index " << h.profile.district << ", Tk " << funds
                  << ", bag " << count << std::endl;
    };
    auto orderHere = [&](const string& key)
    {
        auto& avatar = store.player(a).avatar;
        auto spawn = avatar.center;
        avatar.center = city.shops.counter().point;
        try
        {
            auto result = store.buyTea(a, key);
            avatar.center = spawn;
            return result;
        }
        catch (...)
        {
            avatar.center = spawn;
            throw;
        }
    };
    if (mode == "first")
    {
        bool locked = false;
        try
        {
            CitySimulation duplicate;
            ServerClock other;
            OnlineStore conflict(duplicate, other, "m3-native", data);
        }
        catch (const std::runtime_error& e)
        {
            locked = string(e.what()) == "World already running";
        }
        assert(locked);
        assert(store.login("malformed").empty());
        assert(store.login(string(64, '0')).empty());
        assert(store.login(ticket()).empty()); // expired
        assert(store.login(ticket()).empty()); // other world
        assert(city.roster().empty());
        auto used = ticket();
        assert(store.login(used) == a);
        assert(store.login(ticket()).empty()); // fresh ticket for occupied character
        assert(store.login(ticket()) == b && city.roster().size() == 2);
        assert(store.buyTea(a, order).id.empty());
        auto receipt = orderHere(order);
        assert(!receipt.id.empty() && receipt.balance == 2480 && receipt.price == 20);
        const float food = store.player(a).household.family[0].food;
        for (int n = 0; n < ServerClock::TicksPerMinute; ++n)
            clock.update(ServerClock::Step, [&](float minutes) { city.advance(minutes); });
        assert(store.player(a).household.family[0].food < food);
        auto replay = store.buyTea(a, order);
        assert(replay.id == receipt.id && replay.tick == receipt.tick && replay.balance == 2480);
        verify(a, "Nadia", "Banasree", 7, 2480, 1);
        verify(b, "Karim", "Adabar", 10, 2500, 0);
        store.logout(b);
        store.logout(a);
        assert(store.login(used).empty() && city.roster().empty());
        assert(store.login(ticket()) == a);
        assert(orderHere(second).balance == 2460);
        // Drop the process before any logout, checkpoint or destructor.
        std::_Exit(0);
    }
    else if (mode == "recover")
    {
        assert(store.login(ticket()) == a && city.shops.cups() == 3);
        assert(store.buyTea(a, second).balance == 2460 && city.shops.cups() == 3);
        auto& h = store.player(a).household;
        h.bag.resize(Household::Capacity, city.shops.teaItem());
        assert(orderHere(string(32, '4')).id.empty() && city.shops.cups() == 3);
        h.bag.resize(2);
        h.budget.funds = 19;
        assert(orderHere(string(32, '5')).id.empty() && city.shops.cups() == 3);
        h.budget.funds = 2460;
        store.logout(a);
    }
    else if (mode == "resume")
    {
        assert(city.completedDays == 1 && city.sim.clock >= 1440 && city.population.scheduleMinute == city.sim.clock);
        assert(store.login(ticket()) == b && store.login(ticket()) == a);
        assert(!city.sim.openNow() && orderHere(string(32, '6')).id.empty());
        assert(store.buyTea(a, order).balance == 2480 && city.shops.cups() == 5);
        verify(b, "Karim", "Adabar", 10, 2500, 0);
        verify(a, "Nadia", "Banasree", 7, 2460, 2);
        assert(store.player(a).household.profile.district != std::stoi(argv[5]));
        assert(store.player(b).household.profile.district != std::stoi(argv[6]));
        assert(std::abs(store.player(a).household.family[0].food - 61.9f) < .001f);
        std::cout << "M3 ownership, single occupancy, downtime, reordered addresses and replay passed\n";
    }
    else
    {
        assert(mode == "failure" && store.login(ticket()) == a);
        bool failed = false;
        try
        {
            orderHere(string(32, '3'));
        }
        catch (const std::runtime_error&)
        {
            failed = true;
        }
        assert(failed && city.shops.cups() == 5);
        verify(a, "Nadia", "Banasree", 7, 2460, 2);
    }
}
