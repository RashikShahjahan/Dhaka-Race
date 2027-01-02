#include "Banasree.h"
#include "Atmosphere.h"
#include "StreetContact.h"
#include "Apartment.h"
#include "Pavement.h"
#include "RoadEdges.h"
#include "Utilities.h"
#include "Proportions.h"
#include "RoomLayout.h"
#include "Serving.h"
#include "StreetDetail.h"
#include "VehicleArt.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

// The close shoulder camera uses a player drawn at 0.195 street units/m.
// Allow for the width of the head at eye level on either shoulder.
static void checkSightline(const Game& game, V3 target)
{
    constexpr float scale = .195f / 100;
    V3 eye = game.scene.camera.Position;
    V3 head = at(game.avatar.center, game.city.streetHeight(game.avatar.center) + scale * Proportions::EyeHeight);
    V3 ray = target - eye;
    V3 miss = head - eye - ray * std::clamp((head - eye).dot(ray) / ray.dot(ray), 0.f, 1.f);
    const float radius = scale * Proportions::HeadRadius;
    assert(miss.dot(miss) > radius * radius);
}

static void checkLot(const City& city, const Site& lot)
{
    // A gap along any separating axis keeps the rotated collision boxes apart.
    auto f = forward(lot.yaw);
    for (const Site& other : city.sites)
    {
        if (&other == &lot || (other.point - lot.point).length() > 6)
            continue;
        streetFootprints(city, other, [&](V2 p, V2 a, float w, float d)
        {
            for (auto axis : {f, f.side(), a, a.side()})
            {
                float building = .5f * (std::abs(axis.dot(f)) * lot.d + std::abs(axis.dot(f.side())) * lot.w);
                float obstacle = std::abs(axis.dot(a)) * d + std::abs(axis.dot(a.side())) * w;
                if (std::abs(axis.dot(p - lot.point)) > building + obstacle)
                    return;
            }
            assert(false && "Road 5 site overlaps a street obstacle");
        });
    }
}

static void checkObstruction()
{
    Game game;
    auto& scene = game.scene;
    auto& a = game.avatar;
    scene.screen = {1440, 900};
    scene.frameDt = 1.f / 60;
    a.shoulder = 1;
    a.shoulderOffset = a.shoulderTight = 1;
    scene.followCamera();
    V3 clear = scene.camera.Position;
    // Approach the side of a post. Tuck before the hard limit, never
    // cross the player, and return gradually when it clears.
    game.city.sites.push_back({{.4f, .29f}, 0, .08f, 1, .08f, 1});
    game.city.blocks[{0, 0}].sites.push_back(0);
    auto& post = game.city.sites.front();
    bool anticipated = false;
    for (int i = 0; i <= 56; ++i)
    {
        post.point.X = .4f - i * .005f;
        scene.followCamera();
        V3 eye = scene.camera.Position;
        assert(a.shoulder == 1 && a.yaw == 0 && eye.X >= 0);
        if (post.point.X > .21f && eye.X < clear.X - .003f) anticipated = true;
        if (-eye.Z > .215f)
            assert(eye.X * (.215f / -eye.Z) <= post.point.X - .075f + .0001f);
    }
    assert(anticipated && scene.shoulderTuck > .5f);
    game.city.blocks.clear();
    scene.followCamera();
    assert(scene.camera.Position.X < clear.X * .7f);
    for (int i = 0; i < 100; ++i) scene.followCamera();
    assert((scene.camera.Position - clear).flat().length() < .001f);

    // A moving head has a soft margin before its padded box reaches
    // the ray. Switching on the canopy must not trigger a second zoom.
    ActorKey key{Role::Walker, 3};
    auto& head = scene.actor(key, 5, at({.40f, .32f}, PavingHeight), 0, .195f, Clip::Walk);
    float last = a.armLength;
    for (int i = 0; i < 56; ++i)
    {
        head.Origin.X -= .005f;
        scene.followCamera();
        scene.clearCrowd();
        assert(std::abs(last - a.armLength) < .08f);
        last = a.armLength;
    }
    assert(last < .29f);
    scene.animations.at(key).carry = Carry::Umbrella;
    scene.followCamera();
    scene.clearCrowd();
    assert(std::abs(a.armLength - last) < .002f);
}

static void checkTravel()
{
    // Crossing the angle wrap must take the short arc. At a fixed
    // elapsed time the orbit should agree at both display rates.
    V3 halfway{};
    for (int rate : {30, 60})
    {
        Game game;
        auto& scene = game.scene;
        auto& a = game.avatar;
        scene.screen = {1440, 900};
        scene.frameDt = 1.f / rate;
        a.yaw = 175;
        a.shoulder = -1;
        a.shoulderOffset = -1;
        a.shoulderTight = 1;
        scene.followCamera();
        scene.travelCamera({0, .313f, 0});
        a.driving = true;
        a.yaw = -175;
        a.zoom = 1.55f;
        for (int i = 1; i <= rate; ++i)
        {
            V3 before = scene.camera.Position;
            V3 pivot{.3f, .33f, .1f};
            scene.view(pivot, a.yaw, 21, a.zoom, false);
            V3 goal = scene.camera.Position;
            scene.travelCamera(pivot);
            auto eye = scene.camera.Position;
            assert(scene.camera.Forward.Z < -.9f && a.yaw == -175 && a.zoom == 1.55f && a.shoulder == -1);
            V3 step = eye - before;
            assert(step.dot(step) < .3f * .3f);
            if (i == rate / 2)
            {
                if (rate == 30) halfway = eye;
                else assert((eye - halfway).dot(eye - halfway) < .000001f);
            }
            if (i == rate) assert((eye - goal).dot(eye - goal) < .000001f);
        }
        a.driving = false;
        a.zoom = .56f;
        a.startTransfer(Transfer::ExitBus, {}, forward(90));
        V3 before = scene.camera.Position;
        scene.view({}, 90, 12, .42f, false);
        scene.travelCamera({});
        assert((scene.camera.Position - before).flat().length() < .1f);
        a.transfer = {};
        scene.view({}, 0, 90, 20, true);
        scene.travelCamera({});
        assert(scene.camera.Ortho && scene.travelBlend.mode == Scene::TravelBlend::Off);
    }
}

static void checkInteriorCamera(Game& g)
{
    auto& a = g.avatar;
    auto& h = a.home;
    auto key = [&](int k) { g.event({1440, 900, 1, k}); };
    g.scene.frameDt = .05f;
    g.scene.screen = {1440, 900};
    assert(a.inside);
    a.shoulder = 0;
    key(18);
    assert(a.shoulder == 1);
    // Look back into the flat. A shut door stops the camera. Opening it
    // restores the same view through the gap without moving the player.
    h.pos = {.15f, 0, 3};
    a.homeYaw = 180;
    h.door = false;
    g.scene.drawWorld();
    // The leaf starts at z = 3.9 m, with 7.5 cm of camera clearance.
    assert(std::abs(g.scene.camera.Position.Z - 3.825f) < .001f && a.indoorArm < 1);
    ActorKey player{Role::Family, g.household.selected};
    assert(g.scene.animations.count(player));
    h.pos.Z = 3.4f;
    g.scene.drawWorld();
    assert(!g.scene.animations.count(player));
    assert(std::none_of(g.scene.draws.begin(), g.scene.draws.end(), [&](const Draw& d)
                        { return d.character && d.actorKey == player; }));
    h.pos.Z = 3;
    h.door = true;
    for (int i = 0; i < 30; ++i)
        g.scene.drawWorld();
    assert(g.scene.camera.Position.Z > 5 && h.pos.Z == 3 && g.scene.animations.count(player));
    key(18);
    assert(a.shoulder == -1);
    key(8);
    assert(a.shoulder == 0 && a.homeZoom == 2.65f);
    // The landing behind a descending lift becomes solid at head height.
    h.pos = {2.15f, -1.65f, 9};
    h.lift = h.pos.Y;
    a.homeYaw = 0;
    key(18);
    g.scene.drawWorld();
    assert(g.scene.camera.Position.Z > 8 && g.scene.camera.Position.Z < 9);
    key(18);
    key(18);
    assert(a.shoulder == 0);
}

static void checkCounterView(const Game& game, int site)
{
    const auto& scene = game.scene;
    V3 eye = scene.camera.Position;
    // Approximate both faces at eye level. Allow room for the player's
    // hair and the nearer face, even as a walker passes behind the lens.
    int faces = 0;
    for (const auto& draw : scene.draws)
    {
        if (!draw.character || draw.actorKey.first != Role::Shop || draw.actorKey.second / 2 != site)
            continue;
        V3 face = draw.Origin + draw.Y * (Proportions::EyeHeight / 100);
        V2 pixel = scene.project(face);
        assert(pixel.X > 100 && pixel.X < scene.screen.X - 100);
        assert(pixel.Y > 100 && pixel.Y < scene.screen.Y - 100);
        checkSightline(game, face);
        ++faces;
    }
    assert(faces == 2);
    assert((eye.flat() - game.avatar.center).dot(scene.right) * game.avatar.shoulder > .08f);
}

