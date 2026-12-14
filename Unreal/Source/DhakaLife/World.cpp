#include "Life.h"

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
    if (inside || panel == Panel::Wardrobe || camera.Ortho || water.empty())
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
                 (x < -1.17f && z < -1.68f && z > -3.24f) || (x > 1.85f && z < -2.86f) ||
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
    if (prev[b] >= 0 && b != a)
        for (int k = prev[b]; k != a; k = prev[k])
            route.push_back(world(k));
    return route;
}
void Game::moveFamily(float dt)
{
    constexpr V3 destinations[] = {{-2.85f, 0, 2.23f}, {2.2f, 0, 2.05f},  {-4.05f, 0, .42f}, {-3.f, 0, -3.25f},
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
        actor({Role::Outing, 0}, away, {-.76f, .04f, -1.76f}, -60, 1, Clip::Talk);
        actor({Role::Outing, 1}, 2 + places[place].contact % 2, {.78f, .04f, -1.76f}, 60, 1, Clip::Talk);
        if (panel == Panel::Encounter)
            view({.95f, 1.19f, -1.76f}, 35, 5, .68f, false);
        else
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
        Clip clip = station == 1                                   ? Clip::Sleep
                    : station == 3                                 ? (p->kind == Read ? Clip::Read : Clip::Sit)
                    : station == 4                                 ? Clip::Desk
                    : station == 5                                 ? Clip::Talk
                    : station == 0 || station == 2 || station == 7 ? Clip::Reach
                                                                   : Clip::Idle;
        auto& motion = movement[i];
        float angle = join ? 90 : station >= 0 ? angles[station] : i ? 15 : -33;
        if (!motion.path.empty())
        {
            pos = motion.pos;
            angle = motion.angle;
            clip = Clip::Walk;
        }
        auto& person = actor({Role::Family, i}, i, pos, angle, 1, clip);
        if (i == selected)
            target = person.Origin + V3{0, .05f + person.Y.Y * (homeZoom < 1 ? 1.43f : .89f), 0};
    }
    float fit = std::clamp((homeZoom - 1.2f) / 4, 0.f, 1.f);
    target = target * (1 - fit) + V3{0, .85f, 0} * fit;
    view(target, homeYaw, 8 + fit * 34, homeZoom, false);
    lights = {{{-3, 2, 2}, 5}, {{3, 2, -1}, 5}, {{0, 2, .5f}, 4}};
}
// Sweep the camera boom against the same oriented footprints used for walking.
// Instanced buildings have no Unreal collision. Work in each object's local
// axes so even a thin obstacle between two frames shortens the boom.
void Game::followCamera()
{
    float close = std::clamp((1.1f - zoom) / .54f, 0.f, 1.f);
    shoulderOffset += (shoulder * close - shoulderOffset) * (1 - std::exp(-12 * frameDt));
    float tight = std::abs(shoulderOffset);
    V3 anchor = at(center, streetHeight(center) + .29f + .023f * tight);
    view(anchor, yaw, 10 + zoom * 7 - tight * 7, zoom * (1 - .53f * tight), false);
    V3 ray = camera.Position + at(right * (.122f * shoulderOffset)) - anchor;
    float length = std::sqrt(ray.dot(ray));
    float limit = length;
    auto test = [&](V2 p, V2 f, V3 size, float base = 0.f)
    {
        V2 d = center - p;
        float near = 0, far = 1;
        auto slab = [&](float start, float delta, float radius)
        {
            radius += .035f;
            if (std::abs(delta) < .000001f)
                return std::abs(start) < radius;
            float a = (-radius - start) / delta, b = (radius - start) / delta;
            near = std::max(near, std::min(a, b));
            far = std::min(far, std::max(a, b));
            return near < far;
        };
        if (slab(d.dot(f), ray.flat().dot(f), size.Z * .5f) &&
            slab(d.dot(f.side()), ray.flat().dot(f.side()), size.X * .5f) &&
            slab(anchor.Y - base - size.Y * .5f, ray.Y, size.Y * .5f) && near > 0)
            limit = std::min(limit, near * length);
    };
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
        {
            auto it = blocks.find({int(std::floor(center.X / 16)) + x, int(std::floor(center.Y / 16)) + y});
            if (it == blocks.end())
                continue;
            for (int j : it->second.sites)
            {
                auto& s = sites[j];
                if (s.model <= 16 || s.model == 19 || s.model == 21)
                    test(s.point, forward(s.yaw), {s.w, s.h, s.d});
                else if (s.model <= 20)
                    test(s.point, forward(s.yaw), {.08f, s.h, .08f});
            }
            for (auto& post : it->second.signals)
                test(post.point, post.approach, {.1f, .95f, .1f});
        }
    for (int i = 0; i < int(places.size()); ++i)
        if (auto it = meshes.find(200 + i); it != meshes.end())
        {
            V3 size = it->second.size;
            float k = std::min({.195f, 8 / size.X, 7 / size.Z});
            test(places[i].point * Units, forward(0), {size.X * k, size.Y * .195f, size.Z * k});
        }
    for (auto& car : traffic)
        test(car.pos, car.dir, meshes.at(car.model).size * car.scale(), .04f);
    for (auto& service : buses)
    {
        V2 f;
        auto p = busPosition(service, f);
        test(p, f, {.606f, .637f, 1.688f}, .045f);
    }
    armLength = std::min(limit, armLength + (length - armLength) * (1 - std::exp(-7 * frameDt)));
    camera.Position = anchor + ray * (armLength / length);
}

