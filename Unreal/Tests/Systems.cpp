// These checks link the simulation without Game, Unreal, presentation code or a city archive.
#include "Simulation.h"
#include <cassert>
#include <iostream>
#include <type_traits>

using namespace Dhaka;

static void checkShiftedSchedules()
{
    CitySimulation world;
    auto& city = world.city;
    auto& population = world.population;
    city.nodes = {{0, 0}, {60, 0}};
    city.edges = {0, 1, 3};
    city.buildStreets();
    city.districts.push_back({0, 319, {0, 1}});
    population.people.resize(2);
    for (auto& p : population.people)
    {
        p.primary = city.path(0, 1);
        p.companion = -1;
        p.dinner = 1170;
    }
    auto& day = population.people[0];
    day.family = 60;
    day.bed = 1290;
    day.wake = 390;
    day.first = {&day.primary, School, 445, 5, 305};
    day.second = {&day.primary, Visiting, 1165, 5, 15};
    auto& night = population.people[1];
    night.family = 75;
    night.nights = true;
    night.bed = 410;
    night.wake = 850;
    night.previous = {&night.primary, Working, -140, 8, 490};
    night.first = {&night.primary, Working, 1300, 8, 490};
    // Exercise partial cycles, different family wraps, overlapping meals
    // and visits, and shifted minutes on both sides of midnight.
    for (int t = 0; t < 1440; ++t)
    {
        world.sim.clock = t;
        population.updatePeople();
        std::array<int, 8> expected{};
        for (int id = 0; id < city.districts.front().count; ++id)
            ++expected[population.localActivity(0, id)];
        assert(population.fullTotals == expected);
    }
}

