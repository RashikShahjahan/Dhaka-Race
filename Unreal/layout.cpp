// Build the spatial parts of DHK2 offline. Keep floats and road widths in sync with the native game.
#include "LifeTypes.h"
#include <cstdio>
#include <stdexcept>

using namespace Dhaka;
namespace
{
template <class T> T readValue()
{
    T v;
    if (fread(&v, sizeof(v), 1, stdin) != 1)
        throw std::runtime_error("Truncated layout input");
    return v;
}
template <class T> vector<T> readList(int divisor = 1)
{
    auto n = readValue<int>() / divisor;
    if (n < 0 || n > 10000000)
        throw std::runtime_error("Invalid layout count");
    vector<T> v(n);
    if (fread(v.data(), sizeof(T), n, stdin) != size_t(n))
        throw std::runtime_error("Truncated layout list");
    return v;
}
template <class T> void writeList(const vector<T>& v)
{
    int n = int(v.size());
    if (fwrite(&n, sizeof(n), 1, stdout) != 1 || fwrite(v.data(), sizeof(T), n, stdout) != v.size())
        throw std::runtime_error("Failed to export layout");
}

// Match the original System.Random(1712) parcel sequence, independent of the host STL.
struct Random
{
    int state[56]{}, a = 0, b = 21;
    Random()
    {
        int last = state[55] = 161803398 - 1712, next = 1;
        for (int i = 1; i < 55; ++i)
        {
            int j = i * 21 % 55;
            state[j] = next;
            next = last - next;
            if (next < 0)
                next += INT32_MAX;
            last = state[j];
        }
        for (int k = 0; k < 4; ++k)
            for (int i = 1; i <= 55; ++i)
                if ((state[i] -= state[1 + (i + 30) % 55]) < 0)
                    state[i] += INT32_MAX;
    }
    double sample()
    {
        a = a % 55 + 1;
        b = b % 55 + 1;
        if ((state[a] -= state[b]) < 0)
            state[a] += INT32_MAX;
        return state[a] / double(INT32_MAX);
    }
    int pick(int n) { return int(sample() * n); }
    float range(float lo, float hi) { return lo + (hi - lo) * float(sample()); }
};

constexpr int Side = 4096, Map = 1024;
constexpr float Lot = 5.4f;
struct Anchor
{
    V2 point;
    int style; // First mesh ID in this district, -1 for landmarks, 0 for other sights.
};
struct Edge
{
    int a, b, flags;
};
struct Grid
{
    V2 origin, step;
    int width, height;
    vector<int> values;
    int density(V2 p) const
    {
        float u = std::clamp((p.X - origin.X) / step.X, 0.f, float(width - 1));
        float v = std::clamp((p.Y - origin.Y) / step.Y, 0.f, float(height - 1));
        int x = std::min(int(u), width - 2), y = std::min(int(v), height - 2), i = y * width + x;
        auto row = [&](int j) { return values[j] + (values[j + 1] - values[j]) * (u - x); };
        return int(std::nearbyint((row(i) + (row(i + width) - row(i)) * (v - y)) / 100)) * 100;
    }
};
V2 uv(V2 p) { return {.46f + p.X / 32000, .435f + p.Y / 32000}; }
int indexOf(V2 p)
{
    auto pixel = uv(p) * Side;
    if (pixel.X < 0 || pixel.Y < 0 || pixel.X >= Side || pixel.Y >= Side)
        return -1;
    return (Side - 1 - int(pixel.Y)) * Side + int(pixel.X);
}
using Cell = std::pair<int, int>;
Cell chunk(V2 p) { return {int(std::floor(p.X / (4 * Lot))), int(std::floor(p.Y / (4 * Lot)))}; }
V2 metresOf(V2 p) { return {p.X / Units, p.Y / Units}; }
Cell cell(V2 p) { return {int(std::nearbyint(p.X / Lot)), int(std::nearbyint(p.Y / Lot))}; }
V2 center(Cell c) { return {c.first * Lot, c.second * Lot}; }

struct Layout
{
    vector<V2> nodes = readList<V2>();
    vector<Edge> edges = readList<Edge>();
    vector<Anchor> places = readList<Anchor>();
    Grid grid{readValue<V2>(), readValue<V2>(), readValue<int>(), readValue<int>(), readList<int>()};
    vector<V3> sizes = readList<V3>();
    vector<Tint> map = vector<Tint>(Map * Map, rgb(0xd5e2cd));
    vector<uint8_t> cover = vector<uint8_t>(Side * Side), occupied = cover, road = cover;
    // Keep the original traversal order within each district.
    std::map<Cell, size_t> chunks;
    vector<vector<Site>> sites;
    void add(Site site)
    {
        auto [it, inserted] = chunks.try_emplace(chunk(site.point), sites.size());
        if (inserted)
            sites.emplace_back();
        sites[it->second].push_back(site);
    }
    void writeSites() const
    {
        // Assign individual lots, even where a spatial chunk straddles a boundary.
        static_assert(sizeof(Site) == 28);
        vector<vector<Site>> parcels(places.size());
        for (const auto& group : sites)
            for (const auto& site : group)
                parcels.at(district(metresOf(site.point))).push_back(site);
        for (size_t i = 0; i < places.size(); ++i)
            if (places[i].style > 0)
                writeList(parcels[i]);
    }
    std::map<Cell, int> styles;
    std::map<Cell, float> clearance;
    Random rng;

