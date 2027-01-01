#include "Life.h"
#include "Fleet.h"
#include "VehicleArt.h"
#include "Pavement.h"
#include "Rickshaw.h"
#include "Banasree.h"
#include "TrafficPreview.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

static void fleetTests()
{
    // Exhaust a full period of the sampler on either side of the route
    // cutoff. These are vehicle counts, not passengers or registrations.
    for (bool longRoute : {false, true})
    {
        std::array<unsigned, 44> n{};
        for (unsigned seed = 0; seed < (longRoute ? 564587u : 536202u); ++seed)
            ++n.at(Fleet::model(seed, longRoute ? 400.f : 399.99f));
        assert(n[21] == 135035 && n[43] == 68704 && n[36] == 100279);
        assert(n[38] + n[42] == 145055 && n[37] == 1053 && n[41] == 24032);
        assert(n[39] + n[40] == 62044 && n[38] && n[42] && n[39] && n[40]);
        unsigned count = 0;
        for (int id = 30; id <= 35; ++id)
        {
            assert(bool(n[id]) == longRoute);
            count += n[id];
        }
        assert(count == (longRoute ? 28385u : 0u));
    }
}

static void checkPromotions(const char* data)
{
    Game g;
    g.start(data);
    // Sample fresh arrivals once per place. Nearby spawns can see the
    // same corridor, so count each driver only once across the city.
    std::map<int, int> seen;
    auto& t = g.transport;
    g.sim.clock = 480;
    g.sim.fraction = 0;
    for (int i = 0; i < int(g.city.places.size()); ++i)
    {
        g.explore(i);
        t.traffic.clear();
        t.refreshIn = 0;
        t.syncTraffic();
        for (const auto& v : t.traffic)
        {
            if (v.driver.schoolRun)
                continue;
            const auto& route = g.population.corridorRoute(v.route);
            assert(v.model == Fleet::model(weatherSeed(v.route), route.length()));
            auto it = seen.emplace(v.route, v.model).first;
            assert(it->second == v.model);
        }
    }
    std::array<int, 44> n{};
    for (auto [route, model] : seen)
        ++n.at(model);
    std::cout << seen.size() << " distinct ambient routes at 08:00";
    for (int model : {21, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43})
    {
        assert(n[model]);
        std::cout << "  " << model << "=" << n[model];
    }
    std::cout << std::endl;
}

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
    // Stepping out or going inside must not open the lane through a car.
    for (bool inside : {false, true})
    {
        g.avatar.inside = inside;
        g.player.sedan = vehicle(38, 125);
        traffic = {vehicle(37, 90)};
        traffic.front().driver.velocity = 6;
        step(100);
        auto& follower = traffic.front();
        float separation = (g.player.sedan.pos - follower.pos).dot(follower.dir);
        assert(separation > .76f && separation < 1 && follower.driver.velocity == 0);
    }
    g.avatar.inside = false;
    g.player.sedan = {};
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

    // The same request must move down the road if the door would
    // open onto parked vehicles. The other kerb remains available.
    auto& link = city.streets[0];
    link.firstParked = 0;
    V2 row = link.start + link.along * (request * Units + .22f) - link.along.side() * .9f;
    city.sites = {{row, 90, .34f, .4f, .76f, 38}, {row + link.along, 90, .34f, .4f, .76f, 38}};
    for (int side : {-1, 1})
    {
        link.parkingSide = side;
        traffic = {vehicle(30, 5)};
        step(1);
        float pickup = traffic.front().driver.pickup;
        assert(side < 0 ? pickup > request + 12 : pickup == request);
    }
    link.parkingSide = 0;
    link.firstParked = -1;
    city.sites.clear();

    // A pedestrian at the crossing must retain priority even after a
    // full signal cycle. Walk out of the lane before releasing the queue.
    auto& walker = g.population.people.front();
    for (Weather weather : {Weather{}, weatherAt(67149)})
    {
        g.sim.weather = weather;
        traffic = {vehicle(30, 350), vehicle(TrafficMotorcycle, 325)};
        walker.pos = {-city.streets[0].setback[1] - .25f, -.475f};
        g.population.nearby[0].task = Behaviour::Cross;
        for (int i = 0; i < 400; ++i)
        {
            step(1);
            for (const auto& v : traffic)
                assert(v.pos.X + city.meshes.at(v.model).size.Z * .5f * v.scale() < walker.pos.X);
        }
        assert(traffic.front().driver.brake == Brake::Pedestrian);
        while (walker.pos.Y < roadWidth(4) + .12f)
        {
            walker.pos.Y += .02f;
            step(1, 8);
            for (const auto& v : traffic)
            {
                auto size = city.meshes.at(v.model).size * (.5f * v.scale());
                V2 d = walker.pos - v.pos;
                assert(std::abs(d.dot(v.dir)) > size.Z + .09f || std::abs(d.dot(v.dir.side())) > size.X + .09f);
            }
        }
        g.population.nearby.clear();
        step(320, 8);
        for (const auto& v : traffic)
            assert(v.distance > 444);
    }
    g.sim.weather = {};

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

