#include "Life.h"
#include "../Source/DhakaRig/Studio.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>

using namespace Dhaka;

// Check each link once, including short bends, transitions and distant districts.
static void validateRoads(Game& g)
{
    assert(g.edges.size() == 3 * 140255);
    assert(g.streets.size() == g.edges.size() / 3);
    vector<int> owners(g.streets.size());
    for (auto& [cell, block] : g.blocks)
        for (int edge : block.ownedEdges)
            ++owners[edge / 3];
    int posts = 0;
    for (const auto& [cell, block] : g.blocks)
        for (const auto& post : block.signals)
        {
            assert(g.streetHeight(post.point) > 0 && g.streetHeight(post.point) < .02f);
            ++posts;
        }
    assert(posts > 0);
    for (size_t i = 0; i < g.signalAxis.size(); ++i)
        if (g.signalAxis[i].dot(g.signalAxis[i]) > 0)
            posts -= int(g.arms[i].size());
    assert(posts == 0);
    for (int count : owners)
        assert(count == 1);
    const int first = g.nextRoad;
    for (int i = 0; i < int(g.edges.size());)
    {
        Block batch;
        for (; i < int(g.edges.size()) && batch.ownedEdges.size() < 1024; i += 3)
            batch.ownedEdges.push_back(i);
        g.roadMesh(batch);
        const auto& m = g.meshes.at(batch.road);
        size_t n = batch.ownedEdges.size() * 8;
        assert(m.verts.size() == n && m.uv.size() == n && m.roadSize.size() == n);
        assert(m.colors.size() == n && m.normals.size() == n && m.tris.size() == n * 3 / 2);
        for (size_t k = 0; k < n; k += 8)
        {
            int edge = batch.ownedEdges[k / 8];
            float w = roadWidth(g.edges[edge + 2]);
            Route route;
            route.nodes = {g.edges[edge], g.edges[edge + 1]};
            route.measure(g.nodes);
            V2 forwardDir{}, returnDir{};
            auto outbound = g.followStreet(route, route.length() * .5f, 1, TravelWay::Lane, forwardDir);
            auto inbound = g.followStreet(route, route.length() * .5f, -1, TravelWay::Lane, returnDir);
            assert(forwardDir.dot(returnDir) < -.999f);
            assert((inbound - outbound).dot(forwardDir.side()) > .17f);
            assert(g.streetHeight(outbound) > .02f && g.streetHeight(inbound) > .02f);
            assert(m.roadSize[k].X == -w && m.roadSize[k + 4].X == w);
            assert(m.verts[k].Y < m.verts[k + 4].Y);
            assert((m.colors[k].R > 0) == (g.graph[g.edges[edge]].size() > 2));
            assert((m.colors[k].G > 0) == (g.graph[g.edges[edge + 1]].size() > 2));
            for (size_t j : {k, k + 4})
            {
                assert(m.uv[j].Y < m.uv[j + 1].Y && m.uv[j + 3].Y < m.uv[j + 2].Y);
                assert(m.uv[j].X < 0 && m.uv[j + 2].X > 0);
            }
        }
        g.meshes.erase(batch.road);
    }
    g.nextRoad = first;
}

static void validateWaterView(Game& g)
{
    g.screen = {1440, 900};
    g.center = {-184.47f, 482.4f};
    g.view(at(g.center, .33f), 78, 15, .76f, false);
    assert(g.waterInView());
    g.inside = true;
    assert(!g.waterInView());
    g.inside = false;
    g.view(at(g.center), 0, 90, 10, true);
    assert(!g.waterInView());
    g.explore(g.home);
}

static void validateJunction()
{
    Game g;
    // Two approaches stored backwards, plus a duplicate link.
    g.nodes = {{-100, 0}, {0, 0}, {100, 0}, {0, 100}, {0, -100}};
    g.edges = {0, 1, 3, 2, 1, 3, 3, 1, 3, 1, 4, 3, 1, 4, 3};
    g.buildStreets();
    g.water.assign(4096 * 4096, 0);
    auto spawn = g.nearestSidewalk({-4, 0});
    assert(std::abs(spawn.X + 4) < .001f && std::abs(spawn.Y) > roadWidth(3));
    assert(g.graph[1].size() == 4 && g.graph[4].size() == 1);
    auto straight = g.path(0, 2);
    V2 dir{};
    auto sample = [&](float metres, int sign, TravelWay way)
    {
        return g.followStreet(straight, metres, sign, way, dir);
    };
    assert(sample(50, 1, TravelWay::Lane).Y < 0 && dir.X > .99f);
    assert(sample(150, -1, TravelWay::Lane).Y > 0 && dir.X < -.99f);
    auto foot = sample(50, 1, TravelWay::Sidewalk);
    assert(foot.Y > roadWidth(3) && g.streetHeight(foot) > 0 && g.streetHeight(foot) < .02f);
    assert((foot - sample(50, -1, TravelWay::Sidewalk)).length() < .001f);
    auto stripe = sample(100, 1, TravelWay::Sidewalk);
    assert(std::abs(stripe.X) < .001f && std::abs(stripe.Y - g.streets[2].setback[1] - .25f) < .001f);
    assert(g.streetHeight(stripe) > .02f);
    Crossing crossing;
    g.followStreet(straight, 100, -1, TravelWay::Sidewalk, dir, &crossing);
    assert(crossing.street == 2 && (stripe - crossing.centre).length() < .001f);
    g.followStreet(straight, 150, -1, TravelWay::Sidewalk, dir, &crossing);
    assert(crossing.street == -1);
    for (int goal : {3, 4})
    {
        auto turn = g.path(0, goal);
        for (int sign : {-1, 1})
        {
            auto prev = g.followStreet(turn, 80, sign, TravelWay::Lane, dir);
            for (int i = 801; i <= 1200; ++i)
            {
                V2 next = g.followStreet(turn, .1f * i, sign, TravelWay::Lane, dir);
                assert((next - prev).length() < .025f && std::abs(dir.length() - 1) < .001f);
                assert(g.streetHeight(next) > .02f);
                prev = next;
            }
        }
    }
    // Walk across a tile seam on a bridge sidewalk, then stop at the water.
    g.water.assign(4096 * 4096, 255);
    V2 start{-5, 1.12f};
    V2 end = g.walk(start, {2, 0});
    assert(std::abs(end.X + 3) < .001f);
    V2 bank = g.walk(end, {0, 2});
    assert(bank.Y > 1.4f && bank.Y < 1.47f);
}

static void validateDividedRoad()
{
    // Opposite directions in neighbouring blocks, eight map metres apart.
    Game g;
    g.nodes = {{196, 0}, {196, 80}, {204, 80}, {204, 0}};
    g.edges = {0, 1, 3, 2, 3, 3};
    g.buildStreets();
    auto& west = g.blocks.at({0, 0});
    auto& east = g.blocks.at({1, 0});
    g.roadMesh(west);
    g.roadMesh(east);
    const auto& a = g.meshes.at(west.road);
    const auto& b = g.meshes.at(east.road);
    assert(a.roadSize[4].Y < 0 && b.roadSize[4].Y < 0);
    assert(a.verts[4].X < 16 && b.verts[4].X > 16);
    assert(std::abs(a.verts[7].X - (196 * Units - roadWidth(3))) < .001f);
}

