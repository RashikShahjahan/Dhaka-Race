#include "Simulation.h"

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
    float stop = 0, limit = 1e6f, lateral = 0;
    Brake reason = Brake::None;
    std::pair<int, int> movement{};
    bool admitted = false;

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
    if (model == 21)
        return 1.8f + .1f * (id % 6);
    if (model == 36)
        return 3.7f + .1f * (id % 7);
    return 5.5f + .2f * (id % 11);
}

float requestedStop(const Bus& bus, const Population& population)
{
    float target = bus.sign > 0 ? bus.route.length() : 0;
    auto consider = [&](int stop)
    {
        float candidate = bus.route.cumulative[stop];
        if ((candidate - bus.distance) * bus.sign > .001f && (target - candidate) * bus.sign > 0)
            target = candidate;
    };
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

float congestion(const City& city, int id, int clock)
{
    if (city.districtByStreet.empty() || city.districtByStreet[id] < 0)
        return 1;
    return std::clamp(city.places[city.districtByStreet[id]].congestion(clock), 1.f, 4.f);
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
                        if (h <= 0 || h >= .02f)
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

const vector<int>& Transport::localRoutes(CorridorCache& cache, int span) const
{
    int x = int(std::floor(avatar.center.X / 16)), y = int(std::floor(avatar.center.Y / 16));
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

void Transport::syncTraffic()
{
    if (avatar.inside || avatar.room || avatar.zoom >= 10)
    {
        traffic.clear();
        refreshIn = 0;
        return;
    }
    float moved = (trafficOrigin - avatar.center).length();
    if (refreshIn > 0 && moved < 4)
        return;
    bool entering = moved > 32 || traffic.empty();
    trafficOrigin = avatar.center;
    refreshIn = 2;
    std::erase_if(traffic, [&](const Vehicle& v) { return (v.pos - avatar.center).length() > 55; });

    // Sample distant route traffic only on entry. Once promoted, a driver
    // retains its queue position even when outside the view frustum.
    if (traffic.size() >= 160)
        return;
    activeDrivers.assign(population.people.size() * 2, 0);
    for (const auto& v : traffic)
        activeDrivers[v.route] = 1;
    vector<std::pair<float, Vehicle>> arriving;
    for (int id : localRoutes(driverRoutes, 3))
    {
        if (activeDrivers[id])
            continue;
        const Route& route = population.corridorRoute(id);
        unsigned seed = (id + 1u) * 2654435761u;
        int model = seed % 5 < 2 ? 21 : seed % 4 == 0 ? 36 : 37 + (seed / 4) % 6;
        float cruise = freeSpeed(model, id);
        float phase = std::fmod((sim.clock % 1440 + sim.fraction) * cruise * 60 + seed % 4096, 2 * route.length());
        int sign = phase < route.length() ? 1 : -1;
        Vehicle v{id, model, sign, sign > 0 ? phase : 2 * route.length() - phase};
        v.pos = city.followStreet(route, v.distance, sign, TravelWay::Lane, v.dir);
        float range = (v.pos - avatar.center).length();
        if (range > 48 || (!entering && range < 32) || range < 1.15f)
            continue;
        v.driver.velocity = cruise * .55f * sim.weather.trafficFactor();
        arriving.emplace_back(range, v);
    }
    std::sort(arriving.begin(), arriving.end(), [](const auto& a, const auto& b)
              { return std::pair(a.first, a.second.route) < std::pair(b.first, b.second.route); });
    for (auto& [range, v] : arriving)
    {
        if (traffic.size() >= 160)
            break;
        bool blocked = false;
        for (const auto& other : traffic)
            if ((other.pos - v.pos).length() < 1.15f)
            {
                blocked = true;
                break;
            }
        for (const auto& service : buses)
        {
            V2 dir;
            if ((city.busPosition(service, dir) - v.pos).length() < 1.6f)
                blocked = true;
        }
        if (!blocked)
            traffic.push_back(v);
    }
}

bool Transport::launch()
{
    if (preview.nodes.empty() || preview.length() < 300 || buses.size() >= 6)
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
    budget.post(Account::Bus, pay);
    ++service.trips;
    service.sign = -service.sign;
    service.driver = {};
    service.driver.dwell = 6;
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
    syncRiders();
}

void Transport::trafficStep(float dt, float time, bool local)
{
    const float pace = sim.weather.trafficFactor();
    const float grip = 1 - .26f * sim.weather.wetness;
    const float headway = .85f + .65f * (1 - pace);
    vector<Agent> vehicles;
    vehicles.reserve(buses.size() + (local ? traffic.size() : 0));
    for (auto& b : buses)
    {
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
        const auto& route = a.route;
        const auto& arc = route.cumulative;
        int k = int(std::lower_bound(arc.begin() + 1, arc.end() - 1, a.distance) - arc.begin());
        a.street = streetId(city, route.nodes[k - 1], route.nodes[k]);
        const auto& s = city.streets[a.street];
        a.cruise = std::min(a.cruise, s.width < .45f ? 3.5f : s.width < .7f ? 5.f : 8.f);
        a.cruise /= congestion(city, a.street, sim.clock);
        float end = a.sign > 0 ? route.length() - a.distance : a.distance;
        a.restrictTo(end * Units, Brake::Stop);
        if (a.service)
        {
            if (driver.pickup < 0)
                driver.pickup = requestedStop(*a.service, population);
            a.restrictTo((driver.pickup - a.distance) * a.sign * Units, Brake::Stop);
        }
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
                a.cruise = std::min(a.cruise, 3.f);
            if (driver.junction == node)
                break;
            Signal phase = city.signalAt(node, approach, time);
            float braking = driver.velocity * driver.velocity * Units / (6 * grip);
            if (a.stop >= -.01f && (phase == Signal::Red || (phase == Signal::Amber && a.stop > braking)))
                a.restrictTo(a.stop, Brake::Signal);
            break;
        }
        a.cruise *= pace;
    }
    for (const auto& a : vehicles)
        if (a.driver.junction >= 0)
            junctionOwner[a.driver.junction] = int(&a - vehicles.data());
    for (auto& a : vehicles)
    {
        if (a.next < 0 || a.driver.junction == a.next || a.reason == Brake::Signal || a.stop > 1.3f)
            continue;
        int& owner = junctionOwner[a.next];
        auto priority = [&](const Agent& v)
        {
            return v.driver.waiting + city.streets[v.street].width * 2 - v.stop * 3;
        };
        if (owner < 0 || (vehicles[owner].driver.junction != a.next && priority(a) > priority(vehicles[owner])))
            owner = int(&a - vehicles.data());
    }

    size_t first = 0;
    for (auto* agent : ordered)
    {
        auto& a = *agent;
        if (a.next >= 0 && a.driver.junction != a.next && a.stop <= 1.3f && a.reason != Brake::Signal)
        {
            const Agent& owner = vehicles[junctionOwner[a.next]];
            // Cars in the same stream may follow at normal headway. A
            // different turn or crossing approach must wait for the tail.
            a.admitted = a.movement == (owner.driver.junction == a.next ? owner.driver.movement : owner.movement);
            if (!a.admitted)
                a.restrictTo(a.stop, Brake::Junction);
        }
        auto avoid = [&](V2 p, float radius)
        {
            V2 delta = p - a.pos;
            float along = delta.dot(a.dir);
            if (along >= 0 && std::abs(delta.dot(a.dir.side())) < a.halfWidth + radius)
                a.restrictTo(along - a.halfLength - radius - .12f, Brake::Pedestrian);
        };
        if (local)
        {
            if (avatar.tracked < 0 && avatar.bus < 0)
                avoid(avatar.center, .1f);
            for (const auto& [id, mind] : population.nearby)
                if (mind.task == Behaviour::Cross || mind.task == Behaviour::Walk ||
                    mind.task == Behaviour::SeekShelter || mind.task == Behaviour::LeaveShelter)
                    avoid(population.people[id].pos, .09f);
        }
        bool cycle = a.car && a.car->model == 21;
        const auto& s = city.streets[a.street];
        bool wide = !s.divided && s.width >= .94f && a.next < 0 && a.driver.junction < 0;
        // Rickshaws keep to the kerb. Cars can pass within their half
        // of a broad avenue, only with lateral and rear clearance.
        bool pass = false, occupied = false, alongside = false;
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
            if (alignment > .8f && a.street == b.street)
            {
                if (b.car && b.car->model == 21 && ahead >= 0 && ahead < 3)
                    pass = true;
                if (std::abs(ahead) < span + .45f)
                {
                    if (lateral > .05f)
                        occupied = true;
                    if (lateral < -.05f)
                        alongside = true;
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
            float following = b.driver.velocity + (gap / Units - a.driver.velocity * headway) * .65f;
            a.cruise = std::min(a.cruise, std::max(0.f, following));
        }
        if (cycle && (wide || (occupied && a.driver.shift < 0)))
            a.lateral = -.21f;
        else if (wide && pace > .77f && !a.service && pass && !occupied)
            a.lateral = .22f;
        else if (alongside && a.driver.shift > 0)
            a.lateral = a.driver.shift;
    }

    for (auto& a : vehicles)
    {
        Driver& driver = a.driver;
        if (driver.dwell > 0)
        {
            driver.dwell = std::max(0.f, driver.dwell - dt);
            driver.brake = Brake::Stop;
            continue;
        }
        float acceleration = (a.service ? 1.1f : 1.8f) * grip;
        float braking = (a.service ? 2.4f : 3.2f) * grip;
        float clearance = a.limit / Units;
        float safe = std::sqrt(2 * braking * clearance);
        float target = std::min(safe, a.cruise);
        float nextVelocity = std::clamp(target, driver.velocity - braking * dt, driver.velocity + acceleration * dt);
        float travel = std::min(clearance, (driver.velocity + nextVelocity) * .5f * dt);
        driver.velocity = travel >= clearance ? 0 : nextVelocity;
        driver.brake = safe <= a.cruise || driver.velocity < .1f ? a.reason
                       : pace < .88f ? Brake::Weather : Brake::None;
        driver.waiting = driver.velocity < .1f ? driver.waiting + dt : 0;
        if (a.admitted && a.stop <= travel * Units + .01f && travel > 0)
        {
            driver.junction = a.next;
            driver.movement = a.movement;
        }
        a.distance = std::clamp(a.distance + a.sign * travel, 0.f, a.route.length());
        if (a.service && driver.pickup > 0 && driver.pickup < a.route.length() &&
            std::abs(a.distance - driver.pickup) < .001f)
        {
            a.distance = driver.pickup;
            const auto& arc = a.route.cumulative;
            stopAt(*a.service, int(std::lower_bound(arc.begin(), arc.end(), a.distance) - arc.begin()));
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
            {
                a.sign *= -1;
                driver = {};
                driver.dwell = 2;
            }
        }
        if (a.car)
        {
            driver.shift += std::clamp(a.lateral - driver.shift, -.11f * dt, .11f * dt);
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
}

} // namespace Dhaka
