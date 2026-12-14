#include "Life.h"

namespace Dhaka
{
namespace
{
bool trafficApproaching(const Game& game, Crossing crossing)
{
    // The marked crossing belongs to the near end of this street arm.
    const auto& arm = game.streets[crossing.street];
    int end = (crossing.centre - arm.start).dot(arm.along) > arm.length * .5f;
    int node = game.edges[crossing.street * 3 + end];
    Signal light = game.signalAt(node, arm.along, (game.clock % 1440 + game.fraction) * 60);
    if (light == Signal::Green || light == Signal::Amber)
        return true;

    auto conflict = [&](V2 pos, V2 dir, float reach)
    {
        V2 delta = crossing.centre - pos;
        float ahead = delta.dot(dir);
        return ahead >= -.55f && ahead < reach &&
               std::abs(delta.dot(dir.side())) < arm.width + .16f;
    };
    for (auto& bus : game.buses)
    {
        V2 dir;
        auto pos = game.busPosition(bus, dir);
        if (conflict(pos, dir, bus.driver.velocity > .1f ? 3.2f : .55f))
            return true;
    }
    for (const auto& car : game.traffic)
        if (car.driver.velocity > .1f && conflict(car.pos, car.dir, car.model == 21 ? 1.3f : 2.6f))
            return true;
    return false;
}

int storefront(const Game& game, V2 pos, V2& facing)
{
    int result = -1;
    float nearest = .84f;
    int x = int(std::floor(pos.X / 16)), y = int(std::floor(pos.Y / 16));
    for (int i = x - 1; i <= x + 1; ++i)
        for (int j = y - 1; j <= y + 1; ++j)
        {
            auto block = game.blocks.find({i, j});
            if (block == game.blocks.end())
                continue;
            for (int index : block->second.sites)
            {
                const auto& site = game.sites[index];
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
void advance(const Game& game, Citizen& p, ResidentState& mind)
{
    int minute = game.clock % 1440;
    bool returning = minute >= p.current.end() - p.current.travel;
    int start = returning ? p.current.end() - p.current.travel : p.current.start;
    int departure = game.clock - minute + start;
    float elapsed = minute - start + game.fraction;
    float dt = elapsed - mind.elapsed;
    if (mind.departure != departure || dt < 0 || dt > .25f)
    {
        mind = {};
        mind.departure = departure;
        mind.elapsed = mind.progress = elapsed;
        game.travelPosition(p, elapsed, returning, &mind.crossing);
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
        game.travelPosition(p, mind.progress, returning);
    };
    if (mind.task == Behaviour::Check || mind.task == Behaviour::Yield)
    {
        if (canWait && (elapsed < mind.until || trafficApproaching(game, mind.crossing)))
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
        bool valid = mind.task == Behaviour::Converse ? game.nearby.count(mind.partner) != 0
                     : mind.task == Behaviour::Greet ? game.tracked < 0 && game.bus < 0 &&
                                                       (p.pos - game.center).length() < 1.2f
                                                    : true;
        if (valid && canWait && elapsed < mind.until)
        {
            hold();
            return;
        }
        mind.partner = mind.shop = -1;
    }
    // At most 50% faster after stopping. Check each new crossing once, at
    // the entry kerb, even for a multi-arm intersection.
    float next = std::min(elapsed, mind.progress + dt * 1.5f);
    Crossing crossing;
    game.travelPosition(p, next, returning, &crossing);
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

void Game::updateResidents()
{
    if (inside || zoom >= 10)
    {
        nearby.clear();
        return;
    }
    V2 origin = tracked >= 0 ? people[tracked].pos : center;
    if (tracked >= 0 && people[tracked].companion >= 0 && people[tracked].activity == Travel)
        origin = people[people[tracked].companion].pos;
    // Promote outside the draw radius and release a little farther away.
    for (int i = 0; i < int(people.size()); ++i)
    {
        auto& p = people[i];
        if (p.activity != Travel || p.companion >= 0)
            continue;
        V2 d = p.pos - origin;
        if (d.dot(d) < 14 * 14)
            nearby.try_emplace(i);
    }
    for (auto it = nearby.begin(); it != nearby.end();)
    {
        const auto& p = people[it->first];
        if (p.activity != Travel || (p.pos - origin).length() > 22)
            it = nearby.erase(it);
        else
            ++it;
    }
    for (auto& [id, mind] : nearby)
        advance(*this, people[id], mind);

    // Match only after everyone has moved. Stable ID order prevents two
    // residents from claiming the same conversation partner.
    for (auto& [id, mind] : nearby)
    {
        auto& p = people[id];
        if (!optionalStop(p, mind) || streetHeight(p.pos) > .02f)
            continue;
        for (auto it = nearby.upper_bound(id); it != nearby.end(); ++it)
        {
            auto& other = people[it->first];
            V2 gap = other.pos - p.pos;
            if (!optionalStop(other, it->second) || gap.length() < .24f || gap.length() > .65f ||
                (p.family != other.family && p.district != other.district) || streetHeight(other.pos) > .02f)
                continue;
            stop(mind, Behaviour::Converse, gap.unit(), .34f, it->first);
            stop(it->second, Behaviour::Converse, gap.unit() * -1, .34f, id);
            break;
        }
        if (mind.task == Behaviour::Converse)
            continue;
        V2 player = center - p.pos;
        if (tracked < 0 && bus < 0 && player.length() > .24f && player.length() < .65f && player.dot(p.dir) > 0)
        {
            stop(mind, Behaviour::Greet, player.unit(), .22f);
            continue;
        }
        int minute = clock % 1440;
        if (mind.elapsed >= mind.nextShopCheck && minute >= 375 && minute <= 1310 &&
            (p.current.purpose == Shopping || p.current.purpose == Visiting))
        {
            V2 facing;
            int index = storefront(*this, p.pos, facing);
            if (index < 0)
            {
                mind.nextShopCheck = mind.elapsed + .04f;
                continue;
            }
            // A lone shopkeeper can respond. Leave existing conversations alone.
            const auto& site = sites[index];
            int seed = site.shopSeed();
            V2 vendor = site.shopSpot() - p.pos;
            if (seed % 4 && seed % 3 != 1 && vendor.length() >= .30f && vendor.length() <= .84f &&
                std::none_of(nearby.begin(), nearby.end(), [index](auto& entry) { return entry.second.shop == index; }))
            {
                mind.shop = index;
                stop(mind, Behaviour::Order, vendor.unit(), .36f);
            }
            else
                stop(mind, Behaviour::Browse, facing, .32f);
        }
    }
    // Young children share the adult's visit. Stay beside the adult through
    // all waits and turns instead of independently advancing along the route.
    for (auto& p : people)
        if (p.activity == Travel && p.companion >= 0)
        {
            auto& adult = people[p.companion];
            if (adult.activity != Travel)
                continue;
            p.dir = adult.dir;
            p.pos = adult.pos + adult.dir.side() * .19f;
        }
}

ResidentAction Game::residentAction(int id) const
{
    const auto& p = people[id];
    if (p.activity == Travel)
    {
        auto it = nearby.find(p.companion >= 0 ? p.companion : id);
        Behaviour task = it == nearby.end() ? Behaviour::Walk : it->second.task;
        if (p.companion >= 0 && task != Behaviour::Cross)
            return task == Behaviour::Walk ? ResidentAction{Clip::Walk, "Walking with family"}
                                           : ResidentAction{Clip::Idle, "Waiting with family"};
        switch (task)
        {
        case Behaviour::Check: return {Clip::CheckRoad, "Checking the road"};
        case Behaviour::Yield: return {Clip::CheckRoad, "Waiting for traffic"};
        case Behaviour::Cross: return {Clip::Walk, "Crossing the road"};
        case Behaviour::Greet: return {Clip::Wave, "Saying hello"};
        case Behaviour::Converse: return {Clip::StandTalk, "Chatting with a neighbour"};
        case Behaviour::Order: return {Clip::Order, "Talking to a shopkeeper"};
        case Behaviour::Browse: return {Clip::Browse, "Looking at a shop"};
        default: return {Clip::Walk, clock % 1440 >= p.current.end() - p.current.travel ? "Walking home" : "Walking"};
        }
    }
    int phase = (clock / 15 + id) % 4;
    switch (p.activity)
    {
    case Sleeping: return {Clip::Sleep, "Sleeping"};
    case Eating: return {Clip::Talk, "Eating"};
    case School: return phase ? ResidentAction{Clip::Read, "Reading in class"} : ResidentAction{Clip::Desk, "Schoolwork"};
    case Working: return phase ? ResidentAction{Clip::Desk, "Working"} : ResidentAction{Clip::Sit, "Taking a break"};
    case Shopping: return phase ? ResidentAction{Clip::Browse, "Shopping"} : ResidentAction{Clip::Order, "Ordering"};
    case Visiting: return {Clip::Talk, "Visiting"};
    default:
        if (p.age >= 5 && phase == 0)
            return {Clip::Read, "Reading at home"};
        return {Clip::Sit, "Relaxing at home"};
    }
}
} // namespace Dhaka