static void validateCharacterControls()
{
    Game g;
    Request input{1280, 720};
    input.Dt = g.frameDt = g.animationDt = 1.f / 60;
    ActorKey player{Role::Player, 0};
    auto move = [&](V2 direction)
    {
        V2 step = g.footStep(direction, input);
        g.center = g.center + step;
        g.draws.clear();
        g.actor(player, 0, at(g.center), 0, 1, Clip::Walk);
        return g.velocity.length();
    };
    V2 diagonal{1, 1};
    assert(move(diagonal) < .2f);
    for (int i = 0; i < 30; ++i)
        move(diagonal);
    auto& pose = g.animations.at(player);
    assert(std::abs(move(diagonal) - 1.65f) < .001f && pose.jog < .01f);
    input.Jog = true;
    for (int i = 0; i < 36; ++i)
        move(diagonal);
    assert(pose.jog > .99f && pose.sprint < .01f);
    input.Sprint = true;
    for (int i = 0; i < 40; ++i)
        move(diagonal);
    assert(pose.sprint > .99f && move({}) > 5);
    for (int i = 0; i < 30; ++i)
        move({});
    assert(g.velocity.length() < .001f && pose.jog < .01f);
    g.actor(player, 0, at(g.center), 90, 1, Clip::Idle);
    assert(pose.pivot > 0 && pose.turnPhase > 0);
    g.bag.push_back(0);
    g.weather.rain = 1;
    g.actor(player, 0, at(g.center), 90, 1, Clip::Idle);
    assert(pose.bag && pose.carry == Carry::Umbrella);
    g.open(Panel::Phone);
    g.actor(player, 0, at(g.center), 90, 1, Clip::Idle);
    assert(pose.bag && pose.carry == Carry::Phone && g.draws.back().Id == 29);
    g.open(Panel::None);
    g.center = {};
    g.screen = {1280, 720};
    g.sites.push_back({{0, .6f}, 0, 2, 2, .2f, 1});
    g.blocks[{0, 0}].sites.push_back(0);
    g.followCamera();
    float hit = g.armLength;
    assert(hit < .5f && hit > .4f);
    g.blocks.clear();
    g.shoulder = 1;
    g.followCamera();
    assert(g.armLength > hit && g.armLength < 1 && g.camera.Position.X > 0);
    g.shoulder = -1;
    for (int i = 0; i < 60; ++i)
        g.followCamera();
    assert(g.camera.Position.X < -.11f);
}

static void validateAnimation(Game& g)
{
    // Hold one ankle planted for the middle of stance, including the sample
    // boundary at phase zero. Starting on different ticks must give the same gait.
    ActorKey key{Role::Player, 0};
    auto step = [&](Clip clip, float distance, float dt, float angle = 0)
    {
        g.draws.clear();
        g.animationDt = dt;
        g.actor(key, 0, {0, 0, -distance}, angle, 1, clip);
        auto& state = g.animations.at(key);
        return sample(g, clip, state.phase, state.activityTime * tau / 6);
    };
    auto& track = g.animations[key];
    step(Clip::Walk, 0, 0);
    track.phase = .8f;
    V3 ankle{-.093f, .089f, 0};
    for (int i = 0; i <= 40; ++i)
    {
        float distance = 1.32f * i / 100;
        auto pose = step(Clip::Walk, distance, .01f);
        V3 foot = pose[14].point(ankle);
        assert(std::abs(foot.Z - distance + .264f) < .001f);
        assert(std::abs(foot.X - ankle.X) < .001f && std::abs(foot.Y - ankle.Y) < .001f);
    }
    auto previous = sample(g, Clip::Walk, track.phase, track.activityTime * tau / 6);
    auto paused = step(Clip::Walk, .528f, 0);
    V3 delta = previous[14].offset - paused[14].offset;
    assert(delta.dot(delta) < 1e-10f);
    track.phase = .8f;
    track.target = {};
    for (int i = 1; i <= 10; ++i)
        step(Clip::Walk, .0528f * i, .04f);
    delta = sample(g, Clip::Walk, track.phase, track.activityTime * tau / 6)[14].point(ankle) - previous[14].point(ankle);
    assert(delta.dot(delta) < 1e-9f);
    step(Clip::Idle, .528f, .08f, 90);
    assert(track.yaw > 0 && track.yaw < 90 && track.elapsed < track.duration);
    step(Clip::Idle, .528f, .08f, 90);
    assert(track.elapsed >= track.duration);
    auto talk = step(Clip::StandTalk, .528f, .2f);
    assert(talk[0].point({0, .925f, 0}).Y > .9f);
    auto pedal = step(Clip::Pedal, .528f, .2f);
    float left = pedal[14].point(ankle).Y;
    float right = pedal[15].point({.093f, .089f, 0}).Y;
    pedal = step(Clip::Pedal, 2.578f, .25f);
    assert(std::abs(pedal[14].point(ankle).Y - right) < .001f && std::abs(left - right) > .05f);
    g.animations.clear();
    g.draws.clear();
    for (int i = 0; i < 320; ++i)
    {
        auto& d = g.actor({Role::Resident, i}, 1, {}, 0, 1, Clip(i % int(Clip::Count)));
        assert(d.character && d.actorKey.second == i);
        assert(g.animations.at(d.actorKey).clip == Clip(i % int(Clip::Count)));
    }
    g.animations.clear();
    g.draws.clear();
}

static void validateTraffic()
{
    Game g;
    g.nodes = {{-200, 0}, {0, 0}, {200, 0}, {0, 200}, {0, -200}};
    g.edges = {0, 1, 4, 1, 2, 4, 3, 1, 4, 1, 4, 4};
    g.buildStreets();
    g.prepareTraffic();
    g.center = {20, 20};
    g.people.resize(2);
    g.people[0].primary = g.path(0, 2);
    g.people[0].local = g.path(3, 4);
    g.meshes[37].size = {.39f, .36f, .85f};
    g.meshes[21].size = {.394f, .6f, .8f};
    auto car = [&](int route, float distance, int model = 37)
    {
        Vehicle v{route, model, 1, distance};
        v.pos = g.followStreet(g.corridorRoute(route), distance, 1, TravelWay::Lane, v.dir);
        v.driver.velocity = model == 21 ? 1.8f : 5.f;
        return v;
    };
    auto run = [&](int n, float time)
    {
        for (int i = 0; i < n; ++i)
            g.trafficStep(.125f, time, true);
    };
    assert(g.signalAt(1, {1, 0}, 0) == Signal::Amber);
    assert(g.signalAt(1, {-1, 0}, 6) == Signal::Red);
    assert(g.signalAt(1, {0, 1}, 6) == Signal::Green);
    g.center = {};
    for (int second : {0, 6, 24})
    {
        g.fraction = second / 60.f;
        g.draws.clear();
        g.drawSignals();
        assert(g.draws.size() == 4);
        for (const auto& draw : g.draws)
        {
            int phase = int(g.signalAt(1, draw.Z.flat(), second));
            assert(draw.Id == 899 + phase && !g.meshes.at(draw.Id).tris.empty());
        }
    }
    g.fraction = 0;
    g.center = {20, 20};
    g.traffic = {car(0, 165), car(0, 145)};
    run(120, 6);
    auto& lead = g.traffic[0];
    auto& rear = g.traffic[1];
    assert(lead.driver.velocity == 0 && lead.driver.brake == Brake::Signal);
    assert(lead.pos.X < -1.85f && rear.pos.X < lead.pos.X - .78f && rear.driver.velocity < .1f);
    run(1, 24);
    assert(lead.driver.velocity > 0 && lead.driver.velocity < 1);
    run(112, 24);
    assert(rear.distance > 200 && lead.distance > rear.distance);

    // A bus on the far side of the city still follows the signal when
    // the local simulation is disabled. The map uses its stopped position.
    g.buses.push_back({g.people[0].primary, 154});
    g.buses.front().driver.velocity = 5;
    for (int i = 0; i < 64; ++i)
        g.trafficStep(.25f, 6, false);
    auto& bus = g.buses.front();
    assert(bus.driver.velocity == 0 && bus.driver.brake == Brake::Signal);
    V2 heading;
    auto stopped = g.busPosition(bus, heading);
    assert(stopped.X < -2.34f && heading.X > .99f);
    g.fraction = .9f;
    assert((stopped - g.busPosition(bus, heading)).length() < .001f);
    for (int i = 0; i < 60; ++i)
        g.trafficStep(.25f, 24, false);
    assert(bus.distance > 200);
    g.buses.clear();
    g.fraction = 0;

    // Uncontrolled junctions grant the box to one approach until its tail clears.
    g.signalAxis[1] = {};
    g.traffic = {car(0, 165), car(1, 165)};
    bool held = false;
    for (int i = 0; i < 220; ++i)
    {
        run(1, 0);
        const auto& a = g.traffic[0];
        const auto& b = g.traffic[1];
        held |= a.driver.brake == Brake::Junction || b.driver.brake == Brake::Junction;
        assert(!(a.driver.junction == 1 && b.driver.junction == 1));
        assert((a.pos - b.pos).length() > .75f);
    }
    assert(held && g.traffic[0].distance > 200 && g.traffic[1].distance > 200);

    g.traffic = {car(0, 35)};
    g.people[1].pos = {-11, -.475f};
    g.nearby[1].task = Behaviour::Cross;
    run(80, 0);
    assert(g.traffic[0].driver.brake == Brake::Pedestrian && g.traffic[0].pos.X < -11.5f);
    g.nearby.clear();
    run(32, 0);
    assert(g.traffic[0].pos.X > -11);

    // A slow rickshaw can be passed without entering the opposing lane.
    g.traffic = {car(0, 40, 21), car(0, 20)};
    bool passed = false;
    for (int i = 0; i < 160; ++i)
    {
        run(1, 0);
        const auto& bike = g.traffic[0];
        const auto& taxi = g.traffic[1];
        if (std::abs(bike.pos.X - taxi.pos.X) < .63f)
            assert(taxi.pos.Y - bike.pos.Y > .3f && taxi.pos.Y < -.18f);
        passed |= taxi.distance > bike.distance + 10;
    }
    assert(passed);

    // Player collision still works with an empty draw list.
    g.water.assign(4096 * 4096, 0);
    g.traffic = {car(0, 40)};
    V2 start = g.traffic[0].pos - V2{2, 0};
    assert(g.walk(start, {4, 0}).X < g.traffic[0].pos.X - .37f);
    g.center = g.traffic[0].pos + V2{1.4f, 0};
    run(80, 0);
    assert(g.traffic[0].driver.brake == Brake::Pedestrian && g.traffic[0].driver.velocity == 0);

    // The same trip covers less ground in a downpour and surfaces the delay.
    g.tracked = 0;
    g.traffic = {car(0, 30)};
    run(24, 0);
    float fairDistance = g.traffic[0].distance;
    g.traffic = {car(0, 30)};
    g.weather.rain = g.weather.puddles = g.weather.wetness = 1;
    run(24, 0);
    assert(g.traffic[0].distance < fairDistance && g.traffic[0].driver.brake == Brake::Weather);
}

