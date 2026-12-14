#include "Life.h"
#include <queue>
#include <stdexcept>
#include <zlib.h>

namespace Dhaka
{
namespace
{
void require(bool ok)
{
    if (!ok)
        throw std::runtime_error("Invalid Dhaka asset archive");
}
struct Archive
{
    gzFile file;
    explicit Archive(const string& path) : file(gzopen(path.c_str(), "rb"))
    {
        if (!file)
            throw std::runtime_error("Missing Dhaka.dhk");
        gzbuffer(file, 262144);
    }
    ~Archive() { gzclose(file); }
    void bytes(void* dst, int n)
    {
        if (n)
            require(gzread(file, dst, n) == n);
    }
    template <class T> T get()
    {
        T result;
        bytes(&result, sizeof(T));
        return result;
    }
    int num() { return get<int>(); }
    int count(int max = 2000000)
    {
        int n = num();
        require(n >= 0 && n <= max);
        return n;
    }
    template <class T> void list(vector<T>& values)
    {
        auto n = count(100000000 / sizeof(T));
        values.resize(n);
        bytes(values.data(), n * sizeof(T));
    }
    string text()
    {
        string s(count(4096), '\0');
        bytes(s.data(), int(s.size()));
        return s;
    }
};
} // namespace
void Route::measure(const vector<V2>& graph)
{
    require(!nodes.empty());
    cumulative.resize(nodes.size());
    int prev = nodes.front();
    float dist = 0;
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        int j = nodes[i];
        require(j >= 0 && size_t(j) < graph.size());
        dist += (graph[j] - graph[prev]).length();
        cumulative[i] = dist;
        prev = j;
    }
}
void Game::loadData(const string& data)
{
    Archive r(data);
    require(r.num() == 0x334b4844);
    r.list(nodes);
    r.list(edges);
    require(!nodes.empty() && edges.size() % 3 == 0);
    buildStreets();
    for (int n = r.count(); n--;)
        roads.push_back(r.text());
    places.resize(r.count(300));
    for (auto& p : places)
    {
        p.name = r.text();
        p.kind = r.text();
        p.style = r.text();
        p.pastime = r.text();
        p.point = r.get<V2>();
        p.contact = r.count(9);
        p.spawn = r.get<V2>();
        p.yaw = r.get<float>();
        r.bytes(p.traffic, sizeof(p.traffic));
        if (p.name == "Sadarghat")
            home = int(&p - places.data());
    }
    require(!places.empty());
    for (int n = r.count(1000); n--;)
        catalog.push_back({r.text(), r.text(), r.text(), r.num()});
    for (int model = 1; model <= 20; ++model)
        for (int n = r.count(16); n--;)
        {
            Store shop{r.text(), r.text(), r.get<float>(), {}};
            for (int k = r.count(5); k--;)
                shop.stock.push_back(r.count(int(catalog.size()) - 1));
            stores[model].push_back(std::move(shop));
        }
    for (auto& c : contacts)
        c = {r.text(), r.text(), r.text(), r.num()};
    dx = r.get<float>();
    dy = r.get<float>();
    sx = r.get<float>();
    sy = r.get<float>();
    cols = r.count(10000);
    rows = r.count(10000);
    r.list(density);
    require(cols > 1 && rows > 1 && density.size() == size_t(cols * rows));
    people.resize(r.count(200000));
    for (auto& p : people)
    {
        p.name = r.text();
        p.family = r.num();
        p.age = r.num();
        p.role = r.num();
        p.leisure = r.num();
        p.district = r.count(int(places.size()) - 1);
        p.companion = r.num();
        p.design = r.num();
        require(p.companion < int(people.size()));
        p.cloth = r.get<Tint>();
        p.trim = r.get<Tint>();
        r.bytes(p.seat, sizeof(p.seat));
        for (auto* route : {&p.primary, &p.local})
        {
            route->name = r.text();
            route->category = r.text();
            r.list(route->nodes);
            route->measure(nodes);
            for (size_t i = 1; i < route->nodes.size(); ++i)
            {
                const auto& links = graph[route->nodes[i - 1]];
                require(std::find(links.begin(), links.end(), route->nodes[i]) != links.end());
            }
        }
    }
    prepareTraffic();
    // Index traffic routes once. A camera only visits corridors in its local blocks.
    for (int i = 0; i < int(people.size()) * 2; ++i)
    {
        auto& route = i % 2 ? people[i / 2].local : people[i / 2].primary;
        if (route.length() < 80)
            continue;
        auto indexPoint = [&](V2 p)
        {
            auto& ids = blocks[{int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))}].corridors;
            if (ids.empty() || ids.back() != i)
                ids.push_back(i);
        };
        V2 previous = nodes[route.nodes.front()] * Units;
        indexPoint(previous);
        for (size_t j = 1; j < route.nodes.size(); ++j)
        {
            V2 point = nodes[route.nodes[j]] * Units;
            // A bridge can span several blocks without intermediate nodes.
            int steps = int(std::ceil((point - previous).length() / 12));
            for (int k = 1; k < steps; ++k)
                indexPoint(previous + (point - previous) * (float(k) / steps));
            indexPoint(point);
            previous = point;
        }
    }
    sites.resize(r.count());
    siteDetail.resize(sites.size());
    for (auto& s : sites)
    {
        s = r.get<Site>();
        blocks[{int(std::floor(s.point.X / 16)), int(std::floor(s.point.Y / 16))}].sites.push_back(
            int(&s - sites.data()));
    }
    for (int id : {-1, -2, -3, -4})
    {
        auto& img = images[id];
        img.side = id == -1 ? 1024 : id == -2 ? 4096 : 256;
        const int count = r.num();
        if (id <= -3)
        {
            img.side = int(std::sqrt(count));
        }
        require(count == img.side * img.side);
        if (id == -2)
        {
            water.resize(count);
            r.bytes(water.data(), count);
            img.bytes.resize(count * 4);
            for (int i = 0; i < count; ++i)
            {
                Tint c = rgb(water[i] > 148 ? 0x389996 : water[i] > 65 ? 0x699d63 : 0xd7c7af);
                int noise = ((uint32_t(i) * 2654435761u) >> 28) - 8;
                img.bytes[i * 4] = c.R + noise;
                img.bytes[i * 4 + 1] = c.G + noise;
                img.bytes[i * 4 + 2] = c.B + noise;
                img.bytes[i * 4 + 3] = 255;
            }
        }
        else
        {
            img.bytes.resize(count * 4);
            r.bytes(img.bytes.data(), count * 4);
        }
    }
    while (int id = r.count(999))
    {
        auto& m = meshes[id];
        r.text();
        r.list(m.verts);
        r.list(m.normals);
        r.list(m.colors);
        r.list(m.uv);
        r.list(m.dye);
        r.list(m.tris);
        if (auto n = r.count(50000000))
        {
            auto& img = images[id];
            img.bytes.resize(n);
            r.bytes(img.bytes.data(), n);
        }
        r.list(m.weights);
        auto n = m.verts.size();
        require(n > 0 && m.normals.size() == n && m.colors.size() == n && m.tris.size() % 3 == 0);
        for (auto k : {m.weights.size(), m.uv.size(), m.dye.size()})
            require(k == 0 || k == n);
        for (int index : m.tris)
            require(size_t(index) < n);
        V3 lo = m.verts[0], hi = lo;
        for (V3 p : m.verts)
        {
            lo = {std::min(lo.X, p.X), std::min(lo.Y, p.Y), std::min(lo.Z, p.Z)};
            hi = {std::max(hi.X, p.X), std::max(hi.Y, p.Y), std::max(hi.Z, p.Z)};
        }
        m.size = hi - lo;
        m.pivot = {(lo.X + hi.X) / 2, lo.Y, (lo.Z + hi.Z) / 2};
    }
    r.bytes(bones.data(), sizeof(bones));
    require(r.num() == 0x31444e45);
    for (auto& s : sites)
        require(meshes.count(s.model));
    for (auto& p : people)
        require(meshes.count(50 + p.design));
}
void Game::planDay()
{
    scheduleMinute = -1;
    int day = clock / 1440;
    // Sample each ten-minute departure window once for the whole population.
    std::array<Weather, 288> forecast;
    for (int i = 0; i < int(forecast.size()); ++i)
        forecast[i] = weatherAt((day - 1) * 1440 + i * 10 + 5);
    auto outlook = [&](int start, int d) -> const Weather&
    {
        return forecast[(d == day ? 144 : 0) + start / 10];
    };
    for (int pass = 0; pass < 2; ++pass)
        for (auto& p : people)
        {
            if ((p.companion >= 0) != bool(pass))
                continue;
            int id = int(&p - people.data()), phase = int((id * 7919LL + day * 1723LL + p.family * 241LL) % 10007);
            int shift = (id * 47 + p.family * 11) % 105 + phase % 29;
            bool weekend = day % 7 >= 5;
            auto stop = [&](const Route& route, Activity purpose, int start, int stay, int d)
            {
                float pace = route.length() < 1000 ? 75 : 310 / places[p.district].congestion(((d + 7) % 7) * 1440 + start);
                int travel = std::clamp(int(std::ceil(route.length() / pace)) + 3, 5, 80);
                const auto& conditions = outlook(start, d);
                float delay = route.length() < 1000 ? .14f * conditions.rain + .10f * conditions.fog
                                                   : 1 / conditions.trafficFactor() - 1;
                int extra = std::clamp(int(std::round(travel * delay)), 0, 24);
                return Visit{&route, purpose, start, travel + extra, stay, extra >= 2};
            };
            auto optional = [&](const Route& route, Activity purpose, int start, int stay, int latest)
            {
                bool stormConflict = false;
                for (int shift : {0, 30, 60, 90})
                {
                    if (start + shift >= latest)
                        break;
                    auto visit = stop(route, purpose, start + shift, stay, day);
                    if (visit.end() > latest)
                        break;
                    const auto& conditions = outlook(visit.start, day);
                    const auto& returning = outlook(visit.end() - visit.travel, day);
                    if (std::max(conditions.rain, returning.rain) < .72f &&
                        std::max(conditions.storm, returning.storm) < .35f)
                    {
                        visit.weatherDelay |= shift > 0;
                        return visit;
                    }
                    stormConflict = true;
                }
                p.cancelledByWeather |= stormConflict;
                return Visit{};
            };
            auto overnight = [&](int d)
            { return (d + id + 7) % 7 == 0 ? Visit{} : stop(p.primary, Working, 1240 + id % 87, 465 + id % 36, d); };
            const auto& cat = p.primary.category;
            p.first = p.second = p.previous = {};
            p.cancelledByWeather = false;
            p.dinner = 1140 + (p.family * 13 + day * 7) % 91;
            p.nights = p.role == 2 && (((cat == "Hospital" || cat == "Hotel") && id % 3 == 0) ||
                                       (cat == "Pharmacy" && id % 9 == 0));
            if (p.nights)
            {
                p.previous = overnight(day - 1);
                p.previous.start -= 1440;
                p.first = overnight(day);
                p.bed = std::max(405, p.previous.end() + 25);
                p.wake = p.bed + 440;
                p.dinner = 1130 + phase % 70;
                continue;
            }
            if (pass)
            {
                p.wake = 405 + phase % 60;
                p.bed = std::max(p.dinner + 32, 1230);
                auto extra = people[p.companion].second;
                p.cancelledByWeather = people[p.companion].cancelledByWeather;
                if (extra.end() < p.bed)
                    p.second = extra;
                continue;
            }
            if (p.role == 1 && !weekend)
                p.first = stop(p.primary, School, 390 + shift * 2 / 3, 295 + id % 75, day);
            else if (p.role == 2 && (!weekend || (id + day) % 5 == 0))
            {
                int start = cat == "Market" || cat == "Bakery" || cat == "Groceries"     ? 280
                            : (cat == "Restaurant" || cat == "Fast food") && id % 2 == 0 ? 700
                                                                                         : 410;
                p.first = stop(p.primary, Working, start + shift, 390 + id % 95, day);
                p.first.stay -= std::max(0, p.first.end() - 1380);
            }
            else if (p.role == 0 && phase % 4)
                p.first = optional(p.primary, Shopping, 405 + phase % 285, 27 + id % 55, 1325);
            if (!p.first.route || phase % 5 < 3)
            {
                int start = !p.first.route ? 540 + phase % 550 : std::max(p.first.end() + 36, 975 + phase % 175);
                p.second = optional(p.local, p.leisure ? Visiting : Shopping, start, 30 + phase % 68,
                                    p.age < 16 ? 1229 : 1339);
            }
            p.wake = p.first.route ? std::min(455, p.first.start - 32 - phase % 30) : 415 + phase % 110;
            p.dinner = std::max(p.dinner, std::max(p.first.end(), p.second.end()) + 5);
            p.bed = std::max(p.dinner + 32, (p.age < 16 ? 1230 : 1305) + phase % 93);
        }
}
// Both the timetable and local decisions sample the same sidewalk and door approaches.
// Elapsed is measured from the start of this leg, including on the return journey.
void Game::travelPosition(Citizen& p, float elapsed, bool returning, Crossing* crossing) const
{
    const Visit& v = p.current;
    float minutes = returning ? v.travel - elapsed : elapsed;
    constexpr float door = .42f;
    float distance = std::clamp(minutes, door, v.travel - door) / v.travel * v.route->length();
    V2 walk = followStreet(*v.route, distance, returning ? -1 : 1, TravelWay::Sidewalk, p.dir, crossing);
    p.pos = walk;
    if (minutes < door)
        p.pos = p.seat[0] + (walk - p.seat[0]) * (minutes / door);
    else if (minutes > v.travel - door)
        p.pos = walk + (p.seat[p.station()] - walk) * ((minutes - v.travel + door) / door);
}
void Game::updatePeople()
{
    int t = clock % 1440;
    // Visits and activity totals change only on integer minutes. Keep IDs in
    // resident order so picking, conversation pairing and drawing stay stable.
    if (scheduleMinute != clock)
    {
        scheduleMinute = clock;
        travellers.clear();
        std::fill_n(totals, 8, 0);
        for (auto& p : people)
        {
            auto& v = p.current;
            v = p.previous.contains(t) ? p.previous
                : p.first.contains(t)  ? p.first
                : p.second.contains(t) ? p.second
                                       : Visit{};
            if (!v.route)
            {
                bool rest = p.nights ? t >= p.bed && t < p.wake : t < p.wake || t >= p.bed;
                bool meal = (t >= p.dinner && t < p.dinner + 30) || (t >= p.wake + 10 && t < p.wake + 30);
                p.activity = rest ? Sleeping : meal ? Eating : Home;
            }
            else
            {
                int lunch = v.start + v.travel + v.stay / 2;
                p.activity = t < v.start + v.travel || t >= v.end() - v.travel ? Travel : v.purpose;
                if ((p.activity == School || p.activity == Working) && t >= lunch && t < lunch + 25)
                    p.activity = Eating;
            }
            p.pos = p.seat[p.station()];
            if (p.activity == Travel)
                travellers.push_back(int(&p - people.data()));
            ++totals[p.activity];
        }
    }
    // Always restore the scheduled position before applying local waits.
    for (int id : travellers)
    {
        auto& p = people[id];
        const auto& v = p.current;
        bool returning = t >= v.end() - v.travel;
        travelPosition(p, t - (returning ? v.end() - v.travel : v.start) + fraction, returning);
    }
}
int Game::closest(V2 metres) const
{
    int result = -1;
    float best = 1e30f;
    for (int i = 0; i < int(nodes.size()); ++i)
    {
        V2 d = nodes[i] - metres;
        if (!graph[i].empty() && d.dot(d) < best)
        {
            best = d.dot(d);
            result = i;
        }
    }
    return result;
}
Route Game::path(int start, int goal) const
{
    Route route;
    if (size_t(start) >= nodes.size() || size_t(goal) >= nodes.size() || start == goal)
        return route;
    using Entry = std::pair<float, int>;
    std::priority_queue<Entry, vector<Entry>, std::greater<Entry>> q;
    vector<float> costs(nodes.size(), 1e30f);
    vector<int> prev(nodes.size(), -1);
    costs[start] = 0;
    q.push({0, start});
    while (!q.empty())
    {
        auto [score, a] = q.top();
        q.pop();
        if (a == goal)
            break;
        if (score > costs[a] + (nodes[a] - nodes[goal]).length())
            continue;
        for (int b : graph[a])
        {
            float cost = costs[a] + (nodes[a] - nodes[b]).length();
            if (cost >= costs[b])
                continue;
            prev[b] = a;
            costs[b] = cost;
            q.push({cost + (nodes[b] - nodes[goal]).length(), b});
        }
    }
    if (prev[goal] < 0)
        return route;
    for (int i = goal; i >= 0; i = prev[i])
        route.nodes.push_back(i);
    std::reverse(route.nodes.begin(), route.nodes.end());
    route.measure(nodes);
    return route;
}
int Game::demand(int node) const
{
    V2 p = nodes[node];
    float u = std::clamp((p.X - dx) / sx, 0.f, float(cols - 1)),
          v = std::clamp((p.Y - dy) / sy, 0.f, float(rows - 1));
    int x = std::min(int(u), cols - 2), y = std::min(int(v), rows - 2), k = y * cols + x;
    auto row = [&](int j) { return std::lerp(float(density[j]), float(density[j + 1]), u - x); };
    int count = 0;
    for (auto& person : people)
        if (person.activity != Sleeping && (person.pos - p * Units).length() < 500 * Units)
            count += person.activity == Travel ? 3 : 1;
    int riders = std::min(36, 1 + count / 2 + int(std::round(std::lerp(row(k), row(k + cols), v - y))) / 3500);
    int hour = clock / 60 % 24;
    if (hour < 6 || hour >= 22)
        return riders / 5;
    bool peak = (hour >= 7 && hour < 10) || (hour >= 16 && hour < 20);
    return peak ? riders : riders * 3 / 4;
}
} // namespace Dhaka
