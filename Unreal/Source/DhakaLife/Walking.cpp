#include "Walking.h"

namespace Dhaka
{
WalkInput WalkInput::make(int64_t number, V2 direction, bool jog, bool sprint, bool wave)
{
    int angle = direction.length() < .01f ? 0 : 1 + (3600 + int(std::round(direction.yaw() * 10))) % 3600;
    return {number, uint16_t(angle | (sprint ? Sprint : jog ? Jog : 0) | (wave ? Wave : 0))};
}

bool WalkInput::valid() const
{
    return sequence > 0 && buttons < 32768 && (buttons & 4095) <= 3600 && (buttons & (Jog | Sprint)) != (Jog | Sprint);
}

void WalkInput::apply(Player& avatar, const Transport& transport, int& wave, Member* member) const
{
    Request input{};
    input.Dt = ServerClock::Step;
    input.Jog = buttons & Jog;
    input.Sprint = buttons & Sprint;
    int angle = buttons & 4095;
    V2 direction = angle ? forward((angle - 1) * .1f) : V2{};
    if (avatar.inside)
    {
        auto& home = avatar.home;
        V2 step = avatar.footStep(direction, input);
        V2 before = home.pos.flat();
        int count = 1 + int(step.length() / .06f);
        for (int i = 0; i < count; ++i)
        {
            float x = home.pos.X + step.X / count, z = home.pos.Z - step.Y / count;
            if (home.clear(x, home.pos.Z))
                home.pos.X = x;
            if (home.clear(home.pos.X, z))
                home.pos.Z = z;
        }
        V2 moved = home.pos.flat() - before;
        avatar.walking = moved.length() > .00001f;
        if (avatar.walking)
            home.facing = moved.yaw() + 180;
    }
    else
        avatar.moveOutside(transport, direction, input, member);
    if (avatar.walking)
        wave = 0;
    else if (!wave && (buttons & Wave))
        wave = 24;
    else if (wave)
        --wave;
}

bool WalkSession::submit(WalkInput input)
{
    if (!input.valid() || input.sequence <= (queue.empty() ? acknowledged : queue.back().sequence))
        return false;
    if (queue.size() == 4)
        queue.pop_front();
    queue.push_back(input);
    return true;
}

bool WalkSession::rest(int64_t tick)
{
    if (player.avatar.ride || restUntil || player.avatar.walking)
        return false;
    restUntil = tick + ServerClock::TicksPerMinute;
    return true;
}

string WalkSession::greet(int id)
{
    const auto& group = player.world.population;
    if (player.avatar.ride || player.avatar.inside || restUntil || size_t(id) >= group.people.size())
        return "Unavailable";
    const auto& person = group.people[id];
    if (person.activity != Travel || person.journey.riding() || (person.pos - player.origin()).length() > 1)
        return "Too far away";
    return player.greetResident(id);
}

void WalkSession::step(int64_t tick)
{
    WalkInput input;
    if (!queue.empty())
    {
        input = queue.front();
        queue.pop_front();
        acknowledged = input.sequence;
    }
    if (player.avatar.ride)
    {
        wave = 0;
        player.gesturing = false;
        return;
    }
    if (restUntil)
    {
        input.buttons = 0;
        if (tick >= restUntil)
        {
            auto& member = player.household.family[0];
            member.energy = std::min(100.f, member.energy + 5);
            restUntil = 0;
        }
    }
    input.apply(player.avatar, player.world.transport, wave, &player.household.family[0]);
    player.gesturing = wave > 0;
}

Walker WalkSession::snapshot() const
{
    const auto& a = player.avatar;
    return {int(player.actorId), player.household.profile.name, player.household.looks[0],
            a.inside ? a.home.pos.flat() : a.location(), a.velocity,
            a.inside ? a.home.facing - 180 : a.heading, a.walking, wave, a.ride, a.seat};
}

bool WalkSession::dress(Look look)
{
    if (look.design < 0 || look.design >= FirstVendor / 2 || look.dye < 0 || look.dye > 5 ||
        look.hair < 0 || look.hair > 3)
        return false;
    player.household.looks[0] = look;
    return true;
}

StreetFrame StreetFrame::around(const PlayerState& viewer)
{
    const auto& world = viewer.world;
    const auto& population = world.population;
    StreetFrame frame;
    if (viewer.avatar.inside)
        return frame;
    for (const auto& car : world.transport.traffic)
        if ((car.pos - viewer.origin()).length() <= 20)
            frame.traffic.push_back(car);
    for (const auto& car : world.transport.shuttles)
        if ((car.pos - viewer.origin()).length() <= 20)
            frame.traffic.push_back(car);
    // One rendered vehicle per service. Public lines occupy IDs above the
    // two ambient corridors per resident. Riders never spawn another bus.
    int line = 0;
    for (const auto& bus : world.transport.buses)
    {
        Vehicle service;
        service.model = 30 + line % 6;
        service.route = bus.express ? Transit::StreetBase + Transit::Express : int(population.people.size()) * 2 + line;
        service.riders = bus.riders + world.transport.passengers(line);
        ++line;
        service.pos = world.city.busPosition(bus, service.dir);
        service.driver = bus.driver;
        if ((service.pos - viewer.origin()).length() <= 20)
            frame.traffic.push_back(service);
    }
    for (int id : population.travellers)
    {
        const auto& p = population.people[id];
        if ((p.pos - viewer.origin()).length() > 14 || p.journey.leg == JourneyStage::OnBus)
            continue;
        auto action = population.residentAction(id, viewer.actorId);
        StreetPerson person;
        person.id = id;
        person.pos = p.pos;
        person.facing = p.dir;
        person.leg = p.journey.leg;
        person.distance = p.journey.distance;
        person.clip = action.clip;
        person.gesture = action.gesture;
        person.progress = action.progress;
        person.umbrella = population.residentUmbrella(id);
        auto mind = population.nearby.find(p.companion >= 0 ? p.companion : id);
        if (mind != population.nearby.end())
        {
            person.shop = mind->second.shop;
            if (action.clip != Clip::Walk)
                person.facing = mind->second.facing;
        }
        if (person.leg == JourneyStage::Bargain)
        {
            const auto& path = p.journey.path();
            int sign = p.journey.direction();
            person.bike = world.city.followStreet(path, sign > 0 ? 0 : path.length(), sign, TravelWay::Lane, person.bikeDir);
        }
        frame.people.push_back(person);
    }
    return frame;
}
} // namespace Dhaka
