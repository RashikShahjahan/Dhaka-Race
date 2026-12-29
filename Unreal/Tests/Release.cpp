#include "OnlineStore.h"
#include "RequestBudget.h"
#include <cassert>
#include <iostream>
#include <cstdlib>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 3);
    RequestBudget budget(10);
    for (int i = 0; i < 10; ++i)
        assert(budget.take(1));
    assert(!budget.take(1) && !budget.take(1.05) && budget.take(1.11));
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "pilot", argv[1]);
    string phase = argv[2];
    auto join = [&] {
        string token;
        assert(std::cin >> token);
        return store.login(token);
    };
    if (phase == "closed")
    {
        assert(join().empty() && city.roster().empty());
        return 0;
    }
    if (phase == "start" || phase == "resume")
        assert(join().empty()); // uninvited or superseded ticket
    auto a = join();
    assert(!a.empty() && store.mode == "invited" && store.capacity == 2);
    auto& host = store.player(a);
    host.avatar.center = city.shops.counter().point;
    const string order(32, 'a');
    if (phase == "recovery")
    {
        std::cout << "Signed in" << std::endl;
        string signal;
        assert(std::cin >> signal && signal == "rotate");
        store.refreshRelease();
        assert(store.revoked(a) && store.services(a, "work").front() == "Unavailable");
        store.logout(a);
        assert(join() == a && !store.revoked(a));
        store.logout(a);
        return 0;
    }
    if (phase == "sale")
    {
        // Python holds the till lock, then kills this process after wallet
        // and inventory writes but before the sale can commit.
        store.buyTea(a, string(32, 'b'));
        return 1;
    }
    if (phase == "after")
    {
        assert(host.household.budget.funds == 1980 && host.household.bag.size() == 1);
        assert(store.buyTea(a, order).balance == 2480);
        assert(store.buyTea(a, string(32, 'b')).balance == 1960);
        std::_Exit(0); // Lose the new acknowledgement after COMMIT.
    }
    auto b = join();
    assert(!b.empty());
    store.player(b).avatar.center = host.avatar.center;
    auto command = [&](const string& id, const string& text, const string& expected) {
        auto response = store.services(id, text);
        for (const auto& row : response)
            if (row.find(expected) != string::npos)
                return;
        std::cerr << text << " expected " << expected << std::endl;
        for (const auto& row : response)
            std::cerr << row << std::endl;
        std::abort();
    };
    if (phase == "start")
    {
        assert(join().empty()); // third invited player
        command(a, "status", "Pilot desk");
        command(a, "cash 9999", "Type a service");
        assert(host.household.budget.funds == 2500);
        assert(store.buyTea(a, order).balance == 2480);
        command(a, "work lease 500", "Leased");
        command(a, "work hire", "On duty");
        command(a, "social add " + to_string(store.player(b).actorId), "Added");
        command(b, "social add " + to_string(host.actorId), "Added");
        host.avatar.center = Housing::entrance();
        assert(store.homeAction(a, Housing::Claim, 1).starts_with("Leased"));
        assert(store.homeAction(b, Housing::Enter, 1) == "Entry denied");
        assert(store.ride(a, Transit::Drive, Transit::Lake).size() && store.travel(a).mine);
        store.logout(b);
        store.logout(a);
        return 0;
    }
    assert(store.homes(a).owned == 1 && store.travel(a).mine);
    command(a, "work", "On duty");
    command(a, "social friends", "Karim");
    assert(store.buyTea(a, order).balance == 2480);
    const bool rollback = phase == "rollback";
    if (!rollback)
        assert(store.buyTea(a, string(32, 'b')).balance == 1960);
    assert(host.household.bag.size() == (rollback ? 1u : 2u));
    assert(host.household.budget.funds == (rollback ? 1980 : 1960));
    store.logout(b);
    store.logout(a);
}
