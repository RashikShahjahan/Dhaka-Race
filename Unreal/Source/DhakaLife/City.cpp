#include "Simulation.h"
#include <numeric>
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
void City::loadData(const string& data, vector<Citizen>& people)
{
    Archive r(data);
    require(r.num() == 0x364b4844); // DHK6
    r.list(nodes);
    r.list(edges);
    require(!nodes.empty() && edges.size() % 3 == 0);
    buildStreets();
    for (int n = r.count(); n--;)
        roads.push_back(r.text());
    places.resize(r.count(300));
    districts.resize(places.size());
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
        auto& district = districts[&p - places.data()];
        district.first = censusPopulation + fringePopulation;
        district.count = r.count(100000000 - district.first);
        require((district.count > 0) == (p.kind == "district"));
        (r.count(1) ? censusPopulation : fringePopulation) += district.count;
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
        c = {r.text(), r.text(), r.text(), r.text(), r.num()};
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
        districts[p.district].profiles.push_back(int(&p - people.data()));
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
    distributePopulation(people);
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
    for (auto& s : sites)
    {
        s = r.get<Site>();
        blocks[{int(std::floor(s.point.X / 16)), int(std::floor(s.point.Y / 16))}].sites.push_back(
            int(&s - sites.data()));
    }
    buildings.resize(sites.size());
    for (size_t i = 0; i < sites.size(); ++i)
        if (sites[i].model <= 16)
        {
            auto& b = buildings[i];
            b = r.get<BuildingPlan>();
            // The five bits above the district style select a fitted frontage.
            // Older archives have zero here. Never change the site's model.
            const int entrance = int(b.frontage) >> 3;
            b.frontage = Streetscape(int(b.frontage) & 7);
            if (entrance >= MarketCode)
            {
                require(entrance - MarketCode <= MarketCorner - LaneShutter && sites[i].model >= 1 &&
                        sites[i].model <= 4 && b.course != BuildingPlan::Construction);
                shopHouses.emplace(int(i), LaneShutter + entrance - MarketCode);
            }
            else if (entrance)
            {
                require(entrance <= BalconyCage - FirstGate && sites[i].model >= 5 && sites[i].model <= 7 &&
                        b.course != BuildingPlan::Construction);
                apartmentGates.emplace(int(i), FirstGate + entrance - 1);
            }
            require(b.frontage <= Streetscape::Dhanmondi && b.course < BuildingPlan::Planted + 4 && (b.crown & 15) < 10 &&
                    b.crown < 128 && b.floors >= 1 && b.floors <= 32 &&
                    (!b.minaret() || (b.floors <= 3 && !b.roofDetail(0))));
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
            // The renderer expands this shared mask directly into the
            // terrain texture. Headless cities need only the water samples.
        }
        else
        {
            img.bytes.resize(count * 4);
            r.bytes(img.bytes.data(), count * 4);
        }
    }
    std::map<string, int> signs;
    while (int id = r.count(999))
    {
        auto& m = meshes[id];
        auto name = r.text();
        if (tradeWindow(id))
            require(signs.emplace(name, id).second);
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
        // Bound the foot of the asset before Unreal releases the vertex data.
        // The crown and lamp arm can be far off centre from the actual post.
        if (id == 17 || id == 18 || id == 20)
        {
            require(m.size.X > 0 && m.size.Z > 0);
            V2 a{1, 1}, b{-1, -1};
            for (V3 v : m.verts)
                if (v.Y <= lo.Y + .08f * m.size.Y)
                {
                    V2 u{(v.X - m.pivot.X) / m.size.X, (v.Z - m.pivot.Z) / m.size.Z};
                    a = {std::min(a.X, u.X), std::min(a.Y, u.Y)};
                    b = {std::max(b.X, u.X), std::max(b.Y, u.Y)};
                }
            streetBases[id - 17] = {(a + b) * .5f, (b - a) * .5f};
        }
    }
    r.bytes(bones.data(), sizeof(bones));
    require(r.num() == 0x31444e45);
    // The archive combines the two front tyres in a single rolling
    // axle. Keep that draw for traffic and split the sedan for steering.
    const auto& front = meshes.at(axleMesh(38, 1));
    for (int id : {SedanLeftWheel, SedanRightWheel})
    {
        auto& wheel = meshes[id];
        wheel = front;
        wheel.tris.clear();
        for (size_t t = 0; t < front.tris.size(); t += 3)
            if ((front.verts[front.tris[t]].X < 0) == (id == SedanLeftWheel))
                wheel.tris.insert(wheel.tris.end(), front.tris.begin() + t, front.tris.begin() + t + 3);
    }
    mapSuppliers();
    // A fitted guide counter always needs its full-width original frontage.
    for (const auto& [site, stops] : localStops)
    {
        apartmentGates.erase(site);
        shopHouses.erase(site);
    }
    dressStreets(signs);
    for (auto& s : sites)
        require(meshes.count(s.model));
    for (auto& p : people)
        require(meshes.count(50 + p.design));
}
std::pair<int, int> DistrictPopulation::personAt(int slot) const
{
    int k = int(int64_t(slot) * stride % slots);
    const auto& group = *std::prev(std::upper_bound(groups.begin(), groups.end(), k,
                                                    [](int id, const Group& g) { return id < g.start; }));
    return {group.home, group.local + (k - group.start) * group.step};
}