static void dividedTrafficTest(const City& city)
{
    // Gulshan, by the junction with the two staggered side roads. These
    // independently mapped carriageways have different segment lengths.
    for (auto [a, b] : {std::pair{807, 12389}, std::pair{785, 925}})
    {
        V2 start = city.nodes[a] * Units, end = city.nodes[b] * Units;
        V2 along = (end - start).unit();
        for (bool reverse : {false, true})
        {
            Route road = reverse ? city.path(b, a) : city.path(a, b);
            assert(road.nodes.size() == 2);
            for (int i = 1; i < 10; ++i)
            {
                float t = i * .1f;
                V2 axis = start + (end - start) * t;
                for (int sign : {-1, 1})
                {
                    V2 dir;
                    V2 pos = city.followStreet(road, road.length() * (reverse ? 1 - t : t), sign, TravelWay::Lane, dir);
                    float offset = (pos - axis).dot(along.side());
                    // This side's outer lane is left of its mapped axis.
                    // The reverse trip must be entirely beyond the median.
                    assert(dir.dot(along) > 0 ? offset < 0 : offset > .75f);
                    for (float x : {-.18f, 0.f, .18f})
                        assert(isAsphalt(city.streetHeight(pos + dir.side() * x)));
                }
            }
        }
    }
}

static void turnaroundTest()
{
    Game g;
    auto& city = g.city;
    // Both links stored eastwards. Traffic on the southern side must
    // travel west even though the graph stores the reverse direction.
    city.nodes = {{0, 0}, {200, 0}, {0, 14}, {200, 14}};
    city.edges = {0, 1, 3, 2, 3, 3};
    city.buildStreets();
    city.prepareTraffic();
    city.meshes[21].size = {.387f, .59f, .81f};
    city.meshes[37].size = {.39f, .365f, .85f};
    g.avatar.center = {30, 30};
    g.population.people.resize(1);
    auto& p = g.population.people.front();
    p.primary = city.path(0, 1);
    p.local = city.path(1, 0);
    auto south = city.path(2, 3);
    V2 dir;
    assert(city.followStreet(south, 100, 1, TravelWay::Lane, dir).Y < .5f);
    assert(city.followStreet(south, 100, -1, TravelWay::Lane, dir).Y > 1.12f);
    auto& traffic = g.transport.traffic;
    auto add = [&](int route, int model, float distance, int sign)
    {
        Vehicle v{route, model, sign, distance};
        v.pos = city.followStreet(g.population.corridorRoute(route), distance, sign, TravelWay::Lane, v.dir);
        traffic.push_back(v);
    };
    add(0, 37, 200, 1);
    add(1, 21, 3, 1);
    traffic[1].driver.dwell = 2;
    for (int i = 0; i < 80; ++i)
    {
        g.transport.trafficStep(.125f, i * .125f, true);
        const auto& taxi = traffic[0];
        const auto& cycle = traffic[1];
        if (i < 16)
            assert(taxi.sign == 1);
        if (taxi.sign < 0)
            assert(taxi.pos.X - cycle.pos.X > .67f);
    }
    assert(traffic[0].sign < 0 && traffic[0].distance < 200);
}

