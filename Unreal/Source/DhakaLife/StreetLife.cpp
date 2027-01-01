#include "Life.h"
#include "Monsoon.h"
#include "RoadEdges.h"
#include "Palette.h"
#include "Pavement.h"

namespace Dhaka
{
namespace
{
using Group = StreetGroup;

// Draw colours independently of the mesh. Schoolmates share a uniform,
// colleagues share piping, and friends pick up each other's accents.
struct OutfitColours { int cloth, trim; };
OutfitColours groupColours(Group::Kind kind, unsigned seed, int member)
{
    using namespace Palette;
    constexpr OutfitColours uniform[] = {
        {0xeaf4ff, Indigo}, {0xbadffa, River}, {Mint, Bottle}, {Cream, Plum}};
    constexpr OutfitColours office[][2] = {
        {{Cream, River}, {Sky, River}}, {{Mint, Bottle}, {Cream, Bottle}},
        {{Sky, Ink}, {Lilac, Ink}}, {{Peach, Plum}, {Cream, Plum}}};
    constexpr OutfitColours friends[][2] = {
        {{Peacock, Mango}, {Mango, Bottle}}, {{Rose, Mint}, {Mint, Plum}},
        {{Indigo, Peach}, {Papaya, Indigo}}, {{Coral, Cream}, {Cream, Hibiscus}},
        {{Jade, Butter}, {Butter, Bottle}}, {{Plum, Sky}, {Sky, Plum}},
        {{River, Butter}, {Saffron, River}}, {{Lagoon, Blush}, {Hibiscus, Lagoon}}};
    const unsigned dye = seed >> 12;
    if (kind == Group::Pupils)
        return uniform[dye % std::size(uniform)];
    if (kind == Group::Office)
        return office[dye % std::size(office)][member];
    if (kind == Group::Guard)
        return {0xb9ac7b, Ink};
    return friends[dye % std::size(friends)][member ^ int(seed >> 31)];
}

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

void EasternHomes::Pass::fit(const City& city)
{
    lots.clear();
    if (!homes && !plots) return;
    vector<Area> areas;
    for (const auto& place : city.places) areas.push_back(area(place.name));
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const auto& s = city.sites[j];
        bool stall = s.model == 19;
        bool palm = plots && s.model == 18;
        if (!stall && !palm && (s.model > 16 || j >= int(city.buildings.size()))) continue;
        auto gate = city.apartmentGates.find(j);
        bool apartment = s.model == 6 || (s.model >= 11 && s.model <= 13);
        bool frame = !stall && !palm && city.buildings[j].course == BuildingPlan::Construction;
        if (!palm && !stall && !frame && !apartment && s.model != 7 && gate == city.apartmentGates.end()) continue;
        if (city.localStops.count(j) || city.shopHouses.count(j)) continue;
        const auto district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        const Area use = areas[district];
        if (use == Area::Outside || (use == Area::Study && !study)) continue;
        Detail d;
        if (palm && use != Area::Open && use != Area::Study) continue;
        if (homes && !palm && !stall && !frame)
        {
            const auto plan = city.buildings[j];
            if (plan.minaret()) continue;
            if ((use == Area::Open || use == Area::Study) && s.model == 7 &&
                gate == city.apartmentGates.end() && plan.course < BuildingPlan::Construction)
                d.gate = laneGate(city, s);
            d.vent = d.gate || (gate != city.apartmentGates.end() && use == Area::Settled &&
                                !RoadEdges::approach(s, gate->second).id && s.treeSeed() % 3);
            // Work above the first occupied row, below the first setback.
            // Keep all original shop signs, canopies and activity sockets.
            bool garden = plan.course >= BuildingPlan::Planted || plan.course / 4 == 5;
            if (plan.floors >= 2 && (gate != city.apartmentGates.end() || d.gate ||
                (apartment && (garden || plan.course / 4 == 1 || plan.course / 4 == 3))))
            {
                unsigned seed = s.treeSeed();
                d.screen = seed % 3 != 0 && use != Area::Laundry;
                d.cloth = use != Area::Screens && (seed & 16) && (gate == city.apartmentGates.end() || !(seed & 4));
            }
        }
        if (palm)
        {
            // Only colonise a break wide enough for several clumps on
            // bare land. A street tree keeps its single original verge.
            V2 axis = forward(float(s.treeSeed()%360));
            for (V2 offset : {V2{.57f,0}, {1.10f,.15f}, {.79f,-.56f}, {1.55f,-.37f},
                              {-.63f,.12f}, {-1.06f,-.31f}, {-.38f,-.56f}})
            {
                V2 p = s.point + axis*offset.X + axis.side()*offset.Y;
                if (bare(city, p)) d.weeds.push_back(p);
            }
            if (d.weeds.size() < 4) continue;
        }
        if (plots && (use == Area::Open || use == Area::Study) && (stall || frame))
        {
            // A small stall or exposed slab at an actual break in the row.
            // Grow back into the plot, never along the customer's edge.
            V2 f = forward(s.yaw);
            for (float side : {-1.f, 1.f})
                for (float offset : {.36f, .91f, 1.46f})
                {
                    V2 p = s.point + f.side() * (side * (.5f*s.w + offset)) + f * (.18f*s.d);
                    if (bare(city, p)) d.weeds.push_back(p);
                }
            d.cover = stall && !d.weeds.empty();
        }
        if (d.vent || d.screen || d.cloth || !d.weeds.empty()) lots.emplace(j, std::move(d));
    }
}

void Scene::fitStreetLife()
{
    eastern.fit(city);
    historic.fit(city);
    northwest.fit(city);
    western.fit(city);
    central.fit(city);
    lakeside.fit(city);
    southeast.fit(city);
    northern.fit(city);
    river.fit(city);
    outer.fit(city);
    streetGroups.clear();
    stopGroups.clear();
    stopRoute.clear();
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

// The solo line is created after the city is loaded. Cache its bays only
// for this route. An express uses different platforms and a separate clock.
void Scene::fitStops()
{
    auto line = std::find_if(transport.buses.begin(), transport.buses.end(),
                             [](const Bus& b) { return b.publicLine && !b.express; });
    if (line == transport.buses.end())
    {
        stopRoute.clear();
        stopGroups.clear();
        return;
    }
    if (stopRoute == line->route.nodes)
        return;
    stopRoute = line->route.nodes;
    stopGroups.clear();
    for (int stop : line->stops)
        for (int step : {1, -1})
        {
            if (!stopGroups.empty() && stopGroups.back().source == stopRoute[stop])
                break;
            if (size_t(stop + step) >= stopRoute.size())
                continue;
            int node = stopRoute[stop];
            const auto& links = city.graph[node];
            auto link = std::find(links.begin(), links.end(), stopRoute[stop + step]);
            if (link == links.end())
                continue;
            int edge = city.arms[node][link - links.begin()];
            const auto& road = city.streets[edge];
            if (road.parkingSide || (city.edges[3 * edge + 2] & 8))
                continue;
            int end = city.edges[3 * edge] != node;
            for (int direction : {1, -1})
            {
                if (road.divided && road.carriagewayDirection() != direction * (end ? -1 : 1))
                    continue;
                V2 f = road.along * (end ? -1 : 1);
                // Left kerb on approach or departure. Leave the full bus length around
                // the stop, both junction aprons and the walking strip open.
                float start = std::max(1.31f, road.setback[end] + .62f);
                for (float t = start; t <= 2.9f && t + .62f < road.length - road.setback[1-end]; t += .15f)
                {
                    V2 widths = road.widths[end] + (road.widths[1-end] - road.widths[end]) * (t / road.length);
                    float width = (end != (direction < 0)) ? widths.Y : widths.X;
                    V2 kerb = city.nodes[node] * Units + f * t - f.side() * (direction * width);
                    V2 centre = kerb - f.side() * (.116f * direction);
                    V2 lane = kerb - f.side() * (WalkingOffset * direction);
                    if (!fits(city, centre, f, .216f, .72f) || !fits(city, lane, f, .17f, .86f) ||
                        !clearPad(city, {centre, f.yaw(), .216f, .42f, .72f, Bicycle}))
                        continue;
                    // Paving samples can miss a post or a projecting corner.
                    V2 a = lane - f * .4f, b = lane + f * .4f;
                    if ((transport.walk(a, b - a) - b).length() > .002f ||
                        (transport.walk(b, a - b) - a).length() > .002f)
                        continue;
                    stopGroups.push_back({Group::Waiting, centre, f * direction, node});
                    break;
                }
                if (!stopGroups.empty() && stopGroups.back().source == node) break;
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
    case Group::Waiting:
        return (t >= 410 && t < 610) || (t >= 945 && t < 1150);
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
    const auto& group = streetGroup(index);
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
        // Keep the centre, speed and turn times of the fitted walk. Let
        // one companion draw ahead and fall back within the same strip.
        float speed = office ? .32f : pupils ? .24f : .18f;
        float leg = 2.f / speed;
        float t = std::fmod(beat, 2 * (leg + .9f));
        bool back = t >= leg + .9f;
        if (back)
            t -= leg + .9f;
        V2 dir = f * (back ? -1 : 1);
        V2 mid = p + dir * (std::min(t, leg) * speed - 1);
        const float width = .104f + .005f * ((seed >> 5) % 8);
        const float stagger = .035f + .013f * ((seed >> 9) % 8);
        const float drift = .035f * std::sin(1.7f * beat) * std::sin(180 * Rad * std::min(t / leg, 1.f));
        const float lead = (rainy ? .19f : office ? .15f : stagger) + drift;
        V2 gap = side * width + f * (seed & 8 ? lead : -lead);
        spot[0] = mid - gap;
        spot[1] = mid + gap;
        facing[0] = facing[1] = dir;
        clip = t < leg ? Clip::Walk : Clip::Idle;
    }
    else if (kind == Group::Waiting)
    {
        // Watch the approach from two different angles. Keep the pair
        // apart in rain, within the same reserved strip.
        const float gap = rainy ? .253f : .164f + .009f * (seed % 6);
        spot[0] = p - f * gap;
        spot[1] = p + f * gap;
        facing[0] = (side - f * .62f).unit();
        facing[1] = (side - f * 1.8f).unit();
    }
    else if (kind == Group::Guard)
    {
        V2 toPlayer = avatar.center - p;
        if (toPlayer.length() < 1.5f && toPlayer.dot(f) > 0)
            clip = Clip::Wave;
        else if (std::fmod(beat, 7.f + (seed >> 8) % 6) < 2)
            clip = Clip::CheckRoad;
    }
    else
    {
        // Leave the tea counter's central approach open. Both friends
        // stay within the original .53-wide bay beside the handoff.
        float gap = kind == Group::Cricket ? .86f : .137f + .006f * ((seed >> 5) % 8);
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
    constexpr int youth[] = {2, 5, 10, 13, 14, 19, 22, 25};
    constexpr int grown[] = {8, 15, 18, 21, 26, 33, 40, 49};
    float delivery = std::fmod(beat, 4.f);
    auto pulse = [](float t) { return .5f + .5f * std::cos(std::min(1.f, std::abs(t)) * 180 * Rad); };
    V3 releasePoint{}, contact{}, hold{};
    for (int i = 0; i < count; ++i)
    {
        int variant = (seed + i * (1 + ((seed >> 20) % 7))) % 8;
        int outfit = grown[variant], prop = 0;
        const auto colours = groupColours(kind, seed, i);
        float scale = streetActorScale(group.source + i);
        Performance act;
        if (pupils || kind == Group::Cricket)
        {
            scale = .148f + .004f * (variant % 4);
            outfit = youth[variant];
        }
        if (pupils)
            prop = Satchel;
        if (office)
            prop = Lanyard;
        if (kind == Group::Guard)
        {
            outfit = 19;
            prop = GuardCap;
            if (clip == Clip::Wave)
                act.lookAt = avatar.center - p;
        }
        if (kind == Group::Adda || (walking && !office && !rainy))
            act = {spot[1 - i] - spot[i], index, bool(i)};
        if (kind == Group::Waiting)
        {
            // Stagger glances along the incoming lane. Keep the same feet,
            // umbrella spacing and stop clock throughout the wait.
            float scan = pulse((std::fmod(beat + i * 3.5f, 7.f) - 2.f) / 1.6f);
            act.lookAt = facing[i] * (1 - scan) - f * scan;
        }
        ActorKey key{Role::StreetLife, 2 * index + i};
        V3 feet = at(spot[i], PavingHeight + .004f), size{scale, scale, scale};
        auto& body = actor(key, outfit, feet, facing[i].yaw() + 180, scale, clip, -1, act);
        if (!pupils && kind != Group::Cricket)
            body.castAge = 21 + weatherSeed(key.second) % 52;
        body.Cloth = rgb(colours.cloth);
        body.Trim = rgb(colours.trim);
        auto& state = animations.at(key);
        if (prop)
            draw(prop, feet, state.yaw, size).actorKey = key;
        if ((walking || kind == Group::Waiting) && rainy)
        {
            if (kind == Group::Waiting && city.underAwning(spot[i]))
                Monsoon::shelterPose(state, key.second, seconds, sim.weather.rain);
            else
            {
                state.carry = Carry::Umbrella;
                draw(903 + variant % 4, feet).actorKey = key;
            }
        }
        if (kind == Group::Adda)
        {
            // Sip during a listening turn, leaving the free hand to
            // answer. Skip alternate rounds so the cups aren't a metronome.
            const float turn = std::fmod(seconds + (index % 79) * .1f, 9.6f);
            const float lift = 1.f + .08f * ((seed >> (i * 4)) % 6) + (i ? 0.f : 2.4f);
            const float sip = pulse((turn - lift) / (.76f + .05f * (variant % 5)));
            state.reach = 1;
            state.hand = {.22f - .16f * sip, 1.04f + .29f * sip, -.32f + .10f * sip};
            state.acting.gesture *= 1 - sip;
            state.acting.lean += .07f * sip;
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