void City::distributePopulation(const vector<Citizen>& people)
{
    vector<int> visits(nodes.size());
    for (size_t homeId = 0; homeId < districts.size(); ++homeId)
    {
        const auto& homeDistrict = districts[homeId];
        int n = int(homeDistrict.profiles.size());
        require(n <= homeDistrict.count && (n > 0) == (homeDistrict.count > 0));
        // Sample both ends of local trips. Half the visual population
        // stays near home, the rest contributes to destination footfall.
        for (int j = 0; j < n; ++j)
        {
            const auto& p = people[homeDistrict.profiles[j]];
            int copies = (homeDistrict.count - 1 - j) / n;
            int row = 1;
            auto assign = [&](int dest, int count)
            {
                if (!count)
                    return;
                auto& d = districts[dest];
                d.groups.push_back({int(homeId), j + row * n, d.slots, n});
                d.slots += count;
                row += count;
            };
            for (const auto* route : {&p.primary, &p.local})
            {
                int node = route->nodes.back();
                ++visits[node];
                int dest = districtByStreet[arms[node].front()];
                assign(dest, copies / 4);
            }
            assign(int(homeId), copies - row + 1);
        }
    }
    for (auto& d : districts)
    {
        // A coprime stride mixes the groups without duplicating any IDs.
        d.stride = std::max(1, int(d.slots * .618033989));
        while (std::gcd(d.stride, d.slots) != 1)
            ++d.stride;
    }
    vector<V2> hubs;
    for (const auto& place : places)
        if (place.kind != "district")
            hubs.push_back(place.spawn);
    vector<double> sum(places.size()), progress(places.size()), weight(streets.size());
    for (size_t i = 0; i < streets.size(); ++i)
    {
        const auto& s = streets[i];
        int d = districtByStreet[i];
        if (d < 0 || s.length < 1.4f)
            continue;
        // These are local pavement activity estimates, not surveyed counts.
        V2 mid = (s.start + s.end) * (.5f / Units);
        int x = std::clamp(int(std::round((mid.X - dx) / sx)), 0, cols - 1);
        int y = std::clamp(int(std::round((mid.Y - dy) / sy)), 0, rows - 1);
        int stops = visits[edges[3 * i]] + visits[edges[3 * i + 1]];
        float attraction = 1;
        for (V2 hub : hubs)
        {
            V2 delta = hub - s.start;
            delta = delta - s.along * std::clamp(delta.dot(s.along), 0.f, s.length);
            attraction = std::max(attraction, 1 + 6 * std::max(0.f, 1 - delta.length() / 12));
        }
        weight[i] = s.length * (.35 + density[y * cols + x] / 20000.) *
                    (1 + std::min(5, stops) * .5) * attraction;
        sum[d] += weight[i];
    }
    footfall.resize(streets.size());
    for (size_t i = 0; i < streets.size(); ++i)
    {
        if (!weight[i])
            continue;
        int d = districtByStreet[i];
        int extra = districts[d].slots;
        auto allocated = [&]() { return int(std::round(extra * progress[d] / sum[d])); };
        int start = allocated();
        progress[d] += weight[i];
        footfall[i] = {start, allocated() - start};
    }
}

int City::closest(V2 metres) const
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
Route City::path(int start, int goal, const Events& active, float& costOut) const
{
    Route route;
    costOut = 0;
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
        for (size_t i = 0; i < graph[a].size(); ++i)
        {
            int b = graph[a][i];
            float length = (nodes[a] - nodes[b]).length();
            if (active.local.end || active.festival.place >= 0)
                length *= crowdDelay(arms[a][i], active);
            if (active.weather.puddles > 0 && streets[arms[a][i]].flooded(active.weather))
                length *= 4;
            float cost = costs[a] + length;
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
    costOut = costs[goal];
    route.measure(nodes);
    return route;
}
} // namespace Dhaka
