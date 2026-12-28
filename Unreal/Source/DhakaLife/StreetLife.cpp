#include "Life.h"
#include "Palette.h"
#include "Pavement.h"

namespace Dhaka
{
namespace
{
using Group = StreetGroup;

// Keep a complete strip free for a pair or a game, including the ends
// where companions turn. A pad is a query only, never a collision site.
bool fits(const City& city, V2 p, V2 dir, float width, float length)
{
    int steps = int(std::ceil(length / .12f));
    for (int j = 0; j <= steps; ++j)
        for (float side : {0.f, -.5f, .5f})
            if (city.streetHeight(p + dir * (length * (float(j) / steps - .5f)) + dir.side() * (width * side)) !=
                PavingHeight)
                return false;
    return clearPad(city, {p, dir.yaw(), width, .4f, length, DrainCovers});
}
} // namespace

void Scene::fitStreetLife()
{
    streetGroups.clear();
    groupsByBlock.clear();
    auto add = [&](Group::Kind kind, V2 centre, V2 along, int source)
    {
        auto& ids = groupsByBlock[{int(std::floor(centre.X / 16)), int(std::floor(centre.Y / 16))}];
        ids.push_back(int(streetGroups.size()));
        streetGroups.push_back({kind, centre, along, source});
    };
    // A school route ends at the closest junction. Look for a clear strip
    // along an approach to that same junction.
    auto pavement = [&](Group::Kind kind, int street, int source, int towards = -1)
    {
        const auto& road = city.streets[street];
        bool play = kind == Group::Cricket;
        float span = play ? 2.28f : 2.65f;
        float lo = road.setback[0] + .22f + span * .5f;
        float hi = road.length - road.setback[1] - .22f - span * .5f;
        if (hi < lo || road.divided || (city.edges[3 * street + 2] & 8))
            return false;
        bool reverse = city.edges[3 * street] == towards;
        float t = towards < 0 ? (lo + hi) * .5f : reverse ? lo : hi;
        V2 widths = road.widths[0] + (road.widths[1] - road.widths[0]) * (t / road.length);
        for (float sign : {1.f, -1.f})
        {
            float offset = (sign > 0 ? widths.Y : widths.X) + (play ? .46f : .33f);
            V2 p = road.start + road.along * t + road.along.side() * (sign * offset);
            if (fits(city, p, road.along, play ? .38f : .46f, span))
            {
                add(kind, p, road.along * (reverse ? -1 : 1), source);
                return true;
            }
        }
        return false;
    };
    std::unordered_set<int> schools;
    for (int i = 0; i < int(population.people.size()); ++i)
    {
        const auto& pupil = population.people[i];
        const auto& route = pupil.primary;
        if (pupil.role != 1 || route.category != "School")
            continue;
        int node = route.nodes.back();
        if (!schools.insert(node).second)
            continue;
        for (int street : city.arms[node])
            if (pavement(Group::Pupils, street, i, node))
                break;
    }
    for (int i = 0; i < int(city.streets.size()); ++i)
    {
        int district = city.districtByStreet[i];
        if (district < 0)
            continue;
        const auto& road = city.streets[i];
        const auto& area = city.places[district];
        unsigned seed = weatherSeed(i);
        bool avenue = area.style == "office" || area.style == "gulshan";
        bool lake = city.neighbourhoods[district].edge == LakeRail;
        bool lane = !avenue && !lake && road.width <= .49f && !road.parkingSide && area.style != "mill";
        if (avenue && seed % 7 == 0)
            pavement(Group::Office, i, i);
        if (lane && seed % 31 == 0)
            pavement(Group::Cricket, i, i);
        if (seed % (lake ? 3 : 27) == 1 && (lake || lane || area.style == "dhanmondi" || area.style == "gulshan"))
            pavement(Group::Stroll, i, i);
    }
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const Site& site = city.sites[j];
        bool gate = site.model >= 11 && site.model <= 13 && site.treeSeed() % 4 == 0 &&
                    city.buildings[j].course != BuildingPlan::Construction;
        if (!gate && !city.localStops.count(j))
            continue;
        V2 f = forward(site.yaw), side = f.side();
        V2 front = site.point - f * (site.d * .5f);
        if (gate)
        {
            for (float s : {1.f, -1.f})
            {
                V2 p = front + side * (.23f * s * site.w) - f * .19f;
                if (fits(city, p, f, .18f, .18f))
                {
                    add(Group::Guard, p, f * -1, j);
                    break;
                }
            }
        }
        if (!city.localStops.count(j))
            continue;
        for (const auto& stop : city.localStops.at(j))
        {
            if (!stop.tea)
                continue;
            for (float s : {-1.f, 1.f})
            {
                V2 p = stop.handoff + side * (.68f * s);
                if (fits(city, p, side, .2f, .53f))
                {
                    add(Group::Adda, p, side, j);
                    break;
                }
            }
            break;
        }
    }
}

