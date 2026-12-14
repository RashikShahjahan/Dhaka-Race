#include "Simulation.h"

namespace Dhaka
{
namespace
{
bool trafficApproaching(const Transport& transport, Crossing crossing)
{
    // The marked crossing belongs to the near end of this street arm.
    const auto& arm = transport.city.streets[crossing.street];
    int end = (crossing.centre - arm.start).dot(arm.along) > arm.length * .5f;
    int node = transport.city.edges[crossing.street * 3 + end];
    Signal light = transport.city.signalAt(node, arm.along, (transport.sim.clock % 1440 + transport.sim.fraction) * 60);
    if (light == Signal::Green || light == Signal::Amber)
        return true;

    auto conflict = [&](V2 pos, V2 dir, float reach)
    {
        V2 delta = crossing.centre - pos;
        float ahead = delta.dot(dir);
        return ahead >= -.55f && ahead < reach &&
               std::abs(delta.dot(dir.side())) < arm.width + .16f;
    };
    for (auto& bus : transport.buses)
    {
        V2 dir;
        auto pos = transport.city.busPosition(bus, dir);
        if (conflict(pos, dir, bus.driver.velocity > .1f ? 3.2f : .55f))
            return true;
    }
    for (const auto& car : transport.traffic)
        if (car.driver.velocity > .1f && conflict(car.pos, car.dir, car.model == 21 ? 1.3f : 2.6f))
            return true;
    return false;
}

int storefront(const City& city, V2 pos, V2& facing)
{
    int result = -1;
    float nearest = .84f;
    int x = int(std::floor(pos.X / 16)), y = int(std::floor(pos.Y / 16));
    for (int i = x - 1; i <= x + 1; ++i)
        for (int j = y - 1; j <= y + 1; ++j)
        {
            auto block = city.blocks.find({i, j});
            if (block == city.blocks.end())
                continue;
            for (int index : block->second.sites)
            {
                const auto& site = city.sites[index];
                if (site.model > 7 && site.model != 19)
                    continue;
                V2 front = forward(site.yaw);
                V2 toDoor = site.point - front * (.5f * site.d) - pos;
                float distance = toDoor.length();
                if (toDoor.dot(front) > .08f && distance < nearest)
                {
                    result = index;
                    nearest = distance;
                    facing = toDoor.unit();
                }
            }
        }
    return result;
}

bool optionalStop(const Citizen& person, const ResidentState& mind)
{
    // Reserve time to catch up before the scheduled arrival.
    return mind.task == Behaviour::Walk && mind.elapsed >= mind.cooldown &&
           mind.progress > .5f && mind.elapsed + 1.6f < person.current.travel &&
           mind.elapsed - mind.progress < .04f;
}

bool carriesUmbrella(int id)
{
    return weatherSeed(id) % 10 < 7;
}

bool findShelter(const Transport& transport, const Citizen& resident, V2& shelter)
{
    float best = 1.25f;
    int x = int(std::floor(resident.pos.X / 16)), y = int(std::floor(resident.pos.Y / 16));
    for (int i = x - 1; i <= x + 1; ++i)
        for (int j = y - 1; j <= y + 1; ++j)
        {
            auto block = transport.city.blocks.find({i, j});
            if (block == transport.city.blocks.end())
                continue;
            for (int index : block->second.sites)
            {
                const auto& site = transport.city.sites[index];
                if (site.model > 7 && site.model != 19)
                    continue;
                V2 front = forward(site.yaw), side = front.side();
                V2 covered = site.point - front * (.5f * site.d + .091f);
                covered = covered + side * std::clamp((resident.pos - covered).dot(side), -.35f * site.w, .35f * site.w);
                V2 delta = covered - resident.pos;
                float distance = delta.length();
                if (distance < .10f || distance >= best || delta.dot(front) < -.05f ||
                    (transport.walk(resident.pos, delta) - covered).length() > .045f)
                    continue;
                // A resident stays on the same side of the street to wait out a downpour.
                bool throughRoad = false;
                for (float t : {.25f, .5f, .75f})
                {
                    float height = transport.city.streetHeight(resident.pos + delta * t);
                    throughRoad |= height > PavingHeight;
                }
                if (!throughRoad)
                {
                    best = distance;
                    shelter = covered;
                }
            }
        }
    return best < 1.25f;
}

void stop(ResidentState& mind, Behaviour task, V2 facing, float duration, int partner = -1)
{
    mind.task = task;
    mind.partner = partner;
    mind.until = mind.elapsed + duration;
    mind.cooldown = mind.until + 2.5f;
    mind.facing = facing;
}

// Priority selector for one outdoor leg. Running tasks hold route progress,
// never the city clock. All times below are game minutes relative to departure.
void advance(const Population& group, const Transport& transport, int id, Citizen& p, ResidentState& mind)
{
    int minute = group.sim.clock % 1440;
    bool returning = minute >= p.current.end() - p.current.travel;
    int start = returning ? p.current.end() - p.current.travel : p.current.start;
    int departure = group.sim.clock - minute + start;
    float elapsed = minute - start + group.sim.fraction;
    float dt = elapsed - mind.elapsed;
    if (mind.departure != departure || dt < 0 || dt > .25f)
    {
        mind = {};
        mind.departure = departure;
        mind.elapsed = mind.progress = elapsed;
        group.travelPosition(p, elapsed, returning, &mind.crossing);
        if (mind.crossing.street >= 0)
            mind.task = Behaviour::Cross;
        return;
    }
    mind.elapsed = elapsed;
    float slack = p.current.travel - elapsed;
    float lag = elapsed - mind.progress;
    bool canWait = slack > .55f && lag < std::min(.5f, (slack - .42f) * .5f);
    auto hold = [&]()
    {
        group.travelPosition(p, mind.progress, returning);
    };
    if (mind.task == Behaviour::SeekShelter || mind.task == Behaviour::Shelter || mind.task == Behaviour::LeaveShelter)
    {
        if (mind.task == Behaviour::SeekShelter && elapsed >= mind.shelterStart + mind.shelterTravel)
        {
            mind.task = Behaviour::Shelter;
            mind.facing = (mind.pavement - mind.shelter).unit();
        }
        if (mind.task == Behaviour::Shelter && (elapsed >= mind.until || group.sim.weather.rain < .36f))
        {
            mind.task = Behaviour::LeaveShelter;
            mind.shelterStart = elapsed;
        }
        float progress = std::clamp((elapsed - mind.shelterStart) / mind.shelterTravel, 0.f, 1.f);
        if (mind.task != Behaviour::LeaveShelter || progress < 1)
        {
            float approach = mind.task == Behaviour::Shelter        ? 1
                             : mind.task == Behaviour::LeaveShelter ? 1 - progress
                                                                    : progress;
            p.pos = mind.pavement + (mind.shelter - mind.pavement) * approach;
            p.dir = mind.task == Behaviour::SeekShelter ? (mind.shelter - mind.pavement).unit() : mind.facing;
            return;
        }
        mind.task = Behaviour::Walk;
    }
    else if (mind.task == Behaviour::Check || mind.task == Behaviour::Yield)
    {
        if (canWait && (elapsed < mind.until || trafficApproaching(transport, mind.crossing)))
        {
            if (elapsed >= mind.until)
                mind.task = Behaviour::Yield;
            hold();
            return;
        }
    }
    else if (mind.task == Behaviour::Converse || mind.task == Behaviour::Browse ||
             mind.task == Behaviour::Order || mind.task == Behaviour::Greet)
    {
        bool valid = mind.task == Behaviour::Converse ? group.nearby.count(mind.partner) != 0
                     : mind.task == Behaviour::Greet ? group.avatar.tracked < 0 && group.avatar.bus < 0 &&
                                                       (p.pos - group.avatar.center).length() < 1.2f
                                                    : true;
        if (valid && canWait && elapsed < mind.until && group.sim.weather.rain < .56f)
        {
            hold();
            return;
        }
        mind.partner = mind.shop = -1;
        mind.task = Behaviour::Walk;
    }
    if (group.sim.weather.rain > (carriesUmbrella(id) ? .88f : .53f) && optionalStop(p, mind))
    {
        if (findShelter(transport, p, mind.shelter))
        {
            mind.pavement = p.pos;
            mind.shelterStart = elapsed;
            mind.shelterTravel = std::max(.035f, (mind.shelter - p.pos).length() * .058f);
            stop(mind, Behaviour::SeekShelter, (mind.shelter - p.pos).unit(),
                 mind.shelterTravel + std::lerp(.12f, .25f, group.sim.weather.rain));
            return;
        }
        mind.cooldown = elapsed + .13f;
    }
    // At most 50% faster after stopping. Check each new crossing once, at
    // the entry kerb, even for a multi-arm intersection.
    float next = std::min(elapsed, mind.progress + dt * 1.5f);
    Crossing crossing;
    group.travelPosition(p, next, returning, &crossing);
    if (crossing.street >= 0 && crossing.street != mind.crossing.street && canWait && mind.progress > .42f)
    {
        mind.crossing = crossing;
        mind.progress = std::max(mind.progress, next - crossing.fromKerb * p.current.travel / p.current.route->length());
        mind.task = Behaviour::Check;
        mind.until = elapsed + .09f;
        mind.facing = p.dir.side();
        hold();
        return;
    }
    mind.progress = next;
    mind.crossing = crossing;
    mind.task = crossing.street >= 0 ? Behaviour::Cross : Behaviour::Walk;
}
} // namespace

void Population::updateResidents(const Transport& transport)
{
    if (avatar.inside || avatar.room || avatar.zoom >= 10)
    {
        nearby.clear();
        return;
    }
    V2 origin = avatar.tracked >= 0 ? people[avatar.tracked].pos : avatar.center;
    if (avatar.tracked >= 0 && people[avatar.tracked].companion >= 0 && people[avatar.tracked].activity == Travel)
        origin = people[people[avatar.tracked].companion].pos;
    // Promote outside the draw radius and release a little farther away.
    for (int i : travellers)
    {
        auto& p = people[i];
        if (p.companion >= 0 || p.journey.leg != JourneyStage::None)
            continue;
        V2 d = p.pos - origin;
        if (d.dot(d) < 14 * 14)
            nearby.try_emplace(i);
    }
    for (auto it = nearby.begin(); it != nearby.end();)
    {
        const auto& p = people[it->first];
        if (p.activity != Travel || p.journey.leg != JourneyStage::None || (p.pos - origin).length() > 22)
            it = nearby.erase(it);
        else
            ++it;
    }
    for (auto& [id, mind] : nearby)
        advance(*this, transport, id, people[id], mind);

    // Match only after everyone has moved. Stable ID order prevents two
    // residents from claiming the same conversation partner.
    for (auto& [id, mind] : nearby)
    {
        if (sim.weather.rain >= .56f)
            break;
        auto& p = people[id];
        if (!optionalStop(p, mind) || city.streetHeight(p.pos) > .02f)
            continue;
        for (auto it = nearby.upper_bound(id); it != nearby.end(); ++it)
        {
            auto& other = people[it->first];
            V2 gap = other.pos - p.pos;
            if (!optionalStop(other, it->second) || gap.length() < .24f || gap.length() > .65f ||
                (p.family != other.family && p.district != other.district) || city.streetHeight(other.pos) > .02f)
                continue;
            bool close = p.family == other.family || p.life.friendId == it->first ||
                         p.life.chatPartner == it->first || other.life.chatPartner == id;
            if (!close && (p.life.tense() || other.life.tense() ||
                           (p.life.personality == Temperament::Reserved && other.life.reputation < 50) ||
                           (other.life.personality == Temperament::Reserved && p.life.reputation < 50)))
                continue;
            converse(id, it->first);
            stop(mind, Behaviour::Converse, gap.unit(), .34f, it->first);
            stop(it->second, Behaviour::Converse, gap.unit() * -1, .34f, id);
            break;
        }
        if (mind.task == Behaviour::Converse)
            continue;
        V2 player = avatar.center - p.pos;
        if (avatar.onFoot() && player.length() > .24f && player.length() < .65f && player.dot(p.dir) > 0)
        {
            auto it = met.find({household.selected, id});
            bool known = it != met.end() && it->second.days;
            if (known || (!p.life.tense() && p.life.personality != Temperament::Reserved))
            {
                auto& memory = met[{household.selected, id}];
                if (memory.wave != sim.clock / 1440)
                {
                    memory.wave = sim.clock / 1440;
                    p.life.feel(known ? 3 : 1, known ? -2 : 0);
                }
                stop(mind, Behaviour::Greet, player.unit(), known ? .32f : .22f);
                continue;
            }
        }
        int minute = sim.clock % 1440;
        if (mind.elapsed >= mind.nextShopCheck && minute >= 375 && minute <= 1310 &&
            (p.current.purpose == Shopping || p.current.purpose == Visiting))
        {
            V2 facing;
            int index = storefront(city, p.pos, facing);
            if (index < 0)
            {
                mind.nextShopCheck = mind.elapsed + .04f;
                continue;
            }
            // A lone shopkeeper can respond. Leave existing conversations alone.
            const auto& site = city.sites[index];
            int seed = site.shopSeed();
            V2 vendor = site.shopSpot() - p.pos;
            if (seed % 4 && seed % 3 != 1 && vendor.length() >= .30f && vendor.length() <= .84f &&
                std::none_of(nearby.begin(), nearby.end(), [index](auto& entry) { return entry.second.shop == index; }))
            {
                orderSnack(id, index);
                mind.shop = index;
                stop(mind, Behaviour::Order, vendor.unit(), .36f);
            }
            else
                stop(mind, Behaviour::Browse, facing, .32f);
        }
    }
    // Young children share the adult's visit. Stay beside the adult through
    // all waits and turns instead of independently advancing along the route.
    for (int id : travellers)
        if (auto& p = people[id]; p.companion >= 0)
        {
            auto& adult = people[p.companion];
            if (adult.activity != Travel)
                continue;
            p.dir = adult.dir;
            p.pos = adult.pos + adult.dir.side() * .19f;
        }
}

bool Population::residentUmbrella(int id) const
{
    const auto& resident = people[id];
    if (sim.weather.rain < .17f || resident.activity != Travel || resident.journey.riding())
        return false;
    int adult = resident.companion >= 0 ? resident.companion : id;
    auto state = nearby.find(adult);
    return adult == id && carriesUmbrella(adult) &&
           (state == nearby.end() || state->second.task != Behaviour::Shelter);
}

ResidentAction Population::residentAction(int id) const
{
    const auto& p = people[id];
    if (p.activity == Travel)
    {
        switch (p.journey.leg)
        {
        case JourneyStage::Approach: return {Clip::Walk, "Walking to bus stop"};
        case JourneyStage::Queue:
            return {Clip::Idle, "Waiting for a bus"};
        case JourneyStage::OnBus: return {Clip::Sit, "Riding the bus"};
        case JourneyStage::Bargain: return {Clip::StandTalk, "Negotiating a fare"};
        case JourneyStage::Rickshaw: return {Clip::Sit, "Riding a rickshaw"};
        case JourneyStage::Walk:
        case JourneyStage::LastWalk:
            return {Clip::Walk, p.journey.returning ? "Walking home" :
                                p.current.purpose == Working ? "Walking to work" : "Walking to destination"};
        default: break;
        }
        auto it = nearby.find(p.companion >= 0 ? p.companion : id);
        Behaviour task = it == nearby.end() ? Behaviour::Walk : it->second.task;
        switch (task)
        {
        case Behaviour::SeekShelter: return {Clip::Walk, "Heading for shelter"};
        case Behaviour::Shelter: return {Clip::Idle, "Waiting under cover"};
        case Behaviour::LeaveShelter: return {Clip::Walk, "Leaving shelter"};
        default: break;
        }
        if (p.companion >= 0 && task != Behaviour::Cross)
            return task == Behaviour::Walk ? ResidentAction{Clip::Walk, "Walking with family"}
                                           : ResidentAction{Clip::Idle, "Waiting with family"};
        switch (task)
        {
        case Behaviour::Check: return {Clip::CheckRoad, "Checking the road"};
        case Behaviour::Yield: return {Clip::CheckRoad, "Waiting for traffic"};
        case Behaviour::Cross: return {Clip::Walk, "Crossing the road"};
        case Behaviour::Greet:
        {
            auto memory = met.find({household.selected, id});
            return {Clip::Wave, memory != met.end() && memory->second.days ? "Recognised you" : "Saying hello"};
        }
        case Behaviour::Converse:
            if (it->second.partner == p.life.friendId)
                return {Clip::StandTalk, "Catching up with a friend"};
            if (people[it->second.partner].family == p.family)
                return {Clip::StandTalk, "Chatting with family"};
            return {Clip::StandTalk, "Chatting with a neighbour"};
        case Behaviour::Order: return {Clip::Order, "Talking to a shopkeeper"};
        case Behaviour::Browse: return {Clip::Browse, "Looking at a shop"};
        default:
            if (residentUmbrella(id))
                return {Clip::Walk, "Walking with an umbrella"};
            return {Clip::Walk, sim.clock % 1440 >= p.current.end() - p.current.travel ? "Walking home" : "Walking"};
        }
    }
    int phase = (sim.clock / 15 + id) % 4;
    switch (p.activity)
    {
    case Sleeping: return {Clip::Sleep, "Sleeping"};
    case Eating: return {Clip::Talk, "Eating"};
    case School: return phase ? ResidentAction{Clip::Read, "Reading in class"} : ResidentAction{Clip::Desk, "Schoolwork"};
    case Working: return phase ? ResidentAction{Clip::Desk, "Working"} : ResidentAction{Clip::Sit, "Taking a break"};
    case Shopping: return phase ? ResidentAction{Clip::Browse, "Shopping"} : ResidentAction{Clip::Order, "Ordering"};
    case Visiting: return {Clip::Talk, "Visiting"};
    default:
        if (p.cancelledByWeather)
            return {Clip::Sit, "Staying home because of rain"};
        if (p.age >= 5 && phase == 0)
            return {Clip::Read, "Reading at home"};
        return {Clip::Sit, "Relaxing at home"};
    }
}
} // namespace Dhaka