static void checkSaucer(const Game& game, int site, bool shoulders)
{
    const auto& scene = game.scene;
    const auto& draws = scene.draws;
    auto cup = std::find_if(draws.begin(), draws.end(), [=](const Draw& d)
    { return d.Id == RoomLayout::Cup && d.actorKey == ActorKey{Role::Shop, 2 * site}; });
    assert(cup != draws.end() && cup->Origin.Y > PavingHeight);
    for (int side : {0, 1})
    {
        ActorKey key{Role::Shop, 2 * site + side};
        auto person = std::find_if(draws.begin(), draws.end(), [=](const Draw& d)
        { return d.character && d.actorKey == key; });
        assert(person != draws.end());
        const auto& motion = scene.animations.at(key);
        assert(motion.reach > .999f);
        assert(motion.acting.paired && motion.acting.shift > .7f && !motion.speech);
        assert(motion.headPitch < -.18f && motion.acting.brow > .30f);
        // Compare the two wrist targets in world space, including the
        // actor's own scale and the offset to the centre of the saucer.
        const auto& hand = motion.hand;
        V3 contact = person->Origin + person->X * (hand.X - Serving::Side) +
                     person->Y * (hand.Y + Serving::Thickness) + person->Z * (hand.Z - Serving::Palm);
        V3 miss = contact - cup->Origin;
        assert(miss.dot(miss) < .0002f * .0002f);
    }
    if (shoulders)
        checkSightline(game, cup->Origin + V3{0, .02f, 0});
}

static void checkDistance()
{
    auto sample = [](float day, float high, Weather w)
    {
        const auto light = Atmosphere::streetLight(day, high, w);
        return Atmosphere::distanceLight(day, 4 * day * (1 - day), light, w);
    };
    auto clear = sample(1, 1, weatherAt(720));
    auto storm = sample(1, 1, weatherAt(84240));
    auto sunset = sample(.55f, 0, weatherAt(1098));
    auto dark = sample(0, 0, weatherAt(1350));
    auto fog = sample(.6f, 0, weatherAt(353200));
    assert(clear.horizon.Z > clear.horizon.X && sunset.horizon.X > sunset.horizon.Z);
    assert(clear.haze.X < clear.horizon.X && sunset.haze.X < .7f * sunset.horizon.X);
    assert(sunset.dusk > .9f && !clear.dusk && !dark.dusk);
    assert(dark.horizon.Z < storm.horizon.Z && storm.horizon.Z < clear.horizon.Z);
    assert(storm.horizon.Z > storm.horizon.X && fog.falloff > storm.falloff);

    // Horizontal ray at ground level in UE's exponential height fog.
    // Check contrast remaining on a car, the next block and the far bank.
    auto contrast = [](const Atmosphere::DistanceLight& air, float metres)
    {
        float path = std::max(0.f, metres * Units * 100 - air.start);
        return std::max(1 - air.opacity, std::exp2(-std::log(2.f) * air.density * path / 1000));
    };
    for (auto air : {clear, storm, sunset, dark, fog})
    {
        assert(contrast(air, 20) == 1);
        assert(contrast(air, 100) < 1 && contrast(air, 100) > contrast(air, 300) + .1f);
        assert(contrast(air, 300) > .25f);
    }
    assert(contrast(clear, 300) > contrast(storm, 300) && contrast(storm, 300) > contrast(fog, 300));
}

static void checkNight()
{
    SimulationClock sim;
    sim.culture = true;
    for (int day = 0; day < 365; ++day)
    {
        const auto hours = CityDay::forDay(day);
        auto power = [&](int minute, float fraction = 0.f)
        {
            sim.clock = day * 1440 + minute;
            sim.fraction = fraction;
            assert(sim.openNow() == hours.open(minute));
            return Atmosphere::shopPower(sim);
        };
        assert(power(hours.opens - 8) == 0 && power(hours.opens - 4) == .5f);
        assert(power(hours.opens) == 1 && power(hours.closes, .99f) == 1);
        assert(power(hours.closes + 1) == 1 && !sim.openNow());
        float previous = 1;
        for (int t = 1; t <= 32; ++t)
        {
            float value = power(hours.closes + 1 + t / 4, .25f * (t % 4));
            assert(!sim.openNow() && value >= 0 && value < previous && previous - value < .05f);
            previous = value;
        }
        assert(previous == 0 && Atmosphere::shopLight(sim, 1) == 0);
        if (hours.pause.end)
        {
            assert(power(hours.pause.start) == 1 && !sim.openNow());
            assert(power(hours.pause.start + 4) == .5f && power(hours.pause.end - 8) == 0);
            assert(power(hours.pause.end - 4) == .5f && power(hours.pause.end) == 1 && sim.openNow());
        }
    }
    // Enter the same shop at two frame rates. A reversal mid-fade
    // must resume at the current exposure and return to street level.
    Atmosphere::DoorwayExposure fast, slow;
    for (auto* meter : {&fast, &slow})
    {
        assert(meter->update(0, 1, false, false, 1) == 0);
        int steps = meter == &fast ? 12 : 6;
        for (int i = 0; i < steps; ++i)
            meter->update(.2f / steps, 1, false, true, 1);
    }
    assert(fast.stops < -.2f && fast.stops > -.34f && std::abs(fast.stops - slow.stops) < .00001f);
    assert(fast.update(.05f, 1, false, false, 1) > slow.stops && fast.stops < 0);
    for (int i = 0; i < 40; ++i)
        fast.update(.05f, 1, false, false, 1);
    assert(std::abs(fast.stops) < .001f && fast.update(.05f, 0, false, true, 1) == 0);
}

static void checkLighting()
{
    Weather clear{};
    clear.cloud = clear.rain = clear.fog = 0;
    auto noon = Atmosphere::streetLight(1, 1, clear);
    auto evening = Atmosphere::streetLight(.5f, 0, clear);
    auto night = Atmosphere::streetLight(0, 0, clear);
    assert(noon.sun == 1 && !noon.lowSun && !noon.blueHour);
    assert(evening.lowSun > 0 && evening.blueHour == 1 && !night.bounce);
    assert(evening.reflected({1, 0}, {1, 0}) > evening.reflected({-1, 0}, {1, 0}));
    clear.rain = clear.cloud = 1;
    auto storm = Atmosphere::streetLight(.5f, 0, clear);
    assert(storm.lowSun < evening.lowSun && storm.bounce < evening.bounce && storm.bounce > 0);

    StreetContact map({0, 0});
    auto pixel = [&](int x, int y) { return map.pixels[(256 + y) * map.Side + 256 + x].shadow; };
    map.shoe({0, 0}, {1, 0}, .195f, 0);
    map.shoe({0, 1}, {1, 0}, .195f, .13f);
    map.shoe({0, 2}, {1, 0}, .195f, .25f);
    assert(pixel(0, 0) > 190 && pixel(0, 0) > pixel(0, 64) && pixel(0, 64) > 0 && !pixel(0, 128));
    assert(pixel(0, 2) > 0 && pixel(0, 2) < pixel(0, 0) && !pixel(0, 4));
    map.tyre({0, -1}, {1, 0}, .05f);
    map.tyre({0, -2}, {1, 0}, .15f);
    assert(pixel(0, -64) > 180 && pixel(3, -64) > 0 && pixel(3, -64) < pixel(0, -64));
    assert(!pixel(0, -59) && pixel(0, -123) > 0);

    Street road{};
    road.start = {-4, 0};
    road.end = {4, 0};
    road.along = {1, 0};
    road.length = 8;
    road.width = .55f;
    road.setback[0] = road.setback[1] = 1;
    auto contact = std::make_unique<StreetContact>(V2{});
    contact->repairs(road, {});
    auto darkest = [&]()
    {
        int opacity = 0;
        for (const auto& p : contact->pixels)
        {
            assert(p.water == 0);
            opacity = std::max(opacity, int(p.shadow));
        }
        return opacity;
    };
    assert(darkest() == 0);
    Weather wet{};
    wet.wetness = 1;
    contact->repairs(road, wet);
    const int wetCut = darkest();
    assert(wetCut > 100);
    contact->pixels.fill({});
    wet.puddles = 1;
    contact->repairs(road, wet);
    assert(darkest() > 0 && darkest() < wetCut);

    Animation first{}, second{};
    Monsoon::shelterPose(first, 10, 1, 1);
    Monsoon::shelterPose(second, 21, 1, 1);
    assert(first.acting.shift != second.acting.shift);
    assert(first.acting.lean > 0 && second.acting.lean > 0);
    assert(first.origin.dot(first.origin) == 0 && second.origin.dot(second.origin) == 0);
}

