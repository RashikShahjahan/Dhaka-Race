#include "OnlineStore.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;
namespace M = Dhaka::Market;

int main(int argc, char** argv)
{
    assert(argc == 3);
    const string phase = argv[2];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "market", argv[1]);
    const auto& tong = city.shops.counter();
    const auto& kitchen = M::door(city.shops, 1);
    auto join = [&] {
        string ticket;
        std::cin >> ticket;
        auto id = store.login(ticket);
        assert(!id.empty());
        store.player(id).avatar.center = tong.point;
        return id;
    };
    auto a = join(), b = join(), c = join();
    auto& left = store.player(a).household;
    auto& right = store.player(b).household;
    const auto& menu = M::menu(city.shops, 0);
    const int tea = city.shops.teaItem();
    auto other = std::find_if(menu.begin(), menu.end(), [&](int item) { return item != tea; });
    assert(other != menu.end());
    int snack = *other;
    int meal = city.city.suppliers[city.shops.teaDistrict].meal;
    auto price = [&](int item) { return city.city.catalog[item].price; };
    auto key = [](char ch) { return string(32, ch); };
    auto offer = [&](const string& who, M::Action action, M::Offer terms = {}) {
        return store.trade(who, action, store.offer(who).revision, int(store.player(b).actorId), terms);
    };
    auto begin = [&] {
        assert(offer(a, M::Invite) == "Trade opened");
        assert(offer(a, M::Edit, {0, tea, 0}).starts_with("Offer updated"));
        assert(offer(b, M::Edit, {0, meal, 50}).starts_with("Offer updated"));
    };
    if (phase == "bank_failure")
    {
        try
        {
            store.bank(a, true, 100, key('a'));
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            assert(left.budget.funds == 2500 && left.budget.savings == 0);
        }
        return 0;
    }
    if (phase == "setup")
    {
        assert(store.bank(a, true, 0, key('1')) == "Invalid transfer");
        assert(store.bank(a, false, -50, key('1')) == "Invalid transfer");
        assert(store.bank(a, true, 3000, key('1')) == "Check your balance");
        assert(store.bank(a, true, 200, key('1')).starts_with("Deposit"));
        assert(store.bank(a, true, 200, key('1')).starts_with("Deposit"));
        assert(store.bank(a, false, 200, key('1')) == "Request already used");
        assert(store.buyTea(a, key('1')).id.empty());
        // Requests arrive on the same tick. Only one can spend these savings.
        assert(store.bank(a, false, 150, key('2')).starts_with("Withdrawal"));
        assert(store.bank(a, false, 150, key('3')) == "Check your balance");
        assert(left.budget.savings == 50 && left.budget.funds == 2450);
        assert(store.purchase(a, 0, snack, 1, key('4')).id.empty());
        assert(store.purchase(a, 0, meal, price(meal), key('4')).id.empty());
        assert(store.purchase(a, 1, meal, price(meal), key('4')).id.empty());
        assert(!store.buyTea(a, key('4')).id.empty());
        for (char ch : string("56789"))
            assert(!store.purchase(a, 0, snack, price(snack), key(ch)).id.empty());
        assert(store.purchase(b, 0, snack, price(snack), key('a')).id.empty());
        assert(store.buyTea(a, key('a')).id.empty() && city.shops.cups() == 4);
        store.player(b).avatar.center = kitchen.point;
        assert(!store.purchase(b, 1, meal, price(meal), key('b')).id.empty());
        store.player(b).avatar.center = tong.point;
        assert(offer(a, M::Invite) == "Trade opened");
        assert(offer(c, M::Invite) == "Already trading" && !store.offer(c).peer);
        assert(offer(a, M::Edit, {0, meal, 0}).starts_with("Check"));
        assert(offer(a, M::Edit, {-1, -1, 9999}).starts_with("Check"));
        offer(b, M::Edit, {0, meal, 0});
        assert(offer(a, M::Confirm).starts_with("Bag full"));
        offer(a, M::Cancel);
        begin();
        offer(a, M::Confirm);
        const auto old = store.offer(a).revision;
        offer(b, M::Edit, {0, meal, 80, true});
        assert(!store.offer(a).mine.confirmed && !store.offer(b).mine.confirmed);
        assert(store.trade(a, M::Confirm, old).starts_with("Offer changed"));
        offer(b, M::Confirm);
        assert(offer(a, M::Cancel) == "Trade cancelled");
        assert(offer(b, M::Confirm) == "Trade closed");
        begin();
        store.player(b).avatar.center = kitchen.point;
        store.expireTrades();
        assert(!store.offer(a).peer);
        store.player(b).avatar.center = tong.point;
        begin();
        offer(b, M::Confirm);
        clock.completed += M::Seconds * ServerClock::Rate;
        assert(offer(a, M::Confirm) == "Trade closed");
        clock.completed -= M::Seconds * ServerClock::Rate;
        begin();
        offer(b, M::Confirm);
        int saved = right.budget.funds;
        right.budget.funds = 0;
        assert(offer(a, M::Confirm).starts_with("Bag or wallet changed"));
        right.budget.funds = saved;
        begin();
        offer(b, M::Confirm);
        store.logout(b);
        assert(!store.offer(a).peer && left.bag.front() == tea);
        return 0;
    }
    assert(city.shops.remainingStock(tong, snack) == 0 && city.shops.remainingStock(kitchen, meal) == 4);
    assert(city.shops.cups() == 4 && left.bag.size() == 6 && right.bag.size() == 1);
    const int initial = 2450 - price(tea) - 5 * price(snack);
    assert(left.budget.savings == 50);
    assert(store.bank(a, false, 150, key('2')).starts_with("Withdrawal"));
    assert(!store.purchase(a, 0, snack, price(snack), key('9')).id.empty());
    if (phase == "restart")
    {
        assert(left.bag.front() == snack && left.bag.back() == meal && right.bag.front() == tea);
        assert(left.budget.funds == initial + 50 && right.budget.funds == 2450 - price(meal));
        assert(store.history(a).front().find("Trade with Karim   +Tk 50") != string::npos);
        assert(store.history(b).front().find("Trade with Nadia   -Tk 50") != string::npos);
        assert(store.history(c).empty() && !store.offer(a).peer);
        return 0;
    }
    assert(left.budget.funds == initial && right.budget.funds == 2500 - price(meal));
    begin();
    offer(a, M::Confirm);
    offer(a, M::Confirm);
    assert(left.bag.front() == tea && right.bag.front() == meal);
    if (phase == "reject")
    {
        try
        {
            offer(b, M::Confirm);
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            assert(left.bag.front() == tea && right.bag.front() == meal && initial == left.budget.funds);
        }
        return 0;
    }
    assert(phase == "commit");
    assert(offer(b, M::Confirm) == "Trade complete");
    assert(offer(b, M::Confirm) == "Trade closed");
    // Lose the response and the process before the next checkpoint.
    std::_Exit(0);
}