int main()
{
    checkShiftedSchedules();
    static_assert(!std::is_copy_constructible_v<Household>);
    CitySimulation world;
    PlayerState player{world};
    auto& city = world.city;
    city.catalog.push_back({"Tea", "drink", "milk-tea", 20});
    auto& sim = world.sim;
    auto& notices = player.notices;
    auto& household = player.household;
    Household other{city, sim, notices, world.shops};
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

    // Rent is never charged twice and a stall cannot spend reserved cash.
    other.profile.district = 0;
    auto& cash = other.budget;
    auto& stall = other.stall;
    cash.funds = other.rentOffer() + 34;
    assert(other.add(0, other.make(Tea, 0)));
    assert(!other.prepayRent() && !other.prepaid);
    other.cancel(0, 0);
    assert(other.prepayRent() && !other.prepayRent() && cash.available() == 34);
    stall.site = 0;
    assert(!stall.renew(cash));
    cash.post(Account::Work, Economy::StallRent + 300);
    assert(stall.renew(cash) && !stall.renew(cash));
    assert(!stall.supply(cash, 1));
    stall.kettle = true;
    assert(stall.supply(cash, 1) && !stall.supply(cash, 0) && stall.stock == 30);
    other.closeDay();
    assert(!stall.paid && cash.overdue == Economy::Pantry - 94 && !cash.available());
    cash.post(Account::Work, cash.overdue + 2000);
    assert(stall.renew(cash) && stall.supply(cash, 1) && !stall.supply(cash, 0));
    other.closeDay();
    other.closeDay();
    assert(!other.prepaid && other.bills() == Economy::DailyBills && stall.paid);
    assert(cash.funds == 2000 - 3 * Economy::StallRent - 240 - 2 * Economy::Pantry);
    assert(other.courierLevel() == 1);
    other.deliveries = 3;
    assert(other.courierLevel() == 2);
    other.deliveries = 30;
    assert(other.courierLevel() == 7);

    auto& shops = world.shops;
    Prompt counter;
    counter.id = 17;
    counter.sign = 2;
    assert(!player.recordPurchase(0, counter, 0, 1));
    assert(!player.recordPurchase(0, counter, 0, 1));
    assert(shops.remainingStock(counter, 0) == 3);
    assert(!player.recordPurchase(1, counter, 0, 2));
    assert(!player.recordPurchase(0, counter, 0, 2));
    assert(player.recordPurchase(0, counter, 0, 3));
    const auto& history = player.customers.at({0, 17, 2});
    assert(history.price(3, 20) == 20 && history.price(4, 20) == 18);
    assert(!player.customers.at({1, 17, 2}).regular(4));

    auto& avatar = player.avatar;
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

    auto& population = world.population;
    auto& transport = world.transport;
    city.nodes = {{0, 0}, {60, 0}, {560, 0}, {1060, 0}, {1560, 0}, {2060, 0}, {2120, 0}};
    for (int k = 0; k < 6; ++k)
        city.edges.insert(city.edges.end(), {k, k + 1, 3});
    city.buildStreets();
    city.prepareTraffic();
    city.cols = city.rows = 2;
    city.density.assign(4, 140000);
    player.preview = city.path(1, 5);
    assert(!player.launch());
    budget.post(Account::Work, player.launchFee());
    assert(player.launch() && !budget.available());
    auto& bus = transport.buses.front();
    assert(bus.riders == 0 && bus.stops.size() == 5);
    transport.arrive(bus);
    assert(budget.available() == 0 && bus.trips == 1);

    using Stage = JourneyStage;
    population.people.resize(38);
    for (auto& p : population.people)
    {
        p.primary = city.path(0, 6);
        p.age = 30;
        p.companion = -1;
        p.life.wallet = 200;
        p.first = {&p.primary, Working, sim.clock, 14, 100};
    }
    auto& first = population.people.front();
    auto& poor = population.people.back();
    poor.life.wallet = 0;
    auto minute = [&]()
    {
        ++sim.clock;
        transport.commuteMinute();
        population.updatePeople();
    };
    transport.commuteMinute();
    assert(first.journey.leg == Stage::Approach && poor.journey.leg == Stage::Walk);
    minute();
    minute();
    assert(bus.waiting.size() == 37 && bus.passengers.empty());
    assert(first.journey.leg == Stage::Queue && (first.pos - population.people[1].pos).length() > .2f);
    minute();
    transport.arrive(bus);
    assert(bus.riders == Bus::Capacity && bus.waiting == vector<int>{36});
    assert(first.life.wallet == 190 && population.people[36].life.wallet == 200);
    transport.advanceTraffic(20, false);
    V2 direction;
    assert(first.journey.leg == Stage::OnBus && (first.pos - city.busPosition(bus, direction)).length() < .001f);
    assert(!population.residentUmbrella(0));
    for (int i = 0; i < 20; ++i)
        minute();
    assert(first.activity == Travel && bus.waiting.empty() && population.people[36].journey.result.missed);
    for (int i = 0; i < 20 && bus.trips == 2; ++i)
    {
        transport.advanceTraffic(60, false);
        minute();
    }
    assert(bus.trips == 3 && bus.riders == 0 && first.journey.leg == Stage::LastWalk);
    minute();
    assert(first.activity == Working && first.commute[0].late > 0 && first.commute[0].wait == 1);
    assert(first.life.stress > 25 && budget.available() == bus.earnings && bus.earnings > 0);
    // Keep the previous experience but reset the fixture to tomorrow's departure.
    sim.clock = 1440 + 480;
    first.journey = {};
    transport.commuteMinute();
    assert(first.journey.leg == Stage::Bargain);
    first.journey.quote = 90;
    first.journey.offer = 75;
    minute();
    assert(first.journey.leg == Stage::Rickshaw && first.life.wallet == 115);
    transport.advanceTraffic(60, false);
    minute();
    assert(first.journey.distance > 0 && first.life.wallet == 115);
    // A second feasible service wins after yesterday's delayed ride.
    player.preview = city.path(0, 6);
    budget.post(Account::Work, player.launchFee());
    assert(player.launch());
    sim.clock = 2 * 1440 + first.first.start;
    first.journey = {};
    transport.commuteMinute();
    assert(first.journey.leg == Stage::Approach && first.journey.line == 1);
    minute();
    assert(first.journey.leg == Stage::OnBus && first.life.wallet == 105);
    player.line = 0;
    player.retire();
    assert(first.journey.line == 0 && transport.buses.front().passengers.front() == 0);
    player.retire();
    assert(transport.buses.empty() && first.life.wallet == 115 && first.journey.line == -1);
    assert(first.journey.result.missed && !first.journey.riding());
    std::cout << "Passed isolated movement, household, budget, shop and transport checks\n";
}
