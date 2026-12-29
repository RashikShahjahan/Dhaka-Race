#include "OnlineStore.h"
#include "Walking.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;
namespace Flat = Dhaka::Housing;

int main(int argc, char** argv)
{
    assert(argc == 3);
    CitySimulation city;
    ServerClock time;
    OnlineStore store(city, time, "homes", argv[1]);
    auto login = [&] {
        string token;
        std::cin >> token;
        auto id = store.login(token);
        assert(!id.empty() && !store.room(id));
        store.player(id).avatar.center = Flat::entrance();
        return id;
    };
    const auto a = login(), b = login(), c = login();
    auto& host = store.player(a);
    auto& guest = store.player(b);
    auto& bag = host.household.bag;
    auto& wallet = host.household.budget.funds;
    auto act = [&](const string& who, Flat::Action action, int target = 0) {
        return store.homeAction(who, action, 1, target);
    };
    const string phase = argv[2];
    if (phase == "start")
    {
        host.avatar.center = city.shops.counter().point;
        act(a, Flat::Claim);
        assert(!store.homes(a).owned);
        assert(store.buyTea(a, string(32, '5')).balance == 2480);
        host.avatar.center = Flat::entrance();
        act(a, Flat::Claim);
        act(b, Flat::Claim);
        store.homeAction(a, Flat::Claim, 2);
        assert(store.homes(a).owned == 1 && store.homes(a).access[1] == Flat::Vacant && !store.homes(b).owned);
        assert(act(b, Flat::Enter) == "Entry denied");
        guest.avatar.center = city.shops.counter().point;
        act(a, Flat::Invite, guest.actorId);
        assert(store.homes(a).keys.empty());
        guest.avatar.center = Flat::entrance();
        act(a, Flat::AllowDecor, guest.actorId);
        act(a, Flat::Invite, guest.actorId);
        act(a, Flat::AllowDecor, store.player(c).actorId);
        assert(store.homes(a).keys.size() == 2 && store.homes(b).access[0] == Flat::Visit);
        act(a, Flat::Enter);
        act(b, Flat::Enter);
        assert(host.avatar.inside && guest.avatar.inside && !host.outdoors());
        assert(StreetFrame::around(host).traffic.empty());
        WalkSession walk{guest};
        for (int i = 1; i < 100; ++i)
        {
            assert(walk.submit(WalkInput::make(i, {1, 0}, false, true, false)));
            walk.step();
            assert(guest.avatar.home.clear(guest.avatar.home.pos.X, guest.avatar.home.pos.Z));
        }
        assert(walk.snapshot().position.X > 4 && walk.snapshot().position.X <= 4.25f);
        assert(walk.greet(0) == "Unavailable");
        assert(act(b, Flat::Rug) == "Decorating permission required");
        act(a, Flat::StoreTea);
        assert(bag.empty() && store.homes(a).pantry == 1);
        assert(act(b, Flat::TakeTea) == "Private pantry" && guest.household.bag.empty());
        assert(store.homes(b).keys.empty() && !store.homes(b).pantry);
        act(c, Flat::Enter);
        act(c, Flat::Paint);
        act(c, Flat::Rug);
        assert(store.decor(1) == 5 && act(c, Flat::TakeTea) == "Private pantry");
        for (const auto& key : store.homes(a).keys)
            if (!key.decorate)
                act(a, Flat::Revoke, key.id);
        assert(!guest.avatar.inside && !store.room(b) && store.room(c) == 1);
        assert(act(b, Flat::Enter) == "Entry denied");
        assert(!store.homes(a).due);
    }
    else if (phase == "grace")
    {
        assert(store.homes(a).days == 2 && !store.homes(a).due);
        assert(wallet == 2480 && store.homes(a).pantry == 1);
        city.sim.clock = 4319;
        city.minute();
        assert(wallet == 2480 && !host.household.budget.overdue);
        return 0; // Do not save the artificial midnight.
    }
    else if (phase == "reject_payment" || phase == "reject_transfer")
    {
        // The fixture rejects the final write after the debit or pantry removal.
        act(a, Flat::Enter);
        bool failed = false;
        try
        {
            if (phase == "reject_payment")
                act(a, Flat::Pay, store.homes(a).due);
            else
                act(a, Flat::TakeTea);
        }
        catch (const std::runtime_error&)
        {
            failed = true;
        }
        assert(failed && wallet == 2480 && bag.empty() && store.homes(a).pantry == 1);
        return 0;
    }
    else if (phase == "week")
    {
        auto report = store.homes(a);
        assert(report.owned == 1 && report.days == 7 && report.due == 3 * Flat::Daily);
        assert(wallet == 2480 && report.pantry == 1 && bag.empty());
        assert(report.keys.size() == 1 && report.keys.front().decorate && store.decor(1) == 5);
        assert(act(b, Flat::Enter) == "Entry denied");
        act(c, Flat::Enter);
        assert(store.room(c) == 1 && act(c, Flat::TakeTea) == "Private pantry");
        wallet = report.due - 1;
        assert(act(a, Flat::Pay, report.due) == "Insufficient funds");
        wallet = 2480;
        act(a, Flat::Pay, 1);
        assert(wallet == 2480);
        act(a, Flat::Pay, report.due);
        act(a, Flat::Pay, report.due);
        assert(wallet == 2480 - report.due && !store.homes(a).due);
        act(a, Flat::Enter);
        act(a, Flat::TakeTea);
        act(a, Flat::TakeTea);
        assert(bag.size() == 1 && !store.homes(a).pantry);
        assert(act(a, Flat::Leave) == "Back on Road 5");
        store.logout(c);
        act(a, Flat::Revoke, report.keys.front().id);
    }
    else
    {
        assert(phase == "paid" && wallet == 2480 - 3 * Flat::Daily && bag.size() == 1);
        assert(!store.homes(a).due && store.homes(a).keys.empty() && !store.homes(a).pantry);
        assert(act(c, Flat::Enter) == "Entry denied");
    }
    store.checkpoint();
    std::cout << "M6 " << phase << " passed\n";
}
