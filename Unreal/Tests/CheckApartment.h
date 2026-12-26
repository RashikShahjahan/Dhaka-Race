#pragma once
#include "Apartment.h"
#include "Life.h"
#include "Stairs.h"
#include <cassert>

static void checkStairs()
{
    using namespace Dhaka;
    using namespace Stairs;
    assert(weight({2.2f, -1, 9}) == 0); // lift
    for (float yaw : {30.f, 45.f, 135.f, 210.f})
    {
        const V2 back = forward(yaw);
        for (int side : {0, 1})
        {
            const float z = edge(8 + 2 * side) + Depth * .94f;
            const auto start = foot(at({0, -z}), yaw, 1, side);
            assert(start.planted);
            for (float d : {-.21f, .21f})
            {
                const auto next = foot(at(V2{0, -z} + back * d), yaw, 1, side);
                const auto delta = next.sole - start.sole;
                assert(next.planted && delta.dot(delta) < .000001f);
            }
        }
    }
    for (int direction : {-1, 1})
    {
        Step last[2]{};
        int plants[2]{};
        for (int sample = 0; sample <= 1000; ++sample)
        {
            const float z = direction > 0 ? Top + sample * .005f : Bottom - sample * .005f;
            const V3 p{0, (Top - z) * .6f, z};
            assert(weight(p) == 1);
            const float yaw = direction > 0 ? 180.f : 0.f;
            for (int side : {0, 1})
            {
                const Step now = foot(p, yaw, 1, side);
                const int upper = int(std::floor((now.sole.Z - .127f - Top) / Depth));
                assert(now.sole.Y >= height(upper) - .00001f); // toe and heel clear each riser
                if (now.planted)
                {
                    assert(std::abs(now.sole.Y - height(upper)) < .00001f);
                    if (last[side].planted)
                        assert((now.sole - last[side].sole).flat().length() < .00001f);
                    else
                        ++plants[side];
                }
                const Step rest = foot(p, yaw, 0, side);
                assert(rest.planted && rest.sole.Y == height(int(std::floor((rest.sole.Z - Top) / Depth))));
                if (now.planted)
                    for (float blend : {.75f, .5f, .25f, 0.f})
                    {
                        V3 drift = foot(p, yaw, blend, side).sole - now.sole;
                        assert(drift.dot(drift) < .000001f);
                    }
                last[side] = now;
            }
            assert(last[0].planted || last[1].planted);
        }
        assert(plants[0] >= 4 && plants[1] >= 4);
    }
}

// Exercise the same geometry as Scene::apartment independently of the current
// save. Upgrading a room must keep the serving surfaces and walkable area.
static void checkApartment()
{
    using namespace Dhaka;
    checkStairs();
    // Flood the actual walkable floor from the spawn, including the narrow
    // passage beside the bed. Each furnishing needs a reachable E prompt.
    Game g;
    g.avatar.inside = true;
    g.household.profile.district = 0;
    auto& home = g.avatar.home;
    vector<V3> reachable{home.pos};
    bool visited[35][29]{}, found[Garden + 1]{};
    for (size_t i = 0; i < reachable.size(); ++i)
    {
        home.pos = reachable[i];
        auto prompt = g.homePrompt();
        if (prompt.kind == Target::Home && prompt.id <= Garden)
        {
            assert(prompt.marker.Y > 0 && (prompt.marker.flat() - home.pos.flat()).length() < 2.1f);
            found[prompt.id] = true;
        }
        for (V2 step : {V2{.25f, 0}, {-.25f, 0}, {0, .25f}, {0, -.25f}})
        {
            V3 v = home.pos + at(step);
            if (v.Z > 3.4f || !home.clear(v.X, v.Z))
                continue;
            auto& seen = visited[int((v.X + 4.25f) * 4)][int((v.Z + 3.25f) * 4)];
            if (!seen)
                reachable.push_back(v);
            seen = true;
        }
    }
    for (Task task : {Cook, Sleep, Shower, Read, Work, Garden})
        assert(found[task]);

    for (int palette = 0; palette < 3; ++palette)
        for (int choice = 0; choice < 16; ++choice)
        {
            int upgrades = (choice & 3) | ((choice & 12) << 1);
            assert(Apartment::model(palette, upgrades) == 500 + palette * 16 + choice);
            Mesh m;
            Apartment::Furnishings(m, palette).build(upgrades);
            auto count = m.verts.size();
            assert(count && count == m.normals.size() && count == m.uv.size() && count == m.colors.size());
            assert(m.tris.size() % 3 == 0 && !m.tris.empty());
            for (size_t i = 0; i < count; ++i)
            {
                V3 v = m.verts[i], n = m.normals[i];
                assert(std::isfinite(v.dot(v)) && std::abs(n.dot(n) - 1) < .002f);
                // Neither furniture nor a new ornament should stand in the
                // doorway, the stove approach or either side of the table.
                if (v.Y > .05f && v.Y < 1.78f && std::abs(v.X) <= 4.25f && v.Z >= -3.25f && v.Z < HomeWalk::threshold)
                    assert(HomeWalk::furniture(v.X, v.Z));
            }
            for (int index : m.tris)
                assert(size_t(index) < count);
            auto top = [&](float x, float z)
            {
                float highest = -1;
                for (size_t i = 0; i < m.tris.size(); i += 3)
                {
                    V3 a = m.verts[m.tris[i]], b = m.verts[m.tris[i + 1]], c = m.verts[m.tris[i + 2]];
                    if (a.Y != b.Y || a.Y != c.Y || a.Y <= highest)
                        continue;
                    // A point lies in the triangle if it is on the same side
                    // of every edge, independent of the winding.
                    auto side = [&](V3 p, V3 q) { return (p.X - x) * (q.Z - z) - (q.X - x) * (p.Z - z); };
                    float u = side(a, b), v = side(b, c), w = side(c, a);
                    if (std::min({u, v, w}) >= 0 || std::max({u, v, w}) <= 0)
                        highest = a.Y;
                }
                return highest;
            };
            assert(std::abs(top(-2.23f, 3.31f) - .94f) < .001f);
            for (float x : {-1.04f, -.56f, -.08f})
                assert(std::abs(top(x, .42f) - .81f) < .001f);
        }
}