static void checkShowcase(const string& data, const string& condition)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.shoulders = run.showcase = run.leftHandoff = true;
    run.begin(game, condition);
    const auto& city = game.city;
    const auto& tea = city.guideDoor({city.home, true});
    const auto& lot = city.sites[tea.id];
    assert(Banasree::teaHouse(lot));
    assert((tea.point - Banasree::street(79.60f, 13.73f)).length() < .001f);
    const auto& stop = city.localStops.at(tea.id).front();
    assert(stop.tea && stop.staffed && stop.width > 1.6f && stop.rail > .83f);
    assert((stop.handoff - Banasree::street(79.60f, 13.17f)).length() < .001f);
    auto tree = [&](V2 point)
    {
        auto it = std::find_if(city.sites.begin(), city.sites.end(), [&](const Site& s)
        { return s.model == 17 && (s.point - point).length() < .01f; });
        assert(it != city.sites.end());
        return city.treeKind[it - city.sites.begin()];
    };
    assert(tree(Banasree::street(61.24f, 27.28f)) == Debdaru);
    assert(tree(Banasree::street(90.13f, 4.89f)) == Krishnachura);
    assert(tree(Banasree::street(22.34f, 11.52f)) == Krishnachura);
    assert(tree(V2{1589.487f, 848.907f} * Units) == Krishnachura);
    Request input{1440, 900};
    bool gate = false, exchange = false, cycle = false, petals = false;
    while (!game.quit)
    {
        run.input(game, input);
        game.tick(input);
        run.camera(game);
        for (const auto& d : game.scene.draws)
            if (groundCover(d.Id))
            {
                assert(d.Origin.Y == TerrainHeight || d.Origin.Y == PavingHeight);
                assert(city.streetHeight(d.Origin.flat()) == d.Origin.Y);
                petals |= d.Id == FallenFlowers;
            }
        if (run.leg == StreetReplay::Corner)
            for (const auto& d : game.scene.draws)
                if (d.Id == 621 || d.Id == CycleRiver)
                {
                    auto pixel = game.scene.project(d.Origin + V3{0, .21f, 0});
                    cycle |= pixel.X > 0 && pixel.X < input.Width && pixel.Y > 0 && pixel.Y < input.Height;
                }
        if (!run.shot) continue;
        string shot = run.shot;
        if (shot == "gate")
        {
            for (float edge : {-.5f, .5f})
            {
                V2 p = tea.point + forward(lot.yaw).side() * (stop.width * edge);
                V2 pixel = game.scene.project(at(p, stop.rail));
                assert(pixel.X > 0 && pixel.X < input.Width && pixel.Y > 0 && pixel.Y < input.Height);
            }
            gate = true;
        }
        if (shot == "handoff")
        {
            if (condition == "noon")
                assert(std::abs(game.sim.clock + game.sim.fraction - 720) < 2);
            assert(game.avatar.shoulder == -1);
            checkCounterView(game, tea.id);
            checkSaucer(game, tea.id, true);
            auto& screen = city.meshes.at(Banasree::TeaScreen);
            assert(screen.verts.size() == screen.colors.size() && screen.uv.size() == screen.verts.size());
            // A finish is flat across the triangle. Interpolating a tag
            // would select unrelated materials as the camera turns.
            auto finishes = [&](int id, int first, int second)
            {
                const auto& m = city.meshes.at(id);
                bool a = false, b = false;
                assert(m.colors.size() == m.verts.size() && m.tris.size() % 3 == 0);
                for (size_t i = 0; i < m.tris.size(); ++i)
                {
                    assert(size_t(m.tris[i]) < m.colors.size());
                    int tag = m.colors[m.tris[i]].A;
                    assert(tag == m.colors[m.tris[i - i % 3]].A);
                    a |= tag == first;
                    b |= tag == second;
                }
                assert(a && b);
            };
            finishes(Banasree::TeaScreen, 82, 75);
            finishes(streetProfile(city.places[stop.district]).canopy, 81, 82);
            finishes(ServingLantern, 75, 0);
            finishes(RoomLayout::Cup, 245, 75);
            exchange = true;
        }
        if (shot == "junction")
        {
            assert(run.leg == StreetReplay::Corner && game.avatar.shoulder == -1);
            assert(gate && exchange && petals && (condition != "day" || cycle));
            return;
        }
    }
    assert(false && "Missing G19 junction checkpoint");
}

static void checkDialogue(Game& g, Request input)
{
    auto& scene = g.scene;
    const auto& a = g.avatar;
    const float yaw = a.yaw, zoom = a.zoom;
    const int side = a.shoulder;
    const V2 feet = a.center;
    auto speaker = g.actions.talk;
    assert(speaker.kind != Target::None);
    g.event({1440, 900, 1, 20});
    assert(g.menus.panel == Panel::Interact && g.actions.menu.target.speaker == speaker.speaker);
    for (int i = 0; i < 24; ++i)
    {
        V3 before = scene.camera.Forward;
        g.tick(input);
        assert(before.dot(scene.camera.Forward) > .94f);
    }
    // Keep the speaker clear of the action sheet, with the same walking
    // heading and interaction point on both sides of the conversation.
    V2 face = scene.project(speaker.marker);
    assert(face.X > 60 && face.X < scene.screen.X - 510 * g.menus.ui - 30);
    assert(face.Y > 60 && face.Y < scene.screen.Y - 60);
    g.event({1440, 900, 1, 7});
    for (int i = 0; i < 24; ++i) g.tick(input);
    assert(g.menus.panel == Panel::None && scene.conversationAngles.length() == 0);
    assert(a.yaw == yaw && a.zoom == zoom && a.shoulder == side && (feet - a.center).length() == 0);
}

static void checkShoulderSwap(const string& data, const string& condition)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.shoulders = true;
    run.begin(game, condition);
    Request input{1440, 900};
    while (run.leg != StreetReplay::Handoff || run.elapsed < 22)
    {
        run.input(game, input);
        game.tick(input);
    }
    const auto& tea = game.city.guideDoor({game.city.home, true});
    checkCounterView(game, tea.id);
    checkDialogue(game, input);
    const float yaw = game.avatar.yaw;
    game.event({1440, 900, 1, 18});
    for (int i = 0; i < 20; ++i) game.tick(input);
    assert(game.avatar.shoulder == -1 && game.avatar.yaw == yaw);
    checkCounterView(game, tea.id);
    checkDialogue(game, input);
    game.avatar.yaw += 180;
    for (int i = 0; i < 20; ++i) game.tick(input);
    assert(game.scene.counterView == 0 && game.avatar.shoulder == -1);
}

static void checkPavement(Game& game)
{
    using namespace Banasree;
    auto& c = game.city;
    auto find = [&](int model, V2 point) -> const Site&
    {
        auto it = std::find_if(c.sites.begin(), c.sites.end(), [&](const Site& site)
        {
            return site.model == model && (site.point - point).length() < .001f;
        });
        assert(it != c.sites.end());
        return *it;
    };
    V2 kerb = street(52.86f, -4.5f), out = axis(1).side() * -1;
    // Two player-sized tracks, in opposite directions, with clearance
    // between .071-radius bodies and from both sides of the pavement.
    auto pass = [&](float x)
    {
        V2 edge = street(x, -4.5f);
        for (float sign : {-1.f, 1.f})
        {
            V2 lane = edge + out * (.25f + sign * .085f);
            V2 step = axis(1) * (sign * .04f);
            V2 start = lane - step * 10;
            for (int i = 0; i <= 20; ++i)
            {
                V2 p = start + step * i;
                for (float side : {-.071f, .071f})
                    assert(c.streetHeight(p + out * side) == PavingHeight);
                assert((game.transport.walk(start, step * i) - p).length() < .001f);
            }
        }
    };
    for (float x : {46.f, 52.86f, 59.7f, 95.f, 114.f})
        pass(x);
    find(GarageRamp, kerb - out * .055f);
    for (float x : {46.f, 59.7f})
        find(DrainCovers, street(x, -6.1f));
    auto& span = find(22, street(72, -7.55f));
    assert(c.transformers.count(int(&span - c.sites.data())));
    for (auto ptr : {&find(FruitCart, street(95, -11.875f)), &find(Bricks, street(114, -11.875f))})
    {
        const Site& site = *ptr;
        checkLot(c, site);
        V2 lane = site.point - out * .27f;
        V2 start = lane - axis(1) * .4f;
        assert((game.transport.walk(start, axis(1) * .8f) - (start + axis(1) * .8f)).length() < .001f);
        auto stop = game.transport.walk(lane, out * .27f);
        assert(std::abs((stop - site.point).length() - (.5f * site.d + .071f)) < .001f);
    }
    V2 toe = kerb - out * .11f;
    assert((game.transport.walk(toe, out * .43f) - game.household.profile.entrance).length() < .001f);
}

static void checkRoofSockets(Game& game)
{
    auto& scene = game.scene;
    int frames = 0, plaster = 0, gardens = 0;
    for (size_t j = 0; j < game.city.buildings.size(); ++j)
    {
        const auto& s = game.city.sites[j];
        const auto plan = game.city.buildings[j];
        if (s.model > 16 || !plan.roofDetail(0) || (s.point - Banasree::Junction * Units).length() > 140*Units)
            continue;
        const bool frame = plan.course == BuildingPlan::Construction;
        frames += frame;
        plaster += plan.course == BuildingPlan::Weathered;
        gardens += plan.course >= BuildingPlan::Planted;
        float nearRoof = 0;
        for (int level = 0; level < 3; ++level)
        {
            scene.draws.clear();
            scene.drawBuilding(s, plan, level, 80, false);
            const auto& deck = scene.draws.back();
            assert(deck.Id == plan.roofDetail(level) && buildingModule(deck.Id));
            assert(!game.city.meshes.at(deck.Id).tris.empty());
            if (!level) nearRoof = deck.Origin.Y;
            assert(std::abs(nearRoof - deck.Origin.Y) < .0001f);
            const float base = game.city.meshes.at(s.model).size.Y;
            const float attachment = base + 3.2f * plan.floors + (frame ? 0 : .22f);
            assert(std::abs(deck.Origin.Y - attachment * deck.Y.Y) < .0001f);
            for (int floor = 0; floor < plan.floors; ++floor)
            {
                int row = plan.row(level, floor);
                assert(buildingModule(row) && !game.city.meshes.at(row).tris.empty());
                assert(std::any_of(scene.draws.begin(), scene.draws.end(), [&](const Draw& d) {
                    return d.Id == row && std::abs(d.Origin.Y - (base + 3.2f*floor)*deck.Y.Y) < .0001f;
                }));
            }
        }
    }
    assert(frames == 1 && plaster == 2 && gardens == 3);
    scene.draws.clear();
}

