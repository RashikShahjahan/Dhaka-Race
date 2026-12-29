#include "OnlineStore.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 3);
    string phase = argv[2];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "business", argv[1]);
    auto join = [&] {
        string token;
        std::cin >> token;
        auto id = store.login(token);
        assert(!id.empty());
        store.player(id).avatar.center = city.shops.counter().point;
        return id;
    };
    auto time = [&](int minute) {
        assert(minute >= city.sim.clock);
        city.sim.clock = minute;
        clock.completed = int64_t(minute - 480) * ServerClock::TicksPerMinute;
    };
    auto act = [&](const string& id, const string& verb, const string& prefix) {
        auto lines = store.services(id, "work " + verb);
        if (lines.empty() || !lines.front().starts_with(prefix))
        {
            std::cerr << verb << " expected " << prefix << std::endl;
            for (const auto& line : lines)
                std::cerr << line << std::endl;
            assert(false);
        }
        return lines;
    };
    if (phase == "crash")
        std::_Exit(0); // Startup catch-up just committed payroll. No logout/checkpoint.
    auto owner = join(), worker = join(), buyer = join();
    if (phase == "lunch")
    {
        // Use the real Banasree supply road on the first wet noon.
        const auto& road = city.city.streets.at(city.city.suppliers.at(city.shops.teaDistrict).street);
        int lunch = 720;
        while (lunch < 365 * 1440 && !road.flooded(weatherAt(lunch)))
            lunch += 1440;
        assert(lunch < 365 * 1440);
        time(lunch - 10);
        act(owner, "lease 500", "Leased");
        act(worker, "lease 500", "Only");
        act(owner, "price 900000000000", "Check");
        act(owner, "price 25", "Milk tea");
        act(worker, "price 10", "Only");
        act(owner, "order", "Ordered");
        act(owner, "order", "Check van");
        act(owner, "hire", "On duty");
        act(owner, "till 59", "Check wallet");
        act(worker, "statement", "Only");
        store.logout(owner);
        act(buyer, "buy 20", "Check");
        act(buyer, "buy 25", "Milk tea");
        assert(store.player(buyer).household.bag.size() == 1);
        store.logout(buyer);
        store.logout(worker);
        assert(city.roster().empty());
        time(lunch);
        store.advanceBusiness();
        store.advanceBusiness();
        time(lunch + 350);
        store.checkpoint(); // City reaches payday, then the payroll write fails.
        try
        {
            store.advanceBusiness();
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            std::cout << "Banasree noon " << lunch << " flooded, payroll interrupted" << std::endl;
        }
        return 0;
    }
    if (phase == "staff")
    {
        const auto statement = act(owner, "statement", "Day");
        assert(statement.front().ends_with("Cash profit Tk 1"));
        assert(statement[1] == "Sales 325 - packs 184 - lease 80 - wages 60");
        assert(statement[2] == "Owner transfers 500   /   Till change 501");
        for (const auto& line : statement)
            std::cout << line << std::endl;
        act(owner, "till 50", "Till");
        act(owner, "hire", "Need");
        act(owner, "order", "Check van");
        act(owner, "till 100", "Till");
        act(owner, "hire " + to_string(store.player(worker).actorId), "Offer");
        act(buyer, "accept", "Only");
        act(worker, "accept", "On duty");
        act(owner, "hire", "Need");
        store.logout(owner);
        store.crowdSale(city.sim.clock);
        store.crowdSale(city.sim.clock);
        for (int i = 0; i < 60; ++i)
        {
            time(city.sim.clock + 1);
            store.advanceBusiness();
        }
        assert(store.player(worker).household.budget.funds == 2560);
        std::_Exit(0); // Payroll acknowledged in memory, before any more writes.
    }
    assert(phase == "verify");
    assert(store.player(worker).household.budget.funds == 2560);
    assert(store.player(buyer).household.budget.funds == 2475);
    assert(store.player(buyer).household.bag.front() == city.shops.teaItem());
    assert(act(worker, "pay", "Last").at(1).ends_with("60 min   Tk 60"));
    act(owner, "hire " + to_string(store.player(worker).actorId), "Offer");
    act(worker, "accept", "On duty");
    for (int i = 0; i < 4; ++i)
        act(buyer, "buy 25", "Milk tea");
    act(buyer, "buy 25", "Check");
    assert(store.player(buyer).household.bag.size() == 5);
    time(city.sim.clock + 1);
    store.advanceBusiness();
    store.logout(worker);
    time(city.sim.clock + 1);
    store.advanceBusiness();
    time(city.sim.clock + 7 * 1440);
    store.advanceBusiness();
    act(owner, "hire", "Closed");
    act(owner, "renew 80", "Renewed");
    act(owner, "renew 80", "Type");
}