static void parallelStreetTest()
{
    // Keep ordinary two-way routing when the parallel link belongs to
    // another road or when a substantial two-way stretch interrupts a pair.
    for (bool separate : {false, true})
    {
        Game g;
        auto& city = g.city;
        city.nodes = {{0, 0}, {200, 0}, {0, 14}, {200, 14}, {400, 0}};
        city.edges = {0, 1, 3, 2, 3, 3 | (int(separate) << 8)};
        if (!separate)
            city.edges.insert(city.edges.end(), {1, 4, 3});
        city.buildStreets();
        assert(city.streets[0].divided && !city.streets[0].carriagewayDirection());
        V2 dir;
        V2 pos = city.followStreet(city.path(0, 1), 100, -1, TravelWay::Lane, dir);
        assert(dir.X < 0 && pos.Y > 0 && pos.Y < .5f);
    }
}

static void sharedLinkTest()
{
    Game g;
    auto& c = g.city;
    c.nodes = {{-100, 0}, {0, 0}, {15, 0}, {115, 0}, {0, 100}, {15, -100}};
    c.edges = {0, 1, 3, 1, 2, 3, 2, 3, 3, 1, 4, 2, 2, 5, 2};
    c.buildStreets();
    c.prepareTraffic();
    c.meshes[37].size = {.39f, .365f, .85f};
    g.avatar.center = {30, 30};
    g.population.people.resize(1);
    auto& road = g.population.people[0].primary;
    road = c.path(0, 3);
    // The two junction aprons overlap. Each vehicle has already entered
    // its own box and is past the opposing box's stop line.
    auto& traffic = g.transport.traffic;
    for (int sign : {1, -1})
    {
        Vehicle v{0, 37, sign, sign > 0 ? 102.f : 113.f};
        v.pos = c.followStreet(road, v.distance, sign, TravelWay::Lane, v.dir);
        int node = sign > 0 ? 1 : 2;
        v.driver.junction = node;
        v.driver.movement = {node - sign, node + sign};
        traffic.push_back(v);
    }
    for (int i = 0; i < 480; ++i)
    {
        g.transport.trafficStep(.125f, i * .125f, true);
        assert((traffic[0].pos - traffic[1].pos).length() > .34f);
        if (i == 319)
            assert(traffic[0].distance == 102 && traffic[1].distance == 113);
    }
    assert(traffic[0].distance > 115 && traffic[1].distance < 100);
}

// Look through the real inspection camera at the centre of the road
// and to either side. Each ray should meet glass and no opaque trim.
static void windshieldTest(Game& g)
{
    auto& car = g.player.sedan;
    car = Vehicle{0, 38};
    car.pos = Banasree::street(-36, -2);
    car.dir = Banasree::axis(-1);
    StreetReplay driver;
    driver.leg = StreetReplay::Drive;
    driver.camera(g);
    V3 eye = g.scene.camera.Position - at(car.pos, g.city.streetHeight(car.pos));
    const auto& mesh = g.city.meshes.at(638);
    V3 local = V3{eye.flat().dot(car.dir.side()), eye.Y, eye.flat().dot(car.dir)} * (1 / car.scale());
    V3 direction = g.scene.camera.Forward;
    float pitch = direction.Y / direction.flat().dot(car.dir);
    for (float slope : {-.28f, 0.f, .28f})
    {
        // Project along the ray. The origin lies inside a triangle when
        // each directed edge has the same sign relative to the eye.
        auto project = [&](V3 p) { return V2{p.X - p.Z * slope, p.Y - p.Z * pitch}; };
        auto edge = [](V2 a, V2 b) { return a.X * b.Y - b.X * a.Y; };
        bool glass = false;
        for (size_t i = 0; i < mesh.tris.size(); i += 3)
        {
            V3 a = mesh.verts[mesh.tris[i]] - local, b = mesh.verts[mesh.tris[i + 1]] - local,
               c = mesh.verts[mesh.tris[i + 2]] - local;
            float u = edge(project(b), project(c)), v = edge(project(c), project(a)), w = edge(project(a), project(b));
            if (std::abs(u + v + w) < 1e-10f || (std::min({u, v, w}) < 0 && std::max({u, v, w}) > 0))
                continue;
            if ((a.Z * u + b.Z * v + c.Z * w) / (u + v + w) <= 0)
                continue;
            assert(mesh.colors[mesh.tris[i]].A == 201);
            glass = true;
        }
        assert(glass);
    }
}

