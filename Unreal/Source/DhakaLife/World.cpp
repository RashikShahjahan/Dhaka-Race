#include "Life.h"
#include <set>

namespace Dhaka
{
void Game::view(V3 target, float angle, float pitch, float size, bool ortho)
{
    V2 f = forward(angle);
    right = f.side();
    float c = std::cos(pitch * Rad), s = std::sin(pitch * Rad);
    V3 dir = at(f * c, -s);
    camera = {target - dir * (ortho ? size + 32 : size / .41421356f),
              dir,
              at(f * s, c),
              45,
              2 * size * screen.X / screen.Y,
              int(ortho),
              float(clock % 1440)};
}
V2 Game::project(V3 p) const
{
    V3 d = p - camera.Position;
    float depth = d.dot(camera.Forward);
    if (depth <= .01f)
        return {-10000, -10000};
    float factor = camera.Ortho ? screen.X / camera.Width : screen.Y / (.82842712f * depth);
    return screen * .5f + V2{d.flat().dot(right), -d.dot(camera.Up)} * factor;
}
V2 Game::ground(V2 p) const
{
    auto d = p - screen * .5f;
    if (camera.Ortho)
        return camera.Position.flat() + (right * d.X - camera.Up.flat() * d.Y) * (camera.Width / screen.X);
    V3 ray = camera.Forward + (at(right * d.X) - camera.Up * d.Y) * (.82842712f / screen.Y);
    return (camera.Position + ray * (-camera.Position.Y / std::min(-.01f, ray.Y))).flat();
}
bool Game::waterInView() const
{
    if (inside || camera.Ortho || water.empty())
        return false;
    // Sample the projected terrain instead of paying for a second view on
    // every street. Require more than a single distant shoreline pixel.
    int wetSamples = 0;
    for (int row = 0; row < 12; ++row)
        for (int col = 0; col < 20; ++col)
        {
            V2 p = ground({(col + .5f) * screen.X / 20, (row + .5f) * screen.Y / 12});
            if ((p - center).length() > 24)
                continue;
            int x = int((.46f + p.X / 2560) * 4096), y = int((.435f + p.Y / 2560) * 4096);
            if (x >= 0 && y >= 0 && x < 4096 && y < 4096 &&
                water[(4095 - y) * 4096 + x] > 148 && ++wetSamples >= 3)
                return true;
        }
    return false;
}
Draw& Game::draw(int id, V3 p, float angle, V3 scale)
{
    V2 f = forward(angle);
    draws.push_back(
        {id, images.count(id) ? id : 0, 0, p, at(f.side() * scale.X), {0, scale.Y, 0}, at(f * scale.Z)});
    return draws.back();
}
void Game::actor(int model, V3 p, float angle, float scale, int clip, int who)
{
    auto& d = draw(50 + model, p, angle, {scale, scale, scale});
    if (who >= 0)
    {
        d.Cloth = people[who].cloth;
        d.Trim = people[who].trim;
    }
    if (clip == 2)
    {
        d.Y = d.Z;
        d.Z = {0, -scale, 0};
    }
    float phase = seconds / (clip == 1 ? .924f : 6.283185f) + std::max(0, who) % 61 * .17f;
    d.pose = clip * 32 + int((phase - std::floor(phase)) * 32);
}
// Plan a route only when the station changes. Quarter-metre cells keep paths
// clear of the bed, dining table and kitchen while the clock advances.
static vector<V3> routeHome(V3 start, V3 goal)
{
    auto cell = [](V3 p) { return (13 + int(std::round(4 * p.Z))) * 35 + 17 + int(std::round(4 * p.X)); };
    auto world = [](int index) { return V3{.25f * (index % 35 - 17), 0, .25f * (index / 35 - 13)}; };
    auto clear = [](V3 p)
    {
        float x = p.X, z = p.Z;
        return !((x < -1 && z > 2.5f) || (x > .85f && x < 1.72f && z > .9f) || (x > 2.41f && z > .39f) ||
                 (x < -1.17f && z < -1.68f) || (x > 1.85f && z < -2.86f) ||
                 (x > -1.7f && x < .59f && z > -.69f && z < 1.52f) ||
                 (x > -1.13f && x < .05f && z > -1.27f && z < 2.1f));
    };
    int a = cell(start), b = cell(goal);
    vector<int> prev(35 * 27, -1), queue{a};
    prev[a] = a;
    for (size_t i = 0; i < queue.size() && prev[b] < 0; ++i)
    {
        int k = queue[i];
        for (int j : {k - 1, k + 1, k - 35, k + 35})
        {
            if (j < 0 || j >= 35 * 27 || prev[j] >= 0 || std::abs(k % 35 - j % 35) > 1 || !clear(world(j)))
                continue;
            prev[j] = k;
            queue.push_back(j);
        }
    }
    vector<V3> route{goal};
    if (prev[b] >= 0)
        for (int k = b; k != a; k = prev[k])
            route.push_back(world(k));
    return route;
}
void Game::moveFamily(float dt)
{
    constexpr V3 destinations[] = {{-2.85f, 0, 2.23f}, {2.2f, 0, 2.05f},  {-4.05f, 0, .42f}, {-2.8f, 0, -1.34f},
                                   {4, 0, -.77f},      {-1.91f, 0, .43f}, {.28f, 0, 3.18f},  {3.34f, 0, -2.68f},
                                   {1.42f, 0, -2.08f}, {.62f, 0, .43f}};
    for (int i = 0; i < 2; ++i)
    {
        auto p = family[i].current(), other = family[1 - i].current();
        int goal = other && other->shared() ? 9 : p && !waiting(i) ? p->station() : -1;
        auto& motion = movement[i];
        if (motion.goal != goal)
        {
            auto target = goal < 0 ? (i ? V3{1.01f, 0, -1.34f} : V3{-.78f, 0, -1.79f}) : destinations[goal];
            motion.path = routeHome(motion.pos, target);
            motion.goal = goal;
        }
        float remaining = 1.65f * dt;
        while (remaining > 0 && !motion.path.empty())
        {
            V3 d = motion.path.back() - motion.pos;
            float length = d.flat().length();
            if (length > .0001f)
                motion.angle = d.flat().yaw() + 180;
            if (length <= remaining)
            {
                remaining -= length;
                motion.pos = motion.path.back();
                motion.path.pop_back();
            }
            else
            {
                motion.pos = motion.pos + d * (remaining / length);
                break;
            }
        }
    }
}

void Game::apartment()
{
    int away = pending();
    if (away < 0)
        for (int i : {selected, 1 - selected})
        {
            auto p = family[i].current();
            if (p && p->kind == Trip && p->met)
            {
                away = i;
                break;
            }
        }
    if (away >= 0)
    {
        int place = family[away].current()->target;
        draw(25, {});
        auto prop = [&](int id, V3 p, float k) { draw(id, p - meshes.at(id).pivot * k, 0, {k, k, k}); };
        if (meshes.count(200 + place))
        {
            auto s = meshes.at(200 + place).size;
            prop(200 + place, {0, .04f, 2.21f}, std::min({10 / s.X, 4.9f / s.Z, 5 / s.Y}));
        }
        else
            for (int i = -1; i <= 1; ++i)
                prop(places[place].pastime == "Picnic" ? 18 : 5 + i, {3.58f * i, .04f, 2.5f}, .175f);
        prop(19, {-4.42f, .04f, -1.7f}, .62f);
        prop(18, {5.49f, .04f, .88f}, .4f);
        actor(away, {-.76f, .04f, -1.76f}, -60, 1, 7);
        actor(2 + places[place].contact % 2, {.78f, .04f, -1.76f}, 60, 1, 7);
        view({0, 1, -1.76f}, homeYaw, 12, homeZoom, false);
        return;
    }
    draw(24, {});
    draw(500 + 16 * palette + (upgrades & 3) + ((upgrades & 24) >> 1), {});
    draw(23, {std::sin(seconds * .025f) * 25, -1, -17}, 0, {.32f, .32f, .32f});
    constexpr V3 spots[] = {{-3.32f, .03f, 2.58f}, {3.42f, 1.145f, 1.5f}, {-5.05f, .18f, .4f},
                            {-3, .02f, -2.66f},    {4.57f, .02f, -.86f},  {-1.61f, 0, .42f},
                            {.28f, 0, 3.18f},      {3.34f, 0, -2.68f},    {1.42f, 0, -2.08f}};
    constexpr float angles[] = {180, 0, 90, 0, -90, -90, 180, 0, 0};
    V3 target{};
    for (int i = 0; i < 2; ++i)
    {
        auto p = family[i].current(), other = family[1 - i].current();
        bool join = other && other->shared();
        int station = join ? 5 : p && !waiting(i) ? p->station() : -1;
        V3 pos = join           ? V3{.49f, 0, .42f}
                 : station >= 0 ? spots[station]
                 : i            ? V3{1.01f, 0, -1.34f}
                                : V3{-.78f, 0, -1.79f};
        int clip = station == 1                                   ? 2
                   : station == 3                                 ? (p->kind == Read ? 6 : 3)
                   : station == 4                                 ? 4
                   : station == 5                                 ? 7
                   : station == 0 || station == 2 || station == 7 ? 5
                                                                  : 0;
        auto& motion = movement[i];
        float angle = join ? 90 : station >= 0 ? angles[station] : i ? 15 : -33;
        if (!motion.path.empty())
        {
            pos = motion.pos;
            angle = motion.angle;
            clip = 1;
        }
        actor(i, pos, angle, 1, clip);
        if (i == selected)
            target = pos + V3{0, clip == 2 ? .05f : homeZoom < 1 ? 1.48f : .94f, 0};
    }
    float fit = std::clamp((homeZoom - 1.2f) / 4, 0.f, 1.f);
    target = target * (1 - fit) + V3{0, .85f, 0} * fit;
    view(target, homeYaw, 8 + fit * 34, homeZoom, false);
    lights = {{{-3, 2, 2}, 5}, {{3, 2, -1}, 5}, {{0, 2, .5f}, 4}};
}
// Divided avenues can have separate centre lines less than one road width
// apart. Trim only the facing edges, leaving a slim paved median. Use the
// existing block index so this search stays local even at the edge of a tile.
static V2 roadSides(const Game& game, V2 p, V2 dir, float width)
{
    V2 sides{width, width};
    if (width <= .5f)
        return sides;
    int bx = int(std::floor(p.X / 16)), by = int(std::floor(p.Y / 16));
    for (int x = bx - 1; x <= bx + 1; ++x)
        for (int y = by - 1; y <= by + 1; ++y)
        {
            auto it = game.blocks.find({x, y});
            if (it == game.blocks.end())
                continue;
            for (int j : it->second.edges)
            {
                if (roadWidth(game.edges[j + 2]) <= .5f)
                    continue;
                V2 a = game.nodes[game.edges[j]] * Units;
                V2 d = game.nodes[game.edges[j + 1]] * Units - a;
                float len = d.length();
                if (len < .01f || std::abs(d.dot(dir)) < .96f * len)
                    continue;
                float t = (p - a).dot(d) / len;
                if (t < -.08f || t > len + .08f)
                    continue;
                float gap = (a + d * (t / len) - p).dot(dir.side());
                if (std::abs(gap) < .36f)
                    continue;
                float& side = gap < 0 ? sides.X : sides.Y;
                side = std::min(side, std::max(.18f, std::abs(gap) * .5f - .042f));
            }
        }
    return sides;
}

void Game::roadMesh(Block& b)
{
    b.road = nextRoad++;
    auto& mesh = meshes[b.road];
    for (int i : b.edges)
    {
        int start = edges[i], end = edges[i + 1];
        V2 a = nodes[start] * Units, z = nodes[end] * Units;
        float length = (z - a).length();
        if (length < .001f)
            continue;
        float w = roadWidth(edges[i + 2]);
        V2 dir = (z - a).unit(), side = dir.side();
        V2 widthsA = roadSides(*this, a, dir, w), widthsZ = roadSides(*this, z, dir, w);
        bool divided = std::min({widthsA.X, widthsA.Y, widthsZ.X, widthsZ.Y}) < w;
        // Join continuous bends at their angle bisector. Fall back to an
        // overlapping apron on hairpins and links too short for the mitre.
        auto bevel = [&](int node, int other, V2 along)
        {
            auto& links = graph[node];
            if (links.size() != 2 || junctionWidth[node] != w)
                return 0.f;
            int next = links[0] == other ? links[1] : links[0];
            V2 previous = (nodes[node] - nodes[next]) * Units;
            V2 incoming = previous.unit();
            float alignment = incoming.dot(along);
            if (alignment < -.4f)
                return 0.f;
            float slope = -incoming.dot(side) / (1 + alignment);
            return std::abs(slope) * (w + .85f) < .48f * std::min(length, previous.length()) ? slope : 0.f;
        };
        float first = bevel(start, end, dir), last = bevel(end, start, dir * -1);
        auto clearance = [&](int node)
        {
            return uint8_t(graph[node].size() >= 3 ? std::round(100 * (junctionWidth[node] + .14f)) : 0);
        };
        Tint info{clearance(start), clearance(end), uint8_t(uint32_t(i) * 2654435761u >> 24), 255};
        // A single material draws paint and fittings without coplanar decal
        // triangles. Keep the pavement below the asphalt at crossing streets.
        auto strip = [&](float radius, float height, bool paving)
        {
            int k = int(mesh.verts.size());
            auto corner = [&](float x, float y, float slope, float sign, V2 widths)
            {
                float limit = x < 0 ? widths.X : widths.Y;
                float lateral = std::copysign(limit + (radius - w), x);
                // Both layers must put the kerb at the same world position.
                float u = w + (radius - w) * (2 * w / (widths.X + widths.Y));
                float t = y + (slope != 0 ? lateral * slope : sign * radius * .57f);
                mesh.verts.push_back(at(a + dir * t + side * lateral, height));
                mesh.normals.push_back({0, 1, 0});
                mesh.colors.push_back(info);
                mesh.uv.push_back({std::copysign(u, x), t});
                mesh.roadSize.push_back({paving ? -w : w, divided ? -length : length});
            };
            corner(-radius, 0, first, -1, widthsA);
            corner(-radius, length, -last, 1, widthsZ);
            corner(radius, length, -last, 1, widthsZ);
            corner(radius, 0, first, -1, widthsA);
            for (int index : {0, 1, 2, 0, 2, 3})
                mesh.tris.push_back(k + index);
        };
        strip(w + .738f, .012f, true);
        strip(w, .022f + .017f * w, false);
    }
}
void Game::street()
{
    bool wide = zoom >= 10;
    bool room = tracked >= 0 && people[tracked].activity != Travel && !wide;
    V2 lot = {std::round(center.X / 5.4f) * 5.4f, std::round(center.Y / 5.4f) * 5.4f};
    float pitch = wide ? 90 : std::min(76.f, room ? 22.f : 10 + zoom * 7);
    view(at(center, wide ? 0 : room ? .48f : bus >= 0 ? .58f : .33f), wide ? 0 : yaw, pitch, zoom, wide);
    auto& land = draw(26, at({102.4f, 166.4f}, TerrainHeight), 0, {1280, 1, 1280});
    land.Ground = 1;
    land.Texture = zoom > 28 ? -1 : -2;
    if (zoom > 28)
        return;
    if (room)
    {
        auto& c = people[tracked];
        int id = c.current.route ? int(c.current.purpose) : 0;
        draw(110 + id, at(lot));
    }
    V2 eye = camera.Position.flat();
    float radius = wide ? std::min(54.f, zoom * 2.4f) : std::min(42.f, 24 + zoom * 4);
    auto visible = [&](V2 p, float margin)
    {
        V2 diff = p - eye;
        if ((p - center).length() > radius + margin)
            return false;
        if (wide)
            return true;
        float depth = diff.dot(forward(yaw));
        return depth > -margin && std::abs(diff.dot(right)) < margin + .5f * depth * screen.X / screen.Y;
    };
    auto blocked = [&](V2 point, float w, float d, float angle)
    {
        if (wide)
            return false;
        V2 f = forward(angle), r = f.side();
        for (float t = 0; t <= 1; t += .125f)
        {
            V2 delta = center + (eye - center) * t - point;
            if (std::abs(delta.dot(f)) < d * .5f + .08f && std::abs(delta.dot(r)) < w * .5f + .08f)
                return true;
        }
        return false;
    };
    auto site = [&](int model, V2 point, float angle, V3 dimensions, int level = 0)
    {
        auto& mesh = meshes.at(model);
        V3 scale = {dimensions.X / std::max(.001f, mesh.size.X), dimensions.Y / std::max(.001f, mesh.size.Y),
                    dimensions.Z / std::max(.001f, mesh.size.Z)};
        auto& d = draw(model, at(point), angle, scale);
        // Keep the original atlas, pivot and scale even when small parts vanish.
        for (; level > 0; --level)
        {
            int variant = 600 + level * 100 + model;
            if (meshes.count(variant))
            {
                d.Id = variant;
                break;
            }
        }
        auto pivot = mesh.pivot;
        d.Origin = d.Origin - d.X * pivot.X - d.Y * pivot.Y - d.Z * pivot.Z;
    };
    for (int i = 0; i < int(places.size()); ++i)
        if (meshes.count(200 + i))
        {
            V2 p = places[i].point * Units;
            if (!visible(p, 8))
                continue;
            V3 size = meshes.at(200 + i).size;
            float k = std::min({.195f, 8 / size.X, 7 / size.Z});
            if (!blocked(p, size.X * k, size.Z * k, 0))
                site(200 + i, p, 0, {size.X * k, size.Y * .195f, size.Z * k});
        }
    std::set<int> lanes;
    int minute = clock % 1440;
    float time = minute + fraction;
    constexpr int outfits[] = {4, 5, 8, 9, 10, 11, 12, 15, 18, 21, 24, 25, 32, 29, 46, 49};
    vector<V2> occupied;
    auto extra = [&](int seed, V2 pos, float angle, int clip, float height)
    {
        if (!visible(pos, 1) || (pos - center).length() > 12 || occupied.size() >= 48 ||
            (pos - center).length() < .28f)
            return;
        for (auto other : occupied)
            if ((other - pos).length() < .21f)
                return;
        occupied.push_back(pos);
        actor(outfits[seed % 16], at(pos, height), angle, .195f * (.944f + .016f * (seed % 8)), clip,
              seed % int(people.size()));
    };
    int span = int(std::ceil(radius / 16));
    for (int x = -span; x <= span; ++x)
        for (int y = -span; y <= span; ++y)
        {
            auto it = blocks.find({int(std::floor(center.X / 16)) + x, int(std::floor(center.Y / 16)) + y});
            if (it == blocks.end())
                continue;
            auto& b = it->second;
            if (!b.edges.empty())
            {
                if (!b.road)
                    roadMesh(b);
                draw(b.road, {});
            }
            if (!wide)
                lanes.insert(b.corridors.begin(), b.corridors.end());
            for (int j : b.sites)
            {
                auto& s = sites[j];
                if (!room && minute >= 375 && minute <= 1310 && zoom <= 3 && (s.point - center).length() < 9.2f &&
                    (s.model <= 7 || s.model == 19))
                {
                    int seed = std::abs(int(std::round(s.point.X * 113 - s.point.Y * 153)));
                    if (seed % 4)
                    {
                        auto f = forward(s.yaw);
                        V2 spot = s.point + f.side() * (s.w * (seed % 2 ? -.28f : .25f)) - f * (s.d * .5f + .195f);
                        if (seed % 3 == 1)
                        {
                            extra(seed, spot, s.yaw - 81, 7, .014f);
                            extra(seed + 7, spot + f.side() * .26f, s.yaw + 84, 7, .014f);
                        }
                        else
                            extra(seed, spot, s.yaw + 180 + (seed % 5 - 2) * 19, 0, .014f);
                    }
                }
                if (!visible(s.point, std::max(s.w, s.d)) || (room && (s.point - lot).length() < 4.2f))
                    continue;
                if (wide && s.model > 18)
                    continue;
                if (s.model != 21 && blocked(s.point, s.w, s.d, s.yaw))
                    continue;
                if (s.model == 22)
                    draw(22, at(s.point), s.yaw, {1, 1, s.d / 6});
                else if (s.model == 21)
                    draw(21, at(s.point, .018f), s.yaw, {.722f, .722f, .722f});
                else
                {
                    float depth = (at(s.point, s.h * .5f) - camera.Position).dot(camera.Forward);
                    float spanY = wide ? 2 * zoom : .82842712f * std::max(.01f, depth);
                    float pixels = screen.Y * std::max(s.w, s.d) / spanY;
                    siteDetail[j] = detailLevel(pixels, siteDetail[j]);
                    site(s.model, s.point, s.yaw, {s.w, s.h, s.d}, siteDetail[j]);
                }
                if (!wide && s.model == 20 && (s.point - center).length() < 12)
                    lights.push_back({at(s.point, s.h * .89f), 3.1f, Fixture::Street});
                if (!wide && (s.model == 19 || s.model <= 7) && (s.point - center).length() < 9)
                {
                    V2 door = s.point - forward(s.yaw) * (.5f * s.d + .22f);
                    lights.push_back({at(door, .59f), 2.25f, Fixture::Shop});
                }
            }
        }
    std::sort(lights.begin(), lights.end(), [&](auto& a, auto& b)
              { return (a.position.flat() - center).length() < (b.position.flat() - center).length(); });
    if (lights.size() > 12)
        lights.resize(12);
    if (room)
        lights.push_back({at(lot, 1.64f), 4});
    for (int i : lanes)
    {
        auto& route = i % 2 ? people[i / 2].local : people[i / 2].primary;
        int seed = (route.nodes.front() * 53 + route.nodes.back() * 17) % 100003;
        bool cycle = seed % 5 == 1 || seed % 5 == 2;
        V2 dir{};
        auto travel = [&](float distance)
        {
            float t = std::fmod(distance, route.length() * 2);
            bool back = t > route.length();
            V2 p = route.point(nodes, back ? 2 * route.length() - t : t, &dir) * Units;
            if (back)
                dir = dir * (-1);
            return p;
        };
        auto pos = travel(time * (cycle ? 93 + seed % 32 : 180 + seed % 95) + seed % 712);
        pos = pos - dir.side() * .18f;
        if (visible(pos, 1) && (pos - center).length() > .68f)
        {
            int model = cycle ? 21 : seed % 4 == 0 ? 36 : 37 + (seed / 4) % 6;
            float k = cycle ? .722f : .87f;
            draw(model, at(pos, .048f), dir.yaw(), {k, k, k});
            if (cycle)
                extra(seed, pos + dir * .03f, dir.yaw() + 180, 3, .082f);
        }
        if (minute >= 330 && minute <= 1350)
        {
            auto feet = travel(time * 59 + seed % 941);
            extra(seed, feet - dir.side() * .52f, dir.yaw() + 180, 1, .041f);
        }
    }
    for (int i = 0; i < 18; ++i)
    {
        float t = std::fmod(time * .039f * (i % 2 ? -1 : 1) + i / 18.f + 60, 1.f);
        auto p = V2{260 + 1100 * t, 10095 + 720 * t + 33 + i % 3 * 48} * Units;
        if (visible(p, 3))
        {
            float k = .067f + .014f * (i % 4);
            draw(23, at(p, .03f), i % 2 ? 213 : 33, {k, k, k});
        }
    }
    for (int j = 0; j < int(buses.size()); ++j)
    {
        auto& b = buses[j];
        V2 f{};
        auto p = b.route.point(nodes, distanceAt(b, clock, fraction), &f) * Units;
        f = f * float(b.sign);
        if (visible(p, 2))
            draw(30 + j, at(p - f.side() * .24f, .045f), f.yaw());
    }
    if (wide)
        return;
    for (int i = 0; i < int(people.size()); ++i)
    {
        auto& c = people[i];
        bool moving = c.activity == Travel;
        if (i != tracked && (!visible(c.pos, .5f) || (c.pos - center).length() > 12))
            continue;
        if (!moving && (!room || std::abs(c.pos.X - lot.X) > 2.7f || std::abs(c.pos.Y - lot.Y) > 2.7f))
            continue;
        int clip = moving                   ? 1
                   : c.activity == Sleeping ? 2
                   : c.activity == School   ? 6
                   : c.activity == Working  ? 4
                   : c.activity == Shopping ? 0
                                            : 7;
        float k = .195f * (i % 2 ? 1.012f : .955f) *
                  (c.age < 16    ? .56f + .44f * c.age / 16
                   : c.age >= 65 ? .96f
                                 : 1);
        V3 pos = at(c.pos, moving ? .042f : .28f);
        if (!moving)
        {
            draw(120 + c.activity, pos, 0, {k, k, k});
            if (clip == 2)
                pos = pos + V3{0, .64f * k, -.9f * k};
        }
        actor(c.design, pos, moving ? 180 + c.dir.yaw() : 0, k, clip, i);
    }
    if (tracked < 0 && bus < 0)
        actor(selected, at(center, .045f), heading + 180, .195f, walking ? 1 : 0);
}
void Game::drawWorld()
{
    draws.clear();
    lights.clear();
    release.clear();
    if (nextRoad > 1150)
    {
        for (auto& [key, block] : blocks)
            if (block.road)
            {
                meshes.erase(block.road);
                release.push_back(block.road);
                block.road = 0;
            }
        nextRoad = 1000;
    }
    if (inside)
        apartment();
    else
        street();
}
} // namespace Dhaka
