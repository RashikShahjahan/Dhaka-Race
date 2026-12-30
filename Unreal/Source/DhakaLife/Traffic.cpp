#include "Simulation.h"
#include "Transit.h"

namespace Dhaka
{
namespace
{
// Distances along a route are map metres. The renderer and all lateral tests
// use world units. Velocities are map metres per simulated second.
int streetId(const City& city, int a, int b)
{
    const auto& exits = city.graph[a];
    auto it = std::find(exits.begin(), exits.end(), b);
    return city.arms[a].at(it - exits.begin());
}

struct Agent
{
    const Route& route;
    float& distance;
    int& sign;
    Driver& driver;
    V2 pos, dir;
    float halfLength, halfWidth, cruise;
    Bus* service;
    Vehicle* car;
    Journey* hire = nullptr;
    int street = -1, next = -1;
    float stop = 0, limit = 1e6f, lateral = 0, depth = 0;
    Brake reason = Brake::None;
    std::pair<int, int> movement{};
    bool admitted = false;
    int turn = 0;
    float laneRoom = 0;
    bool bus() const { return service || car->bus(); }
    bool motorcycle() const { return car && car->model == TrafficMotorcycle; }
    bool cycle() const { return car && car->model == 21; }
    int identity() const { return service ? 100000 + route.nodes.front() : car->route; }
    bool waitingOutside() const
    {
        return next >= 0 && driver.junction != next && stop <= 1.3f && reason != Brake::Signal &&
               reason != Brake::BlockedExit;
    }