// Reconstruct each hub from the submitted wheel transform, including
// steering and spin. A body-centre sample would miss a tyre on a kerb.
static void checkTyres(const Game& game)
{
    const auto& car = game.player.sedan;
    for (int end : {0, 1})
    {
        int id = axleMesh(car.model, end);
        const auto& mesh = game.city.meshes.at(id);
        float radius = mesh.size.Y * .5f;
        for (float side : {-1.f, 1.f})
        {
            float offset = side * halfTrack(mesh);
            V2 target = car.pos + (car.dir * mesh.pivot.Z + car.dir.side() * offset) * car.scale();
            int part = end && car.driver.steering != 0 ? (side < 0 ? SedanLeftWheel : SedanRightWheel) : id;
            bool grounded = false;
            for (const auto& d : game.scene.draws)
            {
                if (d.Id != part) continue;
                V3 hub = d.Origin + d.X * offset + d.Y * (mesh.pivot.Y + radius) + d.Z * mesh.pivot.Z;
                if ((hub.flat() - target).length() > .001f) continue;
                float floor = game.city.streetHeight(hub.flat());
                assert(isAsphalt(floor));
                grounded = std::abs(hub.Y - radius * car.scale() - floor) < .001f;
                break;
            }
            assert(grounded);
        }
    }
}

static void replay(const string& data, const string& save, const string& condition, bool shoulders)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.shoulders = shoulders;
    run.begin(game, condition);
    if (!shoulders && condition == "day")
    {
        checkRoofSockets(game);
        checkPavement(game);
    }
    const auto& c = game.city;
    // Taller buildings can inadvertently displace the original starter flat.
    assert((game.household.profile.entrance - Banasree::street(52.86f, -8.5f)).length() < .01f);
    // Both legs must still follow Road 5 if the offline map is updated.
    for (int m = -65; m <= 135; ++m)
        assert(isAsphalt(c.streetHeight(Banasree::street(m, -2))));
    for (auto p : {Banasree::West, Banasree::East})
    {
        bool found = false;
        for (size_t i = 0; i < c.edges.size(); i += 3)
        {
            V2 start = c.nodes[c.edges[i]], end = c.nodes[c.edges[i + 1]];
            if ((end - p).length() < .01f) std::swap(start, end);
            if ((start - p).length() < .01f && (end - Banasree::Junction).length() < .01f)
                found = c.roads.at(unsigned(c.edges[i + 2]) >> 8) == "Road 5";
        }
        assert(found);
    }
    assert(c.streetHeight(c.shopDoor(run.restaurant, 0)) == PavingHeight);
    checkLot(c, c.sites[run.restaurant]);
    assert(c.shopAt(run.restaurant, 0).kind == "hotel");
    assert(run.restaurant != c.guideDoor({c.home, false}).id);
    auto& tea = c.guideDoor({c.home, true});
    const int item = c.suppliers[c.home].drink;
    const int cash = game.household.budget.funds;
    const int stock = game.shops.remainingStock(tea, item);
    int shots = 0, contacts = 0;
    bool sawFrame = false, sawPlaster = false;
    bool ramp = false, covers = false, rack = false, wires = false;
    int passingTree = 0;
    int drips = 0, steps = 0, wakes = 0;
    V3 lastEye{};
    Request input{1440, 900};
    while (!game.quit)
    {
        run.input(game, input);
        game.tick(input);
        run.camera(game);
        if (shoulders && condition == "night" && run.shot)
        {
            const auto& lights = game.scene.lights;
            auto count = [&](Fixture::Kind kind)
            {
                return std::count_if(lights.begin(), lights.end(), [&](const Fixture& l) { return l.kind == kind; });
            };
            string shot = run.shot;
            if (shot == "apartment") assert(count(Fixture::Window) == 3);
            if (shot == "stairs") assert(count(Fixture::Stair) == 1);
            if (shot == "counter" || shot == "dining")
                assert(count(Fixture::Counter) == 2 && count(Fixture::Table) == 2 && lights.size() == 5);
            if (shot == "handoff") assert(count(Fixture::Shop));
            for (const auto& light : lights)
            {
                if (light.kind == Fixture::Interior) continue;
                auto beam = Atmosphere::cone(light, 1);
                assert(beam.inner < beam.outer && beam.outer < 90 && beam.direction.Y < 0);
                if (light.kind == Fixture::Shop)
                    assert(beam.direction.flat().dot(light.wallNormal) > .47f &&
                           Atmosphere::cone(light, 0).direction.flat().length() == 0);
                if (light.kind == Fixture::Counter)
                    assert(std::abs((light.position + beam.direction).X) < .75f);
            }
        }
        if (game.avatar.inside || game.avatar.room ||
            (!game.sim.weather.wetness && !game.sim.weather.puddles))
            assert(game.scene.runoff.empty() && game.scene.splashes.empty() && game.player.spray.empty());
        for (const auto& stream : game.scene.runoff)
        {
            assert(stream.ground.Y == c.streetHeight(stream.ground.flat()));
            assert(stream.flow > 0 && stream.flow <= 1);
            if (std::abs(stream.lip.Y - (c.localStops.at(tea.id).front().rail - .061f)) < .001f &&
                (stream.lip.flat() - tea.point).length() < 1)
                ++drips;
        }
        for (const auto& hit : game.scene.splashes)
        {
            assert(hit.age >= 0 && hit.age < 1 && hit.strength > 0 && hit.strength <= 1);
            assert(hit.ground.Y == c.streetHeight(hit.ground.flat()));
            steps += hit.age == 0;
        }
        if (shoulders && condition == "day" && game.avatar.onFoot())
            assert(std::any_of(game.scene.draws.begin(), game.scene.draws.end(), [](const Draw& d)
                               { return d.character && d.actorKey.first == Role::Player; }));
        // The old footprint cutaway removed the whole krishnachura as the
        // car approached the awning. Keep drawing it through the pass.
        if (run.leg == StreetReplay::Drive && game.avatar.driving)
        {
            checkTyres(game);
            for (const auto& jet : game.player.spray)
                if (jet.seed >= 1200000 && jet.seed < 1200004)
                {
                    assert(jet.floor == c.streetHeight(jet.wheel));
                    assert(jet.backward.dot(game.player.sedan.dir) * game.player.sedan.driver.velocity < 0);
                    ++wakes;
                }
            const V2 tree = Banasree::street(90.13f, 4.89f);
            if ((game.avatar.center - tree).length() < 1.3f)
            {
                assert(std::any_of(game.scene.draws.begin(), game.scene.draws.end(), [&](const Draw& d)
                                   { return streetModel(d.Id) == 17 && (d.Origin.flat() - tree).length() < .01f; }));
                ++passingTree;
            }
        }
        if (run.leg == StreetReplay::Gate || run.leg == StreetReplay::Drive || run.leg == StreetReplay::Return)
            for (const auto& draw : game.scene.draws)
            {
                ramp |= draw.Id == GarageRamp;
                covers |= draw.Id == DrainCovers;
                rack |= draw.Id == Transformer;
                wires |= draw.Id == ServiceLines;
                if (run.leg != StreetReplay::Drive)
                    continue;
                constexpr BuildingPlan frame{Streetscape::Mixed, BuildingPlan::Construction, 6, 3};
                constexpr BuildingPlan plaster{Streetscape::Mixed, BuildingPlan::Weathered, 1, 1};
                sawFrame |= draw.Id >= frame.row(0) && draw.Id <= frame.row(2);
                sawPlaster |= draw.Id >= plaster.row(0) && draw.Id <= plaster.row(2);
            }
        if (condition == "day" && run.leg == StreetReplay::Handoff && run.elapsed > 0)
        {
            const float beat = handoffBeat(game.scene.seconds, tea.id);
            if (beat >= Serving::Meet && beat <= Serving::Release)
            {
                checkSaucer(game, tea.id, shoulders);
                ++contacts;
            }
        }
        if (shoulders && condition == "day" && run.leg == StreetReplay::Handoff && run.elapsed >= 12)
        {
            checkCounterView(game, tea.id);
            V3 eye = game.scene.camera.Position;
            if (run.elapsed > 12)
            {
                V3 step = eye - lastEye;
                assert(step.dot(step) < .01f * .01f);
            }
            lastEye = eye;
        }
        if (shoulders && run.leg == StreetReplay::Apartment && game.avatar.inside)
        {
            assert(game.avatar.shoulder == 1);
            const auto& pos = game.avatar.home.pos;
            const auto& eye = game.scene.camera.Position;
            if (pos.Z > 4.2f && eye.Z < 3.7f)
            {
                // Look back through the opening where the boom crosses the jambs.
                auto crossing = eye + (pos - eye) * ((3.9f - eye.Z) / (pos.Z - eye.Z));
                assert(game.avatar.home.door && crossing.X > -.43f && crossing.X < .77f);
            }
        }
        if (run.shot)
        {
            ++shots;
            assert(std::isfinite(game.scene.camera.Position.Y));
            if (shoulders)
            {
                const auto& a = game.avatar;
                string shot = run.shot;
                if (shot == "door")
                    assert(std::any_of(game.scene.draws.begin(), game.scene.draws.end(), [](const Draw& d)
                                       { return d.Id == Apartment::Skyline; }));
                if (shot == "stairs")
                    assert(a.home.pos.Y < 0 && a.home.pos.Y > -3 && game.scene.camera.Forward.Y < -.4f);
                if (shot == "counter" || shot == "dining")
                {
                    assert(game.scene.counterView == 0);
                    assert(a.room && (shot == "counter" ? a.shoulder == 1 : a.shoulder == -1));
                    float side = (game.scene.camera.Position.flat() - a.room.pos).dot(game.scene.right);
                    assert(side * a.shoulder > .45f);
                }
                if (shot == "portrait")
                    assert(game.scene.camera.Position.Y < 2 && a.indoorArm > 1 && a.indoorArm < 1.3f);
            }
            if (string(run.shot) == "driver")
            {
                assert(game.avatar.driving && !game.transport.traffic.empty());
                assert((game.sim.weather.rain > .7f) == (condition == "rain"));
            }
        }
    }
    if (condition == "rain")
    {
        std::cout << "G30 canopy samples " << drips << ", foot impacts " << steps
                  << ", sedan contact samples " << wakes << std::endl;
        assert(drips && steps && wakes);
    }
    assert(sawFrame && sawPlaster);
    assert(passingTree > 10);
    assert(ramp && covers && rack && wires);
    assert(condition != "day" || contacts >= 6);
    assert(shots == (shoulders ? 12 : 9) && game.avatar.inside && run.paid == c.catalog[item].price);
    auto parked = game.player.sedan.pos;
    assert((parked - Banasree::street(135, -2)).length() < Units);
    game.saves.saveFile = save;
    assert(game.save());
    game.player.sedan.pos = {};
    game.household.budget.funds = 0;
    game.shops.sold.clear();
    assert(game.restore());
    assert((game.player.sedan.pos - parked).length() < .001f);
    assert(game.household.budget.funds == cash - run.paid && game.shops.remainingStock(tea, item) == stock - 1);
    if (shoulders && condition == "day")
        checkInteriorCamera(game);
    std::cout << (shoulders ? "Shoulder " : "Baseline ") << "Road 5 " << condition << " passed, " << run.frame << " frames, tea Tk " << run.paid
              << ", parked sedan and purchase restored" << std::endl;
}