static void drivingTests(Game& g)
{
    auto& car = g.player.sedan;
    V2 start = Banasree::street(-65, -2), dir = Banasree::axis(-1);
    Request input;
    auto reset = [&]()
    {
        car = Vehicle{0, 38};
        car.pos = start;
        car.dir = dir;
        g.sim.weather = weatherAt(431);
        g.transport.traffic.clear();
        g.transport.buses.clear();
        g.population.nearby.clear();
        input = {};
        input.Dt = 1.f / 60;
        input.Vertical = 1;
    };
    for (int sign : {-1, 1})
        for (bool across : {false, true})
        {
            reset();
            input.Vertical = sign;
            Vehicle other{0, 38};
            other.pos = start + dir * (1.5f * sign);
            other.dir = across ? dir.side() : dir;
            g.transport.traffic.push_back(other);
            for (int n = 0; n < 360; ++n)
                g.player.drive(input);
            auto size = g.city.meshes.at(38).size * car.scale();
            float gap = (other.pos - car.pos).dot(dir) * sign - .5f * (size.Z + (across ? size.X : size.Z));
            assert(gap >= 0 && gap < .06f && car.driver.velocity == 0);
            input.Vertical = -sign;
            for (int n = 0; n < 30; ++n)
                g.player.drive(input);
            assert(car.driver.velocity * sign < 0);
        }
    // The nose of a turning car can project into the lane even with
    // both centres well apart. Also check a genuine near miss.
    for (float offset : {.40f, .65f})
    {
        reset();
        Vehicle other{0, 38};
        other.pos = start + dir * 1.5f + dir.side() * offset;
        other.dir = (dir + dir.side()).unit();
        g.transport.traffic.push_back(other);
        input.Dt = .25f;
        car.driver.velocity = 16;
        for (int n = 0; n < 7; ++n)
            g.player.drive(input);
        if (offset < .5f)
            assert(car.driver.velocity == 0 && (other.pos - car.pos).dot(dir) > .39f);
        else
            assert(car.driver.velocity == 16 && (car.pos - other.pos).dot(dir) > .5f);
    }
    // A resident steps into the lane while looking for shelter.
    reset();
    g.sim.weather.rain = g.sim.weather.wetness = 1;
    g.population.nearby[0].task = Behaviour::SeekShelter;
    car.driver.velocity = 8;
    input.Dt = .1f;
    for (int n = 0; n < 24; ++n)
    {
        g.population.people[0].pos = start + dir * 1.3f + dir.side() * (.38f - .014f * n);
        g.player.drive(input);
    }
    assert(car.driver.velocity == 0 && (g.population.people[0].pos - car.pos).dot(dir) > .48f);
    for (auto task : {Behaviour::Cross, Behaviour::Walk, Behaviour::SeekShelter, Behaviour::LeaveShelter})
    {
        reset();
        auto& person = g.population.people[0];
        person.journey = {};
        person.pos = start + dir * 1.5f;
        g.population.nearby[0].task = task;
        for (int n = 0; n < 180; ++n)
            g.player.drive(input);
        float gap = (person.pos - car.pos).dot(dir);
        assert(gap > .48f && gap < .56f && car.driver.velocity == 0);
    }
    for (int fps : {10, 30, 60, 120})
        for (bool wet : {false, true})
        {
            reset();
            g.sim.weather.wetness = wet ? 1 : 0;
            car.driver.velocity = 16;
            input.Vertical = -1;
            input.Dt = 1.f / fps;
            for (int i = 0; i < 2 * fps && car.driver.velocity > 0; ++i)
                g.player.drive(input);
            float expected = 16 * 16 / (24.f * (wet ? .74f : 1.f));
            assert(car.driver.velocity == 0 && std::abs(car.driver.rolling / Units - expected) < .02f);
        }
    for (int side : {-1, 1})
    {
        reset();
        car.pos = Banasree::street(-65, 0);
        car.driver.velocity = 8;
        input.Horizontal = side;
        for (int n = 0; n < 120; ++n)
        {
            g.player.drive(input);
            assert(car.driver.velocity > 0);
            for (int axle : {0, 1})
            {
                const auto& wheels = g.city.meshes.at(axleMesh(38, axle));
                V2 hub = car.pos + car.dir * (wheels.pivot.Z * car.scale());
                for (int sign : {-1, 1})
                    assert(isAsphalt(g.city.streetHeight(hub + car.dir.side() * (sign * halfTrack(wheels) * car.scale()))));
            }
        }
    }
}