    void restrictTo(float gap, Brake cause)
    {
        if (gap < limit)
        {
            limit = std::max(0.f, gap);
            reason = cause;
        }
    }
};

float freeSpeed(int model, int id)
{
    if (model == TrafficMotorcycle)
        return 6.5f + .2f * (id % 8);
    if (model >= 30 && model <= 35)
        return 5.2f;
    if (model == 21)
        return 1.8f + .1f * (id % 6);
    if (model == 36)
        return 3.7f + .1f * (id % 7);
    return 5.5f + .2f * (id % 11);
}

float congestion(const City& city, int id, int clock)
{
    if (city.districtByStreet.empty() || city.districtByStreet[id] < 0)
        return 1;
    return std::clamp(city.places[city.districtByStreet[id]].congestion(clock), 1.f, 4.f);
}
// Pick a reproducible request point, skipping junction aprons, crossings
// and the approach to the terminus. A terminal target means no more requests.
float roadsidePickup(const City& city, const Agent& a, unsigned seed)
{
    const auto& arc = a.route.cumulative;
    float target = a.distance + a.sign * (95 + int(seed % 151));
    while (target > 70 && target < a.route.length() - 70)
    {
        bool clear = true;
        for (auto it = std::lower_bound(arc.begin(), arc.end(), target - 36);
             it != arc.end() && *it <= target + 36; ++it)
        {
            int node = a.route.nodes[it - arc.begin()];
            if (city.arms[node].size() >= 3 && std::abs(target - *it) * Units < city.junctionWidth[node] + 1.7f)
            {
                clear = false;
                break;
            }
        }
        if (clear)
        {
            int k = int(std::lower_bound(arc.begin() + 1, arc.end(), target) - arc.begin());
            int id = streetId(city, a.route.nodes[k-1], a.route.nodes[k]);
            int direction = city.edges[3*id] == a.route.nodes[k-1] ? a.sign : -a.sign;
            const auto& street = city.streets[id];
            if (!street.parkingWidth(direction))
                return target;
            // The sliding door is .22 ahead of the centre. Only skip
            // requests whose boarding path actually meets the parked row.
            V2 f;
            V2 door = city.followStreet(a.route, target, a.sign, TravelWay::Lane, f) + f * .22f;
            for (int j : {street.firstParked, street.firstParked + 1})
            {
                const auto& site = city.sites[j];
                if (std::abs((door - site.point).dot(street.along)) < .5f * site.d + .18f)
                    clear = false;
            }
            if (clear)
                return target;
        }
        target += a.sign * 12;
    }
    return a.sign > 0 ? a.route.length() : 0;
}

unsigned stopSeed(const Agent& a)
{
    return weatherSeed(a.identity() ^ int(a.distance * 4) ^ (a.sign * 7919));
}

// A pupil's scheduled dismissal supplies an ambient van on the same
// corridor. Keep the actual pupil's journey, fares and inventory independent.
constexpr float SchoolDwell = 32;
void collectPupils(Vehicle& van, float remaining)
{
    auto& d = van.driver;
    d.velocity = d.waiting = d.conflict = 0;
    d.pickup = -1;
    d.dwell = remaining;
    d.brake = Brake::Stop;
    d.braking = true;
    d.indicator = -1;
    van.riders = 2;
}

// Sample the approaching or waiting van only when promoting distant
// traffic. After that the normal queue, braking and signal rules take over.
void schoolVan(const City& city, const Citizen& pupil, float minute, Vehicle& v)
{
    const auto& visit = pupil.first;
    if (visit.purpose != School || pupil.primary.category != "School")
        return;
    float elapsed = 60 * (minute - (visit.end() - visit.travel));
    if (elapsed < -180 || elapsed >= SchoolDwell)
        return;
    const auto& road = pupil.primary;
    for (int k = int(road.nodes.size()) - 1; k > 0; --k)
    {
        int id = streetId(city, road.nodes[k-1], road.nodes[k]);
        const auto& s = city.streets[id];
        // Stay on a straight, unoccupied kerb within 80 m of the school.
        float stop = road.cumulative[k] - 2.f / Units;
        if (road.length() - stop > 80)
            break;
        if (s.length < 4 || s.divided || s.parkingSide || (city.edges[id*3+2] & 8))
            continue;
        float distance = stop + std::min(0.f, elapsed) * 3;
        if (distance <= 0)
            return;
        v = Vehicle{v.route, 39, 1, distance};
        v.driver.schoolRun = true;
        v.driver.pickup = stop;
        v.driver.velocity = 3;
        if (elapsed >= 0)
            collectPupils(v, SchoolDwell - elapsed);
        return;
    }
}

// Intermediate household stops are by request. Pick the nearest exit or
// matching queue in the direction of travel. The terminal is mandatory.
float requestedStop(const Bus& bus, const Population& population)
{
    float target = bus.sign > 0 ? bus.route.length() : 0;
    auto consider = [&](int stop)
    {
        float candidate = bus.route.cumulative[stop];
        if ((candidate - bus.distance) * bus.sign > .001f && (target - candidate) * bus.sign > 0)
            target = candidate;
    };
    if (bus.publicLine)
        for (int stop : bus.stops)
            consider(stop);
    for (int id : bus.passengers)
        consider(population.people[id].journey.exit);
    if (bus.riders < Bus::Capacity)
        for (int id : bus.waiting)
        {
            const auto& trip = population.people[id].journey;
            if ((trip.exit - trip.board) * bus.sign > 0)
                consider(trip.board);
        }
    return target;
}

// Ambient bus loads are anonymous. Household buses use the actual waiting
// list at stopAt(), so these exchanges never change the player's accounts.
void roadsidePause(Agent& a)
{
    auto& driver = a.driver;
    unsigned seed = stopSeed(a);
    int& load = a.car->riders;
    int off = std::min(load, int(seed % 5) + (load == Bus::Capacity));
    int on = std::min(Bus::Capacity - load + off, 1 + int((seed >> 8) % 6));
    load += on - off;
    driver.dwell = 3 + .85f * (on + off) + .5f * ((seed >> 16) % 7);
    driver.pickup = -1;
    driver.indicator = -1;
    driver.velocity = driver.waiting = driver.conflict = 0;
    driver.brake = Brake::Stop;
    driver.braking = true;
}

// An exit has to fit the whole vehicle beyond the box, even on a turn.
// A queue held here in turn blocks the previous intersection's exit.
bool exitBlocked(const City& city, const Agent& a, float nodeDistance, const vector<Agent*>& ordered)
{
    float beyond = city.junctionWidth[a.next] + .2f + a.halfLength;
    V2 dir;
    V2 point = city.followStreet(a.route, nodeDistance + a.sign * beyond / Units, a.sign, TravelWay::Lane, dir);
    auto start = std::lower_bound(ordered.begin(), ordered.end(), point.X - 2,
                                  [](const Agent* b, float x) { return b->pos.X < x; });
    for (auto it = start; it != ordered.end() && (*it)->pos.X < point.X + 2; ++it)
    {
        const auto& b = **it;
        if (&a == &b || b.driver.velocity > 1.5f || b.dir.dot(dir) < .65f)
            continue;
        V2 delta = b.pos - point;
        if (std::abs(delta.dot(dir.side())) < a.halfWidth + b.halfWidth + .025f &&
            std::abs(delta.dot(dir)) < a.halfLength + b.halfLength + .09f)
            return true;
    }
    return false;
}

struct Gap
{
    float lo, hi;
};

// Free lateral intervals are measured from the nominal lane centre. Subtract
// the space each neighbour needs, including our own width and a safety margin.
void exclude(vector<Gap>& gaps, float lo, float hi)
{
    for (size_t i = gaps.size(); i-- > 0;)
    {
        auto& g = gaps[i];
        if (lo >= g.hi || hi <= g.lo)
            continue;
        if (lo <= g.lo)
            g.lo = hi;
        else
        {
            float end = g.hi;
            g.hi = lo;
            if (hi < end)
                gaps.push_back({hi, end});
        }
    }
}

} // namespace

void City::prepareTraffic()
{
    // Classify major intersections by their widest approach. Opposing arms
    // share a phase, with a clearance interval before cross traffic starts.
    signalAxis.assign(nodes.size(), {});
    for (size_t i = 0; i < arms.size(); ++i)
    {
        if (arms[i].size() < 3 || junctionWidth[i] < .7f)
            continue;
        V2 axis{};
        int major = 0;
        for (int id : arms[i])
        {
            const auto& s = streets[id];
            major += s.width >= .49f;
            if (s.width == junctionWidth[i] && !axis.dot(axis))
                axis = s.along;
        }
        if (major >= 3)
            for (int id : arms[i])
                if (streets[id].width >= .49f && std::abs(axis.dot(streets[id].along)) < .7f)
                    signalAxis[i] = axis;
    }
    // Locate the full base on paving. A parallel carriageway or the
    // apron of a neighbouring junction can occupy the nominal kerb.
    for (int node = 0; node < int(nodes.size()); ++node)
    {
        if (signalAxis[node].dot(signalAxis[node]) == 0)
            continue;
        vector<SignalPost> proposed;
        for (int id : arms[node])
        {
            const Street& s = streets[id];
            int end = edges[id * 3] == node ? 0 : 1;
            V2 towards = s.along * (end ? 1 : -1);
            auto place = [&](float setback, int side, float offset)
            {
                // Short links can end before the stop line on divided roads.
                float t = std::min(1.f, setback / s.length);
                V2 widths = s.widths[end] + (s.widths[1 - end] - s.widths[end]) * t;
                float width = (end ? side : -side) < 0 ? widths.X : widths.Y;
                V2 p = nodes[node] * Units - towards * setback + towards.side() * (side * (width + offset));
                for (float x : {-.065f, .065f})
                    for (float y : {-.065f, .065f})
                    {
                        float h = streetHeight(p + towards * x + towards.side() * y);
                        if (h != PavingHeight)
                            return false;
                    }
                for (const auto& other : proposed)
                    if ((p - other.point).length() < .32f)
                        return false;
                const auto& posts = blocks.at({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))}).signals;
                for (const auto& other : posts)
                    if ((p - other.point).length() < .32f)
                        return false;
                proposed.push_back({node, p, towards});
                return true;
            };
            bool placed = false;
            for (float offset : {.115f, .52f, .86f, 1.24f, 1.62f})
            {
                for (float extra : {.52f, .82f, 1.16f, 1.55f})
                    if (place(s.setback[end] + extra, -1, offset) || place(s.setback[end] + extra, 1, offset))
                    {
                        placed = true;
                        break;
                    }
                if (placed)
                    break;
            }
            if (!placed)
                break;
        }
        // No invisible red lights. Fall back to yield rules if any approach
        // lacks space for a signal head on the pavement.
        if (proposed.size() != arms[node].size())
            signalAxis[node] = {};
        else
            for (const auto& post : proposed)
                blocks.at({int(std::floor(post.point.X / 16)), int(std::floor(post.point.Y / 16))}).signals.push_back(post);
    }
    districtByStreet.assign(streets.size(), -1);
    vector<int> districtIds;
    for (int i = 0; i < int(places.size()); ++i)
        if (places[i].kind == "district")
            districtIds.push_back(i);
    for (size_t i = 0; i < streets.size(); ++i)
    {
        V2 mid = (streets[i].start + streets[i].end) * (.5f / Units);
        float best = 1e30f;
        for (int j : districtIds)
        {
            V2 d = places[j].point - mid;
            if (d.dot(d) < best)
            {
                best = d.dot(d);
                districtByStreet[i] = j;
            }
        }
    }
}