void Game::street()
{
    bool wide = zoom >= 10;
    bool followingIndoors = tracked >= 0 && people[tracked].activity != Travel && !wide;
    V2 lot = {std::round(center.X / 5.4f) * 5.4f, std::round(center.Y / 5.4f) * 5.4f};
    float pitch = wide ? 90 : std::min(76.f, followingIndoors ? 22.f : 10 + zoom * 7);
    view(at(center, wide ? 0 : followingIndoors ? .48f : bus >= 0 ? .58f : .33f), wide ? 0 : yaw, pitch, zoom, wide);
    if (transfer)
    {
        V2 side = transfer.dir.side() * transfer.side;
        V2 focusPoint = transfer.vehicle + side * .23f;
        if (transfer.phase == Transfer::EnterBus || transfer.phase == Transfer::ExitBus)
            focusPoint = focusPoint + transfer.dir * .22f;
        view(at(focusPoint, .26f), (side * -1 + transfer.dir * .39f).yaw(), 12, .42f, false);
    }
    else if (onFoot())
        followCamera();
    else
        armLength = 100;
    auto& land = draw(26, at({102.4f, 166.4f}, TerrainHeight), 0, {1280, 1, 1280});
    land.Ground = 1;
    land.Texture = zoom > 28 ? -1 : -2;
    if (zoom > 28)
        return;
    if (followingIndoors)
    {
        auto& c = people[tracked];
        int id = c.current.route ? int(c.current.purpose) : 0;
        draw(110 + id, at(lot));
    }
    V2 eye = camera.Position.flat();
    float radius = wide ? std::min(54.f, zoom * 2.4f) : std::min(42.f, 24 + zoom * 4);
    const V2 ahead = camera.Forward.flat().unit();
    auto visible = [&](V2 p, float margin)
    {
        V2 diff = p - eye;
        if ((p - center).length() > radius + margin)
            return false;
        if (wide)
            return true;
        float depth = diff.dot(ahead);
        return depth > -margin && std::abs(diff.dot(right)) < margin + .5f * depth * screen.X / screen.Y;
    };
    auto blocked = [&](V2 point, float w, float d, float angle)
    {
        if (wide)
            return false;
        V2 f = forward(angle), r = f.side();
        for (float t = 0; t <= 1; t += .125f)
        {
            V2 subject = transfer ? transfer.vehicle : center;
            V2 delta = subject + (eye - subject) * t - point;
            // Stay inside the walker's .071 collision margin at the counter.
            if (std::abs(delta.dot(f)) < d * .5f + .06f && std::abs(delta.dot(r)) < w * .5f + .06f)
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
    int minute = clock % 1440;
    float time = minute + fraction;
    constexpr int outfits[] = {4, 5, 8, 9, 10, 11, 12, 15, 18, 21, 24, 25, 32, 29, 46, 49};
    vector<V2> occupied;
    auto extra = [&](ActorKey key, int seed, V2 pos, float angle, Clip clip, float height)
    {
        if (!visible(pos, 1) || (pos - center).length() > 12 || occupied.size() >= 48 ||
            (pos - center).length() < .28f)
            return;
        for (auto other : occupied)
            if ((other - pos).length() < .21f)
                return;
        occupied.push_back(pos);
        if (key.first == Role::Walker)
            height = streetHeight(pos) + .004f;
        if (key.first == Role::Walker)
            offer(Target::Walker, key.second, pos);
        actor(key, outfits[seed % 16], at(pos, height), angle, .195f * (.944f + .016f * (seed % 8)), clip,
              seed % int(people.size()));
        if (key.first == Role::Walker && weather.rain >= .17f && weatherSeed(seed) % 10 < 6)
        {
            animations.at(key).carry = Carry::Umbrella;
            draw(903 + weatherSeed(seed + 73) % 4, at(pos, height)).actorKey = key;
        }
    };
    ++roadFrame;
    int span = int(std::ceil(radius / 16));
    for (int x = -span; x <= span; ++x)
        for (int y = -span; y <= span; ++y)
        {
            auto it = blocks.find({int(std::floor(center.X / 16)) + x, int(std::floor(center.Y / 16)) + y});
            if (it == blocks.end())
                continue;
            auto& b = it->second;
            for (Block* owner : b.roadOwners)
                if (owner->lastDraw != roadFrame)
                {
                    owner->lastDraw = roadFrame;
                    if (!owner->road)
                    {
                        roadMesh(*owner);
                        cachedRoads.push_back(owner);
                    }
                    draw(owner->road, {});
                }
            for (int j : b.sites)
            {
                auto& s = sites[j];
                if (!followingIndoors && minute >= 375 && minute <= 1310 && zoom <= 3 && (s.point - center).length() < 9.2f &&
                    (s.model <= 7 || s.model == 19))
                {
                    int seed = s.shopSeed();
                    if (seed % 4)
                    {
                        auto f = forward(s.yaw);
                        V2 spot = s.shopSpot();
                        if (seed % 3 == 1)
                        {
                            extra({Role::Shop, 2 * j}, seed, spot, s.yaw - 81, Clip::StandTalk, .014f);
                            extra({Role::Shop, 2 * j + 1}, seed + 7, spot + f.side() * .26f,
                                  s.yaw + 84, Clip::StandTalk, .014f);
                        }
                        else
                        {
                            auto customer = std::find_if(nearby.begin(), nearby.end(),
                                                         [j](auto& entry) { return entry.second.shop == j; });
                            if (customer != nearby.end())
                                extra({Role::Shop, 2 * j}, seed, spot, customer->second.facing.yaw(),
                                      Clip::StandTalk, streetHeight(spot) + .004f);
                            else
                                extra({Role::Shop, 2 * j}, seed, spot, s.yaw + 180 + (seed % 5 - 2) * 19,
                                      Clip::Idle, .014f);
                        }
                    }
                }
                if (!visible(s.point, std::max(s.w, s.d)) || (followingIndoors && (s.point - lot).length() < 4.2f))
                    continue;
                if (wide && s.model > 18)
                    continue;
                if (s.model != 21 && blocked(s.point, s.w, s.d, s.yaw) && (!onFoot() || armLength < .09f))
                    continue;
                if (onFoot() && panel == Panel::None)
                    offerSite(j);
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
    if (followingIndoors)
        lights.push_back({at(lot, 1.64f), 4});
    if (!wide)
    {
        drawSignals();
        for (const auto& car : traffic)
        {
            if (!visible(car.pos, 1))
                continue;
            float k = car.scale();
            draw(car.model, at(car.pos, car.model >= 37 ? streetHeight(car.pos) : .048f), car.dir.yaw(), {k, k, k});
            if (car.model == 21)
                extra({Role::Rider, car.route}, car.route, car.pos + car.dir * .03f, car.dir.yaw() + 180,
                      Clip::Pedal, .082f);
        }
    }
    if (!wide && minute >= 330 && minute <= 1350 && occupied.size() < 48)
    {
        for (int i : localRoutes(walkerRoutes, span))
        {
            const auto& route = corridorRoute(i);
            int seed = (route.nodes.front() * 53 + route.nodes.back() * 17) % 100003;
            V2 dir{};
            float t = std::fmod(time * 59 + seed % 941, route.length() * 2);
            bool back = t > route.length();
            auto feet = followStreet(route, back ? 2 * route.length() - t : t, back ? -1 : 1, TravelWay::Sidewalk, dir);
            extra({Role::Walker, i}, seed, feet, dir.yaw() + 180, Clip::Walk, 0);
            if (occupied.size() == 48)
                break;
        }
    }
    for (int i = 0; i < 18; ++i)
    {
        auto p = ferryPosition(i, time);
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
        auto p = busPosition(b, f);
        if (visible(p, 2))
        {
            draw(30 + j, at(p, .045f), f.yaw());
            if (b.driver.dwell > 0 || (b.trips == 0 && b.distance == 0))
                offer(Target::Bus, j, p + f * std::clamp((center - p).dot(f), -.78f, .78f));
        }
    }
    if (wide)
        return;
    // Only the follow-room view also renders residents at their seats.
    int count = followingIndoors ? int(people.size()) : int(travellers.size());
    for (int index = 0; index < count; ++index)
    {
        int i = followingIndoors ? index : travellers[index];
        auto& c = people[i];
        bool moving = c.activity == Travel;
        if (i != tracked && (!visible(c.pos, .5f) || (c.pos - center).length() > 12))
            continue;
        if (!moving && (!followingIndoors || std::abs(c.pos.X - lot.X) > 2.7f || std::abs(c.pos.Y - lot.Y) > 2.7f))
            continue;
        Clip clip = residentAction(i).clip;
        float k = .195f * (i % 2 ? 1.012f : .955f) *
                  (c.age < 16    ? .56f + .44f * c.age / 16
                   : c.age >= 65 ? .96f
                                 : 1);
        V3 pos = at(c.pos, moving ? streetHeight(c.pos) + .004f : .28f);
        if (!moving)
        {
            draw(120 + c.activity, pos, 0, {k, k, k});
            if (clip == Clip::Sleep)
                pos = pos + V3{0, .64f * k, -.9f * k};
        }
        // Keep the follow camera aligned with the route when a pedestrian turns to look.
        V2 facing = c.dir;
        if (moving && clip != Clip::Walk)
        {
            auto state = nearby.find(c.companion >= 0 ? c.companion : i);
            if (state != nearby.end())
                facing = state->second.facing;
        }
        if (moving)
            offer(Target::Resident, i, c.pos);
        actor({Role::Resident, i}, c.design, pos, moving ? 180 + facing.yaw() : 0, k, clip, i);
        if (moving && residentUmbrella(i))
        {
            animations.at({Role::Resident, i}).carry = Carry::Umbrella;
            draw(903 + weatherSeed(i + 73) % 4, pos).actorKey = {Role::Resident, i};
        }
    }
    if (transfer)
        drawTransfer();
    else if (tracked < 0 && bus < 0 && (!onFoot() || armLength > .102f))
    {
        bool acting = !walking && seconds < gestureUntil;
        actor({Role::Player, selected}, selected, at(center, streetHeight(center) + .004f),
              (acting ? gestureYaw : heading) + 180, .195f, walking ? Clip::Walk : acting ? gesture : Clip::Idle);
    }
}
void Game::drawWorld()
{
    prompt = {};
    draws.clear();
    lights.clear();
    release.clear();
    if (panel == Panel::Wardrobe)
    {
        draw(24, {});
        actor({Role::Preview, selected}, selected, {-.55f, 0, -1.6f}, 0, 1, Clip::Idle);
        view({-.05f, .92f, -1.6f}, 0, 4, 1.12f, false);
        lights = {{{-1, 2, -3}, 4}};
    }
    else if (room)
        drawRoom();
    else if (inside)
        apartment();
    else
        street();
    // Never evict a visible tile. Keeping the most recently drawn roads
    // avoids rebuilding collision and render buffers on every cache rollover.
    constexpr size_t budget = 150;
    if (cachedRoads.size() > budget)
    {
        std::sort(cachedRoads.begin(), cachedRoads.end(),
                  [](Block* a, Block* b) { return a->lastDraw > b->lastDraw; });
        while (cachedRoads.size() > budget && cachedRoads.back()->lastDraw != roadFrame)
        {
            Block& block = *cachedRoads.back();
            cachedRoads.pop_back();
            meshes.erase(block.road);
            release.push_back(block.road);
            block.road = 0;
        }
    }
    for (auto it = animations.begin(); it != animations.end();)
    {
        if (!it->second.visible)
            it = animations.erase(it);
        else
        {
            it->second.visible = false;
            ++it;
        }
    }
}
} // namespace Dhaka