// Hold the playable camera still. Only count nearby walkers whose torso
// projects well inside the image, excluding normal frustum entry and exit.
static void checkCrowd(const string& data, const string& condition)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.shoulders = true;
    run.begin(game, condition);
    Request input{1440, 900};
    do
    {
        run.input(game, input);
        game.tick(input);
    } while (!run.shot || string(run.shot) != "gate");
    input = {1440, 900};
    input.Dt = 1.f / 60;
    struct Sample { V2 pos; bool central; };
    std::map<int, Sample> older, previous;
    int samples = 0;
    for (int frame = 0; frame < 600; ++frame)
    {
        game.tick(input);
        std::map<int, Sample> current;
        bool player = false;
        for (const auto& d : game.scene.draws)
        {
            if (!d.character)
                continue;
            player |= d.actorKey.first == Role::Player;
            if (d.actorKey.first != Role::Walker)
                continue;
            int id = d.actorKey.second;
            V2 pos = d.Origin.flat(), pixel = game.scene.project(d.Origin + d.Y * 1.2f);
            bool central = pixel.X > 216 && pixel.X < 1224 && pixel.Y > 135 && pixel.Y < 765;
            current[id] = {pos, central};
            if (!central || (pos - game.avatar.center).length() > 3)
                continue;
            if (auto it = previous.find(id); it != previous.end())
            {
                ++samples;
                assert((it->second.pos - pos).length() < .011f);
            }
            else
                assert(!older.count(id) || !older.at(id).central);
        }
        assert(player);
        older = std::move(previous);
        previous = std::move(current);
    }
    assert(samples > 600);
    std::cout << condition << " gate, " << samples << " continuous walker samples" << std::endl;
}

// Short movement samples in the four reference areas complement the
// continuous Road 5 replay. Start each leg at the pin or its nearest kerb.
static void checkDistricts(const string& data, bool rain)
{
    Game g;
    g.start(data);
    StreetReplay replay;
    replay.begin(g, rain ? "rain" : "day");
    g.sim.speed = 1;
    Request input{1440, 900};
    input.Dt = .05f;
    input.Vertical = 1;
    auto advance = [&](int frames)
    {
        V2 from = g.avatar.center;
        for (int n = 0; n < frames; ++n)
        {
            g.tick(input);
            const auto& camera = g.scene.camera;
            assert(std::isfinite(camera.Position.dot(camera.Position)));
            for (const auto& d : g.scene.draws)
                assert(g.city.meshes.count(d.Id) && (!d.Texture || g.city.images.count(d.Texture)));
        }
        assert((g.sim.weather.rain > .7f) == rain);
        return (g.avatar.center - from).length() / Units;
    };
    int sampled = 0;
    for (int i = 0; i < int(g.city.places.size()); ++i)
    {
        const auto& place = g.city.places[i];
        if (place.name != "Banasree" && place.name != "Gulshan" && place.name != "Old Dhaka" && place.name != "Hatirjheel")
            continue;
        g.explore(i);
        g.avatar.shoulder = 1;
        float walked = advance(100);
        g.explore(i);
        g.player.sedan = {};
        g.player.initTransport(place.spawn);
        g.event({1440, 900, 1, 8});
        assert(g.avatar.driving);
        float drove = advance(75);
        assert(walked > 5 && drove > 5);
        std::cout << place.name << (rain ? " rain" : " day") << ", walked " << walked << " m, drove "
                  << drove << " m" << std::endl;
        ++sampled;
    }
    assert(sampled == 4);
}

static void checkWalkerPoses()
{
    using namespace WalkerPoses;
    Animation motion;
    auto pose = [&](float pixels = 60, bool distant = false)
    {
        return WalkerPoses::select(Role::Walker, motion, pixels, distant);
    };
    // Every clip and hand configuration has its own entire cycle.
    std::array<bool, Count> seen{};
    for (bool walk : {false, true})
        for (bool bag : {false, true})
            for (bool umbrella : {false, true})
            {
                motion.clip = walk ? Clip::Walk : Clip::Idle;
                motion.walk = float(walk);
                motion.bag = bag;
                motion.carry = umbrella ? Carry::Umbrella : Carry::None;
                for (int i = 0; i < Samples; ++i)
                {
                    motion.phase = float(i) / Samples;
                    motion.activityTime = 6 * motion.phase;
                    const int id = pose();
                    assert(id >= 0 && id < Count && !seen[id]);
                    seen[id] = true;
                }
            }
    motion.phase = .999f;
    const int wrap = pose();
    motion.phase = 0;
    assert(pose() == wrap);
    assert(pose(95) == wrap && pose(96) == -1);
    assert(pose(111, true) == wrap && pose(112, true) == -1);
    assert(pose(0, true) == -1);
    for (Role role : {Role::Player, Role::Remote, Role::Resident, Role::Shop, Role::StreetLife})
        assert(WalkerPoses::select(role, motion, 30, true) == -1);
    motion.reach = .2f;
    assert(pose() == -1);
    motion.reach = 0;
    motion.carry = Carry::Phone;
    assert(pose() == -1);
    motion.carry = Carry::None;
    motion.walk = .9f;
    assert(pose() == -1);
    motion.walk = 0;
    motion.clip = Clip::Browse;
    assert(pose() == -1);
    motion.clip = Clip::Idle;
    motion.pivot = .8f;
    assert(pose() == -1);
}