Signal City::signalAt(int node, V2 approach, float time) const
{
    if (signalAxis.empty() || signalAxis[node].dot(signalAxis[node]) == 0)
        return Signal::Uncontrolled;
    float shift = std::abs(signalAxis[node].dot(approach)) >= .7f ? 0 : 20;
    float phase = std::fmod(time + (node * 17) % 40 + shift, 40.f);
    return phase < 15 ? Signal::Green : phase < 18 ? Signal::Amber : Signal::Red;
}

const vector<int>& Transport::localRoutes(V2 centre, CorridorCache& cache, int span) const
{
    int x = int(std::floor(centre.X / 16)), y = int(std::floor(centre.Y / 16));
    if (cache.span == span && cache.x == x && cache.y == y)
        return cache.routes;
    cache.x = x;
    cache.y = y;
    cache.span = span;
    auto& ids = cache.routes;
    ids.clear();
    for (int i = x - span; i <= x + span; ++i)
        for (int j = y - span; j <= y + span; ++j)
        {
            auto it = city.blocks.find({i, j});
            if (it == city.blocks.end())
                continue;
            const auto& routes = it->second.corridors;
            ids.insert(ids.end(), routes.begin(), routes.end());
        }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

bool Transport::nearPlayer(V2 point, float radius) const
{
    for (const auto& [key, actor] : players)
        if (actor->outdoors() && (point - actor->origin()).length() <= radius)
            return true;
    return false;
}

void Transport::syncTraffic()
{
    bool refresh = refreshIn <= 0;
    bool active = false;
    for (const auto& [key, actor] : players)
        if (actor->outdoors())
        {
            active = true;
            if ((actor->trafficOrigin - actor->origin()).length() >= 4)
                refresh = true;
        }
    if (!active)
    {
        traffic.clear();
        refreshIn = 0;
        return;
    }
    if (!refresh)
        return;
    std::erase_if(traffic, [&](const Vehicle& v) { return !nearPlayer(v.pos, 55); });
    refreshIn = 2;
    bool empty = traffic.empty();
    for (auto& [key, actor] : players)
        if (actor->outdoors())
        {
            bool entering = empty || (actor->trafficOrigin - actor->origin()).length() > 32;
            actor->trafficOrigin = actor->origin();
            promoteTraffic(*actor, entering);
        }
}

void Transport::promoteTraffic(PlayerState& actor, bool entering)
{
    V2 centre = actor.origin();
    size_t count = std::count_if(traffic.begin(), traffic.end(), [&](const Vehicle& v)
                                { return (v.pos - centre).length() <= 55; });
    // Sample distant route traffic only on entry. Once promoted, a driver
    // retains its queue position even when outside the view frustum.
    if (count >= 160)
        return;
    activeDrivers.assign(population.people.size() * 2, 0);
    for (const auto& v : traffic)
        activeDrivers[v.route] = 1;
    vector<std::pair<float, Vehicle>> arriving;
    for (int id : localRoutes(centre, actor.driverRoutes, 3))
    {
        if (activeDrivers[id])
            continue;
        const Route& route = population.corridorRoute(id);
        unsigned seed = (id + 1u) * 2654435761u;
        unsigned kind = weatherSeed(id) % 100;
        int model = kind < 31 ? 21 : kind < 50 ? TrafficMotorcycle : kind < 63 ? 36 :
                    kind < 68 && route.length() >= 400 ? 30 + id % 6 : 37 + (seed / 4) % 6;
        float cruise = freeSpeed(model, id);
        float phase = std::fmod((sim.clock % 1440 + sim.fraction) * cruise * 60 + seed % 4096, 2 * route.length());
        int sign = phase < route.length() ? 1 : -1;
        Vehicle v{id, model, sign, sign > 0 ? phase : 2 * route.length() - phase};
        v.driver.velocity = cruise * .55f;
        if (id % 2 == 0)
            schoolVan(city, population.people[id / 2], sim.clock % 1440 + sim.fraction, v);
        v.pos = city.followStreet(route, v.distance, v.sign, TravelWay::Lane, v.dir);
        if (v.bus())
            v.riders = 6 + seed % 30;
        float range = (v.pos - centre).length();
        if (range > 48 || (!entering && range < 32) || range < 1.15f)
            continue;
        v.driver.velocity *= sim.weather.trafficFactor();
        arriving.emplace_back(range, v);
    }
    std::sort(arriving.begin(), arriving.end(), [](const auto& a, const auto& b)
              { return std::pair(a.first, a.second.route) < std::pair(b.first, b.second.route); });
    for (auto& [range, v] : arriving)
    {
        if (count >= 160)
            break;
        bool blocked = false;
        for (const auto& other : traffic)
            if ((other.pos - v.pos).length() < (v.bus() || other.bus() ? 1.8f : 1.15f))
            {
                blocked = true;
                break;
            }
        for (const auto& service : buses)
        {
            V2 dir;
            if ((city.busPosition(service, dir) - v.pos).length() < 1.8f)
                blocked = true;
        }
        for (const auto& [id, cycle] : hired)
            if ((cycle.pos - v.pos).length() < (v.bus() ? 1.4f : 1.1f))
                blocked = true;
        for (const auto& [key, other] : players)
            if (other->sedan.model && (other->sedan.pos - v.pos).length() < (v.bus() ? 1.4f : 1.1f))
                blocked = true;
        if (!blocked)
        {
            traffic.push_back(v);
            ++count;
        }
    }
}

bool PlayerState::launch()
{
    auto& buses = world.transport.buses;
    auto& budget = household.budget;
    if (preview.nodes.empty() || preview.length() < 300 || ownedLines() >= 6)
        return false;
    for (const auto& service : buses)
    {
        const auto& stops = service.route.nodes;
        if (std::minmax(stops.front(), stops.back()) == std::minmax(preview.nodes.front(), preview.nodes.back()))
        {
            notices.news = "These stops already have a service";
            return false;
        }
    }
    int fee = launchFee();
    if (fee > budget.available())
    {
        notices.news = "Not enough unreserved money";
        return false;
    }
    budget.post(Account::Routes, -fee);
    line = int(buses.size());
    buses.push_back({std::move(preview)});
    buses.back().owner = actorId;
    buses.back().indexStops(city);
    buses.back().driver.dwell = 6;
    preview = {};
    avatar.planning = false;
    firstStop = -1;
    notices.news = "Service launched";
    notices.sound("chime");
    return true;
}

void Transport::arrive(Bus& service)
{
    double metres = double(service.riders) * service.route.length() + service.riderOffset;
    service.milliTaka += Economy::payoutMilliTaka(service.receipts, metres);
    service.receipts = 0;
    int pay = service.milliTaka / 1000;
    service.milliTaka %= 1000;
    service.earnings += pay;
    if (auto owner = players.find(service.owner); !service.publicLine && owner != players.end())
        owner->second->household.budget.post(Account::Bus, pay);
    ++service.trips;
    service.sign = -service.sign;
    service.driver = {};
    service.driver.dwell = service.publicLine ? 60 : 6;
    service.distance = service.sign > 0 ? 0 : service.route.length();
    stopAt(service, service.sign > 0 ? 0 : int(service.route.nodes.size()) - 1);
    service.riderOffset = 0;
}

void Transport::advanceTraffic(float duration, bool local)
{
    moveRickshaws(duration, local);
    if (local)
        refreshIn -= duration;
    if (buses.empty() && hired.empty() && (!local || traffic.empty()))
        return;
    // Bound displacement even at 40x speed. A short final step keeps the
    // camera, schedules and signal clock on the same simulation instant.
    int steps = std::max(1, int(std::ceil(duration * 4)));
    float dt = duration / steps;
    float now = (sim.clock % 1440 + sim.fraction) * 60;
    for (int i = 0; i < steps; ++i)
        trafficStep(dt, now + i * dt, local);
    for (auto& bus : buses)
        if (bus.express)
            scheduleExpress(bus, (double(sim.clock) + sim.fraction) * 60 + duration);
    syncRiders();
}

void Transport::trafficStep(float dt, float time, bool local)
{
    const auto events = city.events(sim);
    const float pace = sim.weather.trafficFactor();
    const float grip = 1 - .26f * sim.weather.wetness;
    const float headway = .85f + .65f * (1 - pace);
    vector<Agent> vehicles;
    vehicles.reserve(buses.size() + (local ? traffic.size() : 0));
    for (auto& b : buses)
    {
        if (b.express)
            continue;
        V2 dir;
        auto pos = city.busPosition(b, dir);
        vehicles.push_back({b.route, b.distance, b.sign, b.driver, pos, dir, .844f, .303f, 5.2f, &b, nullptr});
    }
    if (local)
        for (auto& v : traffic)
        {
            V3 size = city.meshes.at(v.model).size * (v.scale() * .5f);
            vehicles.push_back({population.corridorRoute(v.route), v.distance, v.sign, v.driver, v.pos, v.dir,
                                size.Z, size.X, freeSpeed(v.model, v.route), nullptr, &v});
        }

    if (local)
        for (auto& [id, v] : hired)
        {
            auto& j = population.people[id].journey;
            if (j.leg == JourneyStage::Rickshaw && j.distance < j.path().length())
                vehicles.push_back({j.path(), v.distance, v.sign, v.driver, v.pos, v.dir,
                                    .29f, .14f, freeSpeed(21, id), nullptr, &v, &j});
        }

    // Use one snapshot for all following and merge decisions. Sort along X
    // so the narrow phase only sees traffic within braking range.
    vector<Agent*> ordered;
    ordered.reserve(vehicles.size());
    for (auto& v : vehicles)
        ordered.push_back(&v);
    std::sort(ordered.begin(), ordered.end(), [](const Agent* a, const Agent* b)
              { return a->pos.X < b->pos.X; });

    // Choose one movement per junction. A driver already in the box keeps
    // priority through a phase change until its rear clears the junction.
    // Owners are indices into this step's snapshot. Clear only nodes
    // approached this step, then grant occupied boxes first in driver order.
    junctionOwner.resize(city.nodes.size(), -1);
    for (auto& a : vehicles)
    {
        auto& driver = a.driver;
        if (driver.aggression < 0)
        {
            unsigned seed = weatherSeed(a.identity() + 131);
            driver.aggression = (seed & 255) / 255.f;
            driver.patience = 2.f + ((seed >> 8) & 255) * .04f;
        }
        const auto& route = a.route;
        const auto& arc = route.cumulative;
        int k = int(std::lower_bound(arc.begin() + 1, arc.end() - 1, a.distance) - arc.begin());
        a.street = streetId(city, route.nodes[k - 1], route.nodes[k]);
        const auto& s = city.streets[a.street];
        // Left-hand lanes occupy one half of the actual kerb-to-kerb width.
        int direction = route.nodes[k - 1] == city.edges[3*a.street] ? a.sign : -a.sign;
        float lane = .25f * std::min(s.widths[0].X + s.widths[0].Y, s.widths[1].X + s.widths[1].Y);
        a.laneRoom = std::max(0.f, lane - .5f * s.parkingWidth(direction) - a.halfWidth - .015f);
        a.cruise *= .92f + .16f * driver.aggression;
        a.cruise = std::min(a.cruise, s.width < .45f ? 3.5f : s.width < .7f ? 5.f : 8.f);
        a.cruise /= congestion(city, a.street, sim.clock) * city.crowdDelay(a.street, events);
        float end = a.sign > 0 ? route.length() - a.distance : a.distance;
        a.restrictTo(end * Units, Brake::Stop);
        if (a.bus())
        {
            if (driver.pickup < 0)
                driver.pickup = a.service ? requestedStop(*a.service, population) : roadsidePickup(city, a, stopSeed(a));
        }
        if (driver.pickup >= 0)
            a.restrictTo((driver.pickup - a.distance) * a.sign * Units, Brake::Stop);
        if (driver.junction >= 0)
        {
            int node = driver.junction;
            V2 exit = a.pos - city.nodes[node] * Units;
            if (exit.dot(a.dir) > city.junctionWidth[node] + a.halfLength + .2f || exit.length() > 4)
                driver.junction = -1;
        }
        // Look through short shape segments to the actual intersection.
        for (int j = a.sign > 0 ? k : k - 1; j > 0 && j + 1 < int(arc.size()); j += a.sign)
        {
            float gap = std::abs(arc[j] - a.distance) * Units;
            if (gap > 4)
                break;
            int node = route.nodes[j];
            if (city.arms[node].size() < 3)
                continue;
            a.next = node;
            junctionOwner[node] = -1;
            a.movement = {route.nodes[j - a.sign], route.nodes[j + a.sign]};
            a.stop = gap - city.junctionWidth[node] - .56f - a.halfLength;
            V2 approach = (city.nodes[node] - city.nodes[route.nodes[j - a.sign]]).unit();
            V2 departure = (city.nodes[route.nodes[j + a.sign]] - city.nodes[node]).unit();
            if (approach.dot(departure) < .8f)
            {
                a.cruise = std::min(a.cruise, 3.f);
                a.turn = approach.side().dot(departure) < 0 ? -1 : 1;
            }
            if (driver.junction == node)
                break;
            Signal phase = city.signalAt(node, approach, time);
            float braking = driver.velocity * driver.velocity * Units / (6 * grip);
            if (a.stop >= -.01f && (phase == Signal::Red || (phase == Signal::Amber && a.stop > braking)))
                a.restrictTo(a.stop, Brake::Signal);
            else if (a.stop >= -.01f && a.stop <= 1.3f && exitBlocked(city, a, arc[j], ordered))
                a.restrictTo(a.stop, Brake::BlockedExit);
            break;
        }
        a.depth = s.waterDepth(a.pos, sim.weather);
        a.cruise *= pace * (1 - std::min(.65f, .035f * a.depth));
    }
    for (const auto& a : vehicles)
        if (a.driver.junction >= 0)
            junctionOwner[a.driver.junction] = int(&a - vehicles.data());
    for (auto& a : vehicles)
    {
        if (!a.waitingOutside())
            continue;
        int& owner = junctionOwner[a.next];
        auto priority = [&](const Agent& v)
        {
            return v.driver.waiting + city.streets[v.street].width * 2 - v.stop * 3 + v.driver.aggression * .35f;
        };
        if (owner < 0 || (vehicles[owner].driver.junction != a.next && priority(a) > priority(vehicles[owner])))
            owner = int(&a - vehicles.data());
    }

    // Every driver sees the same pedestrian positions in this substep.
    // Gather once in resident order so ties keep the same brake reason.
    vector<V2> pedestrians;
    if (local && !vehicles.empty())
    {
        pedestrians.reserve(population.nearby.size());
        for (const auto& [id, mind] : population.nearby)
            if (mind.task == Behaviour::Cross || mind.task == Behaviour::Walk ||
                mind.task == Behaviour::SeekShelter || mind.task == Behaviour::LeaveShelter)
                pedestrians.push_back(population.people[id].pos);
    }
    vector<Gap> gaps;
    size_t first = 0;
    for (auto* agent : ordered)
    {
        auto& a = *agent;
        if (a.waitingOutside())
        {
            const Agent& owner = vehicles[junctionOwner[a.next]];
            // Cars in the same stream may follow at normal headway. A
            // different turn or crossing approach must wait for the tail.
            a.admitted = a.movement == (owner.driver.junction == a.next ? owner.driver.movement : owner.movement);
            // On a link shorter than the two junction aprons, opposite
            // streams can each own one box while already past the next
            // stop line. After a full signal cycle of standstill let straight
            // traffic clear the link in its own lane if each is waiting
            // for the other's box. Keep normal yield rules before the line.
            if (!a.admitted && a.stop < -.01f && !a.turn && a.driver.junction >= 0 &&
                owner.next == a.driver.junction && owner.stop < -.01f && owner.driver.brake == Brake::Junction &&
                a.driver.brake == Brake::Junction && a.dir.dot(owner.dir) < -.8f &&
                a.driver.waiting >= 40 && owner.driver.waiting >= 40 &&
                owner.driver.junction == a.next && owner.driver.movement.second == a.driver.junction &&
                a.driver.movement.second == a.next)
                a.admitted = true;
            if (!a.admitted)
                a.restrictTo(a.stop, Brake::Junction);
        }
        const auto& s = city.streets[a.street];
        bool open = a.driver.junction < 0 && (a.next < 0 || a.stop > .45f);
        bool wide = !s.divided && s.width >= .94f && a.next < 0 && open;
        bool filter = open && (a.motorcycle() || a.cycle()) && pace > .77f && a.laneRoom > .1f;
        float shift = a.driver.shift;
        float low = -a.laneRoom, high = a.laneRoom;
        bool pass = false, slow = false;
        gaps.clear();
        if (filter)
            gaps.push_back({low, high});
        // Limit lateral *travel* as well as the destination. Never cut
        // through a vehicle or pedestrian already beside us.
        auto beside = [&](float lateral, float clearance)
        {
            if (lateral > 0)
                high = std::min(high, shift + std::max(0.f, lateral - clearance));
            else
                low = std::max(low, shift + std::min(0.f, lateral + clearance));
        };
        auto avoid = [&](V2 p, float radius)
        {
            V2 delta = p - a.pos;
            float along = delta.dot(a.dir), lateral = delta.dot(a.dir.side());
            if (std::abs(along) < a.halfLength + radius + .4f)
                beside(lateral, a.halfWidth + radius + .03f);
            if (along >= 0 && std::abs(lateral) < a.halfWidth + radius + .03f)
                a.restrictTo(along - a.halfLength - radius - .12f, Brake::Pedestrian);
        };
        // The vehicle remains an obstacle after parking, including for
        // public services that keep running while the owner is indoors.
        for (const auto& [key, actor] : players)
        {
            const auto& sedan = actor->sedan;
            if (sedan.model)
            {
                V2 delta = sedan.pos - a.pos;
                float parallel = std::abs(sedan.dir.dot(a.dir)), across = std::abs(sedan.dir.dot(a.dir.side()));
                float span = a.halfLength + .39f * parallel + .175f * across;
                float clearance = a.halfWidth + .175f * parallel + .39f * across + .03f;
                float along = delta.dot(a.dir), lateral = delta.dot(a.dir.side());
                if (std::abs(along) < span + .4f)
                    beside(lateral, clearance);
                if (along >= 0 && std::abs(lateral) < clearance)
                    a.restrictTo(along - span - .10f, Brake::Queue);
            }
            if (local && actor->outdoors() && !actor->avatar.ride && !actor->avatar.driving &&
                actor->avatar.riding < 0 && (!actor->offlineView ||
                (actor->avatar.tracked < 0 && actor->avatar.bus < 0)))
                avoid(actor->origin(), .1f);
        }
        for (V2 point : pedestrians)
            avoid(point, .09f);
        while (first < vehicles.size() && ordered[first]->pos.X < a.pos.X - 4)
            ++first;
        for (size_t j = first; j < vehicles.size() && ordered[j]->pos.X <= a.pos.X + 4; ++j)
        {
            const auto& b = *ordered[j];
            if (&b == &a)
                continue;
            V2 delta = b.pos - a.pos;
            float ahead = delta.dot(a.dir), lateral = delta.dot(a.dir.side());
            float span = a.halfLength + b.halfLength;
            float clearance = a.halfWidth + b.halfWidth + .025f;
            float alignment = a.dir.dot(b.dir);
            if (std::abs(ahead) < span + .36f && std::abs(lateral) > .001f)
                beside(lateral, clearance + .005f);
            if (alignment > .8f && a.street == b.street)
            {
                if (b.cycle() && ahead >= 0 && ahead < 3)
                    pass = true;
                if (filter && ahead >= -span - .25f && ahead < span + 1.25f)
                {
                    float margin = clearance + .005f + .025f * (1 - a.driver.aggression);
                    exclude(gaps, shift + lateral - margin, shift + lateral + margin);
                    if (ahead > 0 && b.driver.velocity < (a.motorcycle() ? 2.8f : 1.f))
                        slow = true;
                }
            }
            if (std::abs(lateral) >= clearance || ahead < 0)
                continue;
            if (alignment < -.6f)
                continue; // opposing lanes are independent on narrow links
            if (alignment < .6f)
            {
                // The admitted vehicle must be able to clear waiting traffic.
                if (a.driver.junction >= 0 || a.admitted)
                    continue;
                if (b.driver.junction < 0 && b.next == a.next)
                    continue;
            }
            if (ahead < .001f && &b > &a)
                continue;
            float gap = ahead - span - .075f;
            a.restrictTo(gap, Brake::Queue);
            float interval = headway * (1.3f - .6f * a.driver.aggression);
            float following = b.driver.velocity + (gap / Units - a.driver.velocity * interval) * .65f;
            a.cruise = std::min(a.cruise, std::max(0.f, following));
        }
        if (a.cycle() && wide)
            a.lateral = -.21f;
        else if (wide && pace > .77f && !a.bus() && !a.motorcycle() && pass)
            a.lateral = .22f;
        if (filter && slow)
        {
            float best = 1e6f;
            for (auto g : gaps)
            {
                g.lo = std::max(g.lo, low);
                g.hi = std::min(g.hi, high);
                if (g.lo > g.hi)
                    continue;
                float centre = (g.lo + g.hi) * .5f;
                float cost = std::abs(centre - shift) + (a.cycle() ? .55f * centre : 0);
                if (cost < best)
                {
                    best = cost;
                    a.lateral = centre;
                }
            }
            if (best < 1e6f)
                a.cruise = std::min(a.cruise, a.motorcycle() ? 2.7f + a.driver.aggression : 1.65f);
            else
                a.lateral = shift;
        }
        a.lateral = low <= high ? std::clamp(a.lateral, low, high) : shift;
    }

    vector<Agent*> turnarounds;
    const float settle = 1 - std::exp(-dt * 5.f);
    for (auto& a : vehicles)
    {
        Driver& driver = a.driver;
        if (driver.dwell > 0)
        {
            driver.acceleration *= 1 - settle;
            driver.dwell = std::max(0.f, driver.dwell - dt);
            driver.brake = Brake::Stop;
            driver.braking = true;
            driver.indicator = a.bus() || driver.schoolRun ? (driver.dwell < 1.5f ? 1 : -1) : 0;
            continue;
        }
        float acceleration = (a.bus() ? 1.1f : a.motorcycle() ? 2.5f : 1.8f) * grip *
                             (.8f + .4f * driver.aggression);
        float braking = (a.bus() ? 2.4f : 3.2f) * grip;
        float clearance = a.limit / Units;
        float safe = std::sqrt(2 * braking * clearance);
        float target = std::min(safe, a.cruise);
        float nextVelocity = std::clamp(target, driver.velocity - braking * dt, driver.velocity + acceleration * dt);
        float travel = std::min(clearance, (driver.velocity + nextVelocity) * .5f * dt);
        float before = driver.velocity;
        driver.velocity = travel >= clearance ? 0 : nextVelocity;
        float load = std::clamp((driver.velocity - before) / std::max(.001f, dt), -braking, acceleration);
        driver.acceleration += (load - driver.acceleration) * settle;
        driver.rolling = std::fmod(driver.rolling + travel * Units, 10000.f);
        driver.braking = driver.velocity < before - .001f || driver.velocity < .1f;
        if (a.turn || driver.junction < 0)
            driver.indicator = a.turn;
        if (!a.turn && std::abs(a.lateral - driver.shift) > .035f)
            driver.indicator = a.lateral > driver.shift ? 1 : -1;
        if ((a.bus() || (driver.schoolRun && driver.pickup > 0)) && a.reason == Brake::Stop && clearance < 26)
            driver.indicator = -1;
        driver.brake = safe <= a.cruise || driver.velocity < .1f ? a.reason
                       : pace < .88f || a.depth > 3 ? Brake::Weather : Brake::None;
        driver.waiting = driver.velocity < .1f ? driver.waiting + dt : 0;
        // Only a close obstruction counts. A normal red light, boarding or
        // yielding to another approach never requests a horn.
        bool blocked = a.reason == Brake::Queue || a.reason == Brake::BlockedExit || a.reason == Brake::Pedestrian;
        bool urgent = before > 2 && clearance < before * .6f && driver.braking;
        driver.conflict = !blocked || clearance > 6 || (!urgent && driver.velocity > .6f) ? 0 :
                          urgent ? driver.patience : driver.conflict + dt;
        if (a.admitted && a.stop <= travel * Units + .01f && travel > 0)
        {
            driver.junction = a.next;
            driver.movement = a.movement;
        }
        a.distance = std::clamp(a.distance + a.sign * travel, 0.f, a.route.length());
        if (driver.pickup > 0 && driver.pickup < a.route.length() &&
            std::abs(a.distance - driver.pickup) < .001f)
        {
            if (a.service)
            {
                a.distance = driver.pickup;
                const auto& arc = a.route.cumulative;
                stopAt(*a.service, int(std::lower_bound(arc.begin(), arc.end(), a.distance) - arc.begin()));
            }
            else if (driver.schoolRun)
                collectPupils(*a.car, SchoolDwell);
            else
                roadsidePause(a);
        }
        if ((a.sign > 0 ? a.route.length() - a.distance : a.distance) < .0001f)
        {
            if (a.hire)
            {
                a.hire->distance = a.route.length();
                continue;
            }
            if (a.service)
                arrive(*a.service);
            else
                turnarounds.push_back(&a);
        }
        if (a.car)
        {
            float step = dt * (a.motorcycle() ? .18f : .11f);
            driver.shift += std::clamp(a.lateral - driver.shift, -step, step);
            auto& v = *a.car;
            v.pos = city.followStreet(a.route, a.distance, a.sign, TravelWay::Lane, v.dir);
            v.pos = v.pos + v.dir.side() * driver.shift;
            if (a.hire)
            {
                a.hire->distance = a.sign > 0 ? a.distance : a.route.length() - a.distance;
                a.hire->shift = driver.shift;
            }
        }
    }
    // Across a median the return lane can have its own queue.
    // Check the final poses, including any return lanes already claimed
    // this step. A blocked driver waits at the terminus and retries.
    for (Agent* a : turnarounds)
    {
        V2 dir;
        V2 pos = city.followStreet(a->route, a->distance, -a->sign, TravelWay::Lane, dir);
        auto overlaps = [&](V2 point, V2 axis, float length, float width)
        {
            V2 delta = point - pos;
            float parallel = std::abs(dir.dot(axis)), across = std::abs(dir.side().dot(axis));
            return std::abs(delta.dot(dir)) < a->halfLength + parallel * length + across * width + .075f &&
                   std::abs(delta.dot(dir.side())) < a->halfWidth + parallel * width + across * length + .025f;
        };
        bool paired = city.streets[a->street].carriagewayDirection() != 0;
        bool occupied = paired && std::any_of(vehicles.begin(), vehicles.end(), [&](const Agent& b)
        {
            if (&b == a)
                return false;
            if (b.car)
                return overlaps(b.car->pos, b.car->dir, b.halfLength, b.halfWidth);
            V2 axis;
            V2 point = city.busPosition(*b.service, axis);
            return overlaps(point, axis, b.halfLength, b.halfWidth);
        });
        for (const auto& [key, actor] : players)
        {
            const auto& car = actor->sedan;
            if (car.model && overlaps(car.pos, car.dir, .39f, .175f))
                occupied = true;
        }
        if (occupied)
            continue;
        a->sign *= -1;
        a->car->pos = pos;
        a->car->dir = dir;
        bool returning = a->driver.schoolRun && a->sign < 0;
        if (a->driver.schoolRun && !returning)
            a->car->riders = 0;
        a->driver = {};
        a->driver.schoolRun = returning;
        a->driver.dwell = 2;
    }
}

} // namespace Dhaka

