#include "Banasree.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace Dhaka;

static void unique(const StreetFrame& frame)
{
    std::set<int> vehicles, customers;
    assert(!frame.traffic.empty());
    for (const auto& v : frame.traffic)
        assert(vehicles.insert(v.route).second);
    for (const auto& p : frame.people)
        assert(customers.insert(p.id).second && p.leg != JourneyStage::OnBus);
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    CitySimulation world;
    world.start(argv[1]);
    world.shops.enableRoadTea();
    PlayerState a(world), b(world);
    WalkSession first{a}, second{b};
    a.avatar.center = Banasree::street(-53, -7);
    b.avatar.center = Banasree::street(-48, -7);
    V2 road = a.origin(), gulshan{};
    for (const auto& p : world.city.places)
        if (p.kind == "district" && p.name == "Gulshan")
            gulshan = p.spawn;
    assert(gulshan.length() > 0 && (road - gulshan).length() > 100);
    ServerClock clock;
    auto step = [&] {
        clock.update(ServerClock::Step, [&](float dt) {
            first.step(clock.completed + 1);
            second.step(clock.completed + 1);
            world.advance(dt);
        });
    };
    assert(first.rest(0) && !first.rest(0));
    auto energy = a.household.family[0].energy;
    V2 before = b.origin();
    for (int i = 1; i <= 127; ++i)
    {
        auto move = WalkInput::make(i, Banasree::axis(-1), false, false, false);
        assert(first.submit(move) && second.submit(move));
        step();
    }
    assert(world.sim.clock == 480 && first.restUntil == 128 && a.household.family[0].energy == energy);
    assert((a.origin() - road).length() == 0 && (b.origin() - before).length() > 1);
    step();
    assert(world.sim.clock == 481 && !first.restUntil && a.household.family[0].energy > energy + 4);
    b.avatar.center = gulshan;
    b.avatar.velocity = {};
    bool localA = false, localB = false;
    for (int i = 0; i < 512; ++i)
    {
        step();
        auto west = StreetFrame::around(a), north = StreetFrame::around(b);
        unique(west);
        unique(north);
        localA |= !west.people.empty();
        localB |= !north.people.empty();
        for (auto& p : north.people)
            assert(first.greet(p.id) == "Too far away");
    }
    assert(localA && localB);
    b.avatar.center = road;
    step();
    auto x = StreetFrame::around(a), y = StreetFrame::around(b);
    unique(x);
    unique(y);
    assert(!x.people.empty() && x.traffic.size() == y.traffic.size() && x.people.size() == y.people.size());
    for (size_t i = 0; i < x.traffic.size(); ++i)
        assert(x.traffic[i].route == y.traffic[i].route && (x.traffic[i].pos - y.traffic[i].pos).length() == 0);
    for (size_t i = 0; i < x.people.size(); ++i)
        assert(x.people[i].id == y.people[i].id && (x.people[i].pos - y.people[i].pos).length() == 0);
    const auto& visitor = y.people.front();
    assert(first.greet(-1) == "Unavailable");
    a.avatar.center = visitor.pos;
    if (visitor.leg != JourneyStage::Rickshaw)
    {
        first.greet(visitor.id);
        assert(a.met.contains({0, visitor.id}) && first.greet(visitor.id) == "Already caught up today");
    }
    a.avatar.center = road;
    Game view;
    view.loadData(argv[1]);
    view.sim.culture = true;
    view.city.buildUmbrellas();
    view.shops.enableRoadTea();
    StreetClient client{view};
    client.receive(clock.completed, 0, {first.snapshot(), second.snapshot()});
    assert(view.sim.clock == world.sim.clock && view.sim.fraction == world.sim.fraction);
    x.traffic.push_back(x.traffic.front());
    if (!x.people.empty())
        x.people.push_back(x.people.front());
    client.environment(clock.completed, x);
    client.environment(clock.completed - 1, {});
    assert(view.transport.traffic.size() == y.traffic.size() && view.population.travellers.size() == y.people.size());
    Request input{1280, 720};
    input.Vertical = 1;
    input.Dt = .1f;
    client.phone = true;
    client.update(input, [](WalkInput cmd) { assert(!cmd.buttons); });
    client.draw(input);
    client.environment(clock.completed + 1, {});
    assert(view.transport.traffic.empty() && view.population.travellers.empty());
    // Local prediction can be inside the shop radius before the server.
    auto arriving = first.snapshot();
    arriving.position = view.shops.counter().point + V2{.68f, 0};
    view.avatar.center = view.shops.counter().point;
    client.receive(clock.completed + 2, client.sequence, {arriving});
    assert(!view.avatar.counterReach);
    arriving.position = view.avatar.center;
    client.receive(clock.completed + 3, client.sequence, {arriving});
    assert(view.avatar.counterReach);
    // A rider has one vehicle body and no second pedestrian on the roof.
    // Predicted walking must stop on boarding and resume on the pavement.
    client.phone = false;
    client.transportPanel = true;
    client.travel.nearest = client.travel.stop = client.travel.car = Transit::Road;
    client.travel.fare = 10;
    client.travel.hire = 140;
    client.draw(input);
    auto labelled = [&](const string& text) {
        return std::any_of(view.menus.labels.begin(), view.menus.labels.end(),
                           [&](const Overlay& o) { return o.caption.find(text) != string::npos; });
    };
    assert(labelled("Road 5 to Hatirjheel") && labelled("Tk 10") && labelled("Tk 140"));
    client.transportPanel = false;
    client.page = StreetClient::ShopsPage;
    client.bag = {view.shops.teaItem()};
    client.stock.assign(Market::menu(view.shops, 0).size(), 4);
    client.update(input, [](WalkInput cmd) { assert(!cmd.buttons); });
    client.draw(input);
    assert(labelled("Bag   1 / 6") && labelled("4 left") && labelled("Tk 20"));
    client.page = StreetClient::BankPage;
    client.savings = 150;
    client.draw(input);
    assert(labelled("Savings   Tk 150") && labelled("Withdraw"));
    client.page = StreetClient::TradePage;
    client.trade = {second.snapshot().id, 12, client.lastTick + 160};
    client.trade.mine.item = view.shops.teaItem();
    client.trade.theirs.cash = 50;
    client.trade.theirs.confirmed = true;
    client.draw(input);
    assert(labelled("Give   Milk tea") && labelled("Get   No item   + Tk 50") && labelled("Confirmed") &&
           client.reviewed == 12);
    client.page = StreetClient::ReceiptsPage;
    client.receipts = {"#9   Trade with Karim   +Tk 50"};
    client.draw(input);
    assert(labelled("#9   Trade") && !labelled("Confirm Give"));
    client.page = StreetClient::Closed;
    client.phone = true;
    client.draw(input);
    assert(labelled("Work, friends & events"));
    client.services = true;
    client.replies.assign(15, "Statement");
    client.replies.front() = "First entry";
    client.replies.back() = "Final entry";
    client.draft = "work statement";
    client.update(input, [](WalkInput cmd) { assert(!cmd.buttons); });
    client.draw(input);
    assert(labelled("City services") && labelled("First entry") && !labelled("Final entry"));
    assert(labelled("work statement") && !labelled("Trade with Karim"));
    client.scroll = 100;
    client.draw(input);
    assert(client.scroll == 3 && labelled("Final entry") && !labelled("First entry"));
    client.services = client.phone = false;
    client.voiceOn = client.speaking = true;
    client.draw(input);
    assert(labelled("Mic live") && !labelled("Final entry"));
    client.speaking = false;
    client.speaker = 42;
    client.draw(input);
    assert(labelled("Hearing 42") && !labelled("Mic live"));
    client.voiceOn = false;
    client.transportPanel = true;
    auto driver = first.snapshot(), guest = second.snapshot();
    driver.ride = guest.ride = Transit::Sedan;
    driver.seat = 1;
    guest.seat = 2;
    driver.position = guest.position = road;
    client.travel.destination = Transit::Lake;
    client.travel.passenger = guest.id;
    client.receive(clock.completed + 4, client.sequence, {driver, guest});
    StreetFrame fleet;
    Vehicle car;
    car.model = 38;
    car.route = Transit::StreetBase + Transit::Sedan;
    car.pos = road;
    car.dir = forward(driver.heading);
    car.driver.velocity = 3;
    view.sim.weather = weatherAt(67210);
    fleet.traffic = {car, car};
    client.environment(clock.completed + 4, fleet);
    client.update(input, [](WalkInput cmd) { assert(!cmd.buttons); });
    client.draw(input);
    assert(!view.player.spray.empty() && view.player.spray.size() <= 4);
    assert(!client.transportPanel && !view.avatar.onFoot() && view.scene.visitors.empty());
    assert((view.avatar.center - road).length() < .001f && labelled("Depart"));
    assert(std::count_if(view.scene.draws.begin(), view.scene.draws.end(),
                         [](const Draw& d) { return d.Id == 638; }) == 1);
    client.receive(clock.completed + 5, client.sequence, {first.snapshot(), second.snapshot()});
    client.environment(clock.completed + 5, {});
    view.sim.weather = weatherAt(67210); // Same rain, empty traffic snapshot.
    client.update(input, [](WalkInput cmd) { assert(cmd.buttons); });
    client.draw(input);
    assert(view.avatar.onFoot() && view.scene.visitors.size() == 1);
    assert(view.player.spray.empty());
    const auto& shops = world.shops;
    const int item = shops.teaItem();
    assert(shops.cups() == 5);
    assert(world.population.buyAt(0, shops.counter(), item));
    assert(shops.cups() == 4);
    world.advance(55);
    assert(world.sim.clock == 540 && shops.cups() == 5);
    std::cout << "M5 split districts, reunion, identities, phone, rest and resident purchase passed\n";
}
