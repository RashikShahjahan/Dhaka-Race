#include "OnlineStore.h"
#include <cassert>
#include <cstdlib>
#include <iostream>

using namespace Dhaka;
namespace H = Dhaka::Housing;

int main(int argc, char** argv)
{
    assert(argc == 3);
    const string phase = argv[2];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "daily", argv[1]);
    auto join = [&] {
        string token;
        std::cin >> token;
        auto id = store.login(token);
        assert(!id.empty());
        store.player(id).avatar.center = H::entrance();
        return id;
    };
    auto a = join(), b = join();
    auto& host = store.player(a);
    auto& guest = store.player(b);
    auto& h = host.household;
    auto& person = h.family[0];
    auto act = [&](const string& id, const string& command, const string& expected) {
        string reply;
        for (const auto& line : store.services(id, command))
            reply += line + "\n";
        if (reply.find(expected) == string::npos)
        {
            std::cerr << command << " expected " << expected << ", got " << reply << std::endl;
            std::abort();
        }
        return reply;
    };
    auto step = [&](int minutes) {
        for (int i = 0; i < minutes; ++i)
        {
            city.minute(false);
            clock.completed += ServerClock::TicksPerMinute;
        }
        store.advanceEvents();
    };
    auto home = [&](const string& id, H::Action action) {
        return store.homeAction(id, action, 1, int(guest.actorId));
    };
    auto tong = city.shops.counter().point;
    auto peer = to_string(guest.actorId);
    auto meal = [&](bool rampura) {
        host.avatar.center = guest.avatar.center = tong;
        auto reply = act(a, "play dinner " + peer + (rampura ? " rampura" : ""), "dinner invited");
        auto key = reply.substr(1, reply.find(' ') - 1);
        act(b, "play accept " + key, "planned");
        int district = store.rampuraDistrict();
        const auto& door = rampura ? city.city.suppliers.at(district).kitchen : city.shops.counter();
        host.avatar.center = door.point;
        guest.avatar.center = door.point + V2{80 * Units, 0};
        step(1140 - city.sim.clock % 1440);
        string price;
        for (int i : city.city.shopAt(door.id, door.sign).stock)
        {
            const auto& item = city.city.catalog[i];
            if (item.category == (rampura ? "meal" : "snack") && item.id != "egg-rice")
            {
                price = to_string(item.price);
                break;
            }
        }
        assert(!price.empty());
        string order = "day dinner " + key + " ";
        act(a, order + price, "Both players");
        guest.avatar.center = door.point;
        step(1);
        act(a, order + "1", "Check menu");
        int before = h.budget.funds;
        act(a, order + price, "Dinner served");
        act(a, order + price, "already paid");
        act(b, order + price, "Dinner served");
        assert(h.budget.funds == before - std::stoi(price));
        std::cout << (rampura ? "Rampura" : "Road 5") << " dinner Tk " << price << " each" << std::endl;
    };
    if (phase == "morning")
    {
        home(a, H::Claim);
        home(a, H::Invite);
        host.avatar.center = tong;
        int snack = -1;
        for (int i : Market::menu(city.shops, 0))
            if (city.city.catalog.at(i).category == "snack")
                snack = i;
        assert(snack >= 0);
        assert(!store.buyTea(a, string(32, '1')).id.empty());
        for (char c : string("23"))
            assert(!store.purchase(a, 0, snack, city.city.catalog.at(snack).price, string(32, c)).id.empty());
        host.avatar.center = H::entrance();
        home(a, H::Enter);
        home(b, H::Enter);
        act(b, "day take 1", "own flat");
        act(b, "day sleep", "own flat");
        act(a, "day store 0", "Choose");
        assert(home(a, H::StoreTea) == "Milk tea stored");
        act(a, "day store 1", "Stored");
        assert(home(a, H::TakeTea) == "Milk tea packed");
        assert(home(a, H::TakeTea) == "No milk tea to move");
        assert(store.homes(a).pantry == 1);
        act(a, "day wash", "Started");
        step(25);
        assert(person.clean == 100);
        float food = person.food;
        act(a, "day breakfast 1", "Consumed");
        assert(person.food > food && h.bag.size() == 1);
        act(a, "day sleep", "Started");
        home(a, H::Leave);
        assert(!person.current());
        home(b, H::Leave);
        meal(true);
        host.avatar.center = H::entrance();
        home(a, H::Enter);
        int now = city.sim.clock;
        act(a, "day sleep", "Started");
        assert(city.sim.clock == now);
        step(419);
        assert(person.current() && person.energy < 100);
        step(1);
        assert(person.energy == 100 && !person.current());
        store.checkpoint();
        return 0;
    }
    assert(store.homes(a).pantry == 1 && h.bag.size() == 1 && person.energy >= 99);
    home(a, H::Enter);
    act(a, "day", "Pantry 1");
    act(a, "day meals", "Dinner #");
    if (phase == "reject")
    {
        try
        {
            store.services(a, "day eat 1");
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            assert(h.bag.size() == 1);
        }
        return 0;
    }
    assert(phase == "evening");
    act(a, "day take 1", "Packed");
    assert(store.homes(a).pantry == 0 && h.bag.size() == 2);
    act(a, "day eat 2", "Consumed");
    home(a, H::Leave);
    meal(false);
    store.checkpoint();
}