static void validateResidents()
{
    Game g;
    g.nodes = {{-100, 0}, {0, 0}, {100, 0}, {0, 100}, {0, -100}};
    g.edges = {0, 1, 3, 1, 2, 3, 1, 3, 3, 1, 4, 3};
    g.buildStreets();
    g.people.resize(3);
    auto& adult = g.people[0];
    auto& child = g.people[1];
    auto& neighbour = g.people[2];
    adult.companion = neighbour.companion = -1;
    child.companion = 0;
    adult.primary = g.path(0, 2);
    adult.first = child.first = {&adult.primary, Shopping, 480, 10, 20};
    g.tracked = 0;
    auto step = [&](float time)
    {
        g.clock = 480 + int(time);
        g.fraction = time - int(time);
        g.updatePeople();
        g.updateResidents();
    };
    step(1);
    assert(g.nearby.size() == 1 && g.residentAction(1).clip == Clip::Walk);
    assert(std::abs((child.pos - adult.pos).length() - .19f) < .001f);
    // The player walks up to a resident, who turns and pauses, then catches up.
    g.tracked = -1;
    g.center = adult.pos + adult.dir * .5f;
    step(1.01f);
    assert(g.nearby.at(0).task == Behaviour::Greet);
    assert(g.met.at({0, 0}).wave == 0 && !g.met.at({0, 0}).days);
    assert(g.residentAction(0).clip == Clip::Wave);
    V2 hello = adult.pos;
    step(1.08f);
    assert((adult.pos - hello).length() < .001f && g.residentAction(1).clip == Clip::Idle);
    step(1.25f);
    assert(g.residentAction(0).clip == Clip::Walk && adult.pos.X > hello.X);
    g.tracked = 0;
    step(1.45f);
    step(1.65f);
    assert(std::abs(g.nearby.at(0).progress - 1.65f) < .001f);

    // Two neighbours at different points on the same pavement stop together.
    neighbour.primary = adult.primary;
    neighbour.first = {&neighbour.primary, Working, 480, 11, 30};
    step(3);
    assert(g.nearby.at(0).partner == 2 && g.nearby.at(2).partner == 0);
    assert(adult.life.chatPartner == 2 && neighbour.life.chatPartner == 0);
    int joy = adult.life.happiness;
    g.converse(0, 2);
    assert(adult.life.happiness == joy);
    assert(g.nearby.at(0).facing.dot(g.nearby.at(2).facing) < -.99f);
    assert(g.residentAction(0).clip == Clip::StandTalk);
    V2 chat = neighbour.pos;
    step(3.2f);
    assert((neighbour.pos - chat).length() < .001f);
    step(3.4f);
    assert(g.nearby.at(0).partner == -1 && g.nearby.at(2).partner == -1);
    neighbour.first = {};

    // Approach the marked crossing, hold at the kerb for a bus, then clear it.
    float t = 4;
    step(t);
    while (t < 5 && g.nearby.at(0).task != Behaviour::Check)
        step(t += .01f);
    assert(g.nearby.at(0).task == Behaviour::Check);
    V2 kerb = adult.pos;
    assert(kerb.X < -roadWidth(3) && g.residentAction(0).clip == Clip::CheckRoad);
    g.buses.push_back({g.path(3, 4)});
    g.buses[0].distance = 73;
    g.buses[0].driver.velocity = 3;
    step(t += .11f);
    assert(g.nearby.at(0).task == Behaviour::Yield && (adult.pos - kerb).length() < .001f);
    g.buses.clear();
    Vehicle car;
    car.pos = {0, 2};
    car.dir = {0, -1};
    car.driver.velocity = 3;
    g.traffic.push_back(car);
    step(t += .01f);
    assert(g.nearby.at(0).task == Behaviour::Yield);
    g.traffic.clear();
    step(t += .01f);
    assert(g.nearby.at(0).task == Behaviour::Cross && adult.pos.X > kerb.X);
    for (; t < 6.5f; t += .02f)
        step(t);
    assert(g.nearby.at(0).task == Behaviour::Walk && std::abs(g.nearby.at(0).progress - (t - .02f)) < .001f);

    // An open shop with a lone vendor gets a conversation. Without a
    // vendor, the resident looks at the same storefront instead.
    step(7);
    g.catalog.push_back({"Milk tea", "drink", "milk-tea", 20});
    g.stores[19].push_back({"Tea stall", "stall", 0, {0}});
    adult.life.wallet = 50;
    g.sites.push_back({adult.pos + V2{0, .65f}, 180, 1, 1, .5f, 19});
    g.blocks[{0, 0}].sites.push_back(0);
    step(7.05f);
    assert(g.nearby.at(0).shop == 0 && g.nearby.at(0).task == Behaviour::Order);
    assert(g.residentAction(0).clip == Clip::Order);
    assert(adult.life.wallet == 30 && adult.life.inventory == vector<int>{0});
    g.orderSnack(0, 0);
    assert(adult.life.wallet == 30 && g.sold.empty());
    g.nearby.clear();
    g.sites[0].point.X -= 2.f / 113;
    step(7.05f);
    assert(g.nearby.at(0).task == Behaviour::Browse && g.nearby.at(0).facing.Y > .95f);
    assert(g.residentAction(0).clip == Clip::Browse);
    step(10);
    assert(adult.activity == Shopping && g.nearby.empty());
    assert(adult.life.chatPartner == 2 && adult.life.inventory == vector<int>{0});
    step(34);
    for (int i = 1; i <= 100 && g.nearby.at(0).task != Behaviour::Check; ++i)
        step(34 + .01f * i);
    assert(g.nearby.at(0).task == Behaviour::Check && adult.pos.X > roadWidth(3));
    g.zoom = 20;
    step(35);
    assert(g.nearby.empty());
    step(40);
    assert(adult.activity != Travel && child.activity != Travel);

    g.zoom = .56f;
    g.weather.rain = 1;
    g.water.assign(4096 * 4096, 0);
    step(7);
    assert(!g.residentUmbrella(1));
    assert(g.residentUmbrella(0) == (weatherSeed(0) % 10 < 7));
    g.sites[0].point = adult.pos + V2{0, .65f};
    step(7.02f);
    assert(g.nearby.at(0).task == Behaviour::SeekShelter);
    step(7.10f);
    assert(g.nearby.at(0).task == Behaviour::Shelter && !g.residentUmbrella(0));
    assert(std::abs((child.pos - adult.pos).length() - .19f) < .001f);
    g.weather.rain = 0;
    step(7.12f);
    assert(g.nearby.at(0).task == Behaviour::LeaveShelter);
    step(7.22f);
    assert(g.nearby.at(0).task == Behaviour::Walk);
}