static void parkingTests(Game& g)
{
    auto& city = g.city;
    int stands = 0, bays = 0;
    for (const auto& s : city.streets)
    {
        if (s.firstParked < 0)
            continue;
        int edge = 3 * int(&s - city.streets.data());
        assert(!s.divided && !(city.edges[edge+2] & 8));
        auto route = city.path(city.edges[edge], city.edges[edge+1]);
        assert(route.nodes.size() == 2);
        V2 out = s.along.side() * s.parkingSide;
        const auto& first = city.sites[s.firstParked];
        const auto& second = city.sites[s.firstParked + 1];
        assert((second.point - first.point).length() > (first.d + second.d) * .5f);
        first.parkedCar() ? ++bays : ++stands;
        V2 mid = (first.point + second.point) * .5f;
        V2 pavement = s.start + s.along * (mid - s.start).dot(s.along) + out * (s.width + WalkingOffset);
        V2 half = s.along * (first.parkedCar() ? 1.f : .8f);
        V2 end = g.transport.walk(pavement - half, half * 2);
        assert((end - (pavement + half)).length() < .005f);
        for (int index : {s.firstParked, s.firstParked + 1})
        {
            const auto& site = city.sites[index];
            assert(site.solid() && (site.parkedCar() || site.model == 21));
            float along = (site.point - s.start).dot(s.along);
            assert(std::min(along, s.length - along) > 1.7f + site.d * .5f);
            V2 dir;
            V2 lane = city.followStreet(route, along / Units, -s.parkingSide, TravelWay::Lane, dir);
            assert(dir.dot(forward(site.yaw)) > .999f);
            assert((site.point - lane).dot(out) > .5f * (site.w + city.meshes.at(30).size.X) + .02f);
            V2 feet = s.start + s.along * along + out * (s.width + WalkingOffset);
            assert(city.streetHeight(feet) == PavingHeight);
            assert((g.transport.walk(feet, out * -.4f) - site.point).dot(out) > site.w * .5f);
            g.avatar.center = feet;
            g.avatar.yaw = (site.point - feet).yaw();
            g.actions.prompt = {};
            g.actions.offerSite(index);
            if (site.model == 21)
                assert(g.actions.prompt.kind == Target::Rickshaw && g.actions.prompt.id == index);
            else
                assert(g.actions.prompt.kind == Target::None);
        }
        auto& car = g.player.sedan;
        car = Vehicle{0, 38};
        car.dir = forward(first.yaw);
        car.pos = first.point - car.dir * 1.25f - out * .1f;
        Request input;
        input.Vertical = 1;
        input.Dt = .2f;
        for (int j = 0; j < 12; ++j)
            g.player.drive(input);
        float gap = (first.point - car.pos).dot(car.dir);
        assert(gap < 1 && gap > first.d * .5f + .38f);
    }
    assert(stands && bays);
    std::cout << stands << " rickshaw stands and " << bays << " parking bays checked\n";
}