    void plot(int x, int y, Tint color)
    {
        if (x >= 0 && x < Map && y >= 0 && y < Map)
            map[(Map - 1 - y) * Map + x] = color;
    }
    void terrain()
    {
        for (int count = readValue<int>(); count > 0; --count)
        {
            bool water = readValue<int>() != 0;
            auto polygon = readList<V2>(sizeof(V2));
            float low = Side, high = 0;
            for (auto& p : polygon)
            {
                p = uv(p) * Side;
                low = std::min(low, p.Y);
                high = std::max(high, p.Y);
            }
            vector<float> hits;
            for (int y = std::max(0, int(low)); y < std::min(float(Side), high); ++y)
            {
                hits.clear();
                V2 a = polygon.back();
                float row = y + .5f;
                for (V2 b : polygon)
                {
                    if ((a.Y > row) != (b.Y > row))
                        hits.push_back(a.X + (b.X - a.X) * (row - a.Y) / (b.Y - a.Y));
                    a = b;
                }
                std::sort(hits.begin(), hits.end());
                for (size_t j = 1; j < hits.size(); j += 2)
                {
                    int end = std::min(Side, int(std::ceil(hits[j] - .5f)));
                    for (int x = std::max(0, int(std::ceil(hits[j - 1] - .5f))); x < end; ++x)
                    {
                        cover[(Side - 1 - y) * Side + x] = water ? 254 : 127;
                        plot(x / 4, y / 4, rgb(water ? 0x6fbeca : 0x84c18c));
                    }
                }
            }
        }
        for (auto [i, j, flags] : edges)
        {
            V2 a = uv(nodes.at(i)), b = uv(nodes.at(j));
            bool major = (flags & 7) >= 3;
            V2 start = a * Side, delta = (b - a) * Side;
            int steps = std::max(1, int(std::ceil(delta.length() * 1.3f)));
            for (int k = 0; k <= steps; ++k)
            {
                V2 p = start + delta * (float(k) / steps);
                int x = int(p.X), y = int(p.Y);
                if (x < 1 || x >= Side - 1 || y < 1 || y >= Side - 1)
                    continue;
                int at = (Side - 1 - y) * Side + x;
                road[at] = 1;
                if (major)
                    road[at - 1] = road[at + 1] = road[at - Side] = road[at + Side] = 1;
            }
            int x = int(std::nearbyint(a.X * Map)), y = int(std::nearbyint(a.Y * Map));
            int dx = int(std::nearbyint(b.X * Map)) - x, dy = int(std::nearbyint(b.Y * Map)) - y;
            steps = std::max({1, std::abs(dx), std::abs(dy)});
            for (int k = 0; k <= steps; ++k)
            {
                plot(x + dx * k / steps, y + dy * k / steps, rgb(major ? 0xffcc7c : 0xfffeef));
                if (major)
                    plot(x + dx * k / steps + 1, y + dy * k / steps, rgb(0xffcc7c));
            }
        }
    }
    int district(V2 p) const
    {
        float best = INFINITY;
        int result = -1;
        for (int i = 0; i < int(places.size()); ++i)
        {
            V2 d = places[i].point - p;
            if (places[i].style > 0 && d.dot(d) < best)
            {
                best = d.dot(d);
                result = i;
            }
        }
        return result;
    }
    int design(V2 point)
    {
        auto& style = styles[chunk(point)];
        if (!style)
            style = places.at(district(metresOf(point))).style;
        int first = rng.pick(5) == 0 ? (rng.pick(2) == 0 ? 5 : 1) : style;
        return first + rng.pick(first == 1 ? 4 : 3);
    }
    bool clear(int k, int radius = 0) const
    {
        for (int y = -radius; y <= radius; ++y)
            for (int x = -radius; x <= radius; ++x)
            {
                int i = k + y * Side + x;
                if (i < 0 || i >= Side * Side || road[i] || cover[i] || occupied[i])
                    return false;
            }
        return true;
    }
    void shrub(V2 p)
    {
        bool palm = rng.pick(6) == 0;
        float h = rng.range(1.45f, 3.13f), w = h * (palm ? .53f : rng.range(.69f, 1.09f));
        add({p, rng.range(0, 360), w, h, w, palm ? 18 : 17});
    }
    void populate(V2 point, float yaw, int row)
    {
        V2 metres = metresOf(point);
        int k = indexOf(metres);
        if (k < 0 || cover[k] > 127 || occupied[k] || road[k])
            return;
        float crowd = std::clamp(grid.density(metres) / 16200.f, 0.f, 1.f);
        if (!cover[k] && float(rng.sample()) < .64f + crowd * .35f - .12f * row)
        {
            int radius = rng.pick(3) == 0 && clear(k, 2) ? 2 : clear(k, 1) ? 1 : 0;
            if (radius)
            {
                int model = design(point);
                float w = rng.range(1.48f, 1.96f) + (radius - 1) * .95f;
                // Preserve the parcel sequence previously used for random floor heights and roof tint.
                rng.sample();
                if (model >= 8 && model <= 13)
                    rng.sample();
                add({point, yaw, w, sizes.at(model).Y, w * rng.range(.83f, 1.07f), model});
                rng.sample();
                for (int y = -radius; y <= radius; ++y)
                    for (int x = -radius; x <= radius; ++x)
                        occupied[k + x + y * Side] = 1;
                return;
            }
        }
        if (rng.pick(4))
            return;
        if (!cover[k] && !row && !rng.pick(4))
        {
            auto s = sizes.at(19);
            add({point, yaw, s.X, s.Y, s.Z, 19});
        }
        else
            shrub(point);
        occupied[k] = 1;
    }
    void scenery()
    {
        for (auto p : places)
            if (p.style == -1)
            {
                int k = indexOf(p.point);
                for (int y = -6; y <= 6; ++y)
                    for (int x = -7; x <= 7; ++x)
                        occupied.at(k + x + y * Side) = 1;
            }
        auto pixel = [](V2 p) { return indexOf(metresOf(p)); };
        for (int row = 0; row < 3; ++row)
            for (int i = 0; i < int(edges.size()); ++i)
            {
                auto [start, end, flags] = edges[i];
                if (flags & 8)
                    continue;
                V2 a = nodes[start] * Units, b = nodes[end] * Units;
                float length = (a - b).length();
                if (length < .04f)
                    continue;
                V2 along{(b.X - a.X) / length, (b.Y - a.Y) / length};
                float angle = float(std::atan2(double(along.Y), double(along.X))) * (1 / Rad), radius = roadWidth(flags);
                int e = i * 3;
                if (!row && length > 2.35f && length < 12 && e % 5 < 2)
                {
                    auto stop = a + along * (.89f + .08f * (e % 7)) + along.side() * ((e % 2 ? -1 : 1) * (radius + .2f));
                    int k = pixel(stop);
                    constexpr float scale = .195f / .27f;
                    if (k < 0 || (!cover[k] && !road[k]))
                        add({stop, angle + (e % 2 ? -87 : 86), .41f * scale, .606f * scale, .85f * scale, 21});
                }
                for (int side : {-1, 1})
                {
                    auto normal = along.side() * side;
                    float yaw = angle + (side > 0 ? 180 : 0);
                    if (!row && length > 4 && length < 17)
                    {
                        auto mid = (a + b) * .5f + normal * (radius + .19f), span = along * (length * .5f - 1.1f);
                        if (clear(pixel(mid - span)) && clear(pixel(mid)) && clear(pixel(mid + span)))
                            add({mid, angle + 90, .34f, 1.67f, length - 2.2f, 22});
                    }
                    for (float d = rng.range(.12f, 2.23f); d < length; d += rng.range(1.96f, 3.13f))
                    {
                        V2 curb = a + along * d + normal * radius;
                        V2 point = curb + normal * (rng.range(1.29f, 1.89f) + row * 2.86f);
                        if (!row && radius > .6f && !rng.pick(4))
                        {
                            int k = pixel(curb + normal * .15f);
                            if (k < 0 || !road[k])
                                add({curb + normal * .13f, yaw - 90, .77f, 1.73f, .09f, 20});
                        }
                        populate(point, yaw, row);
                    }
                }
            }
        for (int i = 0; i < 425000; ++i)
        {
            V2 metres{(rng.range(.14f, .85f) - .46f) * 32000, (rng.range(.03f, .98f) - .435f) * 32000};
            int k = indexOf(metres);
            if (cover[k] > 127 || occupied[k] || road[k])
                continue;
            if (!cover[k] && (rng.pick(5) || grid.density(metres) < 300))
                continue;
            shrub(metres * Units);
        }
    }
    bool blocked(V2 p) const
    {
        auto [x, y] = chunk(p);
        for (int i = x - 1; i <= x + 1; ++i)
            for (int j = y - 1; j <= y + 1; ++j)
            {
                auto it = chunks.find({i, j});
                if (it == chunks.end())
                    continue;
                for (const auto& s : sites[it->second])
                {
                    if (s.model > 16 && s.model != 19 && s.model != 21)
                        continue;
                    V2 delta = p - s.point, f = forward(s.yaw);
                    if (std::abs(delta.dot(f)) < s.d / 2 + .07f && std::abs(delta.dot(f.side())) < s.w / 2 + .07f)
                        return true;
                }
            }
        return false;
    }
    // Start near an anchor on a walkable stretch, favouring wider roads in its district.
    void spawns() const
    {
        vector<V3> result;
        for (auto place : places)
        {
            int area = district(place.point);
            V2 p = place.point * Units, best = p;
            float yaw = 180, score = INFINITY;
            for (auto [i, j, flags] : edges)
            {
                V2 a = nodes[i] * Units, b = nodes[j] * Units;
                float length = (b - a).length();
                if (length < .1f)
                    continue;
                auto along = (b - a).unit();
                float d = std::clamp((p - a).dot(along), 0.f, length);
                V2 candidate = a + along * d;
                float rank = (candidate - p).length() - roadWidth(flags) * 4 - std::min(length, 6.f) * .24f;
                if (rank >= score || rank > 45 || district(metresOf(candidate)) != area)
                    continue;
                int k = indexOf(metresOf(candidate));
                if (k < 0 || (cover[k] > 127 && !road[k]))
                    continue;
                if (!blocked(candidate))
                {
                    score = rank;
                    best = candidate;
                    yaw = (along * (d < length / 2 ? 1 : -1)).yaw();
                }
            }
            result.push_back({best.X, best.Y, yaw});
        }
        writeList(result);
    }
    // Reserve rooms away from the carriageway. Keep children with their accompanying adult.
    void rooms()
    {
        for (auto [i, j, flags] : edges)
        {
            V2 a = nodes[i] * Units, b = nodes[j] * Units;
            int steps = std::max(1, int(std::ceil((a - b).length())));
            for (int n = 0; n <= steps; ++n)
            {
                auto p = a + (b - a) * (float(n) / steps);
                auto [x, y] = cell(p);
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                    {
                        Cell c{x + dx, y + dy};
                        float gap = (center(c) - p).length() - roadWidth(flags);
                        auto it = clearance.try_emplace(c, gap).first;
                        it->second = std::min(it->second, gap);
                    }
            }
        }
        struct Stops
        {
            int home, primary, local, companion;
        };
        auto stops = readList<Stops>();
        std::map<int, Cell> lots;
        std::map<Cell, vector<int>> occupants;
        vector<vector<int>> children(stops.size());
        vector<std::pair<Cell, int>> seats(stops.size() * 3);
        auto reserve = [&](int node, int id, int party = 1)
        {
            if (!lots.count(node) || occupants[lots[node]].size() + party > 6)
            {
                V2 point = nodes.at(node) * Units;
                auto [x, y] = cell(point);
                float best = INFINITY;
                for (int r = 2; best == INFINITY; ++r)
                    for (int dx = -r; dx <= r; ++dx)
                        for (int dy = -r; dy <= r; ++dy)
                        {
                            Cell c{x + dx, y + dy};
                            if (occupants.count(c))
                                continue;
                            float score = (point - center(c)).length();
                            if (auto it = clearance.find(c); it != clearance.end())
                                score += std::max(0.f, 2.85f - it->second) * 5 + std::max(0.f, 1.4f - it->second) * 15;
                            int k = indexOf(metresOf(center(c)));
                            if (k >= 0 && cover[k] > 127)
                                score += 40;
                            if (score < best)
                            {
                                best = score;
                                lots[node] = c;
                            }
                        }
            }
            auto key = lots.at(node);
            auto& group = occupants[key];
            int slot = int(std::find(group.begin(), group.end(), id) - group.begin());
            if (slot == int(group.size()))
                group.push_back(id);
            return std::make_pair(key, slot);
        };
        for (int i = 0; i < int(stops.size()); ++i)
        {
            seats[3 * i] = reserve(stops[i].home, i);
            if (stops[i].companion >= 0)
                children.at(stops[i].companion).push_back(i);
        }
        for (int i = 0; i < int(stops.size()); ++i)
        {
            auto s = stops[i];
            if (s.companion >= 0)
                continue;
            int party = 1 + int(children[i].size());
            seats[3 * i + 1] = reserve(s.primary, i, s.primary == s.local ? party : 1);
            seats[3 * i + 2] = s.primary == s.local ? seats[3 * i + 1] : reserve(s.local, i, party);
            for (int child : children[i])
                seats[3 * child + 1] = seats[3 * child + 2] = reserve(s.local, child);
        }
        vector<V2> result;
        for (auto [key, slot] : seats)
        {
            auto n = occupants.at(key).size();
            float x = n == 1 ? 0 : n == 2 ? (slot - .5f) * 1.65f : (slot % 3 - 1) * 1.61f;
            float y = n <= 3 ? .12f : slot < 3 ? -.98f : 1.33f;
            result.push_back(center(key) + V2{x, y});
        }
        writeList(result);
    }
};
} // namespace

int main()
{
    try
    {
        Layout layout;
        layout.terrain();
        layout.scenery();
        layout.spawns();
        layout.rooms();
        layout.writeSites();
        writeList(layout.map);
        writeList(layout.cover);
    }
    catch (const std::exception& e)
    {
        fprintf(stderr, "City layout failed: %s\n", e.what());
        return 1;
    }
}