static void validateClimate(Game& g)
{
    const auto winter = weatherAt(230 * 1440 + 406);
    const auto winterNoon = weatherAt(230 * 1440 + 720);
    const auto summer = weatherAt(52 * 1440 + 720);
    assert(winter.season == Season::Winter && winter.fog > .2f && winterNoon.fog == 0.f);
    assert(winter.rain < .15f);
    assert(summer.season == Season::Monsoon && summer.sunrise < winter.sunrise && summer.sunset > winter.sunset);
    assert(weatherAt(170 * 1440).season == Season::PostMonsoon);
    assert(weatherAt(480).season == Season::PreMonsoon);
    bool storm = false, drying = false;
    for (int minute = 35 * 1440; minute < 44 * 1440; minute += 2)
    {
        auto state = weatherAt(minute);
        storm |= state.storm > .45f;
        drying |= state.rain < .05f && state.wetness > .12f && state.puddles > .12f;
        assert(state.humidity >= 0 && state.humidity <= 1 && state.wind.length() <= 1.001f);
    }
    assert(storm && drying);
    int clock = g.clock;
    bool cancelled = false, delayed = false;
    for (int day = 35; day < 44 && (!cancelled || !delayed); ++day)
    {
        g.clock = day * 1440;
        g.planDay();
        cancelled |= std::any_of(g.people.begin(), g.people.end(), [](const Citizen& p) { return p.cancelledByWeather; });
        delayed |= std::any_of(g.people.begin(), g.people.end(), [](const Citizen& p) { return p.first.weatherDelay; });
    }
    assert(cancelled && delayed);
    g.clock = clock;
    g.planDay();
    g.updatePeople();
}

