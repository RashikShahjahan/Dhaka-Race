#include "Pavement.h"
#include "Transit.h"
#include <span>
#include <stdexcept>
#include <unordered_set>
#if defined(WITH_ENGINE) && WITH_ENGINE
#include "ProfilingDebugging/CsvProfiler.h"
#endif

namespace Dhaka
{
constexpr float Pavement = .738f;
constexpr float StreetEndMargin = 3.f;
static float asphaltHeight(float width) { return .022f + .017f * width; }

// Divided avenues can have separate centre lines less than one road width
// apart. Trim only the facing edges, leaving a slim paved median. Use the
// existing block index so this search stays local even at the edge of a tile.
static V2 roadSides(const City& city, V2 p, V2 dir, float width, int flags, float& oppositeLane)
{
    constexpr float halfMedian = .042f;
    oppositeLane = 0;
    V2 sides{width, width};
    if (width <= .5f)
        return sides;
    int bx = int(std::floor(p.X / 16)), by = int(std::floor(p.Y / 16));
    for (int j : city.blocks.at({bx, by}).edges)
    {
        const auto& other = city.streets[j / 3];
        if (other.width <= .5f || std::abs(other.along.dot(dir)) < .96f)
            continue;
        float t = (p - other.start).dot(other.along);
        if (t < -.08f || t > other.length + .08f)
            continue;
        float gap = (other.start + other.along * t - p).dot(dir.side());
        if (std::abs(gap) < .36f)
            continue;
        float& side = gap < 0 ? sides.X : sides.Y;
        float inner = std::max(.18f, std::abs(gap) * .5f - halfMedian);
        if (inner < side)
        {
            side = inner;
            // Cross the median, then move a quarter of the way across
            // the opposite carriageway to the centre of its inner lane.
            float offset = inner + 2 * halfMedian + .25f * (inner + other.width);
            oppositeLane = city.edges[j + 2] == flags ? std::copysign(offset, gap) : 0;
        }
    }
    // Parallel links on both sides do not identify a unique partner.
    if (sides.X < width && sides.Y < width)
        oppositeLane = 0;
    return sides;
}

// A street can be queried from several tiles but has just one render owner.
// std::map keeps block addresses stable as more scenery is loaded.
void City::buildStreets()
{
    graph.resize(nodes.size());
    arms.resize(nodes.size());
    junctionWidth.resize(nodes.size());
    streets.resize(edges.size() / 3);
    auto tile = [](float x) { return int(std::floor(x / 16)); };
    for (int i = 0; i < int(edges.size()); i += 3)
    {
        int a = edges[i], b = edges[i + 1];
        if (size_t(a) >= nodes.size() || size_t(b) >= nodes.size())
            throw std::runtime_error("Invalid street endpoints");
        Street& s = streets[i / 3];
        s.start = nodes[a] * Units;
        s.end = nodes[b] * Units;
        s.length = (s.end - s.start).length();
        if (s.length < .001f)
            throw std::runtime_error("Degenerate street");
        s.along = (s.end - s.start).unit();
        s.width = roadWidth(edges[i + 2]);
        s.basinSeed = uint8_t(uint32_t(i) * 2654435761u >> 24);
        for (int node : {a, b})
        {
            int other = node == a ? b : a;
            junctionWidth[node] = std::max(junctionWidth[node], s.width);
            auto& links = graph[node];
            auto it = std::find(links.begin(), links.end(), other);
            if (it == links.end())
            {
                links.push_back(other);
                arms[node].push_back(i / 3);
            }
            else
            {
                int& existing = arms[node][it - links.begin()];
                if (streets[existing].width < s.width)
                    existing = i / 3;
            }
        }
        V2 mid = (s.start + s.end) * .5f;
        Block& owner = blocks[{tile(mid.X), tile(mid.Y)}];
        owner.ownedEdges.push_back(i);
        // Include the full verge and apron, even across tile boundaries.
        int steps = std::max(1, int(std::ceil(s.length / 4)));
        for (int j = 0; j <= steps; ++j)
        {
            V2 p = s.start + (s.end - s.start) * (float(j) / steps);
            for (int x = tile(p.X - 4); x <= tile(p.X + 4); ++x)
                for (int y = tile(p.Y - 4); y <= tile(p.Y + 4); ++y)
                {
                    Block& block = blocks[{x, y}];
                    if (block.edges.empty() || block.edges.back() != i)
                        block.edges.push_back(i);
                    auto& owners = block.roadOwners;
                    if (std::find(owners.begin(), owners.end(), &owner) == owners.end())
                        owners.push_back(&owner);
                }
        }
    }
    for (int i = 0; i < int(edges.size()); i += 3)
    {
        Street& s = streets[i / 3];
        for (int k : {0, 1})
        {
            int node = edges[i + k], other = edges[i + 1 - k];
            auto& links = graph[node];
            s.widths[k] = roadSides(*this, k ? s.end : s.start, s.along, s.width, edges[i + 2], s.oppositeLane[k]);
            s.divided |= std::min(s.widths[k].X, s.widths[k].Y) < s.width;
            // Use the same centimetre quantisation as Road.ush.
            s.setback[k] = links.size() >= 3 ? std::round(100 * (junctionWidth[node] + .14f)) * .01f : 0;
            if (links.size() != 2 || junctionWidth[node] != s.width)
                continue;
            int next = links[0] == other ? links[1] : links[0];
            V2 previous = (nodes[node] - nodes[next]) * Units;
            V2 incoming = previous.unit();
            float alignment = incoming.dot(s.along) * (k ? -1 : 1);
            if (alignment < -.4f)
                continue;
            float slope = -incoming.dot(s.along.side()) / (1 + alignment);
            if (std::abs(slope) * (s.width + .85f) < .48f * std::min(s.length, previous.length()))
                s.slope[k] = k ? -slope : slope;
        }
    }

    // Kerbs, feet and wheels query the same small patches repeatedly.
    // In dense blocks, bin the existing streetHeight broad phase into
    // 4x4 cells. Project the entire cell onto both street axes, including
    // the same end margin and a little slack for world-space rounding.
    constexpr int side = Block::SurfaceSide;
    constexpr float size = 16.f / side;
    for (auto& [key, block] : blocks)
    {
        block.surfaceEdges.clear();
        if (block.edges.size() < 12)
            continue;
        for (int cell = 0; cell < side * side; ++cell)
        {
            V2 centre{key.first * 16 + (cell % side + .5f) * size,
                      key.second * 16 + (cell / side + .5f) * size};
            for (int edge : block.edges)
            {
                const auto& s = streets[edge / 3];
                V2 d = centre - s.start;
                float extent = .5f * size * (std::abs(s.along.X) + std::abs(s.along.Y)) + .01f;
                float t = d.dot(s.along);
                if (t >= -StreetEndMargin - extent && t <= s.length + StreetEndMargin + extent &&
                    std::abs(d.dot(s.along.side())) <= s.width + Pavement + extent)
                    block.surfaceEdges.push_back(edge);
            }
            block.surfaceOffsets[cell + 1] = int(block.surfaceEdges.size());
        }
    }
    // Two unrelated parallel streets can clip the ends of a long link.
    // Only pair it when the interpolated lane is paved along its length.
    for (auto& s : streets)
    {
        if (!s.carriagewayDirection())
            continue;
        int steps = 10 * std::max(1, int(std::ceil(s.length / 5)));
        for (int i = 0; i <= steps; ++i)
        {
            float t = float(i) / steps;
            V2 axis = s.start + (s.end - s.start) * t;
            float offset = s.oppositeLane[0] * (1 - t) + s.oppositeLane[1] * t;
            V2 centre = axis + s.along.side() * offset;
            V2 edge = s.along.side() * .18f;
            if (!isAsphalt(streetHeight(centre)) || !isAsphalt(streetHeight(centre + edge)) ||
                !isAsphalt(streetHeight(centre - edge)))
            {
                s.oppositeLane[0] = s.oppositeLane[1] = 0;
                break;
            }
        }
    }
    // A two-way stretch between one-way segments would make return
    // traffic cut across the median. Only infer directions on consistent
    // corridors. Short junction connectors can fit inside the turn trims.
    // Edge flags encode the road name, class and bridge status.
    std::unordered_set<int> mixed;
    for (size_t i = 0; i < streets.size(); ++i)
    {
        const auto& s = streets[i];
        if (s.width > .5f && !s.carriagewayDirection() && s.length > 2 * (s.width + .4f))
            mixed.insert(edges[3*i + 2]);
    }
    for (size_t i = 0; i < streets.size(); ++i)
    {
        auto& s = streets[i];
        if (s.carriagewayDirection() && mixed.contains(edges[3*i + 2]))
            s.oppositeLane[0] = s.oppositeLane[1] = 0;
    }
}

V2 Street::corner(int k, int side, bool paving) const
{
    float extra = paving ? Pavement : 0;
    float lateral = side < 0 ? -widths[k].X - extra : widths[k].Y + extra;
    float extension = slope[k] != 0 ? lateral * slope[k] : (k ? 1 : -1) * (width + extra) * .57f;
    return (k ? end : start) + along * extension + along.side() * lateral;
}

// Subtract a convex street footprint, keeping the outside pieces convex so
// they can be triangulated as fans. The edge order is counterclockwise.
using Footprint = std::array<V2, 4>;
using Polygon = vector<V2>;
static Footprint footprint(const Street& s, bool paving)
{
    return {s.corner(0, -1, paving), s.corner(1, -1, paving),
            s.corner(1, 1, paving), s.corner(0, 1, paving)};
}

// Reuse the high-water mark of a tile's clipping buffers. Only the first
// count polygons are live. Two scratch polygons alternate as the inside
// of each cut, so even complex junctions can grow without a vertex limit.
struct PavementClipper
{
    vector<Polygon> pieces{1};
    Polygon inside, next;
    int count = 0;

