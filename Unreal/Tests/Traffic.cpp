#include "Life.h"
#include "Rickshaw.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

static void seatingTests(Game& g, V2 kerb)
{
    auto& scene = g.scene;
    auto& draws = scene.draws;
    scene.frameDt = scene.animationDt = 1.f / 30;
    for (int i : {0, 1})
    {
        auto& wheels = g.city.meshes[axleMesh(21, i)];
        wheels.size = {i ? .031f : .40f, .206f, .206f};
        wheels.pivot.Z = i ? .322f : -.201f;
    }
    auto near = [](V3 p, V3 q) { return (p - q).dot(p - q) < 1e-8f; };
    auto checkSeat = [&](const Draw& person, V3 seat)
    {
        const auto& chassis = draws.front();
        assert(near(person.Origin, Rickshaw::mount(chassis, seat)));
        const float k = Rickshaw::RiderScale / Rickshaw::Scale;
        assert(near(person.X, chassis.X * -k) && near(person.Y, chassis.Y * k) && near(person.Z, chassis.Z * -k));
    };
    ActorKey player{Role::Player, g.household.selected};
    // Turn ninety degrees in a single frame, first astride a kerb, then climbing it.
    for (V2 dir : {V2{1, 0}, V2{0, 1}, V2{-1, 0}, V2{0, -1}})
    {
        draws.clear();
        scene.drawVehicle(21, kerb, dir, Rickshaw::Scale, {}, 0);
        assert(std::abs(dir.X ? draws[0].X.Y : draws[0].Z.Y) > .001f);
        checkSeat(Rickshaw::rider(scene, 0, {Role::Rider, -1}, Rickshaw::HireDriver, Clip::Pedal), Rickshaw::Saddle);
        checkSeat(Rickshaw::rider(scene, 0, player, g.household.selected, Clip::Sit), Rickshaw::Bench);
    }
    // Both boarding directions share the same grab rail and final seated pose.
    for (auto phase : {Transfer::EnterRickshaw, Transfer::ExitRickshaw})
        for (float side : {-1.f, 1.f})
        {
            g.avatar.center = kerb + V2{0, .41f * side};
            g.avatar.startTransfer(phase, kerb, {1, 0});
            for (int frame = 0; frame <= 40; ++frame)
            {
                g.avatar.transfer.elapsed = 1.35f * frame / 40;
                draws.clear();
                scene.drawTransfer();
                const auto& passenger = draws.back();
                const auto& motion = scene.animations.at(player);
                assert(draws.front().Id == 621 && passenger.actorKey == player);
                checkSeat(draws[3], Rickshaw::Saddle);
                if (motion.reach > .99f)
                {
                    V3 hand = passenger.Origin + passenger.X * motion.hand.X +
                              passenger.Y * motion.hand.Y + passenger.Z * motion.hand.Z;
                    assert(near(hand, Rickshaw::mount(draws.front(), {.164f * side, .39f, -.092f})));
                }
                if (g.avatar.transfer.progress() > .92f)
                {
                    assert(motion.clip == Clip::Sit);
                    checkSeat(passenger, Rickshaw::Bench);
                }
                if (g.avatar.transfer.progress() < .001f)
                    assert(motion.clip == Clip::Walk && (passenger.Origin.flat() - g.avatar.center).length() < .0001f);
            }
        }
    g.avatar.transfer = {};
}