static void validateContinuity(Game& g)
{
    g.explore(g.home);
    g.autonomy = false;
    g.funds = 20000;
    g.clock = 1440 + 480; // Monday
    g.planDay();
    g.updatePeople();
    auto nextDay = [&]()
    {
        g.clock = (g.clock / 1440 + 1) * 1440 - 1;
        g.minute();
        g.clock += 480;
        g.updatePeople();
    };
    auto action = [&](Verb verb)
    {
        for (int i = 0; i < int(g.menu.actions.size()); ++i)
            if (g.menu.actions[i].verb == verb)
                return i;
        return -1;
    };
    int id = 0;
    while (g.people.at(id).role != 2 || g.people[id].nights || g.people[id].life.friendId < 0)
        ++id;
    auto& life = g.people[id].life;
    assert(g.people[life.friendId].life.friendId == id);
    assert(g.people[life.friendId].family != g.people[id].family);
    int pay = life.income, wallet = life.wallet, favourite = life.favourite;
    assert(pay > 0 && favourite >= 0);
    auto meet = [&]()
    {
        g.open(Panel::None);
        g.prompt = {Target::Resident, id, -1, g.center, 0, g.people[id].name};
        g.interact();
    };
    meet();
    g.choose(action(Verb::Greet));
    g.bag = {favourite};
    meet();
    assert(action(Verb::Greet) < 0 && action(Verb::Share) >= 0);
    g.choose(action(Verb::Share));
    assert(g.bag.empty() && life.inventory.size() == 2);
    int affinity = g.met.at({0, id}).affinity;
    assert(affinity >= 29 && g.met.at({0, id}).gift == favourite);
    g.selected = 1;
    meet();
    assert(action(Verb::Greet) >= 0 && !g.met.count({1, id}));
    g.selected = 0;
    meet();
    g.choose(action(Verb::Profile));
    assert(g.panel == Panel::Profile && g.focus == id);
    g.open(Panel::None);

    int site = 0;
    while (g.sites.at(site).model != 1)
        ++site;
    auto shop = [&](Target target = Target::Store, int sign = 1)
    {
        g.open(Panel::None);
        g.room = {site, sign};
        g.prompt = {target, site, sign, {}, 0, ""};
        g.interact();
    };
    std::array key{0, site, 1};
    shop();
    g.bag.assign(Game::Capacity, favourite);
    g.choose(action(Verb::Pack));
    assert(g.customers.empty());
    g.bag.clear();
    g.choose(action(Verb::Eat));
    shop(Target::Table);
    g.choose(action(Verb::Eat));
    assert(g.customers.at(key).days == 1);
    int happiness = life.happiness, stress = life.stress;
    assert(g.save());
    g.met.clear();
    g.customers.clear();
    life = {};
    assert(g.restore());
    assert(life.happiness == happiness && life.stress == stress && life.favourite == favourite &&
           life.inventory.size() == 2 && g.met.at({0, id}).affinity == affinity);
    nextDay();
    assert(life.wallet >= wallet + pay - 100 && life.progress == life.wallet);
    g.exitBuilding();
    meet();
    g.choose(action(Verb::Greet));
    assert(g.met.at({0, id}).days == 2 && g.met.at({0, id}).affinity > affinity);
    for (int day = 2; day <= 4; ++day)
    {
        shop();
        assert(g.menu.actions.at(0).price == (day == 4 ? 18 : 20));
        assert(action(Verb::AcceptTea) < 0);
        g.choose(action(Verb::Eat));
        nextDay();
    }
    assert(g.clock / 1440 == 5 && g.customers.at(key).days == 4);
    assert(g.save());
    g.customers.clear();
    assert(g.restore());
    g.selected = 1;
    shop();
    assert(g.menu.actions.at(0).price == 20 && action(Verb::AcceptTea) < 0);
    g.selected = 0;
    shop(Target::Store, 0);
    assert(g.menu.actions.at(0).price == 20 && action(Verb::AcceptTea) < 0);
    shop(Target::Table);
    assert(g.menu.detail.find("Milk tea") != string::npos && action(Verb::AcceptTea) >= 0);
    int cash = g.funds;
    g.choose(action(Verb::Pack));
    assert(g.funds == cash - 18 && g.statements[0].net() == -18);
    shop();
    int before = g.clock;
    g.choose(action(Verb::AcceptTea));
    assert(g.clock == before + 15 && g.funds == cash - 18);
    assert(g.save() && g.restore());
    shop();
    assert(action(Verb::AcceptTea) < 0 && g.customers.at(key).teaDay == 5);
    g.open(Panel::Acquaintances);
    assert(g.directory.size() == 2 && g.directory.front().id == site);
    // Remote check-ins share the daily limit with street greetings. Friendship
    // now affects a first introduction to the resident's own friend.
    g.greetResident(id, true);
    assert(g.met.at({0, id}).days == 3);
    g.greetResident(id);
    assert(g.met.at({0, id}).days == 3);
    assert(g.greetResident(life.friendId).find("told me about you") != string::npos);
    // An invalid social record must not partially replace the live household.
    std::ifstream input(g.saveFile);
    string data((std::istreambuf_iterator<char>(input)), {});
    string header = "\n" + to_string(g.people.size()) + " \n";
    size_t start = data.find(header);
    assert(start != string::npos);
    std::ofstream(g.saveFile) << data.substr(0, start + header.size()) << "0 101 0 0 0 -1 -1 -1 0\nEND";
    ++g.funds;
    assert(!g.restore() && g.funds == cash - 17 && g.customers.at(key).teaDay == 5);
    for (int version : {4, 5})
    {
        std::ofstream old(g.saveFile);
        old << "DhakaNative" << version << " 1920 999 32 0 0 0 0 1 1 0 0 0\n"
               "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
               "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n0 100 0 - - 1 0 12 1 0 0 0 ";
        for (size_t i = 0; i < g.statements.size() * size_t(Account::Count); ++i)
            old << "0 ";
        if (version == 5)
            old << "3 1 1 0 0 0 ";
        old << "END";
        old.close();
        assert(g.restore() && g.customers.empty() && g.met.size() == 1);
        assert(g.met.at({0, 12}).last == 1 && g.met.at({0, 12}).days == 1);
        assert(g.looks[0].design == (version == 5 ? 3 : 0));
    }
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    validateResidents();
    validateDividedRoad();
    validateJunction();
    validateTraffic();
    Game g;
    g.start(argv[1], argv[2]);
    validateClimate(g);
    assert(g.clock == 480 && g.people.size() == 12614 && g.totals[Travel] == 1281);
    // The baker checks the base lot count. Retention rules can remove individual sites.
    assert(g.places.size() == 201 && !g.sites.empty() && g.nodes.size() == 121923);
    for (const auto& site : g.sites)
    {
        assert(site.model >= 1 && site.model <= 22 && site.w > 0 && site.h > 0 && site.d > 0);
        assert(std::isfinite(site.point.dot(site.point)) && std::isfinite(site.yaw));
        assert(std::isfinite(site.w + site.h + site.d));
    }
    validateRoads(g);
    validateCharacterControls();
    validateAnimation(g);
    validateWaterView(g);
    assert(detailLevel(400, 2) == 0 && detailLevel(200, 0) == 1 && detailLevel(100, 0) == 2);
    for (uint8_t previous : {0, 1})
    {
        assert(detailLevel(300, previous) == previous);
        assert(detailLevel(145, previous + 1) == previous + 1);
    }
    for (const auto& [id, mesh] : g.meshes)
    {
        int base = streetModel(id);
        if (base == id)
            continue;
        assert(!mesh.tris.empty() && mesh.tris.size() < g.meshes.at(base).tris.size());
        assert(mesh.uv.empty() == g.meshes.at(base).uv.empty() && !g.images.count(id));
    }
    assert(g.images.at(-3).side == 192 && g.images.at(-4).side == 192);
    for (int i = 50; i < 106; ++i)
        assert(g.meshes.at(i).weights.size() == g.meshes.at(i).verts.size());
    for (auto v : g.bones)
        assert(std::isfinite(v.dot(v)));
    for (auto& [id, m] : g.meshes)
        for (auto& w : m.weights)
            for (auto weight : w)
                assert(weight < 32768);
    Request input{1280, 720};
    input.Dt = 1.f / 60;
    auto validate = [&]()
    {
        g.tick(input);
        assert(!g.draws.empty() && !g.labels.empty() && !g.hits.empty());
        for (auto& d : g.draws)
        {
            assert(g.meshes.count(d.Id) && std::isfinite(d.Origin.dot(d.Origin)));
            assert(!d.Texture || g.images.count(d.Texture));
            if (!d.character)
                continue;
            auto& state = g.animations.at(d.actorKey);
            assert(state.phase >= 0 && state.phase < 1 && state.activityTime >= 0 && state.activityTime < 6);
            auto pose = sample(g, state.clip, state.phase, state.activityTime * tau / 6);
            for (auto& j : pose)
            {
                assert(std::isfinite(j.offset.dot(j.offset)));
                assert(std::abs(j.x.dot(j.x) - 1) < .001f && std::abs(j.z.dot(j.z) - 1) < .001f);
                assert(std::abs(j.x.dot(j.y)) < .001f);
            }
        }
    };
    auto key = [&](int k)
    {
        Request e{};
        e.Kind = 1;
        e.Key = k;
        g.event(e);
        validate();
    };
    auto click = [&](string text, string row = "")
    {
        float top = -1;
        if (!row.empty())
        {
            auto match = std::find_if(g.labels.begin(), g.labels.end(), [&](auto& l) { return l.caption == row; });
            assert(match != g.labels.end());
            top = match->Area.Y;
        }
        for (auto it = g.labels.rbegin(); it != g.labels.rend(); ++it)
            if (it->caption == text && (row.empty() || top == it->Area.Y))
            {
                auto b = it->Area;
                Request e{};
                e.X = b.X + b.W * .5f;
                e.Y = b.Y + b.H * .5f;
                e.Kind = 2;
                g.event(e);
                e.Kind = 4;
                g.event(e);
                validate();
                return;
            }
        std::cerr << "Missing button " << text << "\n";
        std::abort();
    };
    validate();
    assert(renderPercent(0, 1280, 720) == 100 && renderPercent(0, 2880, 1800) == 80);
    assert(renderPercent(0, 7680, 4320) == 50);
    input.Width = 2880;
    input.Height = 1800;
    key(7);
    assert(g.panel == Panel::Settings);
    for (int choice : RenderScales)
    {
        click(choice ? to_string(choice) + "%" : "Auto");
        assert(g.renderScale == choice && g.screen.X == 2880 && g.screen.Y == 1800);
        assert(renderPercent(g.renderScale, g.screen.X, g.screen.Y) == (choice ? choice : 80));
    }
    click("Performance");
    assert(g.performanceMode && g.renderScale == 100);
    click("Full effects");
    assert(!g.performanceMode && g.renderScale == 100);
    click("Auto");
    click("Resume");
    key(19);
    click("Next");
    click("Jade");
    click("Copper");
    click("Done");
    assert(g.save());
    g.looks[0] = {};
    assert(g.restore() && g.looks[0].design == 1 && g.looks[0].dye == 5 && g.looks[0].hair == 2);
    g.looks[0] = {};
    assert(!g.renderScale && g.panel == Panel::None);
    input.Width = 1280;
    input.Height = 720;
    validate();
    auto t = std::chrono::steady_clock::now();
    size_t actors = 0;
    for (int i = 0; i < 600; ++i)
    {
        g.tick(input);
        actors += std::count_if(g.draws.begin(), g.draws.end(), [](auto& d) { return d.character; });
    }
    auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    std::cout << "Native simulation + scene submission data, 600 frames: " << ms / 600 << " ms/frame, "
              << actors / 600 << " people, " << g.draws.size() << " visible objects (excludes Unreal and GPU)\n";
    V2 start = g.center;
    input.Vertical = 1;
    for (int i = 0; i < 30; ++i)
        validate();
    input.Vertical = 0;
    assert((start - g.center).length() > .025f);
    key(13);
    int stop = g.clock;
    auto pausedResidents = g.nearby;
    for (int i = 0; i < 30; ++i)
        validate();
    assert(g.clock == stop && pausedResidents.size() == g.nearby.size());
    for (const auto& [id, state] : pausedResidents)
        assert(g.nearby.at(id).task == state.task && g.nearby.at(id).progress == state.progress);
    key(13);
    // The phone owns the management controls. The street has a live, cropped map.
    auto visible = [&](const string& text)
    {
        return std::any_of(g.labels.begin(), g.labels.end(), [&](const auto& item) { return item.caption == text; });
    };
    assert(visible("Phone") && !visible("Citywide") && !visible("Run a bus line") && !visible("Pause"));
    assert(std::any_of(g.labels.begin(), g.labels.end(), [](const Overlay& l)
    {
        return l.Texture == -2 && l.UV.W < .01f && l.UV.H == l.UV.W;
    }));
    click("Phone");
    assert(g.panel == Panel::Phone);
    auto phoneCenter = g.center;
    auto phoneTime = g.fraction;
    input.Vertical = 1;
    validate();
    input.Vertical = 0;
    assert(g.fraction == phoneTime && (g.center - phoneCenter).length() == 0);
    for (auto app : {"Maps", "Messages", "Wallet", "Transport", "Careers", "Marketplace", "Calendar", "Camera", "Contacts"})
        assert(visible(app));
    click("Wallet");
    int initial = g.funds;
    click("Withdraw Tk 500");
    assert(!g.savings && g.funds == initial && visible("Not enough savings"));
    click("Deposit Tk 100");
    assert(g.savings == 100 && g.funds == initial - 100);
    click("Withdraw Tk 100");
    assert(!g.savings && g.funds == initial && !g.statements.front().net());
    click("All apps");
    click("Messages");
    click("Chat together");
    assert(g.family[0].current()->kind == Chat);
    key(17);
    click("Calendar");
    click("View Rafi");
    assert(g.selected == 1);
    click("View Maya");
    click("Cancel");
    assert(!g.family[0].current());
    click("Invitations");
    auto invite = std::find_if(g.labels.begin(), g.labels.end(), [](const Overlay& l)
    {
        return l.caption.starts_with("Join   Tk ");
    });
    assert(invite != g.labels.end());
    click(invite->caption);
    assert(g.family[0].current()->kind == Trip && g.available() < initial);
    g.cancel(0, 0);
    key(17);
    click("Careers");
    assert(!g.directory.empty());
    click("Practice design   /   80 min");
    assert(g.family[0].current()->kind == Learn);
    g.cancel(0, 0);
    key(17);
    click("Marketplace");
    click("Decor and upgrades");
    click("Indigo");
    assert(g.palette == 2);
    click("Jade");
    click("<  Back");
    click("Find local shops");
    click("<  Back");
    assert(g.panel == Panel::Marketplace);
    click("All apps");
    click("Contacts");
    click("Businesses");
    assert(!g.directory.empty());
    click("All apps");
    click("Camera");
    assert(g.panel == Panel::Photo && !visible("Phone"));
    Request shutter{};
    shutter.Kind = 1;
    shutter.Key = 13;
    g.event(shutter);
    g.tick(input);
    assert(g.photoRequested && g.labels.empty() && g.hits.empty());
    g.photoRequested = false;
    key(7);
    key(17);
    click("Maps");
    click("Pin destination");
    assert(g.waypointName == g.places[g.dest].name);
    key(10);
    click("Clear pin");
    assert(g.waypointName.empty());
    click("Citywide");
    assert(g.zoom >= 1000);
    auto place = g.places[g.home].spawn;
    auto uv = g.project(at(place));
    assert((g.ground(uv) - place).length() < .001f);
    g.mapClick(uv, true);
    validate();
    assert(g.zoom < 1 && g.streetHeight(g.center) > 0 && g.streetHeight(g.center) < .02f);
    click("Phone");
    click("Home");
    assert(g.inside);
    click("Activities");
    click("Read a novel");
    assert(g.family[0].current()->kind == Read);
    assert(!g.movement[0].path.empty());
    for (int i = 0; i < 300; ++i)
    {
        validate();
        const auto& anim = g.animations.at({Role::Family, 0});
        auto pose = sample(g, anim.clip, anim.phase, anim.activityTime * tau / 6);
        for (int side : {0, 1})
            assert(pose[14 + side].point({side ? .093f : -.093f, .089f, 0}).Y >= .088f);
    }
    assert(g.movement[0].path.empty() && g.animations.at({Role::Family, 0}).clip == Clip::Read);
    assert(g.movement[0].pos.Z < g.animations.at({Role::Family, 0}).origin.Z);
    assert(std::any_of(g.draws.begin(), g.draws.end(), [](auto& d) { return d.Id == 27; }));
    click("Plans   1");
    click("Cancel");
    key(7);
    g.autonomy = false;
    assert(g.add(0, g.make(Sleep)) && g.add(1, g.make(Nap)) && g.waiting(1));
    g.minute();
    assert(g.family[1].current()->elapsed == 0);
    g.cancel(0, 0);
    g.cancel(1, 0);
    assert(g.add(0, g.make(Meal)) && !g.add(1, g.make(Read)));
    assert(g.available() < g.funds);
    g.cancel(0, 0);
    auto trip = g.make(Trip, g.home);
    assert(trip.cost > 0 && g.add(0, trip));
    for (int i = 0; i < 6; ++i)
        g.minute();
    assert(g.pending() == 0);
    validate();
    auto paused = g.clock;
    g.minute();
    assert(g.clock == paused);
    assert(g.save());
    g.answer(true);
    assert(g.pending() < 0);
    assert(g.restore() && g.pending() == 0);
    int funds = g.funds;
    g.answer(false);
    g.cancel(0, 0);
    assert(g.funds == funds - trip.cost);
    validate();
    click("Phone");
    click("Explore 3D");
    click("Phone");
    click("Contacts");
    click("Residents");
    click("Find a walker");
    assert(g.tracked >= 0);
    auto action = g.residentAction(g.tracked);
    assert(std::any_of(g.labels.begin(), g.labels.end(), [&](const auto& item) { return item.caption == action.label; }));
    assert(g.animations.at({Role::Resident, g.tracked}).clip == action.clip);
    click("See day");
    click("Next");
    click("Follow in 3D");
    key(7);
    key(10);
    assert(g.panel == Panel::Search);
    key(7);
    size_t fullTriangles = 0, drawnTriangles = 0;
    int populated = 0, vehicles = 0;
    bool evicted = false;
    int levels[3]{};
    for (int i = 0; i < int(g.places.size()); ++i)
    {
        g.explore(i);
        validate();
        evicted |= !g.release.empty();
        for (int id : g.release)
            assert(!g.meshes.count(id));
        for (auto* tile : g.cachedRoads)
        {
            assert(tile->road >= 1000 && g.meshes.count(tile->road));
            assert(g.cachedRoads.size() <= 150 || tile->lastDraw == g.roadFrame);
        }
        // A stationary camera must never rebuild a visible road on rollover.
        int next = g.nextRoad;
        g.drawWorld();
        assert(g.nextRoad == next && g.release.empty());
        // Advance one simulated second at every place. A list of parked
        // models alone must not count as a working traffic system.
        const auto beforeTraffic = g.traffic;
        g.advanceTraffic(1);
        bool moving = false;
        for (size_t j = 0; j < g.traffic.size(); ++j)
        {
            const auto& v = g.traffic[j];
            assert(v.driver.velocity >= 0 && std::isfinite(v.driver.velocity));
            moving |= (v.pos - beforeTraffic[j].pos).length() > .001f;
        }
        populated += moving;
        vehicles += int(g.traffic.size());
        for (auto& v : g.traffic)
            assert(v.distance >= 0 && v.distance <= g.corridorRoute(v.route).length() && std::isfinite(v.pos.X));
        V2 sidewalk = g.nearestSidewalk(g.center);
        assert(g.streetHeight(sidewalk) > 0 && g.streetHeight(sidewalk) < .02f);
        assert((g.walk(sidewalk, {}) - sidewalk).length() < .001f);
        for (const auto& d : g.draws)
        {
            const int base = streetModel(d.Id);
            if (base < 1 || base > 20)
                continue;
            assert(d.Texture == (g.images.count(base) ? base : 0));
            fullTriangles += g.meshes.at(base).tris.size() / 3;
            drawnTriangles += g.meshes.at(d.Id).tris.size() / 3;
            ++levels[d.Id == base ? 0 : d.Id / 100 - 6];
        }
    }
    assert(evicted && populated == int(g.places.size()));
    std::cout << "Traffic at " << populated << " spawns, " << vehicles << " drivers, "
              << std::count_if(g.signalAxis.begin(), g.signalAxis.end(), [](V2 d) { return d.dot(d) > 0; })
              << " signalized junctions\n";
    assert(levels[0] && levels[1] && levels[2] && drawnTriangles < fullTriangles);
    std::cout << "Street scenery at 201 spawns: " << drawnTriangles << " of " << fullTriangles
              << " full-detail triangles, instances by level " << levels[0] << ", " << levels[1] << ", "
              << levels[2] << "\n";
    g.explore(g.home);
    validate();
    click("Phone");
    click("Transport");
    assert(!g.menu.actions.empty() && g.menu.actions.front().verb == Verb::Ride);
    click("Run a bus line");
    assert(g.planning);
    g.mapClick(g.project(at(g.places[g.home].point * Units)), false);
    assert(g.firstStop == g.closest(g.places[g.home].point));
    for (int i = 0; i < int(g.places.size()); ++i)
    {
        g.preview = g.path(g.closest(g.places[g.home].point), g.closest(g.places[i].point));
        if (!g.preview.nodes.empty() && g.preview.length() >= 300 && g.preview.length() < 5000)
            break;
    }
    assert(!g.preview.nodes.empty());
    V2 end = g.nodes[g.preview.nodes.back()] * Units;
    g.mapClick(g.project(at(end)), false);
    validate();
    assert(!g.preview.nodes.empty() && g.preview.length() >= 300);
    int launchCost = g.launchFee();
    int beforeLaunch = g.funds;
    click("Launch   Tk " + to_string(launchCost));
    assert(g.buses.size() == 1 && !g.planning);
    assert(g.funds == beforeLaunch - launchCost);
    g.preview = g.path(g.buses[0].route.nodes.back(), g.buses[0].route.nodes.front());
    assert(!g.launch() && g.funds == beforeLaunch - launchCost);
    g.preview = {};
    g.speed = 0;
    float pausedDistance = g.buses[0].distance;
    validate();
    assert(g.buses[0].distance == pausedDistance);
    for (int i = 0; i < 100 && g.buses[0].trips < 2; ++i)
        g.minute();
    assert(g.buses[0].trips == 2 && g.buses[0].earnings > 0);
    int earnings = g.buses[0].earnings;
    int fraction = g.buses[0].milliTaka;
    assert(g.funds == beforeLaunch - launchCost + earnings);
    assert(g.save());
    g.buses.clear();
    assert(g.restore() && g.buses.size() == 1 && g.buses[0].earnings == earnings);
    assert(g.buses[0].milliTaka == fraction);
    for (int day = 0; day < 7; ++day)
    {
        g.clock = day * 1440;
        g.planDay();
        for (int m = 0; m < 1440; m += 30)
        {
            g.clock = day * 1440 + m;
            g.updatePeople();
            assert(int(g.travellers.size()) == g.totals[Travel]);
            assert(std::is_sorted(g.travellers.begin(), g.travellers.end()));
            for (int id : g.travellers)
                assert(g.people[id].activity == Travel);
            assert(std::accumulate(g.totals, g.totals + 8, 0) == int(g.people.size()));
        }
    }
    for (int i = 0; i < int(g.people.size()); i += 127)
    {
        g.tracked = i;
        validate();
    }
    g.tracked = -1;
    g.inside = true;
    for (int palette = 0; palette < 3; ++palette)
        for (int flags = 0; flags < 32; ++flags)
        {
            g.palette = palette;
            g.upgrades = flags & 27;
            validate();
        }
    for (int k = Cook; k <= Tea; ++k)
    {
        g.family[0].queue = {g.make(Task(k), 0)};
        validate();
        if (k == Trip)
        {
            for (int i = 0; i < 6; ++i)
                g.minute();
            validate();
            g.answer(true);
        }
    }
    // Play a counter transaction through the actual street prompt, HUD and save.
    g.explore(g.home);
    g.buses.clear();
    g.family[0] = g.family[1] = {};
    g.autonomy = false;
    g.speed = 0;
    g.selected = 0;
    g.clock = 480;
    g.planDay();
    g.updatePeople();
    g.funds = 500;
    g.statements = {};
    auto moveInside = [&](float horizontal, float vertical)
    {
        input.Dt = .1f;
        input.Horizontal = horizontal;
        input.Vertical = vertical;
        for (int i = 0; i < 26; ++i)
            validate();
        input.Vertical = input.Horizontal = 0;
        input.Dt = 1.f / 60;
        validate();
    };
    auto enter = [&]()
    {
        string name = g.prompt.title;
        V2 street = g.center;
        key(6);
        assert(g.room && g.venue().name == name && g.panel == Panel::None);
        assert(g.prompt.kind == Target::None && !g.onFoot());
        moveInside(1, 0);
        assert(g.room.pos.X > 1 && g.room.pos.X < 2.11f); // shelf collision
        g.room.pos.X = 0;
        moveInside(0, 1);
        assert(g.prompt.kind == Target::Store && g.room.pos.Y >= -.94f);
        assert((g.center - street).length() == 0);
    };
    auto counter = [&](int model, int sign)
    {
        if (g.room)
            g.exitBuilding();
        auto it = std::find_if(g.sites.begin(), g.sites.end(), [&](auto& site) { return site.model == model; });
        assert(it != g.sites.end());
        auto& mesh = g.meshes.at(model);
        auto& store = g.stores[model][sign];
        g.yaw = it->yaw;
        V2 f = forward(it->yaw);
        g.center = it->point - f * (it->d * .5f + .29f) +
                   f.side() * ((store.offset - mesh.pivot.X) * it->w / mesh.size.X);
        validate();
        assert(g.prompt.title == store.name);
    };
    counter(1, 1);
    assert(g.prompt.title == "CHA GHOR");
    g.center = g.center + forward(g.yaw) * (.29f - .071f);
    validate();
    assert(g.prompt.title == "CHA GHOR");
    enter();
    key(6);
    assert(g.panel == Panel::Interact && g.menu.actions.front().verb == Verb::Eat);
    int tea = g.menu.actions.front().index;
    assert(g.catalog[tea].id == "milk-tea");
    click("Pack", "Milk tea");
    assert(g.bag == vector<int>{tea} && g.funds == 480 && g.panel == Panel::None);
    click("E");
    click("Drink   2 min", "Milk tea");
    assert(g.clock == 482 && g.funds == 460 && g.family[0].food > 70);
    assert(g.statements[0].amounts[size_t(Account::Food)] == -40);
    key(16);
    assert(g.panel == Panel::Budget);
    assert(std::any_of(g.labels.begin(), g.labels.end(), [](const auto& label) { return label.caption == "Net change"; }));
    key(16);
    assert(g.panel == Panel::None);
    assert(g.add(0, g.make(Tea, tea)));
    g.funds = 40;
    key(6);
    click("Pack", "Milk tea");
    assert(g.funds == 40 && g.bag.size() == 1 && g.menu.feedback == "Not enough unreserved money");
    key(7);
    g.cancel(0, 0);
    assert(g.remainingStock(g.prompt, tea) == 3);
    auto shop = g.prompt;
    V2 door = g.center;
    assert(g.save());
    g.sold.clear();
    g.exitBuilding();
    assert(g.restore() && g.room && g.room.site == shop.id && g.room.sign == 1);
    assert(g.remainingStock(shop, tea) == 3);
    moveInside(0, -1);
    assert(g.prompt.kind == Target::Exit);
    click("E");
    assert(!g.room && (g.center - door).length() == 0);
    g.funds = 500;
    counter(8, 0);
    enter();
    key(6);
    click("Deposit   Tk 100");
    assert(g.savings == 100 && g.funds == 400);
    key(6);
    click("Withdraw Tk 500");
    assert(g.savings == 100 && g.funds == 400);
    key(7);
    click("Exit to street");
    g.prompt = {};
    g.offer(Target::Resident, 0, g.center);
    key(6);
    click("Introduce yourself");
    assert(g.met.at({0, 0}).last == 0 && g.family[0].social > 63);
    g.prompt = {};
    g.offer(Target::Resident, 0, g.center);
    key(6);
    assert(g.menu.actions.front().verb == Verb::Schedule);
    click("Ask about the nearest landmark");
    assert(g.menu.feedback.find(" m ") != string::npos);
    key(7);
    assert(g.save());
    g.bag.clear();
    g.met.clear();
    g.savings = 0;
    assert(g.restore() && g.savings == 100 && g.bag == vector<int>{tea} && g.met.at({0, 0}).last == 0);
    key(9);
    click("People & shops");
    click(g.people[0].name + "   /   Acquaintance");
    assert(g.focus == 0 && g.panel == Panel::Profile);
    click("People & shops");
    click(g.keeper(shop.id, shop.sign) + "   /   CHA GHOR   /   1/3 days");
    assert(g.waypointName == "CHA GHOR" && g.panel == Panel::None);
    key(15);
    key(14);
    click("Drink   Milk tea");
    assert(g.bag.empty() && g.funds == 400 && g.family[1].food > 70);
    key(7);
    counter(8, 0);
    enter();
    key(6);
    click("Withdraw Tk 100");
    assert(g.funds == 500 && g.savings == 0);
    assert(g.statements[0].net() == -40);
    counter(5, 0);
    enter();
    g.bag.assign(Game::Capacity, tea);
    key(6);
    click("Pack", "Milk tea");
    assert(g.funds == 500 && g.bag.size() == Game::Capacity && g.menu.feedback.starts_with("Bag full"));
    key(7);
    g.bag.clear();
    g.funds = 5000;
    counter(4, 0);
    enter();
    key(6);
    int colour = g.menu.actions.at(0).index;
    assert(g.catalog[colour].category == "apparel");
    g.choose(0);
    key(15);
    assert(g.menu.actions.at(0).verb == Verb::Wear);
    g.choose(0);
    assert(g.outfit[1] == colour && g.bag.empty());
    key(7);
    counter(3, 0);
    enter();
    key(6);
    g.choose(0);
    key(15);
    assert(g.menu.actions.at(0).verb == Verb::Gift);
    g.bond = 50;
    g.choose(0);
    assert(g.bond == 62 && g.bag.empty());
    key(7);
    counter(14, 0);
    enter();
    key(6);
    int beforePay = g.funds;
    click("Help pack orders   +Tk 53   60 min");
    assert(g.funds == beforePay + 53 && g.clock == 542);
    assert(g.statements[0].amounts[size_t(Account::Work)] == 53);
    assert(g.save());
    g.outfit[1] = -1;
    assert(g.restore() && g.outfit[1] == colour);
    g.funds = 400;
    counter(5, 0);
    enter();
    assert(g.remainingStock(g.prompt, tea) == 5);
    for (int j = 0; j < 5; ++j)
    {
        key(6);
        click("Pack", "Milk tea");
    }
    assert(g.remainingStock(g.prompt, tea) == 0 && g.remainingStock(shop, tea) == 3);
    key(6);
    g.choose(1);
    assert(g.funds == 300 && g.bag.size() == 5 && g.menu.feedback.starts_with("Sold out"));
    key(7);
    g.funds = Economy::DailyBills + 400;
    g.clock = 1439;
    g.minute();
    validate();
    assert(g.funds == 400 && !g.overdue);
    assert(g.sold.empty() && g.room && g.prompt.kind == Target::None);
    click("Exit to street");
    assert(!g.room);
    g.clock = 0;
    counter(1, 1);
    key(6);
    assert(g.menu.actions.empty() && g.menu.detail.starts_with("Closed"));
    key(7);
    g.zoom = 10;
    validate();
    key(6);
    assert(g.panel == Panel::None && g.prompt.kind == Target::None);
    g.explore(g.home);
    g.prompt = {};
    auto parked = std::find_if(g.sites.begin(), g.sites.end(), [](auto& s) { return s.model == 21; });
    assert(parked != g.sites.end());
    g.center = parked->point + forward(parked->yaw).side() * .32f;
    g.yaw = (parked->point - g.center).yaw();
    g.offer(Target::Rickshaw, int(parked - g.sites.begin()), g.center);
    key(6);
    auto ride = g.menu.actions.at(0);
    assert(ride.verb == Verb::Ride && ride.price > 0);
    g.choose(0);
    assert(g.dest == ride.index && g.clock == ride.minutes && g.funds == 400 - ride.price);
    assert(g.transfer.phase == Transfer::EnterRickshaw);
    bool seated = false, stepping = false;
    for (int i = 0; i < 180 && g.transfer; ++i)
    {
        validate();
        if (g.transfer)
        {
            auto& motion = g.animations.at({Role::Player, g.selected});
            seated |= motion.clip == Clip::Sit;
            stepping |= motion.step > .6f && motion.reach > .5f;
        }
    }
    assert(seated && stepping && !g.transfer && (g.center - g.places[ride.index].spawn).length() < .01f);
    auto route = g.path(g.closest(g.places[g.home].point), g.closest(g.places[g.dest].point));
    assert(!route.nodes.empty());
    g.buses.push_back({route});
    V2 dir;
    auto busStop = g.busPosition(g.buses[0], dir);
    g.center = busStop + dir.side() * .46f;
    g.yaw = (busStop - g.center).yaw();
    validate();
    assert(g.prompt.kind == Target::Bus);
    key(6);
    assert(g.menu.actions.at(0).price == Economy::busFare(route.length()));
    g.choose(0);
    assert(g.riding == 0 && g.bus == 0);
    assert(g.transfer.phase == Transfer::EnterBus);
    for (int i = 0; i < 90 && g.transfer; ++i)
        validate();
    assert(!g.transfer && g.buses[0].distance == 0);
    g.arrive(g.buses[0]);
    validate();
    assert(g.bus == -1 && g.riding == -1 && g.transfer.phase == Transfer::ExitBus);
    for (int i = 0; i < 90 && g.transfer; ++i)
        validate();
    assert(!g.transfer);
    // Walk into every building model and both signs on a shared frontage.
    g.buses.clear();
    g.clock = 480;
    for (int model = 1; model <= 16; ++model)
        for (int sign = 0; sign < int(g.stores[model].size()); ++sign)
        {
            counter(model, sign);
            enter();
            key(6);
            assert(g.panel == Panel::Interact && g.menu.target.title == g.venue().name);
            assert(!g.menu.actions.empty() || g.venue().kind == "transit");
            key(7);
            click("Exit to street");
        }
    // Table service uses the same stock as the main counter. On movement
    // the player stands in the aisle instead of walking through a chair.
    counter(5, 0);
    click("E");
    moveInside(1, 0);
    assert(g.prompt.kind == Target::Table);
    auto table = g.prompt;
    click("E");
    click("Drink   2 min", "Milk tea");
    assert(g.room.table == 1 && g.remainingStock(table, tea) == 4);
    assert(g.save());
    g.exitBuilding();
    assert(g.restore() && g.room.table == 1 && g.remainingStock(table, tea) == 4);
    moveInside(-1, 0);
    assert(g.room.table == 0);
    counter(7, 0);
    key(6);
    moveInside(-1, 0);
    assert(g.prompt.kind == Target::Store && g.prompt.title == "Browse goods");
    key(6);
    assert(g.menu.actions.front().verb == Verb::Eat);
    key(7);
    click("Exit to street");
    counter(19, 0);
    key(6);
    assert(!g.room && g.panel == Panel::Interact && !g.menu.actions.empty());
    key(7);
    // A pre-budget household keeps its money but starts with a blank statement.
    std::ofstream(argv[2]) << "DhakaNative3 480 999 32 0 0 0 0 1 1 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n0 100 1 milk-tea - - 0 0 0 END";
    assert(g.restore() && g.funds == 999 && g.savings == 100 && !g.overdue && !g.statements[0].net());
    g.autonomy = false;
    g.toggleHome();
    validate();
    click("Activities");
    click("Food delivery");
    click("Milk tea   /   Tk 35");
    assert(g.available() == 964 && !g.statements[0].net());
    int nonFood = 0;
    while (g.catalog.at(nonFood).edible())
        ++nonFood;
    assert(!g.add(0, g.make(Tea, nonFood)));
    g.clock = 1439;
    g.funds = Economy::DailyBills - 225 + 35;
    g.minute();
    assert(!g.available() && g.funds == 35 && g.savings == 100 && g.overdue == 225);
    assert(g.statements[1].net() == 225 - Economy::DailyBills && !g.statements[0].net());
    assert(g.save());
    g.cancel(0, 0);
    assert(g.overdue == 190 && !g.funds && g.statements[0].net() == -35);
    assert(g.restore() && g.overdue == 225 && g.statements[1].net() == 225 - Economy::DailyBills);
    for (int i = 0; i < 14; ++i)
        g.minute();
    assert(!g.funds && g.overdue == 225 && !g.family[0].current());
    assert(g.add(0, g.make(Work)));
    for (int i = 0; i < 150; ++i)
        g.minute();
    assert(!g.overdue && g.funds == 75 && g.savings == 100);
    assert(g.statements[0].net() == 40 && g.statements[0].amounts[size_t(Account::Bills)] == -225);
    assert(std::abs(Economy::payoutMilliTaka(400, 20) * 10 - Economy::payoutMilliTaka(4000, 20)) <= 5);
    assert(Economy::payoutMilliTaka(1000, 5) == 0);
    assert(Economy::payoutMilliTaka(1000, 36) == 10023);
    g.family[0].craft = 100000;
    assert(g.family[0].pay() == 361);
    assert(Economy::DailyBills == 908 && Economy::commission(1) == 300);
    assert(Economy::busFare(400) == 10 && Economy::busFare(10000) == 27);
    // Recovery after missing the old 09:00 work window, then two full weeks.
    g.clock = 601;
    g.funds = 0;
    g.autonomy = true;
    g.family[0] = g.family[1] = {};
    g.statements = {};
    for (int i = 0; i < 14; ++i)
        g.minute();
    assert(g.family[0].current() && g.family[0].current()->kind == Work);
    assert(!g.family[1].current() || g.family[1].current()->kind != Work);
    int opening = 0;
    for (int i = 0; i < 14 * 1440; ++i)
    {
        g.minute();
        assert(g.available() >= 0 && !g.overdue);
        if (g.clock == 8 * 1440)
            opening = g.funds;
    }
    int change = 0;
    for (const auto& day : g.statements)
        change += day.net();
    assert(g.funds == opening + change && g.funds > 0 && g.funds < 3 * Economy::DailyBills);
    std::ofstream(argv[2]) << "DhakaNative2 480 999 32 0 0 0 0 1 1 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n0 100 1 milk-tea - - 0 END";
    assert(g.restore() && !g.room && g.sold.empty() && g.savings == 100 && g.bag == vector<int>{tea});
    // A version-one household has no bag, meetings, wardrobe or savings section.
    std::ofstream(argv[2]) << "DhakaNative1 480 999 32 0 0 0 0 1 1 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
                             "50 50 50 50 50 0 0 0 0 0 0 0 0 0 0 0 0 0\n0 END";
    assert(g.restore() && g.funds == 999 && g.savings == 0 && g.met.empty() && g.bag.empty());
    g.explore(g.home);
    key(17);
    click("Transport");
    const auto booking = g.menu.actions.at(0);
    int departure = g.clock;
    click(booking.label + "   /   " + to_string(booking.minutes) + " min   /   Tk " + to_string(booking.price));
    assert(g.panel == Panel::None && g.dest == booking.index && g.clock == departure + booking.minutes);
    assert(g.funds == 999 - booking.price && g.statements.front().amounts[size_t(Account::Travel)] == -booking.price);
    validateContinuity(g);
    std::ofstream(argv[2]) << "DhakaNative1 999999";
    assert(!g.restore());
    std::cout << "Passed city, input, phone, animation, route, household, economy, weekly schedules, interactions and save checks\n";
}
