// These checks link the simulation without Game, Unreal, presentation code or a city archive.
#include "Simulation.h"
#include <cassert>
#include <iostream>
#include <type_traits>

using namespace Dhaka;

int main()
{
    static_assert(!std::is_copy_constructible_v<Household>);
    City city;
    city.catalog.push_back({"Tea", "drink", "milk-tea", 20});
    SimulationClock sim;
    Feedback notices;
    Household household{city, sim, notices};
    Household other{city, sim, notices};
    auto& budget = household.budget;

    // Queued purchases reserve money for either housemate. Transfers never count as income.
    budget.funds = 650;
    assert(household.add(1, household.make(Tea, 0)));
    assert(budget.available() == 615 && other.budget.available() == 2500);
    assert(!budget.deposit(616) && !budget.deposit(-1) && !budget.withdraw(1));
    assert(!household.buyUpgrade(0) && !household.buyUpgrade(-1));
    assert(household.upgrades == 0 && budget.funds == 650 && notices.cues.empty());
    assert(budget.deposit(615));
    household.closeDay();
    assert(budget.funds == 35 && budget.overdue == Economy::DailyBills);
    household.cancel(1, 0);
    assert(budget.funds == 0 && budget.overdue == Economy::DailyBills - 35);
    assert(budget.withdraw(615) && budget.savings == 0);
    assert(budget.statements.front().net() == -650);
    budget.post(Account::Work, budget.overdue + 620);
    assert(budget.available() == 620 && budget.overdue == 0);
    assert(household.buyUpgrade(0) && !household.buyUpgrade(0));
    assert(budget.available() == 0 && notices.cues.size() == 1);
    assert(budget.statements.front().amounts[size_t(Account::Home)] == -620);

    Shops shops{city};
    Prompt counter;
    counter.id = 17;
    counter.sign = 2;
    assert(!shops.recordPurchase(0, counter, 0, 1));
    assert(!shops.recordPurchase(0, counter, 0, 1));
    assert(shops.remainingStock(counter, 0) == 3);
    assert(!shops.recordPurchase(1, counter, 0, 2));
    assert(!shops.recordPurchase(0, counter, 0, 2));
    assert(shops.recordPurchase(0, counter, 0, 3));
    const auto& history = shops.customers.at({0, 17, 2});
    assert(history.price(3, 20) == 20 && history.price(4, 20) == 18);
    assert(!shops.customers.at({1, 17, 2}).regular(4));

    Player avatar;
    Request input;
    input.Dt = .1f;
    input.Vertical = 1;
    avatar.room.site = 0;
    float entry = avatar.room.pos.Y;
    avatar.walkRoom(input);
    assert(avatar.walking && avatar.room.pos.Y < entry);
    avatar.room = {};
    avatar.startTransfer(Transfer::EnterBus, {}, {1, 0});
    assert(!avatar.onFoot() && avatar.velocity.length() == 0);
    avatar.transfer = {};
    assert(avatar.onFoot());

    Population population{city, sim, avatar, household};
    Transport transport{city, sim, population, avatar, budget, notices};
    city.nodes = {{0, 0}, {1000, 0}};
    city.cols = city.rows = 2;
    city.density.assign(4, 140000);
    transport.preview.nodes = {0, 1};
    transport.preview.measure(city.nodes);
    assert(!transport.launch());
    budget.post(Account::Work, transport.launchFee());
    assert(transport.launch() && !budget.available());
    auto& bus = transport.buses.front();
    assert(bus.riders == 36);
    transport.arrive(bus);
    assert(budget.available() == 10 && bus.trips == 1);
    transport.retire();
    assert(transport.buses.empty() && budget.available() == 10);
    std::cout << "Passed isolated movement, household, budget, shop and transport checks\n";
}