static void streetTests()
{
    Game g;
    auto& city = g.city;
    // Adjacent junctions separated by a 44 m link with room for one stopped car.
    city.nodes = {{-400, 0}, {0, 0}, {44, 0}, {400, 0}, {0, 100}, {44, -100}};
    city.edges = {0, 1, 4, 1, 2, 4, 2, 3, 4, 1, 4, 4, 2, 5, 4};
    city.buildStreets();
    city.prepareTraffic();
    city.signalAxis[1] = {};
    city.signalAxis[2] = {1, 0};
    city.meshes[37].size = {.39f, .365f, .85f};
    city.meshes[TrafficMotorcycle].size = {.18f, .402f, .452f};
    city.meshes[21].size = {.394f, .59f, .8f};
    city.meshes[30].size = {.606f, .637f, 1.688f};
    g.avatar.center = {30, 30};
    g.population.people.resize(1);
    auto& route = g.population.people.front().primary;
    route = city.path(0, 3);
    auto vehicle = [&](int model, float distance, float shift = 0)
    {
        Vehicle v{0, model, 1, distance};
        v.driver.shift = shift;
        v.pos = city.followStreet(route, distance, 1, TravelWay::Lane, v.dir);
        v.pos = v.pos + v.dir.side() * shift;
        return v;
    };
    auto wait = [&](float shift)
    {
        auto car = vehicle(37, 60, shift);
        car.driver.dwell = 40;
        return car;
    };
    auto step = [&](int n, float phase = 0)
    {
        while (n-- > 0)
            g.transport.trafficStep(.125f, phase, true);
    };
    auto& traffic = g.transport.traffic;
    // Park astride a kerb with only the right tyres on the pavement.
    // A centre-height sample alone would leave one side inside the road.
    V2 kerb{-8, roadWidth(4)};
    g.avatar.center = kerb;
    for (int i : {0, 1})
    {
        auto& wheels = city.meshes[axleMesh(37, i)];
        wheels.size = {.344f, .15f, .15f};
        wheels.pivot.Z = i ? .25f : -.25f;
    }
    g.scene.drawVehicle(37, kerb, {1, 0}, 1, {}, 0);
    auto& body = g.scene.draws[0];
    assert(body.X.Y > 0 && std::abs(body.Z.Y) < .001f);
    for (int i : {1, 2})
    {
        const auto& axle = g.scene.draws[i];
        for (float side : {-.15f, .15f})
        {
            V3 tread = axle.Origin + axle.X * side + axle.Z * (i == 1 ? -.25f : .25f);
            assert(std::abs(tread.Y - city.streetHeight(tread.flat())) < .0005f);
        }
    }
    seatingTests(g, kerb);
    g.avatar.center = {30, 30};
    for (int model : {TrafficMotorcycle, 21})
    {
        // Only the motorcycle fits between these two queues.
        traffic = {wait(-.29f), wait(.29f), vehicle(model, 43, -.08f)};
        auto& v = traffic.back();
        v.driver.aggression = 1;
        v.driver.patience = 4;
        for (int i = 0; i < 105; ++i)
        {
            step(1);
            if (std::abs(v.distance - 60) < 7)
                assert(model == TrafficMotorcycle && std::abs(v.driver.shift) < .04f);
        }
        if (model == TrafficMotorcycle)
            assert(v.distance > 70 && !v.driver.wantsHorn());
        else
            assert(v.distance < 53 && v.driver.wantsHorn());
    }
    // The rickshaw uses the open kerb gap while keeping both wheels on the lane.
    traffic = {wait(.14f), vehicle(21, 43)};
    bool beside = false;
    for (int i = 0; i < 160; ++i)
    {
        step(1);
        auto& cycle = traffic.back();
        assert(std::abs(cycle.driver.shift) < .33f);
        if (std::abs(cycle.distance - 60) < 7)
        {
            beside = true;
            assert(cycle.driver.shift < -.18f);
        }
    }
    assert(beside && traffic.back().distance > 70);

    traffic = {vehicle(37, 419), vehicle(37, 359)};
    step(150);
    auto& lead = traffic.front();
    auto& rear = traffic.back();
    assert(lead.driver.brake == Brake::Signal && !lead.driver.wantsHorn());
    assert(rear.driver.brake == Brake::BlockedExit && rear.driver.braking && rear.driver.junction == -1);
    assert(rear.distance < 377 && rear.driver.wantsHorn());
    step(160, 8);
    assert(rear.distance > 444 && !rear.driver.wantsHorn());

    traffic = {vehicle(30, 5)};
    auto& bus = traffic.front();
    step(1);
    assert(bus.driver.acceleration > 0);
    float request = bus.driver.pickup;
    assert(request >= 100 && request <= 250);
    for (int i = 0; i < 550 && !bus.driver.dwell; ++i)
        step(1);
    assert(bus.driver.dwell > 0 && bus.riders > 0 && bus.riders <= Bus::Capacity);
    assert(std::abs(bus.distance - request) < .001f && !bus.driver.wantsHorn());
    assert(bus.driver.acceleration < 0);
    float rolling = bus.driver.rolling;
    step(12);
    assert(std::abs(bus.driver.acceleration) < .01f);
    assert(bus.driver.rolling == rolling && bus.driver.indicator == -1);
    step(150);
    assert(bus.distance > request && bus.driver.pickup > bus.distance);

    // Empty intermediate stops are skipped. A request only counts in the
    // passenger's direction, and the selected exit becomes a required stop.
    traffic.clear();
    g.transport.buses.push_back({route});
    auto& service = g.transport.buses.front();
    service.stops = {0, 1, 2, 3};
    auto& trip = g.population.people.front().journey;
    service.waiting = {0};
    trip.board = 1;
    trip.exit = 0;
    step(1);
    assert(service.driver.pickup == route.length());
    service.driver.pickup = -1;
    trip.exit = 3;
    step(1);
    assert(service.driver.pickup == route.cumulative[1]);
    service.driver.pickup = -1;
    service.waiting.clear();
    service.passengers = {0};
    service.riders = 1;
    trip.exit = 2;
    step(1);
    assert(service.driver.pickup == route.cumulative[2]);
    g.transport.buses.clear();

    route = city.path(0, 4);
    traffic = {vehicle(37, 360)};
    step(1);
    assert(traffic.front().driver.indicator == 1);
    float aggression = traffic.front().driver.aggression;
    float patience = traffic.front().driver.patience;
    g.population.people.front().local = route;
    traffic.front().route = 1;
    traffic.front().driver = {};
    step(1);
    assert(traffic.front().driver.aggression != aggression && traffic.front().driver.patience != patience);
}