bool Scene::groupActive(const StreetGroup& group) const
{
    int t = sim.clock % 1440;
    auto day = sim.today();
    bool workday = sim.clock / 1440 % 7 < 5 && !day.holiday;
    switch (group.kind)
    {
    case Group::Pupils:
    {
        const auto& visit = population.people[group.source].first;
        if (!workday || visit.purpose != School)
            return false;
        int bell = visit.end() - visit.travel;
        return (t >= 435 && t < 510) || (t >= bell - 5 && t < bell + 25);
    }
    case Group::Office:
        return workday && ((t >= 510 && t < 585) || (t >= 990 && t < 1080));
    case Group::Guard:
        return t >= 360 && t < 1320;
    case Group::Adda:
        if (const auto* stop = actions.game.shops.busyStop(group.source, sim))
            return stop->tea && (t < 600 || t >= streetProfile(city.places[stop->district]).afternoonTea);
        return false;
    case Group::Cricket:
        return t >= (workday ? 945 : 870) && t < day.sunset - 10 && sim.weather.rain < .12f &&
               sim.weather.puddles < .4f && !day.pause.live(t);
    case Group::Stroll:
        return t >= day.sunset - 45 && t < day.sunset + 105 && sim.weather.rain < .4f && !day.pause.live(t);
    }
    return false;
}