static void pickupTests(Game& g)
{
    auto& t = g.transport;
    auto& traffic = t.traffic;
    g.avatar.center = {40, 40};
    g.sim.weather = weatherAt(431);
    TrafficPreview::queue(g, 5);
    assert(traffic.front().driver.dwell > 1.5f);
    assert(std::abs(traffic[1].distance - traffic[2].distance) < 4);
    assert(std::abs(traffic.back().driver.shift) > .28f);
    auto& draws = g.scene.draws;
    draws.clear();
    g.scene.drawVehicle(30, g.avatar.center, {1, 0}, 1, traffic.front().driver, 8, true);
    for (int id : {907, 908})
        assert(std::count_if(draws.begin(), draws.end(), [&](const Draw& d) { return d.Id == id; }) == 1);
    for (const auto& d : draws)
        if (d.Id == 907 || d.Id == 908)
            assert(std::abs(d.Origin.X - g.avatar.center.X + (d.Id == 907 ? .224f : 0)) < .001f);
    TrafficPreview::queue(g, 20);
    for (const auto& car : traffic)
        assert(car.distance > 2674.46f && car.driver.velocity > 1);

    // Low visibility disables filtering. The bike queues behind the sedan
    // and both must still clear the bus stop under monsoon braking.
    g.sim.weather = weatherAt(67149);
    assert(g.sim.weather.trafficFactor() <= .77f);
    TrafficPreview::queue(g, 5);
    assert(traffic.front().driver.dwell > 0);
    assert(traffic[2].driver.shift == 0 && traffic[2].distance < traffic[1].distance);
    TrafficPreview::queue(g, 30);
    for (const auto& car : traffic)
        assert(car.distance > 2674.46f);
    g.sim.weather = weatherAt(431);

    // A real pupil's dismissal in Gulshan. Enter during the approach,
    // then watch the same van complete the pickup and move on.
    auto& pupil = g.population.people.at(150);
    auto& day = pupil.first;
    assert(day.purpose == School);
    g.avatar.center = g.city.nodes[pupil.primary.nodes.back()] * Units;
    g.sim.clock = day.end() - day.travel - 1;
    g.sim.fraction = .92f;
    traffic.clear();
    t.refreshIn = 0;
    t.syncTraffic();
    std::erase_if(traffic, [](const Vehicle& v) { return v.route != 300; });
    assert(traffic.size() == 1);
    auto& van = traffic.front();
    assert(van.driver.schoolRun && van.model == 39 && !van.riders);
    float stop = van.driver.pickup;
    assert(stop > van.distance && stop >= pupil.primary.length() - 80);
    t.advanceTraffic(12);
    assert(van.distance == stop && van.driver.braking && van.driver.dwell > 0 && van.riders == 2);
    draws.clear();
    g.scene.drawVehicle(39, van.pos, van.dir, van.scale(), van.driver, van.riders);
    for (int id : {SchoolBoard, 45, 46})
        assert(std::count_if(draws.begin(), draws.end(), [&](const Draw& d) { return d.Id == id; }) == 1);
    t.advanceTraffic(van.driver.dwell + 2);
    assert(van.distance > stop && van.driver.pickup < 0);
    traffic.clear();
    day = {};
    t.refreshIn = 0;
    t.syncTraffic();
    for (const auto& v : traffic)
        assert(v.route != 300 || !v.driver.schoolRun);
}

