#include "OnlineStore.h"
#include "Walking.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;
namespace T = Dhaka::Transit;

int main(int argc, char** argv)
{
    assert(argc == 3);
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "transit", argv[1]);
    auto join = [&] {
        string token;
        std::cin >> token;
        auto id = store.login(token);
        assert(!id.empty());
        store.player(id).avatar.center = Banasree::street(-50, -7);
        return id;
    };
    string a = join(), b = join(), c = join();
    const string phase = argv[2], first(32, 'a'), second(32, 'b'), third(32, 'c');
    auto& bus = city.transport.buses.back();
    auto& guest = store.player(b);
    auto& other = store.player(c);
    auto& cash = guest.household.budget.funds;
    auto tick = [&] {
        clock.update(.5, [&](float dt) { city.advance(dt); });
        store.advanceRides();
    };
    auto safe = [&](const string& id, int stop) {
        const auto& p = store.player(id);
        assert(!p.avatar.ride && !p.avatar.seat && p.avatar.onFoot() && store.travel(id).stop == stop);
        assert(city.city.streetHeight(p.origin()) == PavingHeight);
        assert((city.transport.walk(p.origin(), {}) - p.origin()).length() < .001f);
    };
    auto report = store.travel(a);
    assert(bus.express && bus.publicLine && report.stop == T::Road);
    assert(!report.driver && !report.passenger && !city.transport.passengers(int(city.transport.buses.size()) - 1));
    if (phase == "rush")
    {
        assert(report.bus == T::Road && report.residents > 0 && report.residents == int(bus.passengers.size()));
        const int resident = bus.passengers.front();
        assert(city.population.people[resident].journey.leg == JourneyStage::OnBus);
        for (int i = 1; i < report.free; ++i)
            assert(store.ride(join(), T::Board, T::Lake, report.fare, first).starts_with("Paid"));
        assert(store.travel(a).free == 1);
        int before = cash;
        assert(store.ride(a, T::Board, T::Lake, report.fare, third).starts_with("Paid"));
        assert(store.ride(b, T::Board, T::Lake, report.fare, third) == "No seat available");
        assert(cash == before && !guest.avatar.ride);
        tick();
        assert(store.travel(a).free == 0);
        auto frame = StreetFrame::around(store.player(a));
        assert(std::count_if(frame.traffic.begin(), frame.traffic.end(), [](const Vehicle& v)
                             { return v.route == T::StreetBase + T::Express && v.riders == Bus::Capacity; }) == 1);
        assert(std::none_of(frame.people.begin(), frame.people.end(), [&](const StreetPerson& p) { return p.id == resident; }));
        store.logout(a);
        assert(store.travel(b).free == 1);
        assert(store.ride(b, T::Board, T::Lake, report.fare, third).starts_with("Paid"));
        std::cout << "Full bus shared with " << report.residents << " scheduled resident(s)" << std::endl;
        return 0;
    }
    if (phase == "reject")
    {
        try
        {
            store.ride(b, T::Hire, T::Lake, report.hire, first);
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            assert(cash == 2500 && !guest.avatar.ride);
        }
        return 0;
    }
    if (phase == "restart")
    {
        assert(report.car == T::Lake && report.mine && !store.travel(b).mine && report.cycle == T::Lake);
        assert(cash == 2500 - report.fare);
        auto& body = city.transport.shuttles[0];
        guest.avatar.center = body.pos;
        guest.avatar.center = store.travel(b).platform;
        safe(b, T::Lake);
        auto frame = StreetFrame::around(guest);
        assert(std::count_if(frame.traffic.begin(), frame.traffic.end(), [](const Vehicle& v)
                             { return v.route == T::StreetBase + T::Sedan; }) == 1);
        assert(store.ride(b, T::Drive, T::Road) == "Owner only");
        assert(store.ride(c, T::Hire, T::Lake, report.hire, third) == "No seat available");
        return 0;
    }
    assert(report.car == T::Road && report.cycle == T::Road);
    if (phase == "disconnect")
    {
        assert(!report.claimed);
        assert(store.ride(a, T::Drive, T::Road) == "Board at the departure stop");
        assert(store.ride(a, T::Drive, T::Lake) == "Driver seat");
        assert(store.ride(b, T::Drive, T::Lake) == "Owner only");
        assert(store.ride(b, T::Join, T::Lake) == "Guest seat");
        assert(store.ride(c, T::Join, T::Lake) == "No guest seat");
        assert(store.ride(b, T::Exit, T::Road) == "Back on the pavement");
        safe(b, T::Road);
        assert(store.ride(c, T::Join, T::Lake) == "Guest seat");
        store.logout(c);
        assert(store.travel(a).driver && !store.travel(a).passenger);
        assert(store.ride(b, T::Join, T::Lake) == "Guest seat");
        assert(store.ride(b, T::Hire, T::Lake, report.hire, first) == "Board at the departure stop");
        assert(store.homeAction(a, Housing::Claim, 1) == "Leave the vehicle first");
        assert(store.ride(b, T::Depart, T::Lake) == "Only the driver can do that");
        store.ride(a, T::Depart, T::Lake);
        auto before = guest.origin();
        WalkSession session{guest};
        assert(!session.rest(0) && session.greet(0) == "Unavailable");
        assert(session.submit(WalkInput::make(1, {1, 0}, false, true, true)));
        session.step();
        assert(session.acknowledged == 1 && !session.wave && (guest.origin() - before).length() == 0);
        for (int i = 0; i < 12; ++i)
            tick();
        assert((guest.origin() - before).length() > 10);
        assert(store.ride(a, T::Park, T::Lake) == "Reach the bay first");
        assert(store.ride(b, T::Exit, T::Lake) == "Wait for a safe stop");
        store.logout(a);
        safe(b, T::Road);
        assert(!store.travel(b).driver && !store.travel(b).passenger && store.travel(b).car == T::Road);
        return 0;
    }
    assert(report.mine && store.ride(a, T::Drive, T::Lake) == "Driver seat");
    if (phase == "reject_park")
    {
        store.ride(a, T::Depart, T::Lake);
        for (int i = 0; i < 160 && !store.travel(a).arrived; ++i)
            tick();
        assert(store.travel(a).arrived);
        try
        {
            store.ride(a, T::Park, T::Lake);
            assert(false);
        }
        catch (const std::runtime_error&)
        {
            assert(store.player(a).avatar.ride == T::Sedan && store.travel(a).arrived);
        }
        return 0;
    }
    assert(store.ride(b, T::Join, T::Lake) == "Guest seat");
    store.ride(a, T::Depart, T::Lake);
    other.avatar.center = {};
    assert(store.ride(c, T::Hire, T::Lake, report.hire, third) == "Board at the departure stop");
    other.avatar.center = report.platform;
    other.household.budget.funds = report.hire - 1;
    assert(store.ride(c, T::Hire, T::Lake, report.hire, third) == "Check the fare and wallet");
    assert(!other.avatar.ride && other.household.budget.funds == report.hire - 1);
    other.household.budget.funds = 2500;
    assert(store.ride(c, T::Hire, T::Lake, 1, third) == "Check the fare and wallet");
    assert(store.ride(c, T::Hire, T::Lake, report.hire, third).starts_with("Paid"));
    assert(other.avatar.ride == T::Cycle && other.household.budget.funds == 2500 - report.hire);
    for (int i = 0; i < 160 && !store.travel(a).arrived; ++i)
    {
        tick();
        assert((guest.origin() - store.player(a).origin()).length() == 0);
        assert(guest.avatar.seat == 2 && store.player(a).avatar.seat == 1);
    }
    assert(store.ride(a, T::Park, T::Lake) == "Parked at Hatirjheel");
    safe(a, T::Lake);
    safe(b, T::Lake);
    assert((guest.origin() - store.player(a).origin()).length() >= .22f);
    assert(store.ride(b, T::Board, T::Road, report.fare, second) == "No seat available");
    for (int i = 0; i < 220 && store.travel(b).bus != T::Lake; ++i)
        tick();
    assert(store.travel(b).bus == T::Lake);
    assert(store.ride(b, T::Board, T::Road, 0, second) == "Check the fare and wallet");
    assert(store.ride(b, T::Board, T::Road, report.fare, second).starts_with("Paid"));
    assert(store.ride(a, T::Board, T::Road, report.fare, first).starts_with("Paid"));
    assert(guest.avatar.seat != store.player(a).avatar.seat);
    for (int i = 0; i < 220 && guest.avatar.ride; ++i)
    {
        tick();
        assert((guest.origin() - store.player(a).origin()).length() < .5f);
        assert(store.travel(b).free >= 0);
    }
    safe(a, T::Road);
    safe(b, T::Road);
    safe(c, T::Lake);
    assert(store.ride(b, T::Board, T::Lake, report.fare, second) == "Fare already paid");
    assert(store.ride(c, T::Hire, T::Road, store.travel(c).hire, third) == "Fare already paid");
    assert(cash == 2500 - report.fare);
    store.checkpoint();
    std::cout << "M7 Road 5 round trip, bus Tk " << report.fare << ", rickshaw Tk " << report.hire << std::endl;
}