void Scene::drawGroup(int index, vector<V2>& occupied, vector<PavementObstacle>& obstacles, size_t limit)
{
    const auto& group = streetGroups[index];
    const auto kind = group.kind;
    const int count = kind == Group::Guard ? 1 : 2;
    if (occupied.size() + count > limit)
        return;
    V2 p = group.centre, f = group.along, side = f.side();
    const unsigned seed = weatherSeed(group.source);
    float beat = seconds + float(seed % 67);
    bool pupils = kind == Group::Pupils, office = kind == Group::Office;
    bool walking = pupils || office || kind == Group::Stroll;
    bool rainy = sim.weather.rain >= .17f;
    V2 spot[2]{p, p}, facing[2]{f, f};
    Clip clip = Clip::Idle;
    if (walking)
    {
        // Both people share a stride speed but have independent foot phases.
        // Pause to look around before taking the return leg.
        float speed = office ? .32f : pupils ? .24f : .18f;
        float leg = 2.f / speed;
        float t = std::fmod(beat, 2 * (leg + .9f));
        bool back = t >= leg + .9f;
        if (back)
            t -= leg + .9f;
        V2 dir = f * (back ? -1 : 1);
        V2 mid = p + dir * (std::min(t, leg) * speed - 1);
        V2 gap = side * .117f + f * (rainy || office ? .18f : .036f);
        spot[0] = mid - gap;
        spot[1] = mid + gap;
        facing[0] = facing[1] = dir;
        clip = t < leg ? Clip::Walk : Clip::Idle;
    }
    else if (kind == Group::Guard)
    {
        V2 toPlayer = avatar.center - p;
        if (toPlayer.length() < 1.5f && toPlayer.dot(f) > 0)
            clip = Clip::Wave;
        else if (std::fmod(beat, 9.f) < 2)
            clip = Clip::CheckRoad;
    }
    else
    {
        float gap = kind == Group::Cricket ? .86f : .155f;
        spot[0] = p - f * gap;
        spot[1] = p + f * gap;
        facing[1] = f * -1;
        if (kind == Group::Adda)
            clip = Clip::StandTalk;
    }
    // Reserve the pair as a unit. Give the player, named travellers and
    // the original shop handoff priority, even during a delivery.
    for (int i = 0; i < count; ++i)
    {
        if ((spot[i] - avatar.center).length() < .24f)
            return;
        for (const auto& o : obstacles)
        {
            V2 delta = spot[i] - o.point;
            if (std::abs(delta.dot(o.axis)) < o.depth + .086f &&
                std::abs(delta.dot(o.axis.side())) < o.width + .086f)
                return;
        }
    }
    if (kind == Group::Cricket)
    {
        for (const auto& o : obstacles)
        {
            V2 delta = o.point - p;
            if (std::abs(delta.dot(f)) < 1.12f + o.depth && std::abs(delta.dot(side)) < .12f + o.width)
                return;
        }
        obstacles.push_back({p, f, .11f, 1.12f});
    }
    constexpr int fabric[] = {Palette::Coral,  Palette::Jade,  Palette::Rose, Palette::Lagoon,
                              Palette::Indigo, Palette::Mango, Palette::Plum, Palette::Peacock};
    constexpr int youth[] = {2, 5, 10, 13, 14, 19, 22, 25};
    constexpr int grown[] = {8, 15, 18, 21, 26, 33, 40, 49};
    float delivery = std::fmod(beat, 4.f);
    auto pulse = [](float t) { return .5f + .5f * std::cos(std::min(1.f, std::abs(t)) * 180 * Rad); };
    V3 releasePoint{}, contact{}, hold{};
    for (int i = 0; i < count; ++i)
    {
        int variant = (seed + i * 3) % 8;
        int outfit = grown[variant], cloth = fabric[variant], trim = Palette::Butter, prop = 0;
        float scale = streetActorScale(group.source + i);
        Performance act;
        if (pupils || kind == Group::Cricket)
        {
            scale = .148f + .004f * (variant % 4);
            outfit = youth[variant];
        }
        if (pupils)
        {
            cloth = seed % 2 ? 0xeaf4ff : 0xbadffa;
            trim = Palette::Indigo;
            prop = Satchel;
        }
        if (office)
        {
            cloth = i ? Palette::Sky : Palette::Cream;
            trim = Palette::River;
            prop = Lanyard;
        }
        if (kind == Group::Guard)
        {
            outfit = 19;
            cloth = 0xb9ac7b;
            trim = Palette::Ink;
            prop = GuardCap;
            if (clip == Clip::Wave)
                act.lookAt = avatar.center - p;
        }
        if (kind == Group::Adda || (walking && !office && !rainy))
            act = {spot[1 - i] - spot[i], index, bool(i)};
        ActorKey key{Role::StreetLife, 2 * index + i};
        V3 feet = at(spot[i], PavingHeight + .004f), size{scale, scale, scale};
        auto& body = actor(key, outfit, feet, facing[i].yaw() + 180, scale, clip, -1, act);
        body.Cloth = rgb(cloth);
        body.Trim = rgb(trim);
        auto& state = animations.at(key);
        if (prop)
            draw(prop, feet, state.yaw, size).actorKey = key;
        if (walking && rainy)
        {
            state.carry = Carry::Umbrella;
            draw(903 + variant % 4, feet).actorKey = key;
        }
        if (kind == Group::Adda)
        {
            float sip = pulse((std::fmod(beat + 3 * i, 6.f) - 3) / 1.15f);
            state.reach = 1;
            state.hand = {.22f - .16f * sip, 1.04f + .29f * sip, -.32f + .10f * sip};
            state.speech *= 1 - sip;
            draw(TeaGlass, feet, state.yaw, size).actorKey = key;
        }
        if (kind == Group::Cricket)
        {
            state.reach = 1;
            if (!i)
            {
                // Underarm toss. The ball leaves on the forward swing.
                float toss = pulse((delivery - .65f) / .55f) + pulse((delivery - 2.91f) / .55f);
                state.hand = {.25f, .82f + .27f * toss, .13f - .56f * toss};
                V3 palm = feet + at(f * .08f - side * .25f) * scale;
                hold = palm + at(f * (-state.hand.Z), state.hand.Y) * scale;
                releasePoint = palm + at(f * .43f, 1.09f) * scale;
            }
            else
            {
                auto stroke = [&](float time) { return pulse((time - 1.84f) / .44f); };
                float swing = stroke(delivery);
                state.hand = {.22f, .85f + .22f * swing, -.17f - .25f * swing};
                state.lean = .09f * swing;
                auto& bat = draw(CricketBat, feet, state.yaw, size);
                bat.actorKey = key;
                float angle = -1.04f + 2.42f * swing;
                bat.Y = V3{0, scale * std::cos(angle), 0} + at(f * (scale * std::sin(angle)));
                bat.Z = at(f * (scale * std::cos(angle)), -scale * std::sin(angle));
                // Meet the middle of the blade, 52 cm below its grip.
                float hit = stroke(1.69f), tilt = -1.04f + 2.42f * hit;
                contact = feet + at(side * .22f - f * (.23f + .25f * hit + .52f * std::sin(tilt)),
                                    .85f + .22f * hit - .52f * std::cos(tilt)) *
                                     scale;
                draw(Stumps, at(spot[i] + f * .166f, PavingHeight), f.yaw(), size);
            }
        }
        occupied.push_back(spot[i]);
        obstacles.push_back({spot[i], f, .08f, .08f});
    }
    if (kind == Group::Cricket)
    {
        // One bounce on the way in, then a lofted return to the bowler.
        float t = std::clamp((delivery - .65f) / 1.04f, 0.f, 1.f);
        float out = std::clamp((delivery - 1.69f) / 1.22f, 0.f, 1.f);
        V3 ball = hold;
        if (delivery >= .65f && delivery <= 2.91f)
        {
            ball = releasePoint + (contact - releasePoint) * (t - out);
            constexpr float floor = PavingHeight + .009f;
            if (t < .72f)
                ball.Y = releasePoint.Y - (releasePoint.Y - floor) * t * t / (.72f * .72f);
            else if (t < 1)
            {
                float bounce = (t - .72f) / .28f;
                ball.Y = floor + (contact.Y - floor) * bounce + .025f * bounce * (1 - bounce);
            }
            else
                ball.Y += 1.33f * out * (1 - out);
        }
        draw(TennisBall, ball, 0, {.17f, .17f, .17f});
    }
}
} // namespace Dhaka