static void drawTests(const char* data)
{
    Game g;
    g.start(data);
    dividedTrafficTest(g.city);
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
        if (model == 38)
        {
            const auto straight = draws[2];
            const auto& front = g.city.meshes.at(axleMesh(38, 1));
            assert(g.city.meshes.at(SedanLeftWheel).tris.size() + g.city.meshes.at(SedanRightWheel).tris.size()
                   == front.tris.size());
            for (float turn : {-.48f, .48f})
            {
                d.steering = turn;
                d.rolling = .37f;
                render();
                for (int i : {0, 1})
                {
                    const auto& wheel = draws[2 + i];
                    assert(wheel.Id == (i ? SedanRightWheel : SedanLeftWheel));
                    auto centre = [&](const Draw& part)
                    {
                        return part.Origin + part.X * ((i ? 1.f : -1.f) * halfTrack(front))
                               + part.Y * (front.pivot.Y + front.size.Y * .5f) + part.Z * front.pivot.Z;
                    };
                    V3 offset = centre(wheel) - centre(straight);
                    assert(offset.dot(offset) < 1e-8f);
                    assert(std::abs(wheel.X.dot(straight.Z) + std::sin(turn)) < .001f);
                }
            }
            d = {};
            render();
        }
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
    // A river panel is cosmetic. It keeps the same animated axle pair
    // and seat transforms, and the single distant draw keeps that painting.
    draws.clear();
    scene.drawVehicle(21, g.avatar.center, {1, 0}, Rickshaw::Scale, {}, 1, false, true);
    assert(draws.front().Id == CycleRiver && count(650) && count(651) && count(49));
    auto seat = Rickshaw::mount(draws.front(), Rickshaw::Bench);
    draws.clear();
    scene.drawVehicle(21, g.avatar.center, {1, 0}, Rickshaw::Scale, {}, 1);
    auto offset = Rickshaw::mount(draws.front(), Rickshaw::Bench) - seat;
    assert(offset.dot(offset) < 1e-8f);
    draws.clear();
    scene.drawVehicle(21, g.avatar.center + V2{15, 0}, {1, 0}, Rickshaw::Scale, {}, 1, false, true);
    assert(draws.size() == 1 && draws.front().Id == CycleRiverDistant);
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
    g.avatar.transfer = {};
    parkingTests(g);
    pickupTests(g);
    windshieldTest(g);
    drivingTests(g);
}