static void checkStreetRendering()
{
    // Compare the upload against the old top-down expansion followed by a flip.
    uint8_t mask[] = {65, 66, 148, 149}, pixels[16]{};
    for (int y = 0; y < 2; ++y)
        terrainRow(pixels + y*8, mask, 2, y);
    const Tint colours[] = {rgb(0xd7c7af), rgb(0x699d63), rgb(0x699d63), rgb(0x389996)};
    for (int i = 0; i < 4; ++i)
    {
        int noise = int((uint32_t(i)*2654435761u) >> 28) - 8;
        auto p = pixels + 4*(i ^ 2);
        assert(p[0] == colours[i].R + noise && p[1] == colours[i].G + noise &&
               p[2] == colours[i].B + noise && p[3] == 255);
    }
    vector<std::pair<int, int>> patches;
    auto patch = [&](int start, int count) { patches.emplace_back(start, count); };
    patchInstances(0, [](int) { return false; }, patch);
    patchInstances(50, [](int) { return true; }, patch);
    assert(patches.empty());
    patchInstances(50, [](int i) { return i != 0 && i != 3 && i != 49; }, patch);
    assert((patches == vector<std::pair<int,int>>{{0,4}, {49,1}}));

    std::map<std::pair<int, int>, Block> blocks;
    Block a, b;
    blocks[{3,0}].roadOwners = {&a, &b};
    assert(!nextRoadTile(blocks, {8,1}, {1,0}, 1));
    assert(!nextRoadTile(blocks, {15,1}, {-1,0}, 1));
    assert(nextRoadTile(blocks, {15,1}, {1,0}, 1) == &a);
    a.road = 1000;
    assert(nextRoadTile(blocks, {15,1}, {1,0}, 1) == &b);
    b.road = 1001;
    assert(!nextRoadTile(blocks, {15,1}, {1,0}, 1));
    blocks[{-5,-3}].roadOwners = {&a};
    a.road = 0;
    assert(nextRoadTile(blocks, {-15,-1}, {-1,-1}, 4) == &a);
}

static void checkStreetWarmup(const string& data)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.shoulders = true;
    run.begin(game, "rain");
    auto& city = game.city;
    const auto home = game.household.profile.entrance;
    auto prepare = [&]
    {
        vector<int> ids;
        int x = int(std::floor(home.X / 16)), y = int(std::floor(home.Y / 16));
        for (int i = x - 2; i <= x + 2; ++i)
            for (int j = y - 2; j <= y + 2; ++j)
                if (auto b = city.blocks.find({i,j}); b != city.blocks.end())
                    for (int site : b->second.sites)
                        prepareStreetFittings(game.scene, site, ids);
        return ids;
    };
    const auto ids = prepare();
    assert(prepare().empty());
    for (int id : {ServiceLines, MeterBanks, Banasree::TeaScreen, EasternHomes::Vent,
                   int(RoadEdges::Tiled), int(RoadEdges::Garden), int(RoadEdges::Stair), int(RoadEdges::Tea)})
        assert(std::count(ids.begin(), ids.end(), id) == 1);
    // Exercise the ordinary on-demand path on the same city. Check the
    // actual mesh buffers at the exit, including road-height samples.
    decltype(city.meshes) warm;
    for (int id : ids) warm.insert(city.meshes.extract(id));
    Request input{1440,900};
    while (game.avatar.inside && run.frame < 300)
    {
        run.input(game, input);
        game.tick(input);
    }
    assert(!game.avatar.inside);
    int matched = 0;
    auto equal = [](const auto& a, const auto& b)
    {
        return a.size() == b.size() && (a.empty() || !std::memcmp(a.data(), b.data(), a.size()*sizeof(a[0])));
    };
    for (const auto& [id, mesh] : warm)
        if (city.meshes.count(id))
        {
            const auto& live = city.meshes.at(id);
            assert(!live.verts.empty() && equal(mesh.verts, live.verts) && equal(mesh.normals, live.normals));
            assert(equal(mesh.uv, live.uv) && equal(mesh.colors, live.colors) && mesh.tris == live.tris);
            ++matched;
        }
    assert(matched >= 8);
    std::cout << "G60 " << matched << " prepared fittings matched on-demand meshes at exit\n";
}

static void checkEntrances(const string& data, const string& condition)
{
    Game g;
    g.start(data);
    auto& c = g.city;
    StreetReplay run;
    run.gateWalk = true;
    run.begin(g, condition);
    const int tea = c.guideDoor({c.home, true}).id;
    assert(!c.apartmentGates.count(tea) && Banasree::teaHouse(c.sites[tea]));
    int trio = 0, automatic = 0;
    for (auto [site, gate] : c.apartmentGates)
    {
        const auto& lot = c.sites.at(site);
        assert(!c.localStops.count(site) && lot.model >= 5 && lot.model <= 7);
        const int turn = (gate - FirstGate) % 4;
        for (auto [along, style] : {std::pair{30.37f, 1}, {52.86f, 0}, {78.38f, 2}})
        {
            if ((lot.point - Banasree::street(along, -22)).length() > .3f) continue;
            assert((gate - FirstGate) / 4 == style);
            assert(forward(lot.yaw - 90*turn).dot(Banasree::axis(1).side()) < -.98f);
            if (style == 0)
            {
                const auto entrance = g.household.profile.entrance;
                assert(std::abs((entrance-lot.point).dot(forward(lot.yaw).side())) < .01f);
                g.avatar.inside = false;
                g.avatar.center = entrance - forward(lot.yaw).side() * (1.25f*lot.w/15);
                assert(g.homePrompt().kind == Target::Home);
                g.avatar.inside = true;
                g.avatar.center = entrance;
            }
            trio |= 1 << style;
        }
        if ((lot.point - V2{3130, 4305}*Units).length() < 4) ++automatic;
        for (int level : {0, 1, 2})
        {
            auto& scene = g.scene;
            scene.draws.clear();
            scene.drawBuilding(lot, c.buildings[site], level, level ? 80 : 500, !level, site);
            assert(scene.draws.front().Id == gate && scene.draws.front().Texture == Frontage);
            const auto& shop = scene.draws[1];
            assert(streetModel(shop.Id) == lot.model && shop.Texture == lot.model);
            const float offset = (shop.Origin.flat() - c.shopDoor(site, 0)).dot(forward(lot.yaw).side());
            assert(std::abs(offset) < .42f * lot.w);
            assert(std::abs(offset - (turn ? 0.f : 4.05f) * lot.w/15) < .001f);
            for (const auto& d : scene.draws)
                assert(!districtFitting(d.Id) && d.Id != FirstCounter + lot.model - 1 && d.Id != ServiceDoor);
        }
    }
    assert(trio == 7 && automatic >= 2);
    Request input{1440, 900};
    while (!g.quit)
    {
        run.input(g, input);
        g.tick(input);
        if (run.shot && string(run.shot) == "turn")
            assert(g.homePrompt().kind == Target::Home);
    }
    assert(run.passedNeighbour && run.paid == 20 && g.avatar.inside && !g.avatar.driving);
    std::cout << "G36 " << condition << ", " << c.apartmentGates.size() << " entrances, home again" << std::endl;
}

static void checkJohnsonRoundTrip(const string& data, bool rain)
{
    Game g;
    g.start(data);
    StreetReplay replay;
    replay.begin(g, rain ? "rain" : "day");
    const auto district = std::find_if(g.city.places.begin(), g.city.places.end(),
                                      [](const Place& place) { return place.name == "Shankhari Bazar"; });
    assert(district != g.city.places.end());
    for (int shoulder : {-1, 1})
    {
        g.explore(int(district - g.city.places.begin()));
        g.sim.clock = rain ? 67210 : 480;
        g.sim.weather = weatherAt(g.sim.clock);
        g.sim.fraction = 0;
        g.sim.speed = 1;
        g.population.planDay();
        g.population.updatePeople();
        g.transport.refreshIn = 0;
        const V2 approach = V2{1163, 9660} * Units;
        constexpr float laneZ = 9693.f;
        const V2 turn = V2{1163, laneZ} * Units;
        const V2 lane = V2{1118, laneZ} * Units;
        g.avatar.center = approach;
        g.avatar.yaw = 180;
        g.avatar.shoulder = shoulder;
        Request input{1440, 900};
        input.Dt = .05f;
        float distance = 0;
        for (V2 goal : {turn, lane, turn, approach})
        {
            for (int frame = 0; frame < 1200 && (goal - g.avatar.center).length() > .055f; ++frame)
            {
                const V2 before = g.avatar.center;
                const float angle = std::remainder((goal - before).yaw() - g.avatar.yaw, 360.f);
                input.Turn = std::clamp(angle / (90 * input.Dt), -1.f, 1.f);
                input.Vertical = std::abs(angle) <= 6 ? 1.f : 0.f;
                g.tick(input);
                distance += (g.avatar.center - before).length() / Units;
                const auto& camera = g.scene.camera;
                assert(g.avatar.onFoot() && std::isfinite(camera.Position.dot(camera.Position)));
                assert((g.sim.weather.rain >= .7f) == rain);
            }
            if ((goal - g.avatar.center).length() > .055f)
                throw std::runtime_error("G46 Johnson route did not reach " + to_string(goal.X / Units) +
                                         ", " + to_string(goal.Y / Units) + " from " +
                                         to_string(g.avatar.center.X / Units) + ", " + to_string(g.avatar.center.Y / Units));
        }
        assert(distance > 150 && (g.avatar.center - approach).length() <= .055f);
        assert(!g.transport.traffic.empty());
        std::cout << "G46 Johnson " << (rain ? "rain " : "day ") << (shoulder < 0 ? "left " : "right ")
                  << distance << " m, out and back" << std::endl;
    }
}

// Intersect the sagging drops with the actual rendered triangles, including
// projected signs, gallery rails and the shop inside the apartment shell.
static bool crosses(V3 p, V3 q, V3 a, V3 b, V3 c)
{
    auto cross = [](V3 u, V3 v) { return V3{u.Y*v.Z-u.Z*v.Y,u.Z*v.X-u.X*v.Z,u.X*v.Y-u.Y*v.X}; };
    V3 e = b-a, f = c-a, h = cross(q-p,f);
    float det = e.dot(h);
    if (std::abs(det) < 1.e-10f) return false;
    float u = (p-a).dot(h)/det;
    if (u < 0 || u > 1) return false;
    V3 k = cross(p-a,e);
    float v = (q-p).dot(k)/det, t = f.dot(k)/det;
    return v >= 0 && u+v <= 1 && t >= 0 && t <= 1;
}

