#include "Simulation.h"
#include <queue>

namespace Dhaka
{
// A multi-source street search finds the nearest reachable stop, including
// around canals and divided roads. Run once per new or restored service.
void Bus::indexStops(const City& city)
{
    stops = {0};
    for (int k = 1; k + 1 < int(route.nodes.size()); ++k)
        if (route.cumulative[k] - route.cumulative[stops.back()] >= 400 &&
            route.length() - route.cumulative[k] >= 250 && city.graph[route.nodes[k]].size() == 2)
            stops.push_back(k);
    stops.push_back(int(route.nodes.size()) - 1);
    catchment.clear();
    using Entry = std::pair<float, int>;
    std::priority_queue<Entry, vector<Entry>, std::greater<Entry>> todo;
    for (int k : stops)
    {
        int n = route.nodes[k];
        catchment[n] = {k, 0};
        todo.emplace(0, n);
    }
    while (!todo.empty())
    {
        auto [metresFromStop, node] = todo.top();
        todo.pop();
        auto link = catchment.at(node);
        if (metresFromStop > link.metres)
            continue;
        for (int next : city.graph[node])
        {
            float cost = metresFromStop + (city.nodes[node] - city.nodes[next]).length();
            if (cost > 1000 || (catchment.count(next) && cost >= catchment.at(next).metres))
                continue;
            catchment[next] = {link.stop, cost};
            todo.emplace(cost, next);
        }
    }
}

namespace
{
using Stage = JourneyStage;

int walkTime(const Citizen& p, float metres, const Weather& weather)
{
    return 1 + int(std::ceil(metres * (1 + .14f * weather.rain + .10f * weather.fog) / (75 * p.walkingPace())));
}

void connect(const City& city, Journey& j, int from, int to)
{
    j.origin = from;
    j.connection = city.path(from, to);
    if (from == to)
    {
        j.connection.nodes = {from};
        j.connection.measure(city.nodes);
    }
}

void alternative(const Transport& network, Citizen& p, int node)
{
    auto& j = p.journey;
    j.line = -1;
    j.since = network.sim.clock;
    if (node >= 0)
        connect(network.city, j, node, j.goal());
    float metres = j.path().length();
    j.duration = walkTime(p, metres, network.sim.weather);
    j.leg = Stage::Walk;
    j.result.mode = TravelMode::Foot;
    const auto& previous = p.commute[p.journeyIndex()];
    const auto& weather = network.sim.weather;
    if (int(weatherSeed(p.family ^ j.departed) % 4) >= weather.rideOptions())
        return;
    int base = weather.rickshawFare(metres);
    int seed = int(weatherSeed(p.family ^ j.departed) % 5);
    j.quote = base + 5 * seed;
    j.offer = std::min(p.life.wallet, base - 5 * (p.life.personality == Temperament::Reserved ? 2 : 1));
    float ride = 2 + metres / 125 + base * .055f;
    if (previous.mode == TravelMode::Rickshaw && previous.day >= 0)
        ride += std::clamp(previous.late * .6f - 3, -3.f, 22.f);
    if (metres >= 850 && p.life.wallet >= base * .65f && ride < j.duration * 1.25f)
        j.leg = Stage::Bargain;
}

void depart(Transport& network, Citizen& p, Visit visit, bool returning)
{
    auto& j = p.journey;
    j = {};
    j.visit = visit;
    j.returning = returning;
    j.departed = network.sim.clock;
    alternative(network, p, -1);
    int from = returning ? visit.route->nodes.back() : visit.route->nodes.front();
    const auto& previous = p.commute[p.journeyIndex()];
    float best = j.duration * 1.25f;
    if (j.leg == Stage::Bargain)
        best = std::min(best, 2 + visit.route->length() / 125 + j.quote * .09f +
                              (previous.mode == TravelMode::Rickshaw ? previous.late * .6f : 0));
    for (int i = 0; i < int(network.buses.size()); ++i)
    {
        const Bus& b = network.buses[i];
        auto a = b.catchment.find(from), z = b.catchment.find(j.goal());
        if (a == b.catchment.end() || z == b.catchment.end() || a->second.stop == z->second.stop)
            continue;
        float start = b.route.cumulative[a->second.stop], end = b.route.cumulative[z->second.stop];
        int fare = Economy::busFare(std::abs(end - start));
        if (fare > p.life.wallet)
            continue;
        float walk = (a->second.metres + z->second.metres) / (75 * p.walkingPace());
        // Unfold the two directions into one circuit to estimate how
        // far away the next bus will be when this resident reaches the stop.
        float loop = 2 * b.route.length();
        float position = b.sign > 0 ? b.distance : loop - b.distance;
        float pickup = start < end ? start : loop - start;
        float access = a->second.metres / (75 * p.walkingPace());
        float gap = pickup - position - access * 180;
        float wait = (gap - loop * std::floor(gap / loop)) / 180;
        float score = walk + std::abs(end - start) / 245 + 1 + .45f * wait + fare * .06f;
        if (std::minmax(previous.first, previous.last) == std::minmax(b.route.nodes.front(), b.route.nodes.back()))
        {
            // A late run is a poor bet for this deadline even if its
            // nominal speed looks good. An on-time line earns a small bias.
            if (previous.missed || previous.late > 5)
                score = std::max(score + 12, previous.minutes + previous.wait * .5f + 4);
            else
                score -= 3;
        }
        if (score >= best)
            continue;
        best = score;
        j.line = i;
        j.board = a->second.stop;
        j.exit = z->second.stop;
    }
    if (j.line < 0)
        return;
    const Bus& b = network.buses[j.line];
    j.result.first = b.route.nodes.front();
    j.result.last = b.route.nodes.back();
    j.leg = Stage::Approach;
    connect(network.city, j, from, b.route.nodes[j.board]);
    j.duration = walkTime(p, j.path().length(), network.sim.weather);
}

void finishLeg(Citizen& p, int now)
{
    auto& j = p.journey;
    auto& record = j.result;
    record.minutes = now - j.departed;
    record.late = std::max(0, now - j.due());
    record.day = now / 1440;
    p.commute[p.journeyIndex()] = record;
    if (record.late)
        p.life.feel(-2, std::min(12, 1 + record.late / 3));
    else if (record.mode == TravelMode::Bus)
        p.life.feel(2, -3);
    j.connection = {};
    j.origin = -1;
    j.since = now;
    j.leg = j.returning ? Stage::None : Stage::AtVenue;
}
} // namespace

void Transport::commuteMinute(bool initialise)
{
    const int now = sim.clock, t = now % 1440;
    cycles.clear();
    for (int id = 0; id < int(population.people.size()); ++id)
    {
        auto& p = population.people[id];
        auto& j = p.journey;
        // A delayed worker cannot be in two places at once. Cancel a
        // conflicting outing for both the adult and any children in tow.
        if (p.second.route && t == p.second.start &&
            (j.leg != Stage::None || (p.companion >= 0 && population.people[p.companion].missedOuting)))
        {
            p.missedOuting = true;
            p.second = {};
        }
        if (j.leg == Stage::None)
        {
            auto v = p.previous.contains(t) ? p.previous : p.second.contains(t) ? p.second : p.first;
            if ((v.start != t && !(initialise && v.contains(t))) || !p.choosesTransport(v))
                continue;
            v.start += now - t;
            if (now >= v.start + v.travel && now < v.end() - v.travel)
            {
                j = {};
                j.visit = v;
                j.leg = Stage::AtVenue;
                j.since = now;
            }
            else
                depart(*this, p, v, now >= v.end() - v.travel);
            continue;
        }
        int elapsed = now - j.since;
        switch (j.leg)
        {
        case Stage::Approach:
            if (elapsed >= j.duration)
            {
                j.leg = Stage::Queue;
                j.since = now;
                buses[j.line].waiting.push_back(id);
                buses[j.line].driver.pickup = -1;
            }
            break;
        case Stage::Queue:
            if (elapsed >= std::clamp(j.due() - j.since - 7, 14 + id % 9, 32))
            {
                auto& b = buses[j.line];
                std::erase(b.waiting, id);
                b.driver.pickup = -1;
                j.result.missed = true;
                j.result.wait = elapsed;
                alternative(*this, p, b.route.nodes[j.board]);
            }
            break;
        case Stage::Bargain:
        {
            // The driver can concede a little. The passenger can raise their
            // initial bid once, never beyond cash in hand.
            int floor = j.quote - 15;
            int agreed = std::max(floor, j.offer);
            if (agreed <= j.offer + 10 && agreed <= p.life.wallet)
            {
                p.life.wallet -= agreed;
                j.result.fare = agreed;
                j.result.mode = TravelMode::Rickshaw;
                j.leg = Stage::Rickshaw;
                cycles.push_back(id);
            }
            else
                j.leg = Stage::Walk;
            j.since = now;
            break;
        }
        case Stage::Rickshaw:
            if (j.distance < j.path().length())
            {
                cycles.push_back(id);
                break;
            }
            j.leg = Stage::LastWalk;
            j.duration = 1;
            j.since = now;
            connect(city, j, j.goal(), j.goal());
            break;
        case Stage::Walk:
        case Stage::LastWalk:
            if (elapsed >= j.duration)
                finishLeg(p, now);
            break;
        case Stage::AtVenue:
            if (now >= j.visit.end() - j.visit.travel)
                depart(*this, p, j.visit, true);
            break;
        default: break;
        }
    }
    for (auto& b : buses)
        if (b.driver.dwell > 0 && !b.waiting.empty())
            for (int stop : b.stops)
                if (b.distance == b.route.cumulative[stop])
                    stopAt(b, stop);
    syncRiders();
}

void Transport::moveRickshaws(float seconds, bool local)
{
    const auto events = city.events(sim);
    // Only nearby drivers need the fine-grained queue and signal model.
    // Promotion preserves the paid journey's distance in either direction.
    std::erase_if(hired, [&](const auto& pair)
    {
        const auto& p = population.people[pair.first];
        return !local || p.journey.leg != Stage::Rickshaw || !nearPlayer(p.pos, 36);
    });
    for (int id : cycles)
    {
        auto& j = population.people[id].journey;
        const Route& road = j.path();
        float along = j.direction() > 0 ? j.distance : road.length() - j.distance;
        if (local && (hired.count(id) || nearPlayer(population.people[id].pos, 30)))
        {
            auto [entry, added] = hired.try_emplace(id);
            if (added)
            {
                auto& v = entry->second;
                v = Vehicle{id, 21, j.direction(), along};
                v.pos = city.followStreet(road, along, v.sign, TravelWay::Lane, v.dir);
            }
            continue;
        }
        j.shift = 0;
        auto it = std::lower_bound(road.cumulative.begin() + 1, road.cumulative.end() - 1, along);
        int k = int(it - road.cumulative.begin());
        int a = road.nodes[k - 1], b = road.nodes[k];
        auto arm = std::find(city.graph[a].begin(), city.graph[a].end(), b);
        int street = city.arms[a][arm - city.graph[a].begin()];
        int district = city.districtByStreet.empty() ? -1 : city.districtByStreet[street];
        float delay = district < 0 ? 1 : std::clamp(city.places[district].congestion(sim.clock), 1.f, 4.f);
        delay *= city.crowdDelay(street, events);
        float speed = (1.8f + .1f * (id % 6)) * sim.weather.trafficFactor() / delay;
        if (sim.weather.puddles > 0)
        {
            V2 dir;
            V2 pos = city.followStreet(road, along, j.direction(), TravelWay::Lane, dir);
            speed *= 1 - std::min(.65f, .035f * city.streets[street].waterDepth(pos, sim.weather));
        }
        j.distance = std::min(road.length(), j.distance + seconds * speed);
    }
}

void Transport::stopAt(Bus& b, int stop)
{
    float at = b.route.cumulative[stop];
    int previous = b.riders;
    int changes = 0;
    std::erase_if(b.passengers, [&](int id)
    {
        auto& p = population.people[id];
        auto& j = p.journey;
        if (j.exit != stop)
            return false;
        connect(city, j, b.route.nodes[stop], j.goal());
        j.leg = Stage::LastWalk;
        j.line = -1;
        j.duration = walkTime(p, j.path().length(), sim.weather);
        j.since = sim.clock;
        ++changes;
        return true;
    });
    // Release seats before boarding. Keep everyone who needs the other
    // direction or couldn't fit in their original queue order.
    std::erase_if(b.waiting, [&](int id)
    {
        auto& p = population.people[id];
        auto& j = p.journey;
        int capacity = Bus::Capacity - passengers(j.line);
        if (j.board != stop || (j.exit - stop) * b.sign <= 0 || int(b.passengers.size()) >= capacity)
            return false;
        int fare = Economy::busFare(std::abs(at - b.route.cumulative[j.exit]));
        if (p.life.wallet < fare)
            return false;
        p.life.wallet -= fare;
        b.receipts += fare;
        j.result.mode = TravelMode::Bus;
        j.result.fare = fare;
        j.result.wait = sim.clock - j.since;
        j.leg = Stage::OnBus;
        j.since = sim.clock;
        j.connection = {};
        j.origin = -1;
        b.passengers.push_back(id);
        ++changes;
        return true;
    });
    b.riders = int(b.passengers.size());
    float done = b.sign > 0 ? at : b.route.length() - at;
    b.riderOffset += double(done) * (previous - b.riders);
    auto& d = b.driver;
    d.pickup = -1;
    d.velocity = d.waiting = d.conflict = 0;
    d.brake = Brake::Stop;
    d.braking = true;
    d.dwell = std::max(d.dwell, (b.publicLine ? 32 : 4) + changes * .85f);
}

void Transport::syncRiders()
{
    for (auto& b : buses)
    {
        V2 dir;
        auto point = city.busPosition(b, dir);
        for (int id : b.passengers)
        {
            auto& p = population.people[id];
            p.pos = point;
            p.dir = dir;
        }
        for (int i = 0; i < int(b.waiting.size()); ++i)
        {
            auto& p = population.people[b.waiting[i]];
            auto& j = p.journey;
            int sign = j.exit > j.board ? 1 : -1;
            int slot = 0;
            for (int k = 0; k < i; ++k)
            {
                auto& q = population.people[b.waiting[k]].journey;
                slot += q.board == j.board && (q.exit - q.board) * sign > 0;
            }
            float offset = (slot + 1) * .26f / Units;
            // Opposite-direction lines extend away from each other.
            float along = b.route.cumulative[j.board] - sign * offset;
            if (j.board == 0 || j.board == int(b.route.nodes.size()) - 1)
                along = b.route.cumulative[j.board] + sign * offset;
            p.pos = city.followStreet(b.route, along, sign, TravelWay::Sidewalk, p.dir);
            if (j.board == 0 || j.board == int(b.route.nodes.size()) - 1)
                p.dir = p.dir * -1;
        }
    }
}

int Transport::passengers(int line) const
{
    return int(std::count_if(players.begin(), players.end(), [line](const auto& entry)
    {
        const auto& avatar = entry.second->avatar;
        return avatar.riding >= 0 && avatar.bus == line;
    }));
}

void PlayerState::retire()
{
    auto& network = world.transport;
    if (size_t(line) >= network.buses.size() || network.buses[line].owner != actorId)
        return;
    network.removeLine(line);
    avatar.riding = avatar.bus = -1;
    line = 0;
}

void Transport::removeLine(int line)
{
    const auto& bus = buses[line];
    auto it = std::lower_bound(bus.route.cumulative.begin(), bus.route.cumulative.end(), bus.distance);
    if (it != bus.route.cumulative.begin() && bus.distance - it[-1] < *it - bus.distance)
        --it;
    int nearest = bus.route.nodes[it - bus.route.cumulative.begin()];
    for (auto& p : population.people)
    {
        auto& j = p.journey;
        if (j.line > line)
            --j.line;
        else if (j.line == line)
        {
            bool riding = j.leg == Stage::OnBus;
            if (riding)
            {
                p.life.wallet = std::min(1000000, p.life.wallet + j.result.fare);
                j.result.fare = 0;
            }
            j.result.missed = true;
            int node = riding ? nearest : bus.route.nodes[j.board];
            if (j.leg == Stage::Approach)
            {
                float progress = std::clamp((sim.clock - j.since + sim.fraction) / j.duration, 0.f, 1.f);
                auto& path = j.connection;
                auto pos = std::lower_bound(path.cumulative.begin(), path.cumulative.end(), progress * path.length());
                node = path.nodes[pos - path.cumulative.begin()];
            }
            alternative(*this, p, node);
        }
    }
    buses.erase(buses.begin() + line);
    for (auto& [id, player] : players)
    {
        auto& avatar = player->avatar;
        if (avatar.bus == line)
            avatar.riding = avatar.bus = -1;
        else if (avatar.bus > line)
            --avatar.bus;
        if (player->line == line)
            player->line = 0;
        else if (player->line > line)
            --player->line;
    }
}

void Population::journeyPosition(Citizen& p) const
{
    const auto& j = p.journey;
    if (j.leg == Stage::Queue || j.leg == Stage::OnBus)
        return; // linked to the service in syncRiders
    const Route& path = j.path();
    float elapsed = sim.clock - j.since + sim.fraction;
    float fraction = std::clamp(elapsed / j.duration, 0.f, 1.f);
    float along = j.leg == Stage::Rickshaw ? j.distance : j.leg == Stage::Bargain ? 0 : fraction * path.length();
    p.pos = city.followStreet(path, j.direction() > 0 ? along : path.length() - along, j.direction(),
                              j.leg == Stage::Rickshaw ? TravelWay::Lane : TravelWay::Sidewalk, p.dir);
    if (j.leg == Stage::Rickshaw || j.leg == Stage::Bargain)
    {
        p.pos = p.pos + p.dir.side() * j.shift;
        return;
    }
    if (elapsed < .42f && j.since == j.departed)
    {
        V2 seat = p.seat[j.returning ? p.station() : 0];
        p.pos = seat + (p.pos - seat) * (elapsed / .42f);
    }
    if (j.leg != Stage::Approach && j.duration - elapsed < .42f)
    {
        V2 seat = p.seat[j.returning ? 0 : p.station()];
        p.pos = seat + (p.pos - seat) * ((j.duration - elapsed) / .42f);
    }
}

string Population::tripStatus(int id) const
{
    auto& p = people[id];
    auto& j = p.journey;
    if (j.leg == Stage::Bargain)
        return "Asked Tk " + to_string(j.quote) + "   /   Offered Tk " + to_string(j.offer);
    if (j.leg != Stage::None && j.leg != Stage::AtVenue)
    {
        string text = j.line >= 0 ? "Line " + to_string(j.line + 1) : j.returning ? "Homeward" : "Outbound";
        if (j.leg == Stage::Queue)
            text += "   /   " + to_string(sim.clock - j.since) + " min waiting";
        else if (j.result.fare)
            text += "   /   Tk " + to_string(j.result.fare);
        int delta = sim.clock - j.due();
        return text + "   /   " + to_string(std::abs(delta)) + (delta > 0 ? " min late" : " min left");
    }
    if (p.missedOuting)
        return "Missed outing after a delayed return";
    auto& record = p.commute[j.leg == Stage::AtVenue ? p.journeyIndex() : 0];
    if (record.day < 0)
        return {};
    string mode = record.missed ? "Missed bus" : record.mode == TravelMode::Bus ? "Bus"
                : record.mode == TravelMode::Rickshaw ? "Rickshaw" : "Walk";
    return mode + "   /   " + to_string(record.minutes) + " min   /   " +
           (record.late ? to_string(record.late) + " min late" : "On time");
}
} // namespace Dhaka