static void fittings(const char* data)
{
    namespace Art = VehicleArt;
    Game game;
    game.start(data, "", false, false);
    StreetReplay replay;
    replay.begin(game, "day");
    game.explore(game.city.home);
    auto& scene = game.scene;
    auto& city = game.city;
    auto& draws = scene.draws;
    for (int id = Art::Hood; id <= Art::Car; ++id)
        assert(!city.meshes.contains(id));
    for (int model : {21, 36, 30, 31, 32, 33, 34, 35, 39, 41})
        for (unsigned paint : {0u, 1u, 2u})
            for (float distance : {0.f, 15.f})
            {
                draws.clear();
                Driver driver;
                driver.acceleration = -2;
                driver.rolling = .7f;
                auto point = game.avatar.center + V2{distance, 0};
                scene.drawVehicle(model, point, forward(38), Vehicle::scaleFor(model), driver, 9, false, paint == 2);
                size_t count = draws.size();
                Art::traffic(scene, 0, model, paint, false);
                assert(draws.size() == count + 1);
                const auto& detail = draws.back();
                assert(Art::accessory(detail.Id));
                for (V3 offset : {detail.Origin - draws[0].Origin, detail.X - draws[0].X,
                                  detail.Y - draws[0].Y, detail.Z - draws[0].Z})
                    assert(offset.dot(offset) < 1e-10f);
                const auto& m = city.meshes.at(detail.Id);
                assert(!m.tris.empty() && m.verts.size() == m.normals.size() && m.verts.size() == m.colors.size());
                const auto& envelope = city.meshes.at(model);
                for (V3 p : m.verts)
                {
                    assert(std::abs(p.X - envelope.pivot.X) <= envelope.size.X * .5f + .00001f);
                    assert(std::abs(p.Z - envelope.pivot.Z) <= envelope.size.Z * .5f + .00001f);
                    for (int axle : {0, 1})
                    {
                        const auto& wheel = city.meshes.at(axleMesh(model, axle));
                        float r = .5f * wheel.size.Y;
                        assert(std::hypot(p.Z - wheel.pivot.Z, p.Y - wheel.pivot.Y - r) > r + .002f);
                    }
                    if (model == 21)
                        assert(p.Y >= .39f - 1e-6f && p.Z < -.06f);
                    if (model >= 30 && model <= 35)
                    {
                        const auto& door = city.meshes.at(907);
                        assert(p.Z < door.pivot.Z - .224f - door.size.Z * .5f ||
                               p.Z > door.pivot.Z + door.size.Z * .5f);
                    }
                }
                if (model == 39)
                {
                    Art::traffic(scene, 0, model, paint, true);
                    assert(draws.size() == count + 1);
                }
            }
    for (int id : {int(Art::Parcel), Art::Parcel + 1})
    {
        Art::attach(scene, 0, id);
        const auto& rack = city.meshes.at(id);
        for (V3 p : rack.verts)
            assert(p.Y > .78f && p.Y < 1.09f && std::abs(p.Z) < .3f && p.X > -.8f && p.X < -.35f);
    }
    auto& bus = game.transport.buses.at(0);
    for (int sign : {1, -1})
    {
        bus.sign = sign;
        int place = Art::terminal(city, bus);
        string label = sign > 0 ? "Aftabnagar" : "Banasree";
        assert(city.places.at(place).name == label);
        game.actions.prompt = {};
        game.actions.offer(Target::Bus, 0, game.avatar.center);
        game.actions.interact();
        assert(game.actions.menu.detail.starts_with("Near " + label + "   /   "));
        assert(game.actions.menu.actions.at(0).verb == Verb::Board);
        game.menus.open(Panel::None);
        draws.clear();
        scene.drawVehicle(30, game.avatar.center, forward(33), 1, {}, 4);
        Art::service(scene, 0, bus, false);
        assert(draws.back().Id == Art::board(place));
        for (V3 p : city.meshes.at(draws.back().Id).verts)
            assert(p.Y >= .56f && p.Y <= .63f && p.Z <= .844f);
        Art::service(scene, 0, bus, true);
        assert(draws.back().Id == Art::Door &&
               city.meshes.at(Art::Door).pivot.Y > city.meshes.at(907).pivot.Y + city.meshes.at(907).size.Y);
    }
    // Compare the actual street draws, including a site of each kind.
    auto marked = [&](V2 point, int id)
    {
        return std::any_of(draws.begin(), draws.end(), [&](const Draw& d)
                           { return d.Id == id && (d.Origin.flat() - point).length() < .001f; });
    };
    scene.screen = {1440, 900};
    auto look = [&](V2 feet, V2 point)
    {
        game.avatar.center = feet;
        game.avatar.yaw = (point - feet).yaw();
        game.avatar.zoom = .6f;
        draws.clear();
        scene.street();
    };
    bool stand = false, bay = false;
    for (const auto& street : city.streets)
    {
        if (street.firstParked < 0)
            continue;
        const auto& site = city.sites[street.firstParked];
        bool& checked = site.parkedCar() ? bay : stand;
        if (checked)
            continue;
        V2 out = street.along.side() * street.parkingSide;
        V2 feet = street.start + street.along * (site.point - street.start).dot(street.along) +
                  out * (street.width + WalkingOffset);
        look(feet, site.point);
        assert(marked(site.point, 600 + site.model));
        assert(marked(site.point, Art::Hire) == !site.parkedCar());
        assert(!marked(site.point, Art::Car));
        checked = true;
    }
    assert(stand && bay);
    const auto& car = game.player.sedan;
    look(car.pos + car.dir.side() * .6f, car.pos);
    assert(game.player.besideCar() && marked(car.pos, Art::Car));
    game.avatar.driving = true;
    look(car.pos, car.pos + car.dir);
    assert(!marked(car.pos, Art::Car));
    std::cout << "G43 wheel envelopes, carrier bounds, school exclusion and both terminal boards passed\n";
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    fleetTests();
    streetTests();
    sharedLinkTest();
    turnaroundTest();
    parallelStreetTest();
    checkPromotions(argv[1]);
    drawTests(argv[1]);
    fittings(argv[1]);
    std::cout << "Traffic behaviour and vehicle draw checks passed\n";
}