static void checkUtilities(const string& data)
{
    using namespace Banasree;
    Game g;
    g.start(data);
    auto& c = g.city;
    assert(!c.meshes.count(ServiceLines) && !c.meshes.count(MeterBanks));
    auto pole = std::find_if(c.sites.begin(), c.sites.end(), Utilities::feedPoles);
    assert(pole != c.sites.end());
    const auto drops = Utilities::network(c,*pole);
    int meters = 0;
    assert(!drops[0].branch && drops[1].branch && !drops[2].branch);
    for (const auto& feed : drops)
    {
        assert(feed.meters);
        meters += feed.meters;
        const V3 start = feed.world(feed.pin), end = feed.world(feed.hook);
        if (feed.branch)
        {
            V3 joint = drops[0].vertex(drops[0].steps()/3)-start;
            assert(joint.dot(joint) < 1.e-8f);
        }
        else
        {
            const auto& support = c.meshes.at(UtilityPole);
            V2 line = forward(pole->yaw);
            V2 base = pole->point + line*(feed.meters == 2 ? -pole->d/2 : pole->d/2);
            assert(std::any_of(support.verts.begin(), support.verts.end(), [&](V3 p)
            {
                V3 delta = start-at(base + line.side()*(p.X*.18f) + line*(p.Z*.18f), PavingHeight+p.Y*.18f);
                return delta.dot(delta) < .01f*.01f;
            }));
        }
        assert((end.flat()-feed.origin).length() < .21f);
        assert(feed.point(.5f).Y < (start.Y+end.Y)*.5f-.05f);
        for (int i = 0; i <= 100; ++i)
        {
            const auto p = feed.world(feed.point(i*.01f));
            const auto d = p.flat()-street(0,0);
            const float x = d.dot(axis(1))/Units;
            assert(p.Y > .49f && d.dot(axis(1).side()) < -5.8f*Units);
            assert(x < 46 || x > 71); // bare frontage between the two feeds
        }
    }
    assert(meters == 9);
    auto& scene = g.scene;
    g.explore(c.home);
    g.avatar.center = street(53,-6);
    g.avatar.yaw = axis(1).yaw();
    Request input{1440,900};
    input.Dt = .05f;
    for (bool original : {true,false})
    {
        scene.originalUtilities = original;
        g.tick(input);
        for (int id : {ServiceLines,MeterBanks,CableSpan})
        {
            int count = 0;
            for (const auto& d : scene.draws)
                if (d.Id == id && (d.Origin.flat()-pole->point).length() < .001f)
                {
                    assert(d.Texture == Frontage);
                    ++count;
                }
            assert(count == int(original == (id == CableSpan)));
        }
    }
    for (int id : {ServiceLines,MeterBanks})
    {
        auto& m = c.meshes.at(id);
        assert(streetAddition(id) && !m.tris.empty() && m.verts.size() == m.normals.size());
        assert(m.verts.size() == m.uv.size() && m.verts.size() == m.colors.size());
        for (int i : m.tris) assert(i >= 0 && i < int(m.verts.size()));
    }
    // Check the same mesh transforms used for submission. Sample the
    // windshield sightline to a tail lamp 22 m ahead in both directions.
    auto checkMesh = [&](const Draw& d, const Mesh& m, V2 target)
    {
        bool shade = false;
        auto vertex = [&](int k)
        {
            V3 p = m.verts[m.tris[k]];
            return d.Origin + d.X*p.X + d.Y*p.Y + d.Z*p.Z;
        };
        for (int k = 0; k < int(m.tris.size()); k += 3)
        {
            V3 a = vertex(k), b = vertex(k+1), v = vertex(k+2);
            shade |= crosses(at(target,.53f),at(target,4),a,b,v);
            if (std::min({a.Y,b.Y,v.Y}) > 1.65f) continue;
            if (std::max({a.Y,b.Y,v.Y}) >= .48f && d.Id != ServiceLines && d.Id != MeterBanks)
                for (const auto& feed : drops)
                    for (int i = d.Id == UtilityPole ? 1 : 0; i < feed.steps(); ++i)
                        assert(!crosses(feed.vertex(i),feed.vertex(i+1),a,b,v));
            if (std::min({a.Y,b.Y,v.Y}) > .27f) continue;
            for (int direction : {-1,1})
                for (int x = 30; x <= 112; x += 2)
                {
                    V2 car = street(x,-1.65f*direction), ahead = axis(1)*direction;
                    V3 eye = at(car + ahead.side()*.07f + ahead*.08f,c.streetHeight(car)+.21f);
                    V3 lamp = at(car + ahead*(22*Units),.16f);
                    assert(!crosses(eye,lamp,a,b,v));
                }
        }
        return shade;
    };
    int crowns = 0;
    for (const auto& d : scene.draws)
    {
        if (d.Id == ServiceLines || d.Id == MeterBanks || d.Id == UtilityPole)
            checkMesh(d,c.meshes.at(d.Id),{});
        if (streetModel(d.Id) != 17) continue;
        auto near = [&](float x, float y) { return (d.Origin.flat()-street(x,y)).length() < .001f; };
        bool garden = near(83.84f,-5.28f), queue = near(90.13f,4.89f);
        if (!garden && !queue && !near(105.4f,-10.05f) && !near(125.42f,-11.52f)) continue;
        ++crowns;
        int species = garden ? Banyan : queue ? Krishnachura : near(105.4f,-10.05f) ? Mahogany : Bakul;
        assert(d.Id >= TreeMeshes[species] && d.Id <= TreeMeshes[species]+2);
        for (int level : {0,1,2})
        {
            const auto& m = c.meshes.at(TreeMeshes[species]+level);
            const V2 target = garden ? street(82,-11.88f) : street(87,10);
            bool shade = checkMesh(d,m,target);
            if (garden || queue) assert(shade);
        }
    }
    assert(crowns == 4);

    for (int level : {0,1,2})
    {
        scene.draws.clear();
        for (int i=0; i<int(c.sites.size()); ++i)
        {
            const auto& lot = c.sites[i];
            if (lot.model <= 16 && (lot.point-pole->point).length() < 6)
                scene.drawBuilding(lot,c.buildings[i],level,level ? 80 : 500,!level,i);
        }
        for (const auto& d : scene.draws)
            checkMesh(d,c.meshes.at(d.Id),{});
    }
    // ReadGeometry transfers vertex buffers to Unreal after the first draw.
    for (int id : {ServiceLines, MeterBanks}) c.meshes.at(id).verts.clear();
    g.tick(input);
    for (int id : {ServiceLines, MeterBanks})
        assert(std::any_of(scene.draws.begin(), scene.draws.end(), [id](const Draw& d) { return d.Id == id; }));
    std::cout << "G39 three services, nine meters, three detail levels and two-way sightlines passed" << std::endl;
}

static void checkEdgeSurfaces(const Game& g)
{
    using namespace RoadEdges;
    const auto& city = g.city;
    int counts[RoadEdges::Tea-Tiled+1]{};
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const Site& lot = city.sites[j];
        const auto gate = city.apartmentGates.find(j);
        auto a = approach(lot, gate == city.apartmentGates.end() ? 0 : gate->second);
        if (!a.id) continue;
        ++counts[a.id-Tiled];
        assert(streetAddition(a.id) && a.id < 1000);
        assert((a.door-a.kerb).dot(a.inward) > .5f);
        assert(city.streetHeight(a.kerb-a.inward*.12f) < PavingHeight);
        if (a.id == Tiled)
        {
            // The wedge and both runs of lids existed before this pass.
            const float low = city.streetHeight(a.kerb-a.inward*.11f);
            assert(isAsphalt(low));
            for (int n = 1; n < 11; ++n)
                assert(std::abs(city.streetHeight(a.kerb-a.inward*(.01f*n)) -
                                (PavingHeight + (low-PavingHeight)*n/11)) < .0001f);
        }
        assert(city.meshes.count(a.id));
        const auto& mesh = city.meshes.at(a.id);
        assert(!mesh.tris.empty() && mesh.verts.size() == mesh.normals.size());
        // Probe corners and interior of every painted triangle. Only
        // geometry inside the original solid lot can rise above the shoe.
        for (size_t k = 0; k < mesh.tris.size(); k += 3)
        {
            auto p = mesh.verts[mesh.tris[k]], q = mesh.verts[mesh.tris[k+1]], r = mesh.verts[mesh.tris[k+2]];
            for (V3 v : {p,q,r,(p+q+r)*(1.f/3)})
            {
                V2 at = a.kerb + a.inward.side()*v.X + a.inward*v.Z;
                float delta = v.Y - city.streetHeight(at);
                if (v.Y > PavingHeight+.004f)
                {
                    assert(a.id == Tiled && (at-a.door).dot(a.face) >= -.0001f);
                    assert(std::abs((at-lot.point).dot(a.face.side())) < .5f*lot.w);
                }
                else
                {
                    assert(delta >= 0 && delta < .004f);
                }
            }
        }
    }
    for (int count : counts) assert(count == 1);
}