namespace Dhaka
{
// The limited-stop service runs to a timetable even outside the active
// traffic radius. Keep its phase on the city clock across empty days and
// restarts. Every intermediate halt uses the ordinary resident queue.
void Transport::scheduleExpress(Bus& b, double seconds)
{
    constexpr int pause = 12;
    const int trip = int(seconds / Transit::LegSeconds);
    const float elapsed = float(seconds - double(trip) * Transit::LegSeconds);
    if (trip != b.trips)
    {
        arrive(b);
        b.trips = trip;
    }
    const float length = b.route.length();
    const float speed = length / (Transit::LegSeconds - Transit::TerminalSeconds - pause * (int(b.stops.size()) - 2));
    float running = elapsed - Transit::TerminalSeconds;
    float dwell = std::max(0.f, -running);
    for (int i = 1; i + 1 < int(b.stops.size()); ++i)
    {
        int stop = b.stops[b.sign > 0 ? i : b.stops.size() - 1 - i];
        float at = b.route.cumulative[stop];
        float arrival = (b.sign > 0 ? at : length - at) / speed;
        if (running < arrival)
            break;
        if ((at - b.distance) * b.sign > .001f)
            stopAt(b, stop);
        running -= pause;
        if (running < arrival)
        {
            dwell = arrival - running;
            running = arrival;
            break;
        }
    }
    float progress = std::clamp(running * speed, 0.f, length);
    b.distance = b.sign > 0 ? progress : length - progress;
    b.driver.dwell = dwell;
    b.driver.velocity = dwell ? 0 : speed;
    b.driver.rolling = progress * Units;
    b.driver.braking = dwell > 0;
}
}