static void drawTests(const char* data)
{
    Game g;
    g.start(data);
    auto& scene = g.scene;
    auto& draws = scene.draws;
    auto count = [&](int id)
    {
        return std::count_if(draws.begin(), draws.end(), [&](const Draw& d) { return d.Id == id; });
    };
    // The launch shares the old long-axis socket, including the waterline.
    const auto& hull = g.city.meshes.at(23);
    assert(hull.size.X == 42 && hull.size.Z == 10 && hull.pivot.Y < 0);
    for (int model : {21, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, TrafficMotorcycle})
    {
        Driver d;
        auto render = [&]()
        {
            draws.clear();
            scene.drawVehicle(model, g.avatar.center, {1, 0}, 1, d, 5);
            for (const auto& draw : draws)
                assert(!g.city.meshes.at(draw.Id).tris.empty() && std::isfinite(draw.Origin.dot(draw.Origin)));
        };
        render();
        assert(draws.size() >= 3 && !count(47) && !count(48));
        assert(draws[0].Id == 600 + model);
        const bool printed = (model >= 30 && model <= 35) || (model >= 37 && model <= 42);
        assert(draws[0].Texture == (printed ? 30 : 0));
        auto original = draws[1];
        auto& axle = g.city.meshes.at(original.Id);
        auto hub = [&](const Draw& draw)
        {
            return draw.Origin + draw.Y * (axle.pivot.Y + axle.size.Y * .5f) + draw.Z * axle.pivot.Z;
        };
        d.rolling = axle.size.Y * .78539816f;
        d.indicator = -1;
        d.braking = true;
        render();
        assert(std::abs(draws[1].Y.dot(original.Y)) < .001f);
        V3 delta = hub(original) - hub(draws[1]);
        assert(delta.dot(delta) < .000001f);
        if (model != 21)
            assert(count(47) == 2 && count(48) == 2);
        if (model >= 30 && model <= 35)
            assert(count(44) == 1 && count(45) + count(46) == 5);
        if (model != 21)
        {
            auto level = draws[0];
            d.acceleration = -2;
            render();
            assert(draws[0].Z.Y < level.Z.Y && std::abs(draws[0].Y.dot(draws[0].Z)) < .0001f);
            assert((hub(draws[1]) - hub(original)).dot(hub(draws[1]) - hub(original)) < .000001f);
            d.acceleration = 0;
        }
        scene.seconds = .5f;
        render();
        assert(!count(48));
        scene.seconds = 0;

        // A legacy Studio record appended after the GLBs would replace the
        // distant model without affecting any of the near draw checks.
        size_t triangles = 0;
        for (int i = 0; i < 3; ++i)
            triangles += g.city.meshes.at(draws[i].Id).tris.size();
        if (model >= 30 && model <= 35)
        {
            assert(count(907) == 1 && count(908) == 1);
            for (int id : {907, 908})
                triangles += g.city.meshes.at(id).tris.size();
        }
        draws.clear();
        scene.drawVehicle(model, g.avatar.center + V2{15, 0}, {1, 0}, 1, d, 5);
        assert(draws.size() == 1 && draws[0].Id == model && draws[0].Texture == (printed ? 30 : 0));
        assert(g.city.meshes.at(model).tris.size() == triangles);
    }
    // A full bus has six pairs of seats. Neither the rider nor the seat
    // may block the moving panel on either side of the boarding path.
    for (auto phase : {Transfer::EnterBus, Transfer::ExitBus})
        for (float side : {-1.f, 1.f})
        {
            V2 stop = g.avatar.center, dir = forward(27);
            g.avatar.center = stop + dir.side() * (.46f * side);
            g.avatar.startTransfer(phase, stop, dir);
            for (float elapsed : {0.f, .68f, 1.35f})
            {
                g.avatar.transfer.elapsed = elapsed;
                draws.clear();
                scene.drawVehicle(30, stop, dir, 1, {}, 40);
                assert(count(907) == 1 && count(908) == 1 && count(45) + count(46) == 12);
                bool open = phase == Transfer::EnterBus ? elapsed > 0 : elapsed < 1.35f;
                for (const auto& part : draws)
                {
                    float z = (part.Origin - draws[0].Origin).dot(draws[0].Z);
                    if (part.Id == 907 || part.Id == 908)
                    {
                        bool moving = (part.Id == 907 ? -1 : 1) == side && open;
                        assert(std::abs(z - (moving ? -.224f : 0.f)) < .0001f);
                    }
                    if (part.Id == 45 || part.Id == 46)
                    {
                        const auto& person = g.city.meshes.at(part.Id);
                        assert(std::abs(z - .22f) > .105f + person.size.Z * .5f);
                        float eye = (part.Origin - draws[0].Origin).dot(draws[0].Y);
                        assert(eye + person.pivot.Y + person.size.Y < .52f);
                        assert(std::abs(eye + person.pivot.Y - .3125f) < .024f);
                    }
                }
            }
            g.avatar.center = stop;
        }
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    streetTests();
    drawTests(argv[1]);
    std::cout << "Traffic behaviour and vehicle draw checks passed\n";
}