// Start on either side of the same ramp. Use the ordinary locomotion,
// entry and car controls with the wet weather and traffic running.
static void checkRoadEdges(const string& data, int direction)
{
    using namespace Banasree;
    Game g;
    g.start(data);
    StreetReplay replay;
    replay.begin(g, "rain");
    for (int id = RoadEdges::Tiled; id <= RoadEdges::Tea; ++id)
        assert(!g.city.meshes.count(id)); // never reuse a baked facade
    g.explore(g.city.home);
    g.sim.clock = 67210;
    g.sim.weather = weatherAt(g.sim.clock);
    g.sim.speed = 1;
    auto& car = g.player.sedan;
    auto& a = g.avatar;
    const float home = 52.86f, start = home - direction*12;
    const float side = -direction*8.5f;
    car.pos = street(start, -direction*1.65f);
    car.dir = axis(1)*direction;
    a.center = street(home, side);
    Request input{1440, 900};
    input.Dt = .05f;
    auto tick = [&](float throttle)
    {
        input.Vertical = throttle;
        g.tick(input);
        assert(g.sim.weather.rain > .7f);
    };
    auto walk = [&](V2 goal)
    {
        int frames = 0;
        while ((goal-a.center).length() > .021f)
        {
            if (++frames > 220)
            {
                std::cerr << "Walk stopped at " << a.center.X << "," << a.center.Y
                          << " aiming at " << goal.X << "," << goal.Y << std::endl;
                assert(false);
            }
            a.yaw = (goal-a.center).yaw();
            tick(1);
        }
        for (int i = 0; i < 3; ++i) tick(0);
        assert((goal-a.center).length() < .04f && a.onFoot());
    };
    for (int sign : {-1,1})
    {
        a.yaw = (axis(1)*sign).yaw();
        tick(0);
    }
    checkEdgeSurfaces(g);
    walk(street(home, -side));
    walk(street(home, side));
    walk(street(start, side));
    assert(g.player.besideCar());
    g.event({1440,900,1,8});
    assert(a.driving);
    V2 bay = street(home, -direction*1.65f);
    int frames = 0;
    while ((bay-car.pos).dot(car.dir) > .057f)
    {
        ++frames;
        assert(frames < 250);
        tick(.23f);
    }
    for (int i = 0; i < 20 && car.driver.velocity > 0; ++i) tick(-1);
    assert(car.driver.velocity == 0);
    assert((car.pos-bay).length() < .08f && isAsphalt(g.city.streetHeight(car.pos)));
    g.event({1440,900,1,8});
    assert(!a.driving && a.onFoot() && g.city.streetHeight(a.center) == PavingHeight);
    // Walk around the parked sedan before crossing back from the far side.
    walk(street(home-direction*8, side));
    if (direction < 0) walk(street(home-direction*8, -8.5f));
    walk(g.household.profile.entrance);
    assert(g.homePrompt().kind == Target::Home);
    g.event({1440,900,1,6});
    assert(a.inside);

    // Approach Shital from both sides of its handoff, through the same prompt.
    g.explore(g.city.home);
    const auto& tea = g.city.guideDoor({g.city.home,true});
    a.center = street(79.6f-direction*9, 9.5f);
    walk(tea.point-forward(g.city.sites[tea.id].yaw)*.34f);
    a.yaw = g.city.sites[tea.id].yaw;
    tick(0);
    assert(g.actions.prompt.id == tea.id);
    g.event({1440,900,1,6});
    assert(a.room.site == tea.id);

    // Hold a test bus beside the covers on the actual link. Check both
    // directions without changing the timetable or adding a public stop.
    g.explore(g.city.home);
    g.sim.speed = 0;
    Route link = g.city.path(g.city.closest(Junction), g.city.closest(East));
    assert(link.nodes.size() == 2);
    int index = int(g.transport.buses.size());
    Bus bus{link};
    bus.sign = direction;
    bus.distance = direction > 0 ? 44.f : 79.6f;
    bus.driver.dwell = 10;
    g.transport.buses.push_back(bus);
    V2 facing;
    V2 vehicle = g.city.busPosition(bus, facing);
    a.center = street(bus.distance, side);
    assert(g.city.streetHeight(a.center) == PavingHeight);
    a.yaw = (vehicle-a.center).yaw();
    tick(0);
    assert(g.actions.prompt.kind == Target::Bus && g.actions.prompt.id == index);
    auto mounted = [&](int id)
    {
        return std::any_of(g.scene.draws.begin(), g.scene.draws.end(), [&](const Draw& d)
        {
            return d.Id == id && (d.Origin.flat() - vehicle).length() < .001f;
        });
    };
    int board = VehicleArt::board(VehicleArt::terminal(g.city, bus));
    assert(mounted(board) && mounted(VehicleArt::Door));
    g.transport.buses[index].riders = Bus::Capacity;
    tick(0);
    assert(mounted(board) && !mounted(VehicleArt::Door));
    g.transport.buses[index].riders = 0;
    g.transport.buses[index].driver.dwell = 0;
    tick(0);
    assert(mounted(board) && !mounted(VehicleArt::Door) && g.actions.prompt.kind != Target::Bus);
    g.transport.buses[index].driver.dwell = 10;
    tick(0);
    assert(mounted(board) && mounted(VehicleArt::Door));
    g.event({1440,900,1,6});
    assert(g.actions.menu.actions.at(0).verb == Verb::Board);
    g.actions.choose(0);
    assert(a.transfer.phase == Transfer::EnterBus);
    for (int i = 0; i < 90 && a.transfer; ++i) tick(0);
    assert(!a.transfer && a.bus == index && a.riding == 0);
    std::cout << "G38 " << (direction > 0 ? "east" : "west")
              << " rain walk, crossing, sedan, parking, home, tea and bus passed" << std::endl;
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    checkStreetWarmup(argv[1]);
    checkUtilities(argv[1]);
    for (int direction : {-1,1}) checkRoadEdges(argv[1], direction);
    checkEntrances(argv[1], "day");
    checkEntrances(argv[1], "rain");
    checkJohnsonRoundTrip(argv[1], false);
    checkJohnsonRoundTrip(argv[1], true);
    checkObstruction();
    checkTravel();
    checkWalkerPoses();
    checkStreetRendering();
    // A 100 ms walking step can arrive in a 30 ms rendered frame. Never
    // carry work across a real hitch, a backwards clock or a long jump.
    assert(reuseStreetFrame(.03, .1f));
    assert(reuseStreetFrame(.05, .05f));
    assert(!reuseStreetFrame(.1, .05f));
    assert(!reuseStreetFrame(.03, -.01f));
    assert(!reuseStreetFrame(.03, .2f));
    assert(deferWalkerPose(.03, .1f, .02f - .94f, 48));
    assert(!deferWalkerPose(.03, .1f, .19f, 48));
    assert(!deferWalkerPose(.03, .1f, .03f, 72));
    assert(!deferWalkerPose(.03, 0, 0, 48));
    StreetLoad load;
    load.sample(.09);
    for (int i = 0; i < 60; ++i)
        load.sample(.017);
    assert(!load.busy);
    for (int i = 0; i < 22; ++i)
        load.sample(i % 3 == 0 ? .04 : .02);
    assert(load.busy);
    assert(deferWalkerPose(.03, .1f, .21f, 96, load.busy));
    assert(!deferWalkerPose(.03, .1f, .26f, 96, load.busy));
    assert(!deferWalkerPose(.05, .1f, .21f, 96, load.busy));
    assert(!deferWalkerPose(.03, .1f, .21f, 112, load.busy));
    assert(!deferWalkerPose(.03, .1f, .01f, 144, load.busy));
    // Gaining a few ms or having one quick frame must not flip the
    // renderer back and forth on alternate frames.
    for (int i = 0; i < 200; ++i)
        load.sample(.022);
    assert(load.busy);
    for (int i = 0; i < 119; ++i)
        load.sample(.016);
    assert(load.busy);
    load.sample(.016);
    assert(!load.busy);
    for (int i = 0; i < 20; ++i)
        load.sample(.035);
    assert(load.busy);
    for (int i = 0; i < 239; ++i)
        load.sample(.016);
    assert(load.busy);
    load.sample(.016);
    assert(!load.busy);
    for (int i = 0; i < 4; ++i)
        load.sample(.035);
    assert(load.busy && load.recovery == 480);
    load.sample(0);
    assert(!load.busy && load.recovery == 120);
    for (bool shoulders : {false, true})
        for (const char* condition : {"day", "sunset", "night", "rain"})
            replay(argv[1], argv[2], condition, shoulders);
    for (const char* condition : {"day", "rain", "night"})
        checkCrowd(argv[1], condition);
    checkShoulderSwap(argv[1], "day");
    checkShoulderSwap(argv[1], "rain");
    checkNight();
    checkLighting();
    checkDistance();
    checkShowcase(argv[1], "noon");
    checkShowcase(argv[1], "sunset");
    checkShowcase(argv[1], "day");
    checkShowcase(argv[1], "rain");
    for (bool rain : {false, true})
        checkDistricts(argv[1], rain);
}