    void reset(const Footprint& apron)
    {
        pieces[0].assign(apron.begin(), apron.end());
        count = 1;
    }
    void subtract(const Footprint& cut);
};

void PavementClipper::subtract(const Footprint& cut)
{
    for (int j = count - 1; j >= 0; --j)
    {
        auto& piece = pieces[j];
        auto separated = [&](V2 a, V2 b)
        {
            V2 inward = (b - a).side();
            return std::none_of(piece.begin(), piece.end(), [&](V2 p) { return inward.dot(p - a) > 0; });
        };
        if (separated(cut[0], cut[1]) || separated(cut[1], cut[2]) ||
            separated(cut[2], cut[3]) || separated(cut[3], cut[0]))
            continue;
        inside.swap(piece);
        --count;
        if (j != count)
            piece.swap(pieces[count]);
        for (int k = 0; k < 4 && inside.size() >= 3; ++k)
        {
            V2 origin = cut[k], inward = (cut[(k + 1) % 4] - origin).side();
            if (count == int(pieces.size()))
                pieces.emplace_back();
            auto& outside = pieces[count];
            outside.clear();
            next.clear();
            V2 prev = inside.back();
            float d = inward.dot(prev - origin);
            for (V2 p : inside)
            {
                float e = inward.dot(p - origin);
                if ((d < 0 && e > 0) || (d > 0 && e < 0))
                {
                    V2 hit = prev + (p - prev) * (d / (d - e));
                    outside.push_back(hit);
                    next.push_back(hit);
                }
                if (e <= 0)
                    outside.push_back(p);
                if (e >= 0)
                    next.push_back(p);
                prev = p;
                d = e;
            }
            if (outside.size() >= 3)
                ++count;
            inside.swap(next);
        }
    }
}

void City::roadMesh(Block& b)
{
#if defined(WITH_ENGINE) && WITH_ENGINE
    CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaBuildRoadTile);
    CSV_CUSTOM_STAT_GLOBAL(DhakaRoadTiles, 1, ECsvCustomStatOp::Accumulate);
#endif
    b.road = nextRoad++;
    auto& mesh = meshes[b.road];
    const auto vertices = b.ownedEdges.size() * 32;
    mesh.verts.reserve(vertices);
    mesh.normals.reserve(vertices);
    mesh.colors.reserve(vertices);
    mesh.uv.reserve(vertices);
    mesh.roadSize.reserve(vertices);
    mesh.tris.reserve(vertices * 2);
    PavementClipper clipper;
    vector<int> nearby;
    for (int i : b.ownedEdges)
    {
        const Street& s = streets[i / 3];
        Tint info{uint8_t(std::round(s.setback[0] * 100)), uint8_t(std::round(s.setback[1] * 100)),
                  s.basinSeed, uint8_t(s.style)};
        auto vertex = [&](V2 p, float h, V3 normal, float width, float u, float faceWidth = 0)
        {
            mesh.verts.push_back(at(p, h));
            mesh.normals.push_back(normal);
            mesh.colors.push_back(info);
            mesh.uv.push_back({u, (p - s.start).dot(s.along)});
            // Vertical faces use signed half-width instead of length so
            // their paint and joints wrap down from the correct kerb.
            mesh.roadSize.push_back({width, width == 0 ? faceWidth : (s.divided ? -s.length : s.length)});
        };
        auto fan = [&](int first)
        {
            // A cut through a shared corner can round two vertices to the
            // same point. Check the area at Chaos collision precision (cm).
            V3 a = mesh.verts[first] * 100;
            for (int end = first + 2; end < int(mesh.verts.size()); ++end)
            {
                V3 bPoint = mesh.verts[end - 1] * 100, c = mesh.verts[end] * 100;
                auto same = [](V3 p, V3 q) { return p.X == q.X && p.Y == q.Y && p.Z == q.Z; };
                if (same(a, bPoint) || same(a, c) || same(bPoint, c))
                    continue;
                V3 u = bPoint - a, v = c - a;
                V3 cross{u.Y * v.Z - u.Z * v.Y, u.Z * v.X - u.X * v.Z, u.X * v.Y - u.Y * v.X};
                if (cross.dot(cross) > 1.e-8f)
                    mesh.tris.insert(mesh.tris.end(), {first, end - 1, end});
            }
        };
        auto road = footprint(s, false), apron = footprint(s, true);
        int base = int(mesh.verts.size());
        for (int j = 0; j < 4; ++j)
            vertex(road[j], asphaltHeight(s.width), {0, 1, 0}, s.width, j < 2 ? -s.width : s.width);
        fan(base);

        // The carriageway always wins, even over a neighbouring link's verge.
        // Give overlapping pavements to the earlier link to avoid coplanar tiles.
        clipper.reset(apron);
        clipper.subtract(road);
        nearby.clear();
        const Block* previous = nullptr;
        int steps = int(std::ceil(s.length / 4));
        for (int k = 0; k <= steps; ++k)
        {
            V2 p = s.start + (s.end - s.start) * (float(k) / steps);
            const auto& block = blocks.at({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
            if (previous && &block != previous)
                nearby.insert(nearby.end(), previous->edges.begin(), previous->edges.end());
            previous = &block;
        }
        // buildStreets already emits unique edges in order within one block.
        if (!nearby.empty())
        {
            nearby.insert(nearby.end(), previous->edges.begin(), previous->edges.end());
            std::sort(nearby.begin(), nearby.end());
            nearby.erase(std::unique(nearby.begin(), nearby.end()), nearby.end());
        }
        for (int other : nearby.empty() ? previous->edges : nearby)
        {
            if (other == i)
                continue;
            const auto& t = streets[other / 3];
            V2 delta = (t.start + t.end - s.start - s.end) * .5f;
            float reach = (s.length + t.length) * .5f + 5;
            if (delta.dot(delta) <= reach * reach)
                clipper.subtract(footprint(t, other < i));
        }

        for (int j = 0; j < clipper.count; ++j)
        {
            const auto& piece = clipper.pieces[j];
            int first = int(mesh.verts.size());
            for (V2 p : piece)
            {
                V2 d = p - s.start;
                float t = std::clamp(d.dot(s.along) / s.length, 0.f, 1.f);
                V2 spans = s.widths[0] + (s.widths[1] - s.widths[0]) * t;
                float x = d.dot(s.along.side());
                float u = x < 0 ? x + spans.X - s.width : x - spans.Y + s.width;
                vertex(p, PavingHeight, {0, 1, 0}, -s.width, u);
            }
            fan(first);
            // Close the exposed kerb and outer edge down to ground level.
            V2 a = piece.back();
            for (V2 p : piece)
            {
                V2 outward = (a - p).side().unit();
                if ((p - a).length() > .0001f && streetHeight((a + p) * .5f + outward * .001f) != PavingHeight)
                {
                    int side = int(mesh.verts.size());
                    float faceWidth = std::copysign(s.width, ((a + p) * .5f - s.start).dot(s.along.side()));
                    vertex(a, PavingHeight, at(outward), 0, PavingHeight, faceWidth);
                    vertex(p, PavingHeight, at(outward), 0, PavingHeight, faceWidth);
                    vertex(p, TerrainHeight, at(outward), 0, TerrainHeight, faceWidth);
                    vertex(a, TerrainHeight, at(outward), 0, TerrainHeight, faceWidth);
                    fan(side);
                }
                a = p;
            }
        }
    }
}

// Test the same two triangles as the renderer, including clipped medians and
// mitred corners. Road footprints cut through all raised paving at junctions.
float City::streetHeight(V2 p, const Street** surface) const
{
    if (surface)
        *surface = nullptr;
    auto it = blocks.find({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
    float height = TerrainHeight;
    if (it == blocks.end())
        return height;
    const auto& block = it->second;
    std::span<const int> candidates(block.edges);
    if (!block.surfaceEdges.empty())
    {
        constexpr int side = Block::SurfaceSide;
        int x = int(std::floor(p.X * (side / 16.f))) - it->first.first * side;
        int y = int(std::floor(p.Y * (side / 16.f))) - it->first.second * side;
        int cell = y * side + x;
        const auto& offsets = block.surfaceOffsets;
        candidates = std::span<const int>(block.surfaceEdges).subspan(offsets[cell], offsets[cell + 1] - offsets[cell]);
    }
    for (int i : candidates)
    {
        const Street& s = streets[i / 3];
        V2 delta = p - s.start;
        float t = delta.dot(s.along);
        if (std::abs(delta.dot(s.along.side())) > s.width + Pavement ||
            t < -StreetEndMargin || t > s.length + StreetEndMargin)
            continue;
        auto contains = [&](bool paving)
        {
            V2 a = s.corner(0, -1, paving), b = s.corner(1, -1, paving);
            V2 c = s.corner(1, 1, paving), d = s.corner(0, 1, paving);
            auto left = [&](V2 u, V2 v) { return (v - u).side().dot(p - u) >= 0; };
            return left(a, c) ? left(c, d) && left(d, a) : left(a, b) && left(b, c);
        };
        if ((height == PavingHeight || height < asphaltHeight(s.width)) && contains(false))
            height = asphaltHeight(s.width);
        else if (height == TerrainHeight && contains(true))
            height = PavingHeight;
        else
            continue;
        if (surface)
            *surface = &s;
    }
    // Keep the same underlying link for weather and routes. The concrete
    // wedge runs from the gutter up to the existing vertical kerb face.
    if (isAsphalt(height))
        for (int j : it->second.ramps)
        {
            const auto& ramp = sites[j];
            V2 f = forward(ramp.yaw), v = p - ramp.point;
            float t = .5f + v.dot(f) / ramp.d;
            if (t >= 0 && t <= 1 && std::abs(v.dot(f.side())) <= ramp.w * .5f)
                return height + ramp.h * t;
        }
    return height;
}

// Substep the footprint so a slow frame cannot carry the walker through a shop.
V2 Transport::walk(V2 start, V2 delta, WalkCache* cache) const
{
    int steps = std::max(1, int(std::ceil(delta.length() / .055f)));
    const V2 stride = delta * (1.f / steps);
    // A walk to shelter can take 23 substeps with two collision passes
    // each. Build the same ordered list once per neighbourhood.
    WalkCache local;
    auto& blocks = (cache ? *cache : local).blocks;
    V2 p = start;
    for (int step = 0; step < steps; ++step)
    {
        int blockX = int(std::floor(p.X / 16)), blockY = int(std::floor(p.Y / 16));
        auto [entry, fresh] = blocks.try_emplace(std::pair{blockX, blockY});
        auto& obstacles = entry->second;
        if (fresh)
        {
            obstacles.reserve(traffic.size() + buses.size());
            auto collect = [&](V2 origin, V2 f, float halfWidth, float halfDepth)
            {
                obstacles.push_back({origin, f, halfWidth, halfDepth});
            };
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                {
                    auto it = city.blocks.find({blockX + x, blockY + y});
                    if (it == city.blocks.end())
                        continue;
                    for (const auto& post : it->second.signals)
                        collect(post.point, post.approach, .04f, .04f);
                    for (int j : it->second.sites)
                        streetFootprints(city, city.sites[j], collect);
                }
            // Use live positions, including traffic outside the camera frustum.
            for (const auto& car : shuttles)
            {
                auto size = city.meshes.at(car.model).size * (.5f * car.scale());
                collect(car.pos, car.dir, size.X, size.Z);
            }
            for (const auto& car : traffic)
            {
                auto size = city.meshes.at(car.model).size * (.5f * car.scale());
                collect(car.pos, car.dir, size.X, size.Z);
            }
            for (const auto& [id, player] : players)
                if (player->sedan.model && !player->avatar.driving)
                    collect(player->sedan.pos, player->sedan.dir, .16f, .39f);
            for (const auto& service : buses)
            {
                V2 dir;
                V2 pos = city.busPosition(service, dir);
                collect(pos, dir, .303f, .844f);
            }
        }
        V2 trial = p + stride;
        auto resolve = [&](V2 origin, V2 f, float halfWidth, float halfDepth)
        {
            V2 d = trial - origin;
            if (d.dot(d) > 36)
                return;
            V2 r = f.side();
            float x = d.dot(r), z = d.dot(f);
            float side = std::abs(x) - halfWidth, end = std::abs(z) - halfDepth;
            constexpr float skin = .071f;
            if (side >= skin || end >= skin)
                return;
            V2 a = r * (x < 0 ? -1.f : 1.f), b = f * (z < 0 ? -1.f : 1.f);
            if (side > 0 && end > 0)
            {
                V2 corner = a * side + b * end;
                if (corner.length() < skin)
                    trial = trial + corner.unit() * skin - corner;
            }
            else
                trial = trial + (side > end ? a * (skin - side) : b * (skin - end));
        };
        for (int pass = 0; pass < 2; ++pass)
            for (const auto& o : obstacles)
                resolve(o.point, o.axis, o.width, o.depth);
        if (!walkableGround(city, trial))
            break;
        p = trial;
    }
    return p;
}

// Keep the detour relative to the scheduled path so it naturally rejoins
// after the pool. Never step out into traffic or through a shop to stay dry.
V2 Transport::avoidPuddle(V2 feet, V2 dir, WalkCache* cache) const
{
    if (sim.weather.puddles <= 0)
        return feet;
    const Street* surface;
    if (city.streetHeight(feet, &surface) != PavingHeight)
        return feet;
    V2 side = surface->along.side();
    if ((feet - surface->start).dot(side) < 0)
        side = side * -1;
    float depth = surface->waterDepth(feet, sim.weather);
    float ahead = surface->waterDepth(feet + dir * .22f, sim.weather);
    float offset = std::min(.28f, std::max(depth, ahead * .65f) / 30);
    if (offset < .005f)
        return feet;
    V2 target = feet + side * offset;
    if (city.streetHeight(target) != PavingHeight || city.waterDepth(target, sim.weather) > depth ||
        (walk(feet, side * offset, cache) - target).length() > .01f)
        return feet;
    return target;
}

// A map click can be midway along a long link. Project onto both sidewalks
// and reject spots hidden under crossing streets or occupied by scenery.
V2 Transport::nearestSidewalk(V2 p) const
{
    V2 best = p;
    float score = 1e30f;
    for (const auto& s : city.streets)
    {
        float t = (p - s.start).dot(s.along);
        V2 nearest = s.start + s.along * std::clamp(t, 0.f, s.length);
        if ((nearest - p).length() > score + s.width + WalkingOffset)
            continue;
        float a = std::min(s.length * .45f, s.setback[0] + .52f);
        float b = std::min(s.length * .45f, s.setback[1] + .52f);
        t = std::clamp(t, a, s.length - b);
        V2 widths = s.widths[0] + (s.widths[1] - s.widths[0]) * (t / s.length);
        for (float offset : {-widths.X - WalkingOffset, widths.Y + WalkingOffset})
        {
            V2 point = s.start + s.along * t + s.along.side() * offset;
            float dist = (point - p).length();
            if (dist >= score || city.streetHeight(point) != PavingHeight)
                continue;
            if ((walk(point, {}) - point).length() > .001f)
                continue;
            score = dist;
            best = point;
        }
    }
    return best;
}

namespace
{
// Route distance always stays in map metres, including on the return leg.
// Keeping the original cumulative distances preserves bus fares and saves.
struct Leg
{
    const Street& street;
    bool reversed;
    V2 direction() const { return street.along * (reversed ? -1 : 1); }
    float trim(bool end) const
    {
        return std::min(street.length * .45f, std::max(street.width + .4f, street.setback[end != reversed] + .36f));
    }
    V2 sample(float t, TravelWay way, int sign) const
    {
        float f = reversed ? 1 - t : t;
        V2 widths = street.widths[0] * (1 - f) + street.widths[1] * f;
        float offset;
        if (way == TravelWay::Lane)
        {
            // Routes are bidirectional even when each carriageway has its
            // own graph edge. Keep through traffic in the outer left lane
            // and place the reverse leg in the far side's inner lane.
            int direction = reversed ? -sign : sign;
            if (street.carriagewayDirection() == -direction)
                offset = street.oppositeLane[0] * (1 - f) + street.oppositeLane[1] * f;
            else
                offset = (widths.Y - widths.X) * .5f -
                         direction * ((widths.X + widths.Y) * .25f - street.parkingWidth(direction) * .5f);
        }
        else
        {
            // Keep the same pavement on the way home. Prefer the outer
            // pavement when the facing curb was clipped against a median.
            V2 sum = street.widths[0] + street.widths[1];
            bool right = sum.X == sum.Y ? !reversed : sum.Y > sum.X;
            offset = right ? widths.Y + WalkingOffset : -widths.X - WalkingOffset;
        }
        return street.start + street.along * (street.length * f) + street.along.side() * offset;
    }
};
} // namespace

V2 City::followStreet(const Route& route, float distance, int sign, TravelWay way, V2& dir,
                      Crossing* crossing) const
{
    if (crossing)
        *crossing = {};
    const auto& pathNodes = route.nodes;
    if (pathNodes.size() < 2)
    {
        dir = {0, -1};
        return pathNodes.empty() ? V2{} : nodes[pathNodes.front()] * Units;
    }
    auto leg = [&](int index)
    {
        int a = pathNodes[index], b = pathNodes[index + 1];
        const auto& links = graph[a];
        auto it = std::find(links.begin(), links.end(), b);
        if (it == links.end())
            throw std::runtime_error("Route leaves the street graph");
        int id = arms[a][it - links.begin()];
        return Leg{streets[id], edges[id * 3] != a};
    };
    const auto& lengths = route.cumulative;
    distance = std::clamp(distance, 0.f, route.length());
    int i = int(std::lower_bound(lengths.begin() + 1, lengths.end() - 1, distance) - lengths.begin()) - 1;
    Leg current = leg(i);
    float progress = (distance - lengths[i]) / (lengths[i + 1] - lengths[i]);
    float along = progress * current.street.length;
    int join = -1;
    if (i > 0 && along < current.trim(false))
        join = i;
    else if (i + 2 < int(pathNodes.size()) && current.street.length - along < current.trim(true))
        join = i + 1;
    if (join < 0)
    {
        dir = current.direction() * sign;
        return current.sample(progress, way, sign);
    }

    Leg in = leg(join - 1), out = leg(join);
    float before = in.trim(true), after = out.trim(false);
    float delta = join == i ? along : along - current.street.length;
    float t = (before + delta) / (before + after);
    V2 a = in.sample(1 - before / in.street.length, way, sign);
    V2 b = out.sample(after / out.street.length, way, sign);
    V2 f = in.direction(), g = out.direction();
    int node = pathNodes[join];
    V2 origin = nodes[node] * Units;
    auto orient = [&](V2 d) { dir = (d.dot(d) > 1e-9f ? d.unit() : f) * sign; };

    // Walk around the junction perimeter. Each intervening arm contributes
    // a curb-to-curb crossing at the centre of its painted zebra bands.
    if (way == TravelWay::Sidewalk && arms[node].size() >= 3)
    {
        int side = (a - origin).dot(f.side()) > 0 ? 1 : -1;
        if ((b - origin).dot(g.side()) * side > 0)
        {
            auto angle = [&](V2 v)
            {
                float radians = std::atan2(v.dot(f.side()) * side, -v.dot(f));
                return radians < 0 ? radians + 6.2831853f : radians;
            };
            float sweep = angle(g);
            vector<std::pair<float, int>> cross;
            for (int id : arms[node])
            {
                const auto& s = streets[id];
                if (&s == &in.street || &s == &out.street)
                    continue;
                V2 v = s.along * (edges[3 * id] == node ? 1 : -1);
                float rotation = angle(v);
                if (rotation < sweep)
                    cross.emplace_back(rotation, id);
            }
            if (!cross.empty())
            {
                std::sort(cross.begin(), cross.end());
                vector<V2> points{a};
                for (auto [rotation, id] : cross)
                {
                    const Street& s = streets[id];
                    int k = edges[3 * id] == node ? 0 : 1;
                    V2 v = s.along * (k ? -1 : 1);
                    float depth = std::min(s.length * .48f, s.setback[k] + .25f);
                    V2 centre = origin + v * depth;
                    V2 widths = s.widths[k] + (s.widths[1 - k] - s.widths[k]) * (depth / s.length);
                    if (k)
                        std::swap(widths.X, widths.Y);
                    V2 left = centre - v.side() * (widths.X + .12f);
                    V2 rightCurb = centre + v.side() * (widths.Y + .12f);
                    points.push_back(side > 0 ? rightCurb : left);
                    points.push_back(side > 0 ? left : rightCurb);
                }
                points.push_back(b);
                float length = 0;
                for (size_t j = 1; j < points.size(); ++j)
                    length += (points[j] - points[j - 1]).length();
                float remaining = t * length;
                for (size_t j = 1; j < points.size(); ++j)
                {
                    V2 d = points[j] - points[j - 1];
                    float span = d.length();
                    if (remaining <= span || j + 1 == points.size())
                    {
                        // Odd segments approach or leave a kerb. Even segments cross an arm.
                        if (crossing && j % 2 == 0)
                        {
                            float walked = sign > 0 ? remaining : span - remaining;
                            *crossing = {cross[j / 2 - 1].second, (points[j - 1] + points[j]) * .5f,
                                         walked * (before + after) / (length * Units)};
                        }
                        orient(d);
                        return points[j - 1] + d.unit() * remaining;
                    }
                    remaining -= span;
                }
            }
        }
    }
    // Cubic turn with tangents parallel to the incoming and outgoing lanes.
    // Limit handles for short links and tight inside turns.
    float handle = std::min((b - a).length() * .42f, std::min(before, after) * .75f);
    V2 c = a + f * handle, d = b - g * handle;
    float u = 1 - t;
    orient((c - a) * (u * u) + (d - c) * (2 * u * t) + (b - d) * (t * t));
    return a * (u * u * u) + c * (3 * u * u * t) + d * (3 * t * t * u) + b * (t * t * t);
}

V2 City::busPosition(const Bus& service, V2& dir) const
{
    float distance = service.express ? Transit::along(service.route.length(), service.distance) : service.distance;
    return followStreet(service.route, distance, service.sign, TravelWay::Lane, dir);
}
} // namespace Dhaka

namespace Dhaka
{
// Signed clearance on the best separating axis of the two oriented
// footprints. Use the same conservative sedan bounds for bays and live traffic.
static float sedanGap(V2 pos, V2 dir, V2 obstacle, V2 axis, float width, float length)
{
    V2 delta = pos - obstacle;
    auto gap = [&](V2 a)
    {
        float car = .175f * std::abs(a.dot(dir.side())) + .39f * std::abs(a.dot(dir));
        float other = width * std::abs(a.dot(axis.side())) + length * std::abs(a.dot(axis));
        return std::abs(a.dot(delta)) - car - other;
    };
    return std::max({gap(dir), gap(dir.side()), gap(axis), gap(axis.side())});
}

// Each block indexes complete road verges, even if the bay straddles a tile.
static bool overlapsParking(const City& city, V2 pos, V2 dir)
{
    auto block = city.blocks.find({int(std::floor(pos.X / 16)), int(std::floor(pos.Y / 16))});
    if (block == city.blocks.end())
        return false;
    for (int edge : block->second.edges)
    {
        int first = city.streets[edge / 3].firstParked;
        if (first < 0)
            continue;
        for (int j : {first, first + 1})
        {
            const auto& site = city.sites[j];
            if (sedanGap(pos, dir, site.point, forward(site.yaw), site.w * .5f, site.d * .5f) <= .015f)
                return true;
        }
    }
    return false;
}

Vehicle City::parkedSedan(V2 entrance) const
{
    // Park parallel to the closest kerb, facing with left-hand traffic.
    Vehicle sedan;
    float best = 1e30f;
    for (const Street& s : streets)
    {
        if (s.length < 1)
            continue;
        float t = std::clamp((entrance - s.start).dot(s.along), .48f, s.length - .48f);
        V2 axis = s.start + s.along * t;
        if ((axis - entrance).length() > best + s.width)
            continue;
        V2 widths = s.widths[0] + (s.widths[1] - s.widths[0]) * (t / s.length);
        for (int sign : {-1, 1})
        {
            float offset = sign > 0 ? .2f - widths.X : widths.Y - .2f;
            V2 pos = axis + s.along.side() * offset;
            float score = (pos - entrance).length();
            if (score < best && isAsphalt(streetHeight(pos)) && !overlapsParking(*this, pos, s.along))
            {
                sedan.model = 38;
                sedan.pos = pos;
                // Both kerbs face the same way on a divided road.
                int direction = s.carriagewayDirection();
                sedan.dir = s.along * (direction ? direction : sign);
                best = score;
            }
        }
    }
    return sedan;
}

void PlayerState::initTransport(V2 entrance)
{
    if (!sedan.model)
        sedan = city.parkedSedan(entrance);
    world.transport.publicService(entrance);
}

void Transport::publicService(V2 entrance)
{
    for (const auto& bus : buses)
        if (bus.publicLine)
            return;
    int start = city.closest(entrance * (1 / Units));
    vector<std::pair<float, int>> options;
    for (int i = 0; i < int(city.places.size()); ++i)
    {
        float distance = (city.places[i].spawn - entrance).length() / Units;
        options.emplace_back(std::abs(distance - 1500), i);
    }
    std::sort(options.begin(), options.end());
    for (auto [score, place] : options)
    {
        int end = city.closest(city.places[place].spawn * (1 / Units));
        Route route = city.path(start, end);
        if (route.nodes.empty() || route.length() < 300)
            continue;
        buses.push_back({std::move(route)});
        auto& bus = buses.back();
        bus.publicLine = true;
        bus.indexStops(city);
        bus.driver.dwell = 60;
        break;
    }
}

void PlayerState::drive(const Request& input)
{
    const auto& population = world.population;
    const auto& transport = world.transport;
    auto& motor = sedan.driver;
    // Use the same contact patches as drawVehicle. The bumpers may
    // overhang a kerb during a turn, but the wheels must stay on asphalt.
    V2 patches[4];
    for (int i : {0, 1})
    {
        const auto& axle = city.meshes.at(axleMesh(sedan.model, i));
        float along = axle.pivot.Z * sedan.scale(), track = halfTrack(axle) * sedan.scale();
        patches[2 * i] = {along, -track};
        patches[2 * i + 1] = {along, track};
    }
    auto onRoad = [&](V2 pos, V2 dir)
    {
        for (V2 patch : patches)
            if (!isAsphalt(city.streetHeight(pos + dir * patch.X + dir.side() * patch.Y)))
                return false;
        return isAsphalt(city.streetHeight(pos));
    };
    float previous = motor.velocity;
    float dt = std::clamp(input.Dt, 0.f, .25f);
    float grip = 1 - .26f * sim.weather.wetness;
    motor.braking = previous * input.Vertical < 0;
    // Brake to rest before engaging the opposite gear. Integrate only up
    // to the target speed, then coast at that speed for the rest of the tick.
    float target = motor.braking ? 0 : input.Vertical * (input.Vertical < 0 ? 4.f : 16.f) * sim.weather.trafficFactor();
    float rate = motor.braking ? 12 * grip : input.Vertical ? 6 : 4;
    float ramp = std::min(dt, std::abs(target - previous) / rate);
    motor.velocity = previous + std::clamp(target - previous, -rate * dt, rate * dt);
    if (std::abs(motor.velocity - target) < .0001f)
        motor.velocity = target;
    motor.steering = std::atan((patches[2].X - patches[0].X) * 88 * Rad * input.Horizontal);
    motor.indicator = int(input.Horizontal);
    motor.brake = motor.braking ? Brake::Queue : Brake::None;
    float distance = (motor.velocity * dt + (previous - motor.velocity) * .5f * ramp) * Units;
    int steps = std::max(1, int(std::ceil(std::abs(distance) / .02f)));
    float step = distance / steps;
    for (int i = 0; i < steps && step != 0; ++i)
    {
        V2 dir = forward(sedan.dir.yaw() + input.Horizontal * step * 88);
        V2 next = sedan.pos + dir * step;
        if (!onRoad(next, dir))
        {
            // Scrub speed into the kerb and slide along the street. Ease the
            // heading back toward the tangent instead of snapping to it.
            const Street* road = nullptr;
            // At a junction the highest strip under the centre may be
            // perpendicular to the car. Follow the entry or exit lane
            // still supporting the wheels instead.
            float alignment = 0;
            for (float z : {0.f, -.34f, .34f})
            {
                const Street* surface;
                city.streetHeight(sedan.pos + sedan.dir * z, &surface);
                if (surface && std::abs(sedan.dir.dot(surface->along)) > std::abs(alignment))
                {
                    road = surface;
                    alignment = sedan.dir.dot(surface->along);
                }
            }
            if (std::abs(alignment) < .25f)
            {
                motor.velocity = 0;
                motor.braking = true;
                break;
            }
            V2 tangent = road->along * (alignment < 0 ? -1.f : 1.f);
            float turn = std::remainder(tangent.yaw() - sedan.dir.yaw(), 360.f);
            float limit = std::abs(step) * 100;
            dir = forward(sedan.dir.yaw() + std::clamp(turn, -limit, limit));
            float loss = std::exp(-std::abs(step) * (1 + 4 * (1 - std::abs(alignment))));
            motor.velocity *= loss;
            step *= loss;
            next = sedan.pos + tangent * (step * std::abs(alignment));
            if (!onRoad(next, dir))
            {
                // At a bend either corner may meet the kerb first. Search
                // both sides for the nearest legal centre, trying to keep
                // the requested turn before falling back to a straight roll.
                V2 normal = tangent.side();
                if ((sedan.pos - road->start).dot(normal) > 0)
                    normal = normal * -1;
                auto fit = [&]()
                {
                    float reach = onRoad(sedan.pos, sedan.dir) ? std::abs(step) : .09f;
                    int samples = std::max(1, int(std::ceil(reach / .004f)));
                    V2 requested = forward(sedan.dir.yaw() + input.Horizontal * step * 88);
                    for (int n = 0; n <= samples; ++n)
                        for (float side : {1.f, -1.f})
                        {
                            V2 centre = next + normal * (side * reach * n / samples);
                            for (V2 heading : {requested, dir, sedan.dir})
                                if (onRoad(centre, heading))
                                {
                                    dir = heading;
                                    next = centre;
                                    return true;
                                }
                        }
                    return false;
                };
                if (!fit())
                {
                    motor.velocity = 0;
                    motor.braking = true;
                    break;
                }
            }
        }
        auto blocked = [&](V2 pos, V2 f, float width, float length)
        {
            V2 delta = next - pos;
            if (delta.dot(delta) > 4)
                return false;
            float gap = sedanGap(next, dir, pos, f, width, length);
            // If another agent entered our margin, still allow backing out.
            return gap < .005f && gap < sedanGap(sedan.pos, sedan.dir, pos, f, width, length);
        };
        bool clear = !overlapsParking(city, next, dir);
        for (const auto& [id, mind] : population.nearby)
        {
            const auto& person = population.people[id];
            // Allow a stride into the lane between population updates.
            // Keep the margin independent of the road's compass bearing.
            if (person.journey.leg != JourneyStage::OnBus && person.journey.leg != JourneyStage::Rickshaw &&
                blocked(person.pos, dir, .10f + .16f * dt, .10f))
                clear = false;
        }
        for (const auto& other : transport.traffic)
        {
            auto size = city.meshes.at(other.model).size * (.5f * other.scale());
            if (blocked(other.pos, other.dir, size.X, size.Z))
                clear = false;
        }
        for (const auto& bus : transport.buses)
        {
            V2 f;
            V2 point = city.busPosition(bus, f);
            if (blocked(point, f, .303f, .844f))
                clear = false;
        }
        if (!clear)
        {
            motor.velocity = 0;
            motor.braking = true;
            break;
        }
        motor.rolling += std::copysign((next - sedan.pos).length(), step);
        sedan.dir = dir;
        sedan.pos = next;
    }
    // Match the ambient suspension without pitching violently on a collision.
    if (dt > 0)
    {
        float load = std::clamp((motor.velocity - previous) / dt, -7.f, 7.f);
        motor.acceleration += (load - motor.acceleration) * (1 - std::exp(-9 * dt));
    }
    avatar.center = sedan.pos;
    avatar.yaw = sedan.dir.yaw();
}
} // namespace Dhaka
