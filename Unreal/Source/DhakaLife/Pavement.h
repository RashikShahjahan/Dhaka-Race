#pragma once
#include "Simulation.h"

namespace Dhaka
{
bool clearPad(const City& city, const Site& pad, int support = -1);
void addPad(City& city, Site pad);

constexpr float WalkingOffset = .32f;

// Bridges and raised pavements can cross a water texel. Bare terrain
// there cannot support a walker, a shopkeeper or a customer.
inline bool walkableGround(const City& city, V2 point)
{
    int x = int((.46f + point.X / 2560) * 4096), y = int((.435f + point.Y / 2560) * 4096);
    return x >= 0 && y >= 0 && x < 4096 && y < 4096 &&
           (city.water[(4095 - y) * 4096 + x] <= 148 || city.streetHeight(point) != TerrainHeight);
}

// One set of footprints for the player, passing crowd and shoulder camera.
// Poles support a span at the ends only. The middle remains walkable.
template<class Visit>
void streetFootprints(const City& city, const Site& site, Visit visit)
{
    V2 axis = forward(site.yaw);
    if (site.solid())
        visit(site.point, axis, site.w * .5f, site.d * .5f);
    else if (site.model == 22)
    {
        for (float end : {-.5f, .5f})
            visit(site.point + axis * (site.d * end), axis, .032f, .032f);
    }
    else if (site.model == 17 || site.model == 18 || site.model == 20)
    {
        const auto& base = city.streetBases[site.model - 17];
        V2 centre = site.point + axis.side() * (base.offset.X * site.w) + axis * (base.offset.Y * site.d);
        visit(centre, axis, std::clamp(base.half.X * site.w, .018f, .12f),
                            std::clamp(base.half.Y * site.d, .018f, .12f));
    }
}

struct PavementObstacle
{
    V2 point, axis;
    float width, depth; // half extents
};

// Valid while traffic is stationary, for instance during one crowd draw.
// Keep block and obstacle order identical to individual player walks.
struct WalkCache
{
    std::map<std::pair<int, int>, vector<PavementObstacle>> blocks;
};

// Find a lateral gap on the same pavement. Ease out before an obstacle
// and rejoin the original route after it, without advancing the timetable.
inline bool passOnPavement(const City& city, const vector<PavementObstacle>& obstacles,
                           V2& point, V2 outward, float previous)
{
    struct Interval { float lo, hi; };
    vector<Interval> blocked;
    V2 along = outward.side();
    for (const auto& o : obstacles)
    {
        V2 d = o.point - point;
        float reach = o.width + o.depth + .85f;
        if (d.dot(d) > reach * reach)
            continue;
        float c = std::abs(outward.dot(o.axis)), s = std::abs(along.dot(o.axis));
        float gap = std::abs(d.dot(along)) - o.width * c - o.depth * s;
        if (gap >= .46f)
            continue;
        float t = std::clamp((.46f - gap) / .36f, 0.f, 1.f);
        float radius = (o.width * s + o.depth * c + .076f) * t * t * (3 - 2 * t);
        float offset = d.dot(outward);
        if (std::abs(offset) < radius + .41f)
            blocked.push_back({offset - radius, offset + radius});
    }
    float left = 0, right = 0;
    // Merge just the intervals connected to the nominal walking line.
    for (size_t i = 0; i < blocked.size(); ++i)
    {
        float a = left, b = right;
        for (auto span : blocked)
            if (span.lo < right && span.hi > left)
            {
                left = std::min(left, span.lo);
                right = std::max(right, span.hi);
            }
        if (a == left && b == right)
            break;
    }
    // Keep the same passing side when the two gaps are similar.
    float bias = std::clamp(previous, -.12f, .12f);
    if (std::abs(left - bias) < std::abs(right - bias))
        std::swap(left, right);
    for (float shift : {right, left})
    {
        if (std::abs(shift) > .41f)
            continue;
        V2 target = point + outward * shift;
        if (city.streetHeight(target) != PavingHeight)
            continue;
        if (std::abs(shift) > .1f && city.streetHeight(point + outward * (.5f * shift)) != PavingHeight)
            continue;
        point = target;
        return true;
    }
    return false;
}
} // namespace Dhaka
