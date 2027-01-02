#include "Life.h"
#include "Atmosphere.h"
#include "Apartment.h"
#include "Stairs.h"
#include "Palette.h"
#include "RoomLayout.h"
#include "Food.h"
#include "Rickshaw.h"
#include "Road5.h"
#include "RoadEdges.h"
#include "Utilities.h"
#include "Serving.h"
#include "ShopActivity.h"
#include "Pavement.h"
#include "VehicleArt.h"

namespace Dhaka
{
void Scene::view(V3 target, float angle, float pitch, float size, bool ortho)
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
              float(sim.clock % 1440)};
}
V2 Scene::project(V3 p) const
{
    V3 d = p - camera.Position;
    float depth = d.dot(camera.Forward);
    if (depth <= .01f)
        return {-10000, -10000};
    float factor = camera.Ortho ? screen.X / camera.Width : screen.Y / (.82842712f * depth);
    return screen * .5f + V2{d.flat().dot(right), -d.dot(camera.Up)} * factor;
}
V2 Scene::ground(V2 p) const
{
    auto d = p - screen * .5f;
    if (camera.Ortho)
        return camera.Position.flat() + (right * d.X - camera.Up.flat() * d.Y) * (camera.Width / screen.X);
    V3 ray = camera.Forward + (at(right * d.X) - camera.Up * d.Y) * (.82842712f / screen.Y);
    return (camera.Position + ray * (-camera.Position.Y / std::min(-.01f, ray.Y))).flat();
}
bool Scene::waterInView() const
{
    if (avatar.inside || menus.panel == Panel::Wardrobe || camera.Ortho || city.water.empty())
        return false;
    // Sample the projected terrain instead of paying for a second view on
    // every street. Require more than a single distant shoreline pixel.
    int wetSamples = 0;
    for (int row = 0; row < 12; ++row)
        for (int col = 0; col < 20; ++col)
        {
            V2 p = ground({(col + .5f) * screen.X / 20, (row + .5f) * screen.Y / 12});
            if ((p - avatar.center).length() > 24)
                continue;
            int x = int((.46f + p.X / 2560) * 4096), y = int((.435f + p.Y / 2560) * 4096);
            if (x >= 0 && y >= 0 && x < 4096 && y < 4096 &&
                city.water[(4095 - y) * 4096 + x] > 148 && ++wetSamples >= 3)
                return true;
        }
    return false;
}
Draw& Scene::draw(int id, V3 p, float angle, V3 scale)
{
    V2 f = forward(angle);
    draws.push_back(
        {id, city.images.count(id) ? id : 0, 0, p, at(f.side() * scale.X), {0, scale.Y, 0}, at(f * scale.Z)});
    return draws.back();
}
// Plan a route only when the station changes. Quarter-metre cells keep paths
// clear of the bed, dining table and kitchen while the clock advances.
static vector<V3> routeHome(V3 start, V3 goal)
{
    auto cell = [](V3 p) { return (13 + int(std::round(4 * p.Z))) * 35 + 17 + int(std::round(4 * p.X)); };
    auto world = [](int index) { return V3{.25f * (index % 35 - 17), 0, .25f * (index / 35 - 13)}; };
    auto clear = [](V3 p) { return !HomeWalk::furniture(p.X, p.Z); };
    start.Z = std::clamp(start.Z, -3.25f, 3.25f);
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
void Scene::moveFamily(float dt)
{
    constexpr V3 destinations[] = {{-2.85f, 0, 2.23f}, {2.2f, 0, 2.05f},  {-4.05f, 0, .42f}, {-3.f, 0, -3.25f},
                                   {4, 0, -.77f},      {-1.91f, 0, .43f}, {.28f, 0, 3.18f},  {3.34f, 0, -2.68f},
                                   {1.42f, 0, -2.08f}, {.62f, 0, .43f}};
    for (int i = 0; i < 2; ++i)
    {
        if (household.solo() && i != household.selected)
            continue;
        auto p = household.family[i].current(), other = household.family[1 - i].current();
        int goal = other && other->shared() ? 9 : p && !household.waiting(i) ? p->station() : -1;
        auto& motion = movement[i];
        if (household.solo() && (!p || avatar.home.hall()))
        {
            motion = {avatar.home.pos};
            continue;
        }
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

void Scene::drawVisitors()
{
    for (const auto& other : visitors)
    {
        ActorKey key{Role::Remote, other.id};
        float ground = avatar.inside ? 0 : city.streetHeight(other.position) + .004f;
        auto& person = actor(key, 2 * other.look.design, at(other.position, ground), other.heading + 180,
                             avatar.inside ? 1.f : .195f, other.clip());
        animations.at(key).hair = other.look.hair;
        dyeColours(other.look.dye, person.Cloth, person.Trim);
    }
}

void Scene::apartment()
{
    int away = household.pending();
    if (away < 0)
        for (int i : {household.selected, 1 - household.selected})
        {
            auto p = household.family[i].current();
            if (p && p->kind == Trip && p->met)
            {
                away = i;
                break;
            }
        }
    if (away >= 0)
    {
        int place = household.family[away].current()->target;
        draw(25, {});
        auto prop = [&](int id, V3 p, float k) { draw(id, p - city.meshes.at(id).pivot * k, 0, {k, k, k}); };
        if (city.meshes.count(200 + place))
        {
            auto s = city.meshes.at(200 + place).size;
            prop(200 + place, {0, .04f, 2.21f}, std::min({10 / s.X, 4.9f / s.Z, 5 / s.Y}));
        }
        else
            for (int i = -1; i <= 1; ++i)
                prop(city.places[place].pastime == "Picnic" ? 18 : 5 + i, {3.58f * i, .04f, 2.5f}, .175f);
        prop(19, {-4.42f, .04f, -1.7f}, .62f);
        prop(18, {5.49f, .04f, .88f}, .4f);
        actor({Role::Outing, 0}, away, {-.76f, .04f, -1.76f}, -60, 1, Clip::Talk);
        actor({Role::Outing, 1}, 2 + city.places[place].contact % 2, {.78f, .04f, -1.76f}, 60, 1, Clip::Talk);
        if (menus.panel == Panel::Encounter)
            view({.95f, 1.19f, -1.76f}, 35, 5, .68f, false);
        else
            view({0, 1, -1.76f}, avatar.homeYaw, 12, avatar.homeZoom, false);
        return;
    }
    // Keep the river diorama's near bank beyond the ground-floor gate.
    draw(24, household.solo() ? V3{0, -4, 13} : V3{});
    const int flat = Apartment::model(household.palette, household.upgrades);
    if (std::find(openedFlats.begin(), openedFlats.end(), flat) == openedFlats.end())
    {
        // Replace the closed Studio mesh too when loading an earlier DHK6 archive.
        Mesh home;
        Apartment::Furnishings(home, household.palette).build(household.upgrades);
        city.meshes.insert_or_assign(flat, std::move(home));
        openedFlats.push_back(flat);
    }
    draw(flat, {});
    Food::atHome(*this);
    draw(23, {std::sin(seconds * .025f) * 25, -1, -17}, 0, {.32f, .32f, .32f});
    constexpr V3 spots[] = {{-3.32f, .03f, 2.58f}, {3.42f, 1.145f, 1.5f}, {-5.05f, .18f, .4f},
                            {-3, .02f, -2.66f},    {4.57f, .02f, -.86f},  {-1.61f, 0, .42f},
                            {.28f, 0, 3.18f},      {3.34f, 0, -2.68f},    {1.42f, 0, -2.08f}};
    constexpr float angles[] = {180, 0, 90, 0, -90, -90, 180, 0, 0};
    V3 target{};
    for (int i = 0; i < 2; ++i)
    {
        if (household.solo() && i != household.selected)
            continue;
        auto p = household.family[i].current(), other = household.family[1 - i].current();
        bool join = other && other->shared();
        int station = join ? 5 : p && !household.waiting(i) ? p->station() : -1;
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
        if (household.solo() && (!p || avatar.home.hall()))
        {
            pos = avatar.home.pos;
            angle = avatar.home.facing;
            clip = avatar.walking ? Clip::Walk :
                   actions.game.shops.teaDistrict >= 0 && seconds < avatar.gestureUntil ? avatar.gesture : Clip::Idle;
        }
        else if (household.solo())
            avatar.home.pos = motion.pos;
        auto& person = actor({Role::Family, i}, i, pos, angle, 1, clip);
        if (i == household.selected)
            target = person.Origin + V3{0, .05f + person.Y.Y * (avatar.homeZoom < 1 ? 1.43f : .89f), 0};
    }
    float fit = household.solo() ? 0.f : std::clamp((avatar.homeZoom - 1.2f) / 4, 0.f, 1.f);
    target = target * (1 - fit) + V3{0, .85f, 0} * fit;
    float pitch = 8 + fit * 34;
    if (household.solo())
    {
        // Look over the cupboards on the return trip, easing back to the
        // normal follow angle as the player clears the kitchen.
        float back = std::clamp(forward(avatar.homeYaw).Y, 0.f, 1.f);
        float kitchen = std::clamp(2.f - std::abs(target.Z - 2.4f), 0.f, 1.f);
        // The upper landing is directly behind the descending platform.
        // Raise the camera before the lift drops below its edge.
        float shaft = std::clamp(3.f - std::abs(target.Z - 9), 0.f, 1.f) *
                      std::clamp(target.X - .6f, 0.f, 1.f);
        float descending = std::clamp(-forward(avatar.homeYaw).Y * 1.5f, 0.f, 1.f);
        pitch = 36 + std::max(39 * kitchen * back, 42 * shaft * descending);
    }
    view(target, avatar.homeYaw, pitch, avatar.homeZoom, false);
    lights = {{{-3, 2, 2}, 5}, {{3, 2, -1}, 5}, {{0, 2, .5f}, 4}};
    drawVisitors();
    drawHall();
    if (household.solo())
    {
        if (avatar.shoulder && (!household.family[household.selected].current() || avatar.home.hall()))
            interiorCamera(flat, avatar.home.pos, avatar.homeYaw, avatar.homeZoom);
        if (household.blackout())
        {
            lights.clear();
            lights.push_back({{0, 1.9f, 6}, 3});
            lights.push_back({{0, -.8f, 13}, 3});
        }
    }
}
namespace
{
void appendBox(Mesh& mesh, V3 p, float w, float h, float depth, int color, int finish = 255)
{
    auto face = [&](V3 p, V3 u, V3 v, V3 normal, Tint color)
    {
        int start = int(mesh.verts.size());
        for (auto q : {p, p + u, p + u + v, p + v})
        {
            mesh.verts.push_back(q);
            mesh.normals.push_back(normal);
            mesh.colors.push_back(color);
            mesh.uv.push_back({-2, 0});
        }
        for (int i : {0, 1, 2, 0, 2, 3})
            mesh.tris.push_back(start + i);
    };
    V3 x{w, 0, 0}, y{0, h, 0}, z{0, 0, depth};
    face(p, x, y, {0, 0, -1}, rgb(color, finish));
    face(p + z, x, y, {0, 0, 1}, rgb(color, finish));
    face(p, z, y, {-1, 0, 0}, rgb(color, finish));
    face(p + x, z, y, {1, 0, 0}, rgb(color, finish));
    face(p, x, z, {0, -1, 0}, rgb(color, finish));
    face(p + y, x, z, {0, 1, 0}, rgb(color, finish));
}

// Two cached batches for the whole block. Keep the wall brackets at all
// distances so the drops never end in mid-air when the meters disappear.
void fitUtilities(City& city, const Site& poles)
{
    Mesh lines, banks;
    lines.size = banks.size = {poles.d, poles.h, 1};
    for (const auto& feed : Utilities::network(city, poles))
    {
        if (!feed.meters) continue;
        const size_t start = lines.verts.size(), detail = banks.verts.size();
        // Four-sided dark cable with a warm reflected edge. The section
        // is transverse to the run, independent of its length and sag.
        const V2 across = (feed.hook-feed.pin).flat().unit().side();
        const V3 u = at(across), v{0,1,0};
        const V3 ring[] = {u, v, u*-1, v*-1};
        const int steps = feed.steps();
        for (int i = 0; i <= steps; ++i)
        {
            const V3 centre = feed.point(float(i)/steps);
            const int base = int(lines.verts.size());
            for (int j = 0; j < 4; ++j)
            {
                lines.verts.push_back(centre + ring[j]*.006f);
                lines.normals.push_back(ring[j]);
                lines.colors.push_back(rgb(j == 1 ? 0x594A49 : 0x272638, 255));
                lines.uv.push_back({-2, 0});
                const int a = base+j, b = base+(j+1)%4;
                if (i) for (int k : {a-4,b-4,b, a-4,b,a}) lines.tris.push_back(k);
            }
        }
        const auto h = feed.hook;
        appendBox(lines, {-.024f,h.Y-.053f,-.012f}, .048f,.075f,.017f, Palette::Ink);
        appendBox(lines, {-.009f,h.Y-.021f,h.Z-.01f}, .018f,.018f,-h.Z, 0x754F45);
        appendBox(lines, {-.014f,h.Y-.009f,h.Z-.013f}, .028f,.027f,.026f, Palette::Butter);
        if (feed.branch)
        {
            appendBox(lines, feed.pin-V3{.035f,.017f,.016f}, .07f,.034f,.032f, Palette::Ink);
            for (float x : {-.023f,.017f})
                appendBox(lines, feed.pin+V3{x,-.019f,-.018f}, .006f,.038f,.036f, 0xAF7850);
        }
        else
            appendBox(lines, feed.pin-V3{.013f,.014f,.013f}, .026f,.028f,.026f, Palette::Ink);
        // Conduit, rain hood, grouped enamel cases and glass dials.
        const float w = feed.meters*.061f;
        appendBox(banks, {-.006f,.36f,-.018f}, .012f,h.Y-.36f,.014f, 0x5B5351);
        appendBox(banks, {-w/2,.245f,-.019f}, w,.12f,.023f, 0x544740);
        appendBox(banks, {-w/2-.009f,.362f,-.06f}, w+.018f,.01f,.063f, Palette::Bottle);
        for (int i = 0; i < feed.meters; ++i)
        {
            const float x = -w/2+.061f*i+.005f;
            appendBox(banks, {x,.256f,-.044f}, .051f,.094f,.026f, i%2 ? 0x78958D : 0x849FA7);
            appendBox(banks, {x+.007f,.294f,-.048f}, .037f,.043f,.005f, Palette::Ink);
            appendBox(banks, {x+.012f,.305f,-.049f}, .027f,.025f,.002f, 0xF7DAA7);
            appendBox(banks, {x+.017f,.312f,-.050f}, .017f,.006f,.002f, Palette::Ink);
            appendBox(banks, {x+.033f,.267f,-.047f}, .009f,.011f,.004f, Palette::Chai);
            appendBox(banks, {x+.007f,.265f,-.046f}, .019f,.012f,.003f, 0xE4D7B9);
            appendBox(banks, {x+.011f,.269f,-.047f}, .011f,.003f,.002f, 0x655045);
            appendBox(banks, {x+.002f,.346f,-.046f}, .046f,.003f,.005f, 0xB8C9B1);
        }
        // Taper the runoff into the plaster. Thin painted faces also
        // let the lower edges of the pasted bills tear independently.
        auto patch = [&](float x, float y, float width, float height, float z,
                         int colour, float taper = 0, float slant = 0)
        {
            int first = int(banks.verts.size());
            for (auto p : {V3{x+taper,y,z}, V3{x+width-taper,y+slant,z},
                           V3{x+width,y+height+slant,z}, V3{x,y+height,z}})
            {
                banks.verts.push_back(p);
                banks.normals.push_back({0,0,-1});
                banks.colors.push_back(rgb(colour, 255));
                banks.uv.push_back({-2,0});
            }
            for (int k : {0,1,2,0,2,3}) banks.tris.push_back(first+k);
        };
        for (int i = 0; i < feed.meters; ++i)
        {
            const float y = .121f + .023f*((i+feed.meters)%4);
            const float x = -.46f*w+.059f*i;
            patch(x,y,.028f,.25f-y,-.0015f,0xC6AB8A,.013f,.008f);
            patch(x+.007f,y+.024f,.011f,.228f-y,-.002f,0xAC876B,.005f);
            patch(x+.032f,y+.047f,.008f,.202f-y,-.0015f,0xB99B7B,.003f);
        }
        const float x = feed.meters == 3 ? w/2+.016f : -w/2-.101f;
        patch(x,.217f,.079f,.10f,-.002f,0xC79C77,0,-.005f);
        patch(x+.006f,.227f,.053f,.011f,-.0025f,0x916858,0,-.003f);
        patch(x+.018f,.249f,.067f,.091f,-.003f,0xE8DAAB,0,.004f);
        patch(x+.023f,.32f,.055f,.011f,-.004f,0xAF5642,0,.003f);
        for (int i = 0; i < 3; ++i)
            patch(x+.025f,.30f-i*.013f,.042f-i*.006f,.005f,-.004f,0x8C795F,0,.003f);
        for (int i = 0; i < 5; ++i)
        {
            const float y = .235f + .004f*((i*2+feed.meters)%5);
            patch(x+.018f+i*.013f,y,.013f,.258f-y,-.0034f,0xE8DAAB,.002f,.002f);
        }
        auto place = [&](Mesh& mesh, size_t first)
        {
            for (size_t i = first; i < mesh.verts.size(); ++i)
            {
                mesh.verts[i] = feed.world(mesh.verts[i]) - at(poles.point);
                const V3 n = mesh.normals[i];
                mesh.normals[i] = at(feed.face.side()*n.X + feed.face*n.Z, n.Y);
            }
        };
        place(lines, start);
        place(banks, detail);
    }
    // Stage discards uploaded vertices. Keep the batch keys for later frames.
    if (!banks.verts.empty()) city.meshes.emplace(MeterBanks, std::move(banks));
    city.meshes.emplace(ServiceLines, std::move(lines));
}

Mesh entranceSurface(const City& city, const RoadEdges::Approach& edge)
{
    auto mesh = RoadEdges::paint(city, edge);
    if (edge.id == RoadEdges::Tiled)
    {
        // Steps rise inside the solid gate recess, beyond the shoe line.
        float x = (edge.door-edge.kerb).dot(edge.inward.side());
        float z = (edge.door-edge.kerb).dot(edge.inward);
        appendBox(mesh, {x-.20f, PavingHeight, z+.001f}, .40f, .022f, .076f, 0x9C563F, 83);
        appendBox(mesh, {x-.195f, PavingHeight+.022f, z+.038f}, .39f, .020f, .039f, 0xC88963, 83);
        appendBox(mesh, {x-.20f, PavingHeight+.013f, z}, .40f, .006f, .004f, Palette::Butter);
    }
    return mesh;
}

Mesh schoolBoard()
{
    Mesh m;
    m.size = {.26f, .08f, .03f};
    appendBox(m, {-.13f, 0, -.012f}, .26f, .08f, .024f, Palette::Ink);
    appendBox(m, {-.125f, .005f, -.014f}, .25f, .07f, .028f, Palette::Mango);
    // SCHOOL, readable from both ends of the van.
    constexpr const char* letters[] = {"111100111001111", "111100100100111", "101101111101101",
                                       "111101101101111", "111101101101111", "100100100100111"};
    for (int side : {-1, 1})
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < 15; ++i)
                if (letters[j][i] == '1')
                    appendBox(m, {side * (11 - 4*j - i%3) * .01f - .005f, .015f + (4 - i/3) * .01f,
                                  side > 0 ? .014f : -.015f}, .01f, .01f, .001f, Palette::Ink);
    return m;
}

// A sagging cord mounted to the two ends of the shop canopy. Reuse one
// instanced mesh per palette and stretch it to the actual frontage width.
Mesh garland(int style)
{
    constexpr int colours[][4] = {{Palette::Coral, Palette::Mango, Palette::Peacock, Palette::Cream},
                                   {Palette::Bottle, Palette::Butter, Palette::Cream, Palette::Lagoon},
                                   {Palette::Hibiscus, Palette::Cream, Palette::Coral, Palette::Mango}};
    Mesh mesh;
    mesh.size = {1, .20f, .30f};
    for (float x : {-.5f, .5f})
        appendBox(mesh, {x - .003f, 0, 0}, .006f, .008f, .28f, 0x503933);
    auto cord = [](float x) { return V3{x, .32f * x * x - .08f, 0}; };
    for (int i = 0; i < 16; ++i)
    {
        V3 left = cord(i / 16.f - .5f), right = cord((i + 1) / 16.f - .5f);
        V3 mid = (left + right) * .5f;
        int k = int(mesh.verts.size());
        int colour = colours[style][i % 4];
        for (auto v : {left, right, left + V3{0, .006f, 0}, right + V3{0, .006f, 0},
                       left + (right - left) * .11f, right + (left - right) * .11f,
                       mid + V3{.003f, -.105f, -.014f}})
        {
            mesh.verts.push_back(v);
            mesh.normals.push_back({0, 0, -1});
            mesh.colors.push_back(rgb(int(mesh.verts.size()) - k <= 4 ? 0x594333 : colour));
            mesh.uv.push_back({-2, 0});
        }
        mesh.tris.insert(mesh.tris.end(), {k, k + 1, k + 2, k + 1, k + 3, k + 2, k + 4, k + 5, k + 6});
        int bulb = int(mesh.colors.size());
        appendBox(mesh, left + V3{-.004f, -.023f, -.012f}, .008f, .023f, .022f, 0xffdf86);
        std::fill(mesh.colors.begin() + bulb, mesh.colors.end(), rgb(0xffdf86, 0));
    }
    return mesh;
}

// Local -Z faces the street. Scale the cloth across one shop bay while
// keeping the hanging brass lanterns the same size on narrow premises.
// M_Dhaka uses the finish byte independently of dye and texture.
constexpr int CanvasFinish = 81, WoodFinish = 82, BrassFinish = 75;

Mesh stripedCanopy(const StreetProfile& profile)
{
    Mesh mesh;
    mesh.size = {1, .16f, .37f};
    const float bay = 1.f / profile.stripes;
    for (int j = 0; j < profile.stripes; ++j)
    {
        float x = -.5f + j * bay;
        int first = int(mesh.verts.size());
        appendBox(mesh, {x, 0, -.36f}, bay, .012f, .36f, profile.cloth, CanvasFinish);
        appendBox(mesh, {x + .37f * bay, .001f, -.361f}, .26f * bay, .012f, .36f, profile.trim, CanvasFinish);
        // Pitch the fabric and its normals about the front rail.
        for (int k = first; k < int(mesh.verts.size()); ++k)
        {
            auto& v = mesh.verts[k];
            v.Y += (v.Z + .36f) * .23f;
            auto& n = mesh.normals[k];
            n.Z -= .23f * n.Y;
            n = n * (1 / std::sqrt(n.dot(n)));
        }
        // Carry the phone's stripe down each scallop so a pedestrian can
        // count the stripes from below the roof. Split the edges at the
        // colour changes to prevent the trim bleeding into the cloth.
        auto scallop = [&](float left, float right, int steps, int colour)
        {
            for (int i = 0; i <= steps; ++i)
            {
                float t = left + (right - left) * i / steps;
                float u = x + t * bay;
                float y = -.024f - .029f * (4 * t * (1 - t));
                int k = int(mesh.verts.size());
                for (auto v : {V3{u, .012f, -.361f}, V3{u, y, -.366f},
                               V3{u, y, -.366f}, V3{u, y - .008f, -.369f}})
                {
                    mesh.verts.push_back(v);
                    mesh.normals.push_back({0, 0, -1});
                    mesh.uv.push_back({-2, 0});
                }
                for (int tint : {colour, colour, Palette::Mango, Palette::Mango})
                    mesh.colors.push_back(rgb(tint, CanvasFinish));
                if (i)
                    for (int a : {k - 4, k - 2})
                        mesh.tris.insert(mesh.tris.end(), {a, a + 4, a + 1, a + 1, a + 4, a + 5});
            }
        };
        scallop(0, .37f, 3, profile.cloth);
        scallop(.37f, .63f, 2, profile.trim);
        scallop(.63f, 1, 3, profile.cloth);
    }
    for (float x : {-.47f, .46f})
        appendBox(mesh, {x, -.018f, -.35f}, .01f, .02f, .35f, 0x5d4434, WoodFinish);
    return mesh;
}

void leafCrown(Mesh& m, V3 root, float scale)
{
    using namespace Palette;
    // Fold broad leaves along the midrib and drop their tips
    // over the rails. A darker lower tier makes the shade read.
    for (int n = 0; n < 26; ++n)
    {
        float a = 2.4f*n+root.X;
        V3 dir{std::sin(a),0,std::cos(a)}, side{dir.Z,0,-dir.X};
        V3 base = root+V3{0,.026f*n*scale,0};
        V3 tip = base+(dir*1.13f+V3{0,.3f*std::sin(3*a)-.19f,0})*scale;
        V3 ridge = base+(dir*.53f+V3{0,.42f,0})*scale;
        auto start = int(m.verts.size());
        for (V3 v : {base,ridge+side*(.43f*scale),ridge+V3{0,.07f*scale,0},ridge-side*(.43f*scale),tip})
        {
            m.verts.push_back(v);
            m.normals.push_back(dir*.6f+V3{0,.8f,0});
            m.colors.push_back(rgb(n < 9 ? Bottle : n%3 ? Leaf : n%2 ? Jade : Lime));
            m.uv.push_back({-2,0});
        }
        for (int k : {0,1,2,0,2,3,1,4,2,2,4,3}) m.tris.push_back(start+k);
    }
}

// The railed end faces the existing road. Leave the outer edge open for
// the passing launches. The crossbar marks the limit of the playable pier.
Mesh riverLanding()
{
    using namespace Palette;
    Mesh m;
    m.size = {2.4f,.52f,1.8f};
    appendBox(m,{-1.18f,0,.21f},2.36f,.092f,.62f,Ink,71);
    appendBox(m,{-1.18f,.092f,.21f},2.36f,.02f,.62f,Butter,71);
    appendBox(m,{-.187f,.05f,-.9f},.374f,.062f,1.11f,Peacock,71);
    for (int i = 0; i < 14; ++i)
        appendBox(m,{-.17f,.112f,-.89f+i*.078f},.34f,.006f,.071f,i%3 ? Cream : Butter,WoodFinish);
    for (float side : {-1.f,1.f})
    {
        float x = side*.178f;
        for (int i = 0; i <= 6; ++i)
            appendBox(m,{x-.01f,.112f,-.89f+i*.18f},.02f,.17f,.02f,Peacock,71);
        for (float y : {.17f,.264f})
            appendBox(m,{x-.011f,y,-.89f},.022f,.018f,1.105f,Cream,71);
        for (float z : {.27f,.74f})
            for (float end : {.56f,1.07f})
            {
                appendBox(m,{side*end-.028f,.112f,z-.028f},.056f,.071f,.056f,Ink);
                appendBox(m,{side*end-.04f,.183f,z-.04f},.08f,.014f,.08f,Mango);
            }
        for (float end : {.32f,.76f,1.13f})
            appendBox(m,{side*end-.045f,.01f,.83f},.09f,.114f,.046f,Ink);
    }
    for (int i = 0; i < 8; ++i)
        appendBox(m,{-.17f+i*.0425f,.207f,-.896f},.0425f,.046f,.02f,i%2 ? Cream : Hibiscus);
    // Offset the small covered waiting bay to keep the river visible straight ahead.
    for (float x : {-.97f,-.37f})
        for (float z : {.32f,.67f})
            appendBox(m,{x,.112f,z},.025f,.344f,.025f,Bottle,71);
    for (int i = 0; i < 10; ++i)
    {
        float y = .447f+.012f*std::min(i,9-i);
        appendBox(m,{-1.03f,y,.225f+.055f*i},.75f,.024f,.056f,i%2 ? Peacock : Jade,71);
    }
    appendBox(m,{-.965f,.418f,.315f},.62f,.046f,.03f,Mango);
    appendBox(m,{-.924f,.112f,.53f},.5f,.069f,.085f,Chai,WoodFinish);
    return m;
}

// A shallow freight hull alongside the bank. Shape each strake between
// cross sections so the keel narrows and the sheer rises towards the bow.
Mesh riverHull()
{
    using namespace Palette;
    Mesh m;
    m.size = {4.4f,1.25f,1.3f};
    const float stations[] = {-2.15f,-1.86f,-1.44f,-.92f,-.36f,.18f,.73f,1.24f,1.65f,1.96f,2.16f};
    const float widths[] = {.29f,.49f,.55f,.55f,.55f,.55f,.55f,.5f,.385f,.205f,.012f};
    auto plate = [&](V3 a, V3 b, V3 c, V3 d, V3 normal, int paint)
    {
        int start = int(m.verts.size());
        for (auto v : {a,b,c,d})
        {
            m.verts.push_back(v);
            m.normals.push_back(normal);
            m.colors.push_back(rgb(paint,71));
            m.uv.push_back({-2,0});
        }
        for (int i : {0,1,2,0,2,3,2,1,0,3,2,0}) m.tris.push_back(start+i);
    };
    for (int i = 0; i < 10; ++i)
    {
        float x = stations[i], end = stations[i+1];
        auto edge = [&](int n, float side, float t)
        {
            return V3{stations[n],t*(.46f+.6f*(.55f-widths[n])),side*widths[n]*(.75f+.25f*t)};
        };
        for (float side : {-1.f,1.f})
        {
            V2 normal = V2{widths[i]-widths[i+1],side*(end-x)}.unit();
            auto band = [&](float low, float high, int paint)
            {
                plate(edge(i,side,low),edge(i+1,side,low),edge(i+1,side,high),edge(i,side,high),
                      {normal.X,0,normal.Y},paint);
            };
            band(0,.36f,i%3 ? Chai : 0x9f4434);
            band(.36f,.88f,i == 6 ? 0x874641 : i%2 ? 0x38455c : Ink);
            band(.88f,.94f,Butter);
            band(.94f,1,Peacock);
        }
        plate(edge(i,-1,1),edge(i+1,-1,1),edge(i+1,1,1),edge(i,1,1),{0,1,0},0x76473b);
        if (!i || i == 9)
        {
            int n = i ? 10 : 0;
            plate(edge(n,-1,0),edge(n,1,0),edge(n,1,1),edge(n,-1,1),{i ? 1.f : -1.f,0,0},Ink);
        }
    }
    // Incomplete hold coaming, stacked steel and staging along the near flank.
    appendBox(m,{-.95f,.46f,-.39f},2.09f,.07f,.78f,Ink);
    for (int i = 0; i < 9; ++i)
        for (float z : {-.42f,.39f})
            appendBox(m,{-.95f+.255f*i,.46f,z},.035f,.22f,.03f,Chai,71);
    for (int i = 0; i < 5; ++i)
        appendBox(m,{.31f+.02f*i,.53f+i*.027f,-.32f},.65f,.027f,.62f,i%2 ? Chai : Plum,71);
    for (int i = 0; i < 6; ++i)
        appendBox(m,{-.9f+i*.42f,0,-.62f},.024f,.59f,.024f,Chai,WoodFinish);
    appendBox(m,{-.97f,.29f,-.65f},2.27f,.03f,.11f,Butter,WoodFinish);
    appendBox(m,{-.95f,.55f,-.62f},2.23f,.018f,.018f,Mango);
    appendBox(m,{-1.79f,.46f,-.38f},.69f,.33f,.76f,Peacock,71);
    appendBox(m,{-1.71f,.79f,-.36f},.61f,.27f,.72f,Cream,71);
    for (int i = 0; i < 4; ++i)
        for (float z : {-.37f,.35f})
            appendBox(m,{-1.68f+.145f*i,.876f,z},.116f,.141f,.02f,Ink);
    for (float x : {-1.72f,-1.11f})
        appendBox(m,{x,.876f,-.31f},.02f,.141f,.62f,River);
    appendBox(m,{-1.79f,1.06f,-.416f},.78f,.043f,.832f,Coral,71);
    appendBox(m,{-1.91f,.59f,.03f},.11f,.61f,.14f,Ink);
    appendBox(m,{-1.91f,1.13f,.03f},.11f,.04f,.14f,Mango);
    return m;
}

// A five-metre module. Keep the planting below the sightline and the
// concrete high enough to hide the wheels across the carriageway.
Mesh northernMedian(bool planted)
{
    using namespace Palette;
    Mesh m;
    m.size = {.06f,.21f,.4f};
    if (planted)
    {
        appendBox(m,{-.03f,0,-.2f},.06f,.044f,.4f,0x995337,72);
        appendBox(m,{-.025f,.044f,-.2f},.05f,.005f,.4f,0x583927);
        for (int i = 0; i < 8; ++i)
        {
            float z = -.173f+.049f*i;
            appendBox(m,{-.003f,.046f,z},.006f,.103f,.006f,Bottle,71);
            if (i != 3 && i != 4)
            {
                float y = .066f+.017f*((i*5)%4);
                appendBox(m,{-.004f,.048f,z},.008f,y-.048f,.006f,Bottle);
                leafCrown(m,{0,y,z},.022f);
            }
        }
        for (float y : {.073f,.149f})
            appendBox(m,{-.005f,y,-.2f},.01f,.009f,.4f,Peacock,71);
    }
    else
    {
        appendBox(m,{-.03f,0,-.199f},.06f,.049f,.398f,0x71685f,72);
        appendBox(m,{-.022f,.049f,-.198f},.044f,.121f,.396f,0xb3a58d,72);
        appendBox(m,{-.023f,.17f,-.198f},.046f,.012f,.396f,0xd2c2a5,72);
        for (float x : {-.023f,.022f})
        {
            appendBox(m,{x,.05f,-.177f},.001f,.103f,.071f,Ink,71);
            appendBox(m,{x,.064f,-.177f},.001f,.061f,.071f,Mango,71);
            for (float z : {-.059f,.138f})
                appendBox(m,{x,.093f,z},.001f,.01f,.01f,0x706661);
        }
    }
    return m;
}

// Keep the original shop and its signs centred. A roll-up door on
// the left serves the delivery van and the right bay holds parcels.
Mesh northernShop()
{
    using namespace Palette;
    Mesh m;
    m.size = {15,5.45f,15};
    appendBox(m,{-7.5f,5,-7.5f},15,.45f,15,0xceb690,72);
    appendBox(m,{-7.5f,0,1},15,5,6.5f,0x635853,72);
    for (float x : {-7.5f,7.17f})
        appendBox(m,{x,0,-7.5f},.33f,5,8.5f,0xc9ae8b,72);
    for (float x : {-7.15f,3.29f})
    {
        appendBox(m,{x,0,-.47f},3.86f,5,1.47f,0x445960,71);
        for (int i = 0; i < 20; ++i)
            appendBox(m,{x,.19f*i,-.53f},3.86f,.038f,.06f,0x768585,71);
    }
    appendBox(m,{3.31f,0,-6.98f},3.86f,1.49f,6.3f,Peacock,71);
    for (int i = 0; i < 5; ++i)
    {
        float x = 3.52f+1.16f*(i%3), y = i < 3 ? 1.49f : 2.23f;
        appendBox(m,{x,y,-6.86f},1.12f,.74f,1.2f,i%2 ? 0xb37c41 : 0xd79d58);
        appendBox(m,{x+.45f,y,-6.87f},.19f,.74f,.024f,Butter);
    }
    for (int i = 0; i < 12; ++i)
    {
        int cloth = i%3 ? Peacock : Butter;
        appendBox(m,{3.28f+.32f*i,4.26f,-7.49f},.32f,.18f,6.83f,cloth);
        appendBox(m,{3.28f+.32f*i,3.91f,-7.49f},.32f,.35f,.08f,cloth);
    }
    return m;
}

// Alternating turquoise glazing and pale vertical fins wrap each return.
// The same storey fits below and above the existing setback.
Mesh officeRibbon()
{
    Mesh m;
    m.size = {15,3.2f,15};
    appendBox(m, {-7.5f,0,-7.5f}, 15,.62f,15,0x244753,71);
    appendBox(m, {-7.38f,.62f,-7.38f}, 14.76f,2.46f,14.76f,0x427883,78);
    appendBox(m, {-7.5f,3.08f,-7.5f}, 15,.12f,15,Palette::Butter,72);
    for (float edge : {-7.5f,7.28f})
        for (int i = 0; i <= 6; ++i)
        {
            float a = 2.4f*i-7.32f;
            const int paint = i == 1 || i == 5 ? Palette::Cream : 0x274954;
            appendBox(m, {a,0,edge}, .24f,3.2f,.22f,paint,71);
            appendBox(m, {edge,0,a}, .22f,3.2f,.24f,paint,71);
        }
    return m;
}

// Keep the centre open for the previous shop front. The two vehicles
// sit behind the kerb inside the same solid lot as the vendor counter.
Mesh serviceFront(bool stand)
{
    using namespace Palette;
    Mesh m;
    m.size = {15,3.65f,15};
    appendBox(m, {-7.5f,3.50f,-7.5f}, 15,.15f,15,0xb89872,72);
    appendBox(m, {-7.5f,0,5.2f}, 15,3.50f,2.3f,0x534748,72);
    for (float x : {-7.5f,7.19f})
        appendBox(m, {x,0,-7.5f}, .31f,3.50f,12.7f,0xd4bc91,72);
    if (stand)
    {
        // Scalloped valance, striped cloth and two rows of stacked fruit.
        for (int i = 0; i < 14; ++i)
        {
            const int stripe = i%2 ? Mango : Chai;
            appendBox(m, {2.85f+.30f*i,2.88f,-7.45f}, .30f,.12f,3.36f,stripe);
            appendBox(m, {2.85f+.30f*i,2.66f+.05f*(i%2),-7.49f}, .30f,.23f,.08f,stripe);
        }
        appendBox(m, {3,0,-7.39f}, 3.96f,1.14f,1.05f,Peacock,71);
        for (int i = 0; i < 3; ++i)
        {
            float x = 3.05f+i*1.31f;
            appendBox(m, {x,1.14f,-7.43f}, 1.21f,.18f,1.12f,0x996544);
            for (int j = 0; j < 6; ++j)
                appendBox(m, {x+.07f+.37f*(j%3),1.32f,-7.36f+.43f*(j/3)}, .31f,.24f+.04f*(j%2),.36f,
                          i == 0 ? Lime : i == 1 ? Saffron : Chai);
        }
    }
    else
    {
        appendBox(m, {-7.19f,0,-2}, 14.38f,3.5f,7.2f,0x79584c,72);
        for (float x : {-7.16f,3.14f})
        {
            appendBox(m, {x,0,-7.1f}, 4.02f,3.48f,5.1f,0xb69378,72);
            appendBox(m, {x+.18f,.06f,-7.23f}, 3.66f,2.88f,.14f,0x546a68,71);
            for (int i = 0; i < 15; ++i)
                appendBox(m, {x+.18f,.19f+.18f*i,-7.27f}, 3.66f,.047f,.05f,
                          i < 3 ? 0x976c4b : i%4 ? 0x788781 : 0x86988e,71);
            appendBox(m, {x,2.93f,-7.48f}, 4.02f,.23f,.44f,0x7d4c35,71);
            appendBox(m, {x+1.77f,.12f,-7.32f}, .44f,.2f,.06f,Ink,71);
        }
    }
    return m;
}

Mesh flyoverShade()
{
    Mesh m;
    // Dark inset between the existing beams and repeated transverse ties.
    // Even the lower edge stays above the pier caps.
    m.size = {.476f,.126f,1};
    appendBox(m, {-.222f,.09f,-.5f}, .444f,.036f,1,0x514853,72);
    for (int i = 0; i < 4; ++i)
        appendBox(m, {-.238f,.018f,-.385f+i*.25f}, .476f,.08f,.026f,0x857568,72);
    return m;
}

// Local -Z faces the street. Leave the original lobby on its centreline
// behind the portico, with all new geometry inside the old ground floor.
Mesh lakesideFront(bool tower)
{
    using namespace Palette;
    Mesh m;
    m.size = {15,3.65f,15};
    appendBox(m, {-7.5f,0,-7.5f}, 15,.1f,15,tower ? 0xbcab95 : 0x937665,72);
    appendBox(m, {-7.5f,3.43f,-7.5f}, 15,.22f,15,tower ? Cream : 0xd6b897,72);
    appendBox(m, {-7.49f,.1f,-1.1f}, 14.98f,3.33f,8.59f,0x514845,72);
    for (float hand : {-1.f,1.f})
    {
        appendBox(m, {hand*7.32f-.17f,.1f,-7.32f}, .34f,3.33f,6.23f,tower ? 0x475860 : 0xa27664,72);
        // Bands of lighter stone lead back to the door.
        appendBox(m, {hand*1.89f-.08f,.1f,-7.5f}, .16f,.02f,5.8f,Butter,72);
        if (tower)
        {
            // Stagger the piers and the vertical sun screen to give
            // passing traffic two distinct planes of parallax.
            for (float depth : {-6.83f,-4.38f})
            {
                float x = hand*3.12f;
                appendBox(m, {x-.24f,.1f,depth}, .48f,3.33f,.56f,0xd9d5bf,72);
                appendBox(m, {x-.27f,.1f,depth-.03f}, .54f,.45f,.62f,Peacock,71);
                appendBox(m, {x-.05f,.55f,depth-.02f}, .1f,2.88f,.03f,0x90634a,71);
            }
            for (int i = 0; i < 7; ++i)
                appendBox(m, {hand*(4.28f+.44f*i)-.07f,.1f,-4.96f}, .14f,3.33f,.65f,Peacock,71);
            appendBox(m, {hand*5.52f-1.53f,.1f,-6.96f}, 3.06f,.68f,1.62f,0x555555,72);
            appendBox(m, {hand*5.52f-1.57f,.78f,-7}, 3.14f,.12f,1.7f,Cream,72);
            for (int i = 0; i < 3; ++i)
                leafCrown(m, {hand*(4.6f+.91f*i),.9f,-6.2f}, .52f);
        }
        else
        {
            // Faded render, interrupted brick courses and folded gates.
            const float left = hand < 0 ? -7.22f : 2.4f;
            appendBox(m, {left,.1f,-7.26f}, 4.82f,1.85f,.28f,0xc8aa88,72);
            appendBox(m, {left,1.95f,-7.36f}, 4.82f,.14f,.47f,0x887463,72);
            for (int row = 0; row < 7; ++row)
                for (int j = 0; j < 10; ++j)
                {
                    if (row >= 2 && (j+row*row+int(hand))%9 > 5-row) continue;
                    appendBox(m, {left+.46f*j+.21f*(row%2),.11f+.16f*row,-7.29f}, .44f,.14f,.04f,
                              (j+row)%3 ? Chai : 0x974f40,72);
                }
            float x = hand*2.38f;
            appendBox(m, {x-.25f,.1f,-7.41f}, .5f,2.36f,.67f,0xe0c798,72);
            appendBox(m, {x-.32f,2.46f,-7.48f}, .64f,.15f,.81f,Chai,72);
            appendBox(m, {x-.11f,2.07f,-7.45f}, .22f,.24f,.06f,0xa67f50,0);
            for (int j = 0; j < 8; ++j)
                appendBox(m, {x-.08f,.1f,-6.76f+.35f*j}, .16f,2.05f,.08f,Bottle,71);
            for (float y : {.32f,1.7f})
                appendBox(m, {x-.07f,y,-6.78f}, .14f,.11f,2.62f,Bottle,71);
            for (float u : {3.73f,5.97f})
            {
                appendBox(m, {hand*u-.12f,.1f,-6.1f}, .24f,2.14f,.23f,0x664133);
                leafCrown(m, {hand*u,2.23f,-6.02f}, 1);
                if (hand < 0)
                    leafCrown(m, {hand*u+.36f,2.54f,-5.92f}, .72f);
            }
        }
    }
    if (tower)
    {
        appendBox(m, {-3.68f,3.08f,-7.48f}, 7.36f,.35f,3.5f,Bottle,71);
        appendBox(m, {-3.67f,3.14f,-7.5f}, 7.34f,.055f,.03f,Butter,71);
        for (float z : {-6.7f,-5.3f})
            appendBox(m, {-2.31f,3.04f,z}, 4.62f,.05f,.12f,0xad935e,0);
    }
    return m;
}

// The existing lobby or shop is drawn inside this shell. Its centre
// stays on the original interaction axis. Local -Z faces the pavement.
// Model-space sockets. Keep the front at -7.5 and the two original
// textile door axes intact. All stock sits behind the collision line.
Mesh centralFront(int id, float h)
{
    using namespace Palette;
    Mesh m;
    m.size = {15,h,15};
    const bool garden = id == Central::Fence, cloth = id == Central::Fabrics;
    const bool repair = id == Central::Repair;
    appendBox(m, {-7.5f,0,-7.5f}, 15,.1f,15,0x977766,72);
    appendBox(m, {-7.5f,h-.18f,-7.5f}, 15,.18f,15,garden ? Bottle : Cream,72);
    appendBox(m, {-7.49f,.1f,-1.35f}, 14.98f,h-.28f,8.84f,0x514645,72);
    for (float hand : {-1.f,1.f})
    {
        appendBox(m, {hand*7.34f-.14f,.1f,-7.38f}, .28f,h-.28f,6.05f,garden ? Chai : 0x80746c,72);
        if (garden)
        {
            const float left = hand < 0 ? -7.2f : 2.2f;
            appendBox(m, {left,.1f,-7.45f}, 5,.49f,.48f,0xbf694e,72);
            appendBox(m, {left,.59f,-7.49f}, 5,.11f,.58f,Cream,72);
            for (float y : {.81f,1.89f})
                appendBox(m, {left,y,-7.25f}, 5,.065f,.07f,Bottle,71);
            for (int n = 0; n <= 16; ++n)
                appendBox(m, {left+n*.305f,.7f,-7.29f}, .046f,1.39f,.06f,Ink,71);
            // Layered, lobed tree crowns above the iron fence.
            for (float x : {left+1.16f,left+3.71f})
            {
                appendBox(m, {x-.13f,.1f,-6.32f}, .26f,2.53f,.25f,0x654439);
                leafCrown(m, {x,2.29f,-6.21f}, 1);
            }
        }
    }
    if (garden) return m;
    if (cloth)
    {
        constexpr int dyes[] = {Hibiscus, Mango, Peacock, Lilac, Plum, Jade, Saffron};
        for (int n = 0; n < 18; ++n)
        {
            const float x = -7.2f+.8f*n;
            const int shade = n%3 ? Hibiscus : Butter;
            appendBox(m, {x,3.04f,-7.48f}, .8f,.09f,5.4f,shade);
            appendBox(m, {x,2.83f-.08f*(n%2),-7.48f}, .8f,.3f,.055f,shade);
        }
        // Draped lengths with a folded edge and two woven borders.
        for (float centre : {-5.93f,0.f,5.93f})
        {
            appendBox(m, {centre-1.25f,2.61f,-5.27f}, 2.5f,.06f,.07f,Ink,71);
            appendBox(m, {centre-1.24f,.1f,-6.13f}, 2.48f,.62f,1.15f,Chai);
            for (int n = 0; n < 4; ++n)
            {
                float x = centre-1.2f+n*.6f, bottom = 1.02f+.11f*(n%3);
                int k = int(centre+6)+n;
                appendBox(m, {x,bottom,-5.33f}, .57f,2.61f-bottom,.07f,dyes[k%7]);
                appendBox(m, {x,bottom,-5.4f}, .09f,2.61f-bottom,.07f,dyes[k%7]);
                for (float dy : {.09f,.18f})
                    appendBox(m, {x,bottom+dy,-5.42f}, .57f,.04f,.03f,Butter);
                for (int i = 0; i <= k%3; ++i)
                    appendBox(m, {x,.72f+.084f*i,-6.08f}, .55f,.08f,.6f,dyes[(k+i+3)%7]);
            }
        }
        return m;
    }
    // A raised shutter and two inset tracks lead away from the kerb.
    for (int n = 0; n < 6; ++n)
        appendBox(m, {-7.2f,h-.33f-.145f*n,-6.98f}, 14.4f,.13f,.15f,repair ? River : Peacock,71);
    for (float x : {-1.98f,1.98f})
        appendBox(m, {x,.1f,-7.41f}, .16f,.02f,4.89f,Butter);
    auto wheel = [&](float x, float y, float z, float radius)
    {
        // Rotate short tread blocks and spokes about the axle.
        for (int i = 0; i < 16; ++i)
        {
            float a = i*.39269908f, c = std::cos(a), s = std::sin(a);
            auto first = m.verts.size();
            appendBox(m, {x-.08f,radius*.8f,-radius*.2f}, .16f,radius*.2f,radius*.4f,Ink);
            if (i%2 == 0) appendBox(m, {x-.024f,0,-.018f}, .048f,radius*.84f,.036f,0xc2b7a2,71);
            auto rotate = [&](V3 v) { return V3{v.X,c*v.Y-s*v.Z,s*v.Y+c*v.Z}; };
            for (size_t j = first; j < m.verts.size(); ++j)
            {
                m.verts[j] = rotate(m.verts[j])+V3{0,y,z};
                m.normals[j] = rotate(m.normals[j]);
            }
        }
    };
    if (repair)
    {
        // Workshop proposal only. Twin lift posts, arms and a wheel rack.
        for (float hand : {-1.f,1.f})
        {
            float x = hand*3.28f;
            appendBox(m, {x-.24f,.1f,-5.75f}, .48f,3.96f,.57f,River,71);
            appendBox(m, {x-.33f,.65f,-5.79f}, .66f,.62f,.66f,Ink,71);
            for (float z : {-6.26f,-5.08f})
                appendBox(m, {std::min(x,hand*2.16f),.75f,z}, 1.12f,.18f,.88f,Mango,71);
        }
        appendBox(m, {-6.9f,.1f,-6.1f}, 2.35f,.93f,1.37f,Hibiscus);
        for (int j = 0; j < 3; ++j) wheel(4.6f+.76f*j,.84f,-5.68f,.72f);
        return m;
    }
    auto crate = [&](float x, float y, float z, int tint)
    {
        appendBox(m, {x,y,z}, 1.26f,.58f,.96f,tint);
        for (float dy : {.05f,.47f})
            appendBox(m, {x-.035f,y+dy,z-.04f}, 1.33f,.08f,1.04f,0xe6c282);
        appendBox(m, {x+.41f,y+.29f,z-.012f}, .44f,.11f,.02f,Ink);
    };
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4-i; ++j)
            crate(2.59f+1.45f*i,.1f+.59f*j,-4.95f-.87f*i,(i+j)%2 ? Chai : Saffron);
    // Handcart faces into the bay. Handles point back to the street.
    for (float x : {-5.53f,-3.37f})
    {
        wheel(x,.68f,-5.07f,.57f);
        appendBox(m, {x-.075f,.8f,-7.43f}, .15f,.17f,3.92f,Bottle,71);
        appendBox(m, {x-.09f,.78f,-7.45f}, .18f,.2f,.48f,Chai);
        appendBox(m, {x-.08f,.1f,-6.29f}, .16f,.7f,.15f,Bottle,71);
    }
    appendBox(m, {-5.43f,.87f,-6.27f}, 1.96f,.17f,2.48f,Chai);
    appendBox(m, {-5.74f,.62f,-5.13f}, 2.58f,.12f,.12f,Ink,71);
    crate(-5.08f,1.04f,-5.97f,Jade);
    crate(-5.08f,1.04f,-4.89f,Peacock);
    return m;
}

Mesh westernFront(int id)
{
    using namespace Palette;
    Mesh m;
    m.size = {15,3.65f,15};
    const bool garden = id == Western::GardenWall;
    const bool slab = id == Western::OpenSlab;
    const int cement = 0xb4a896;
    appendBox(m, {-7.5f,0,-7.5f}, 15,.13f,15,0x997f6d,72);
    appendBox(m, {-7.5f,3.38f,-7.5f}, 15,.27f,15,slab ? cement : Cream,72);
    const float back = garden ? 5.7f : 7.49f;
    appendBox(m, {-back,.13f,-1.5f}, back*2,3.25f,8.99f,garden ? 0x656454 : 0x463b3c,72);
    if (garden)
    {
        // Brick plinth, plaster panels, iron grille and planting behind
        // the coping. Break the line only at the existing central lobby.
        for (float hand : {-1.f,1.f})
        {
            const int startPanel = int(m.verts.size()), startIndex = int(m.tris.size());
            const float left = hand < 0 ? -7.49f : 2.49f;
            appendBox(m, {left,.13f,-7.29f}, 5,1.56f,.26f,0xd9c7a5,72);
            appendBox(m, {left,.13f,-7.35f}, 5,.46f,.36f,Chai,72);
            appendBox(m, {left,1.68f,-7.36f}, 5,.12f,.39f,0xe8d3ad,72);
            appendBox(m, {left,2.33f,-7.19f}, 5,.065f,.07f,Bottle,71);
            for (int j = 0; j < 20; ++j)
                appendBox(m, {left+.25f*j,1.79f,-7.17f}, .034f,.56f,.04f,Bottle,71);
            for (float x : {2.55f,5.09f,7.32f})
            {
                appendBox(m, {hand*x-.15f,.13f,-7.42f}, .3f,2.33f,.47f,0xc47956,72);
                appendBox(m, {hand*x-.18f,2.46f,-7.47f}, .36f,.09f,.55f,Cream,72);
            }
            appendBox(m, {left,.13f,-6.94f}, 5,1.54f,1.3f,0x655036);
            // Two staggered fans of folded leaves. The outer leaves
            // fall lower and show their darker underside through the bars.
            for (int j = 0; j < 6; ++j)
            {
                const float x = left+.59f+.76f*j;
                for (int k = -2; k <= 2; ++k)
                {
                    const float h = 2.79f+.43f*std::sin(2*x)+.12f*std::cos(x*5+k)-.16f*std::abs(k);
                    const int start = int(m.verts.size());
                    const V3 mid{x+.16f*k,h-.44f,-6.62f+.1f*k};
                    for (V3 v : {V3{x,1.62f,-6.1f}, mid+V3{-.23f,0,0}, mid+V3{0,.06f,-.12f},
                                 mid+V3{.23f,0,0}, V3{x+.25f*k+.075f*std::cos(8*x),h,-6.76f+.08f*k}})
                    {
                        m.verts.push_back(v);
                        m.normals.push_back({0,.6f,-.8f});
                        m.colors.push_back(rgb(v.Y == h ? (j%2 ? Lime : Jade) : k%2 ? Leaf : Bottle));
                        m.uv.push_back({-2,0});
                    }
                    for (int i : {0,1,2,0,2,3,1,4,2,2,4,3}) m.tris.push_back(start+i);
                }
            }
            // Turn each wing along the side of the compound. Shorten
            // the repeats so the front and rear piers do not overlap.
            const int endPanel = int(m.verts.size()), endIndex = int(m.tris.size());
            for (int bay = 0; bay < 3; ++bay)
            {
                const int offset = int(m.verts.size()) - startPanel;
                for (int i = startPanel; i < endPanel; ++i)
                {
                    const auto v = m.verts[i], n = m.normals[i];
                    const auto tint = m.colors[i];
                    m.verts.push_back({-hand*v.Z,v.Y,(hand*v.X-2.49f)*.96f-6.94f+bay*4.8f});
                    m.normals.push_back({-hand*n.Z,n.Y,hand*n.X});
                    m.colors.push_back(tint);
                    m.uv.push_back({-2,0});
                }
                for (int k = startIndex; k < endIndex; ++k) m.tris.push_back(offset+m.tris[k]);
            }
        }
        return m;
    }

    // Leave both returns open under the beam. The tea shop has a
    // painted wraparound fascia and pendant lamps. The unfinished market
    // shows the formwork joints and the full depth of the concrete deck.
    for (float hand : {-1.f,1.f})
    {
        float x = 7.23f*hand-.18f;
        for (float z : {-7.34f,-3.5f})
            appendBox(m, {x,.13f,z}, .36f,3.25f,.38f,slab ? cement : Peacock,72);
        appendBox(m, {x,3.04f,-7.39f}, .36f,.34f,5.9f,slab ? cement : Bottle,72);
        if (!slab)
        {
            appendBox(m, {hand*7.34f-.15f,2.73f,-7.47f}, .3f,.71f,6,Bottle,71);
            appendBox(m, {hand*7.37f-.12f,2.77f,-7.48f}, .24f,.09f,6,Mango,71);
        }
    }
    if (!slab)
    {
        appendBox(m, {-7.48f,2.73f,-7.45f}, 14.96f,.68f,.37f,Bottle,71);
        appendBox(m, {-7.49f,2.78f,-7.49f}, 14.98f,.09f,.05f,Mango,71);
        for (int j = -3; j <= 3; ++j)
        {
            appendBox(m, {j*2.f,2.41f,-6.31f}, .04f,.98f,.04f,Ink);
            appendBox(m, {j*2.f-.24f,2.37f,-6.53f}, .52f,.14f,.5f,Hibiscus);
            appendBox(m, {j*2.f-.11f,2.16f,-6.43f}, .26f,.21f,.27f,Butter,0);
        }
        // Two narrow benches facing the counter, with a central aisle.
        for (float x : {-5.98f,2.3f})
        {
            for (float offset : {.18f,3.34f})
                appendBox(m, {x+offset,.13f,-7.11f}, .16f,.48f,.46f,Ink,71);
            appendBox(m, {x,.61f,-7.13f}, 3.68f,.09f,.52f,Chai,WoodFinish);
        }
        return m;
    }
    for (int i = -3; i <= 3; ++i)
        appendBox(m, {i*2.f,3.36f,-7.49f}, .042f,.03f,6,0x746556);
    for (float x : {-5.9f,-3.3f,3.3f,5.9f})
    {
        const float y = x < 0 ? .54f : .60f;
        appendBox(m, {x-1.18f,.13f,-7.21f}, 2.36f,y-.13f,1.3f,0x68442d,WoodFinish);
        for (int j = 0; j < 3; ++j)
            appendBox(m, {x-1.19f,y-.31f+.15f*j,-7.29f}, 2.38f,.10f,.11f,Chai,WoodFinish);
        const int tint = x < -5 ? Mango : x < 0 ? Jade : x < 5 ? Coral : Lime;
        for (int tier = 0; tier < 2; ++tier)
            for (int j = 0; j < 6-tier; ++j)
                for (int k = 0; k < 3-tier; ++k)
                {
                    float a = x-1.06f+j*.37f+tier*.18f, b = -7.1f+k*.38f+tier*.18f;
                    const float radius = .155f+.022f*std::sin(j*3+k+x);
                    const V3 centre{a+.15f,y+.13f+.20f*tier,b+.15f};
                    int first = int(m.verts.size());
                    // Squat fruit with a flat top catching the light.
                    for (float h : {-.72f,.12f,.77f})
                        for (int side = 0; side < 6; ++side)
                        {
                            const float angle = side*60*Rad+.17f*j;
                            const float r = std::abs(h) < .5f ? 1.f : .62f;
                            V3 n{r*std::cos(angle),h,r*std::sin(angle)};
                            m.verts.push_back(centre+n*radius);
                            m.normals.push_back(n);
                            m.colors.push_back(rgb(tint));
                            m.uv.push_back({-2,0});
                            if (h < 0) continue;
                            const int next = (side+1)%6;
                            int ring = first+(h > .5f ? 6 : 0);
                            for (int v : {side,next,6+side,6+side,next,6+next})
                                m.tris.push_back(ring+v);
                        }
                    for (int v = 1; v < 5; ++v)
                        for (int i : {0,v,v+1}) m.tris.push_back(first+12+i);
                }
    }
    return m;
}

// The upper gallery sits one storey above the district fittings. Local
// -Z faces the street. Both ends of the slab run back into the wall.
Mesh screenedBay()
{
    Mesh m;
    using namespace Palette;
    m.size = {3.75f, 3.2f, 1.62f};
    for (float h : {0.f, 3.04f})
    {
        appendBox(m, {-1.875f,h,-1.58f}, 3.75f,.16f,1.62f, 0xd6c9ac,72);
        appendBox(m, {-1.875f,h+.04f,-1.59f}, 3.75f,.07f,.02f, Peacock,72);
    }
    for (float x : {-1.81f, 1.72f})
        appendBox(m, {x,.16f,-1.47f}, .09f,2.88f,1.47f, Bottle,71);
    for (int i = -7; i <= 7; ++i)
        appendBox(m, {i*.225f-.02f,.16f,-1.47f}, .04f,2.88f,.045f, Ink,71);
    for (float y : {.28f,1.12f,2.6f,2.88f})
    {
        appendBox(m, {-1.81f,y,-1.49f}, 3.62f,.055f,.05f, Bottle,71);
        for (float x : {-1.81f,1.75f})
            appendBox(m, {x,y,-1.46f}, .055f,.055f,1.5f, Bottle,71);
    }
    return m;
}

// Fill the recess between the original longitudinal girders. Keep
// the bearing plane and both running surfaces of skyline.py intact.
Mesh boxGirder()
{
    Mesh m;
    m.size = {1.26f,.13f,1};
    appendBox(m, {-.26f,.003f,-.5f}, .52f,.131f,1, 0x988b80,72);
    for (int i = 0; i < 4; ++i)
    {
        float x = .516f+.037f*i;
        for (float left : {-x, .48f})
            appendBox(m, {left,.052f+.02f*i,-.5f}, x-.48f,.021f,1, 0xb3a28e,72);
    }
    for (int i = -2; i <= 2; ++i)
        appendBox(m, {-.224f,.001f,i*.2f-.002f}, .448f,.003f,.004f, 0x655d59,72);
    return m;
}

Mesh stairShade()
{
    Mesh m;
    m.size = {.29f,2.73f,1.78f};
    // Follow the stair stringers, supported on the existing railing.
    for (int i = 0; i <= 25; i += 5)
        for (float x : {-.109f,.109f})
            appendBox(m, {x-.007f,2.25f-i*.08f,-.642f+i*.068f}, .014f,.47f,.014f, Palette::Bottle,71);
    int first = int(m.verts.size());
    appendBox(m, {-.145f,2.7f,-.675f}, .29f,.017f,1.76f, Palette::Butter,71);
    for (int i = 0; i < 11; ++i)
        appendBox(m, {-.145f,2.691f,-.642f+i*.17f}, .29f,.032f,.016f, Palette::Peacock,71);
    for (int i = first; i < int(m.verts.size()); ++i)
    {
        auto& v = m.verts[i];
        v.Y -= (v.Z+.635f)*(.08f/.068f);
        auto& n = m.normals[i];
        n.Z += n.Y*(.08f/.068f);
        n = n*(1/std::sqrt(n.dot(n)));
    }
    return m;
}

Mesh departureApron()
{
    using namespace Northwest;
    Mesh m;
    m.size = {Apron,.26f,Apron};
    appendBox(m, {-Apron/2,-.02f,-Apron/2}, Apron,.02f,Apron, 0x998e7e,72);
    for (int row : {-1,1})
    {
        for (int j = -3; j <= 3; ++j)
            appendBox(m, {1.19f*j-.02f,.001f,row*2.83f-1.13f}, .04f,.003f,2.26f, Palette::Butter,72);
        // Leave the centre of the apron open. Bags sit in the
        // intervals between painted bays, clear of every bus nose.
        for (int j : {-2,0,2})
        {
            if (j == -2*row || (!j && row < 0)) continue;
            float x = j*1.19f, z = row*1.48f;
            appendBox(m, {x-.13f,0,z-.08f}, .26f,.19f,.16f, j ? Palette::Plum : Palette::River,81);
            for (float dx : {-.08f,.055f})
                appendBox(m, {x+dx,0,z-.082f}, .025f,.194f,.164f, Palette::Chai,82);
            appendBox(m, {x-.04f,.19f,z-.012f}, .08f,.035f,.024f, Palette::Ink);
            appendBox(m, {x+.14f,0,z-.12f}, .2f,.13f,.2f, Palette::Papaya,81);
        }
    }
    return m;
}

// Keep the two sign and stock sockets in market.py at x = +/-4.51.
// Both designs fill the existing shell, including the threshold.
Mesh historicShop(const City& city, int module)
{
    using namespace Palette;
    if (module == HistoricCore::Tray || module == HistoricCore::Rail)
    {
        const bool rail = module == HistoricCore::Rail;
        Mesh m = city.meshes.at(rail ? LaneFold : LaneShutter);
        for (float hand : {-1.f, 1.f})
        {
            // Shallow divided trays on the face of each counter. Leave
            // the original seller's wares and the overhead blade clear.
            float x = hand*4.765f;
            appendBox(m, {x-1.79f,.73f,-7.45f}, 3.58f,.06f,.28f, Chai, WoodFinish);
            for (int i = 0; i < 9; ++i)
            {
                float left = x-1.76f+.395f*i;
                int tint = i%3 == 1 ? Butter : rail ? Coral : Jade;
                appendBox(m, {left,.79f,-7.42f}, .34f,.06f+.045f*(i%2),.16f,tint);
                appendBox(m, {left,.77f,-7.46f}, .34f,.038f,.05f,Mango,BrassFinish);
            }
            // Pendants beneath the shade, set back from its valance.
            for (int i = -1; i <= 1; ++i)
            {
                float a = x + i*1.39f, y = 2.18f + (rail && i ? .12f : 0);
                appendBox(m, {a-.022f,y,-6.78f}, .044f,.53f,.044f,Ink);
                appendBox(m, {a-.15f,y,-6.9f}, .30f,.08f,.28f,rail ? Mango : Hibiscus);
                appendBox(m, {a-.077f,y-.12f,-6.84f}, .154f,.12f,.15f,Butter,0);
            }
        }
        return m;
    }

    // Wide lintel, narrow folding gate and two open work bays. Draw the
    // rear stock wall back from the counter without moving the shop door.
    const bool rack = module == HistoricCore::Rack;
    Mesh m;
    m.size = {15,3.6f,15};
    const int paint = rack ? River : Bottle, trim = rack ? Papaya : Butter;
    appendBox(m, {-7.5f,0,-7.5f}, 15,.19f,15,Chai);
    appendBox(m, {-7.49f,.19f,-2.8f}, 14.98f,2.6f,10.29f, Cream);
    appendBox(m, {-7.49f,2.76f,-7.46f}, 14.98f,.84f,14.95f,paint);
    appendBox(m, {-7.5f,3.48f,-7.49f}, 15,.10f,.14f,trim);
    appendBox(m, {-1.49f,.19f,-7.08f}, 2.98f,2.57f,4.3f,Ink);
    for (int i = 0; i < 12; ++i)
        appendBox(m, {-1.45f+i*.25f,.2f,-7.19f}, .075f,2.54f,.14f,Peacock);
    for (int row = 0; row < 3; ++row)
        for (int i = 0; i < 6; ++i)
            for (float sign : {-1.f,1.f})
            {
                float x = -1.485f+.49f*i, y = .25f+.81f*row;
                int start = int(m.verts.size());
                for (V2 p : {V2{0,0}, V2{.063f,0}, V2{.49f,.78f}, V2{.427f,.78f}})
                {
                    m.verts.push_back({sign*(x+p.X),y+p.Y,-7.21f+.01f*sign});
                    m.normals.push_back({0,0,-1});
                    m.colors.push_back(rgb(trim, BrassFinish));
                    m.uv.push_back({-2,0});
                }
                for (int k : {0,1,2,0,2,3}) m.tris.push_back(start+k);
            }
    for (float hand : {-1.f,1.f})
    {
        float x = hand*4.51f;
        for (float jamb : {1.64f,7.3f})
            appendBox(m, {hand*jamb-.18f,.19f,-7.47f}, .36f,2.57f,4.71f,trim);
        appendBox(m, {x-2.62f,.19f,-2.89f}, 5.24f,2.57f,.1f,Ink);
        // Continuous rails lead the eye from the bench to the back room.
        for (float side : {-1.f,1.f})
            appendBox(m, {x+side*2.52f-.06f,2.45f,-7.38f}, .12f,.21f,4.56f,paint);
        for (float z : {-6.f,-3.8f})
            appendBox(m, {x-1.59f,2.67f,z}, 3.18f,.10f,.13f,Cream,0);
        for (int row = 0; row < 3; ++row)
        {
            float y = .54f+row*.63f;
            appendBox(m, {x-2.52f,y,-3.46f}, 5.04f,.08f,.59f,Chai,WoodFinish);
            for (int i = 0; i < 6; ++i)
                appendBox(m, {x-2.43f+i*.83f,y+.08f,-3.4f}, .71f,.27f+.11f*((row+i)%3),.45f,
                          (row+i)%2 ? trim : Coral);
        }
        float side = rack ? hand : -hand;
        for (int i = 0; i < 5; ++i)
        {
            float z = -5.94f+i*.48f;
            appendBox(m, {x+side*2.26f-.13f,.19f,z}, .26f,1.42f+.19f*(i%4),.32f,
                      i%2 ? Saffron : Sky);
        }
        for (float dx : {-1.99f,1.85f})
            appendBox(m, {x+dx,.19f,-7.07f}, .14f,.72f,.61f,paint);
        appendBox(m, {x-2.1f,.86f,-7.24f}, 4.2f,.11f,.99f,Chai,WoodFinish);
        appendBox(m, {x-2.05f,.73f,-7.21f}, 4.1f,.14f,.12f,trim);
    }
    return m;
}

Mesh lantern()
{
    Mesh m;
    m.size = {.057f, .138f, .057f};
    appendBox(m, {-.003f, -.05f, -.003f}, .006f, .05f, .006f, 0x47372a);
    int start = int(m.colors.size());
    appendBox(m, {-.023f, -.121f, -.023f}, .046f, .068f, .046f, 0xffd685);
    std::fill(m.colors.begin() + start, m.colors.end(), rgb(0xffd685, 0));
    for (float y : {-.131f, -.057f})
        appendBox(m, {-.028f, y, -.028f}, .056f, .012f, .056f, 0x95682e, BrassFinish);
    for (float x : {-.025f, .020f})
        appendBox(m, {x, -.121f, -.025f}, .005f, .067f, .005f, 0x704427, BrassFinish);
    return m;
}

// Shital's sliding door. Keep a single quiet field behind the two palms
// and repeat the cup's flower only at the edges of the serving window.
// A shaded vent on the solid return, inside the gate's 15-unit shell.
// The sill and angled leaves sit between the plaster and the lot line.
Mesh gateVent()
{
    Mesh m;
    m.size = {2.12f, 1.46f, .12f};
    appendBox(m, {-1, 0, -.04f}, 2, 1.36f, .05f, Palette::Ink);
    for (float y : {0.f, .64f, 1.28f})
        appendBox(m, {-1.04f, y, -.076f}, 2.08f, .078f, .045f, Palette::Bottle, WoodFinish);
    for (int i = -4; i <= 4; ++i)
        appendBox(m, {i*.24f-.026f, 0, -.085f}, .052f, 1.36f, .045f, Palette::Peacock);
    appendBox(m, {-1.06f,-.10f,-.118f}, 2.12f, .14f, .12f, Palette::Chai);
    for (int i = -4; i <= 4; ++i)
    {
        float x = .20f*i, y = .22f + .115f*((i+4)*5%4);
        for (float hand : {-1.f, 1.f})
        {
            int start = int(m.verts.size());
            for (V2 v : {V2{x,0}, {x-.09f,y*.6f}, {x+hand*.18f,y}, {x+.09f,y*.42f}})
            {
                m.verts.push_back({v.X, v.Y, -.101f+.011f*hand});
                m.normals.push_back({0,0,-1});
                m.colors.push_back(rgb(hand > 0 ? Palette::Jade : Palette::Lime, 81));
                m.uv.push_back({-2,0});
            }
            for (int k : {0,1,2,0,2,3}) m.tris.push_back(start+k);
        }
    }
    return m;
}

// A tied, patched flysheet over the existing fruit stall. The four
// uprights stay inside the reserved footprint, clear of the walking strip.
Mesh stallCover()
{
    Mesh m;
    m.size = {1, 1.1f, 1};
    for (float x : {-.46f,.46f})
        for (float z : {-.45f,.45f})
            {
            appendBox(m, {x-.012f,0,z-.012f}, .024f,1.1f,.024f, 0xB4773B, WoodFinish);
            for (float tie : {.25f,.62f,.95f})
                appendBox(m, {x-.015f,tie,z-.015f}, .03f,.026f,.03f, Palette::Chai);
        }
    auto top = [](int i, int j)
    {
        float x = i/8.f-.5f, z = j/4.f-.5f;
        return V3{x,1.021f+.19f*x*x+.025f*z+.006f*(i%2),z};
    };
    auto panel = [&](V3 a, V3 b, V3 c, V3 d, int paint, V3 normal)
    {
        int start = int(m.verts.size());
        for (auto v : {a,b,c,d})
        {
            m.verts.push_back(v);
            m.normals.push_back(normal);
            m.colors.push_back(rgb(paint));
            m.uv.push_back({-2,0});
        }
        for (int k : {0,1,2,0,2,3,2,1,0,3,2,0}) m.tris.push_back(start+k);
    };
    for (int i = 0; i < 8; ++i)
    {
        for (int j = 0; j < 4; ++j)
            panel(top(i,j), top(i+1,j), top(i+1,j+1), top(i,j+1),
                  i == 2 && j == 1 ? Palette::Sky : i%2 ? Palette::River : Palette::Indigo, {0,1,0});
        auto a = top(i,0), b = top(i+1,0);
        panel(a,b,b-V3{0,.105f,0},a-V3{0,.09f,0},i == 6 ? Palette::Mango : Palette::River,{0,0,-1});
    }
    return m;
}

Mesh teaScreen()
{
    Mesh m;
    m.size = {.54f, .43f, .034f};
    appendBox(m, {-.26f, .045f, .014f}, .52f, .413f, .02f, 0x204746, WoodFinish);
    for (float side : {-1.f, 1.f})
    {
        const float x = side * .244f;
        appendBox(m, {x-.026f, .045f, .002f}, .052f, .417f, .018f, 0x703e30, WoodFinish);
        appendBox(m, {x-.021f, .06f, 0}, .042f, .384f, .004f, Palette::Bottle, WoodFinish);
        for (float edge : {-.022f, .019f})
            appendBox(m, {x+edge, .06f, 0}, .003f, .384f, .005f, 0xe7b163, BrassFinish);
        for (float y : {.108f, .25f, .392f})
        {
            // Painted almond-shaped petals around a brass centre.
            for (int k = 0; k < 8; ++k)
            {
                V2 a = forward(45.f * k);
                int first = int(m.verts.size());
                for (V2 p : {a*.002f, a*.011f - a.side()*.004f, a*.019f, a*.011f + a.side()*.004f})
                {
                    m.verts.push_back({x+p.X, y+p.Y, -.001f});
                    m.normals.push_back({0, 0, -1});
                    m.colors.push_back(rgb(k % 2 ? Palette::Butter : Palette::Coral, WoodFinish));
                    m.uv.push_back({-2, 0});
                }
                for (int i : {0, 1, 2, 0, 2, 3}) m.tris.push_back(first + i);
            }
            appendBox(m, {x-.003f, y-.003f, -.003f}, .006f, .006f, .004f, Palette::Mango, BrassFinish);
        }
    }
    for (float y : {.058f, .435f})
    {
        appendBox(m, {-.218f, y-.011f, .005f}, .436f, .022f, .012f, 0x703e30, WoodFinish);
        appendBox(m, {-.218f, y, .003f}, .436f, .003f, .004f, 0xe7b163, BrassFinish);
    }
    return m;
}

Mesh counterShutter()
{
    Mesh mesh;
    mesh.size = {1, 1, .026f};
    appendBox(mesh, {-.5f, 0, -.006f}, 1, 1, .016f, 0x506369);
    for (int i = 0; i < 17; ++i)
    {
        const float y = i / 17.f;
        appendBox(mesh, {-.49f, y, -.015f}, .98f, .018f, .01f, 0x33464c);
        appendBox(mesh, {-.49f, y + .018f, -.017f}, .98f, .015f, .005f, 0x788586);
    }
    for (float side : {-.5f, .47f})
        appendBox(mesh, {side, 0, -.019f}, .03f, 1, .025f, 0x495558);
    appendBox(mesh, {-.5f, 0, -.023f}, 1, .037f, .026f, 0x3d494d);
    appendBox(mesh, {-.055f, .11f, -.026f}, .11f, .028f, .017f, 0x9b886c);
    return mesh;
}

void drawCanopies(Scene& scene, int site)
{
    auto& city = scene.city;
    auto stops = city.localStops.find(site);
    if (stops == city.localStops.end())
        return;
    const auto& s = city.sites[site];
    V2 f = forward(s.yaw);
    const float closed = 1 - Atmosphere::shopPower(scene.sim);
    for (const auto& stop : stops->second)
    {
        const auto& profile = streetProfile(city.places[stop.district]);
        if (!city.meshes.count(profile.canopy))
            city.meshes.emplace(profile.canopy, stripedCanopy(profile));
        const float width = stop.width, rail = stop.rail;
        V2 door = city.guideDoor(stop).point;
        const bool shital = stop.tea && Banasree::teaHouse(s);
        if (shital)
        {
            if (!city.meshes.count(Banasree::TeaScreen))
                city.meshes.emplace(Banasree::TeaScreen, teaScreen());
            scene.draw(Banasree::TeaScreen, at(door + f * .12f), s.yaw);
        }
        scene.draw(profile.canopy, at(door + f * .18f, rail), s.yaw, {width, 1, 1});
        if (closed > .01f)
        {
            // Lower inside the canvas edge, above the counter plinth.
            // Keep the sign band and both canopy ends visible.
            if (!city.meshes.count(CounterShutter))
                city.meshes.emplace(CounterShutter, counterShutter());
            auto shutter = [&](float side, float span, float top, float sill)
            {
                const float height = closed * (top - sill);
                if (height > .004f)
                    scene.draw(CounterShutter, at(door + f * .147f + f.side() * side, top - height), s.yaw,
                               {span, height, 1}).Texture = Frontage;
            };
            if (shital)
            {
                // Two service windows flank the painted sliding door.
                for (float side : {-.323f, .323f})
                    shutter(side * width, .257f * width, rail - .405f, .225f);
            }
            else
                shutter(0, width * .8f, rail - (s.model <= 7 ? .21f : .066f), s.model <= 7 ? .11f : .038f);
        }
        if (scene.sim.weather.wetness > 0)
        {
            // Catch water at the underside of the scallops. A weaker
            // interior drip joins the two outlets only in heavier rain.
            const float span = width * (.5f - .5f / profile.stripes);
            const float bias = std::clamp(scene.sim.weather.wind.dot(f.side()), -.45f, .45f);
            for (int side : {-1, 1})
            {
                V2 lip = door - f * .189f + f.side() * (side * span);
                Monsoon::collect(scene.runoff, city, scene.sim.weather, scene.avatar.center,
                                 at(lip, rail - .061f), f * -1, scene.seconds, site * 4 + side,
                                 .78f + side * .42f * bias);
            }
            if (scene.sim.weather.rain > .64f && profile.stripes >= 7)
            {
                const float seam = s.shopSeed() & 1 ? 1.f : -1.f;
                V2 lip = door - f * .189f + f.side() * (seam * width / profile.stripes);
                Monsoon::collect(scene.runoff, city, scene.sim.weather, scene.avatar.center,
                                 at(lip, rail - .061f), f * -1, scene.seconds, site * 4 + 2,
                                 (scene.sim.weather.rain - .64f) * 1.28f);
            }
        }
        if (scene.actions.game.shops.localPick(stop, scene.sim).busy)
        {
            if (!city.meshes.count(ServingLantern))
                city.meshes.emplace(ServingLantern, lantern());
            for (float side : {-.41f, .41f})
                scene.draw(ServingLantern, at(door - f * .16f + f.side() * (side * width), rail), s.yaw,
                           {1, stop.lanternHeight() / .131f, 1});
        }
    }
}

// Three shared, vertex-coloured signal heads. Alpha zero selects the existing
// emissive finish for the active lens. Local +Z faces approaching vehicles.
Mesh signalHead(int lit)
{
    Mesh mesh;
    mesh.size = {.144f, .91f, .145f};
    appendBox(mesh, {-.016f, 0, -.016f}, .032f, .62f, .032f, 0x454640);
    appendBox(mesh, {-.04f, 0, -.04f}, .08f, .09f, .08f, 0x393935);
    appendBox(mesh, {-.072f, .54f, -.045f}, .144f, .37f, .09f, 0x222829);
    int colors[] = {0xff2413, 0xffae08, 0x12ff78};
    for (int i = 0; i < 3; ++i)
    {
        float y = .84f - i * .115f;
        appendBox(mesh, {-.06f, y + .048f, .045f}, .12f, .01f, .055f, 0x15191b);
        for (int j = 0; j < 12; ++j)
        {
            float a = j * 30 * Rad, b = (j + 1) * 30 * Rad;
            int k = int(mesh.verts.size());
            for (float t : {a, b, -1.f})
            {
                float r = t < 0 ? 0 : .044f;
                mesh.verts.push_back({r * std::cos(t), y + r * std::sin(t), .047f});
                mesh.normals.push_back({0, 0, 1});
                mesh.colors.push_back(i == lit ? rgb(colors[i], 0) : rgb(0x090f12));
                mesh.uv.push_back({-2, 0});
            }
            mesh.tris.insert(mesh.tris.end(), {k, k + 1, k + 2});
        }
    }
    return mesh;
}
} // namespace

void prepareStreetFittings(Scene& scene, int site, vector<int>& meshes)
{
    auto& city = scene.city;
    const auto& lot = city.sites[site];
    // These meshes are generated on demand, after the usual archive warmup.
    // Use the same builders as the street draw. Never replace an uploaded
    // mesh, whose CPU vertices may already have been discarded.
    auto prepare = [&](int id, auto make)
    {
        if (!city.meshes.count(id))
        {
            city.meshes.emplace(id, make());
            meshes.push_back(id);
        }
    };
    if (!scene.originalUtilities && Utilities::feedPoles(lot) && !city.meshes.count(ServiceLines))
    {
        fitUtilities(city, lot);
        meshes.push_back(ServiceLines);
        if (city.meshes.count(MeterBanks)) meshes.push_back(MeterBanks);
    }
    if (lot.model < 5 || lot.model > 7) return;
    if (!scene.originalEdges)
    {
        auto gate = city.apartmentGates.find(site);
        auto edge = RoadEdges::approach(lot, gate == city.apartmentGates.end() ? 0 : gate->second);
        if (edge.id) prepare(edge.id, [&] { return entranceSurface(city, edge); });
    }
    auto detail = scene.eastern.lots.find(site);
    if (detail != scene.eastern.lots.end() && detail->second.vent)
        prepare(EasternHomes::Vent, gateVent);
    if (Banasree::teaHouse(lot))
    {
        prepare(Banasree::TeaScreen, teaScreen);
        prepare(ServingLantern, lantern);
        prepare(CounterShutter, counterShutter);
        auto stops = city.localStops.find(site);
        if (stops != city.localStops.end())
            for (const auto& stop : stops->second)
            {
                const auto& profile = streetProfile(city.places[stop.district]);
                prepare(profile.canopy, [&] { return stripedCanopy(profile); });
            }
    }
}

void OuterEast::Pass::fit(const City& city)
{
    shade.clear();
    low.clear();
    if (!lane && !horizon && !study) return;
    // Search only the neighbourhood of each reviewed start. Recheck
    // ownership at the site, since several of the circles overlap.
    constexpr float radius = 800 * Units;
    const int reach = int(std::ceil(radius / 16));
    for (int district = 0; district < int(city.places.size()); ++district)
    {
        const auto& place = city.places[district];
        const auto use = area(place.name);
        if (use == Area::Outside || (use == Area::Lane && !lane) ||
            (use == Area::Horizon && !horizon) || (use == Area::Study && !study)) continue;

        auto consider = [&](int j)
        {
            const auto& s = city.sites[j];
            if ((s.point-place.spawn).length() > radius) return;
            if (use == Area::Horizon)
            {
                // Retain occasional taller neighbours, open frames,
                // landmarks, apartment gates and every guide address.
                if (s.model < 1 || s.model > 7 || s.treeSeed()%5 == 0) return;
                const auto& plan = city.buildings[j];
                if (plan.floors < 2 || plan.minaret() || plan.course >= BuildingPlan::Construction ||
                    city.apartmentGates.contains(j) || city.localStops.contains(j)) return;
                if (city.nearestDistrict(s.point) == district) low.insert(j);
                return;
            }
            // Never change the low skirt used by the follow camera.
            if ((s.model != 17 && s.model != 18) || city.treeKind[j] == Debdaru) return;
            const Street* road = nullptr;
            if (isAsphalt(city.streetHeight(s.point, &road))) return;
            if (road && (road->divided || road->width > .4f)) return;
            if (city.nearestDistrict(s.point) == district) shade.insert(j);
        };
        const int x = int(std::floor(place.spawn.X / 16)), y = int(std::floor(place.spawn.Y / 16));
        for (int i = x-reach; i <= x+reach; ++i)
            for (int k = y-reach; k <= y+reach; ++k)
            {
                auto tile = city.blocks.find({i,k});
                if (tile == city.blocks.end()) continue;
                for (int j : tile->second.sites) consider(j);
            }
    }
}

void WorkingRiver::Pass::fit(City& city)
{
    covers.clear();
    berths.clear();
    if (!landing && !yard && !study) return;
    // Two authored moorings, never a district-wide waterfront rule.
    // Reject a changed bank or a raised road across the water.
    auto moor = [&](Area use, V2 metres, float yaw, int model, Mesh (*make)())
    {
        V2 centre = metres*Units, f = forward(yaw);
        int district = city.nearestDistrict(centre);
        if (district < 0 || area(city.places[district].name) != use || city.water.empty()) return;
        if (!city.meshes.contains(model)) city.meshes.emplace(model,make());
        const auto& mesh = city.meshes.at(model);
        for (auto v : mesh.verts)
            if (walkableGround(city,centre+f.side()*v.X+f*v.Z)) return;
        berths.push_back({centre,yaw,.5f*V2{mesh.size.X,mesh.size.Z}.length(),model});
    };
    if (landing) moor(Area::Terminal,{1210.02f,10665.23f},-141.77f,Pontoon,riverLanding);
    if (yard) moor(Area::Yard,{-2020,10394},0,Hull,riverHull);
    if (!landing && !study) return;
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const auto& s = city.sites[j];
        if (s.model != 19 || s.w <= .5f) continue;
        int district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        const auto& place = city.places[district];
        auto use = area(place.name);
        bool approach = landing && use == Area::Terminal && (s.point-V2{1248,10617}*Units).length() < 80*Units;
        bool proposal = study && use == Area::Study && (s.point-place.spawn).length() < 750*Units;
        if (!approach && !proposal) continue;
        // The bank can pass through one corner of an existing cart.
        auto f = forward(s.yaw);
        bool supported = true;
        for (float x : {-.472f,-.448f,.448f,.472f})
            for (float z : {-.462f,-.438f,.438f,.462f})
                if (!walkableGround(city,s.point+f.side()*(x*s.w)+f*(z*s.d))) supported = false;
        if (supported) covers.insert(j);
    }
}

void Northern::Pass::fit(City& city)
{
    covers.clear();
    shops.clear();
    medians.clear();
    if (!planted && !highway && !study) return;
    vector<Area> areas;
    for (const auto& place : city.places) areas.push_back(area(place.name));
    for (int i = 0; i < int(city.streets.size()); ++i)
    {
        const auto& road = city.streets[i];
        if (road.width < .7f || road.length < 40*Units ||
            road.widths[0].Y >= road.width || road.widths[1].Y >= road.width) continue;
        const auto& name = city.roads.at(city.edges[3*i+2] >> 8);
        // Use only one facing kerb. Interpolate along its actual bevel,
        // leaving the first and last fifteen metres open for turns.
        const bool green = planted && name == "Sonargaon Janapath" && road.along.X > .9f;
        if (!green && !(highway && name == "Dhaka-Mymensingh Highway" && road.along.Y < -.9f)) continue;
        const V2 a = road.corner(0,1,false), edge = road.corner(1,1,false)-a;
        const V2 axis = edge.unit(), side = axis.side();
        const float length = edge.length();
        for (float t = 17.5f*Units; t <= length-17.5f*Units; t += 5*Units)
        {
            V2 p = a + axis*t + side*.042f;
            int district = city.nearestDistrict(p);
            if (district < 0 || areas[district] != (green ? Area::Planted : Area::Highway)) continue;
            bool safe = true;
            for (float z : {-.2f,-.1f,0.f,.1f,.2f})
            {
                V2 q = p+axis*z;
                for (float x : {-.031f,0.f,.031f})
                    if (city.streetHeight(q+side*x) != PavingHeight) safe = false;
                for (float x : {-.12f,.12f})
                    if (!isAsphalt(city.streetHeight(q+side*x))) safe = false;
            }
            if (!safe) continue;
            auto& block = city.blocks.at({int(std::floor(p.X/16)),int(std::floor(p.Y/16))});
            medians[&block].push_back({p,axis,green ? Planter : Barrier});
        }
    }
    for (int j = 0; j < int(city.sites.size()); ++j)
    {
        const auto& s = city.sites[j];
        if (s.model != 19 && !(highway && s.model >= 14 && s.model <= 16 && s.w >= 1.6f && s.d >= 2.f)) continue;
        int district = city.nearestDistrict(s.point);
        if (district < 0 || (s.point-city.places[district].spawn).length() > 750*Units) continue;
        auto use = areas[district];
        if (s.model == 19)
        {
            if (((planted && use == Area::Planted) || (study && use == Area::Study)) &&
                s.w > .5f && s.treeSeed()%3 != 0) covers.insert(j);
            continue;
        }
        if (use != Area::Highway || city.localStops.count(j) || city.apartmentGates.count(j) ||
            city.shopHouses.count(j)) continue;
        auto plan = city.buildings.at(j);
        if (!plan.floors || plan.minaret() || plan.course == BuildingPlan::Construction) continue;
        auto road = HistoricCore::frontage(city,s);
        if (!road || city.roads.at(city.edges[3*(road-city.streets.data())+2] >> 8) != "Dhaka-Mymensingh Highway") continue;
        float t = (s.point-road->start).dot(road->along);
        if (std::min(t,road->length-t) < 15*Units) continue;
        float base = city.meshes.at(s.model).size.Y;
        if (base*s.h/(base+3.2f*plan.floors+city.meshes.at(plan.roof()).size.Y) >= .84f) shops.insert(j);
    }
    if (!shops.empty() && !city.meshes.contains(VanBay)) city.meshes.emplace(VanBay,northernShop());
    if (planted && !city.meshes.contains(Planter)) city.meshes.emplace(Planter,northernMedian(true));
    if (highway && !city.meshes.contains(Barrier)) city.meshes.emplace(Barrier,northernMedian(false));
}

void Southeast::Pass::fit(City& city)
{
    landmark = -1;
    lanes.clear();
    bays.clear();
    decks.clear();
    if (!offices && !interchange && !study) return;
    vector<Area> areas;
    for (const auto& place : city.places) areas.push_back(area(place.name));
    if (interchange)
        for (const auto& [key, block] : city.blocks)
            for (const auto& part : block.spans)
                if (part.model == FlyoverDeck)
                {
                    int district = city.nearestDistrict(part.origin.flat());
                    if (district >= 0 && areas[district] == Area::Interchange) decks.insert(&part);
                }

    for (int j = 0; j < int(city.buildings.size()); ++j)
    {
        const auto& s = city.sites[j];
        const auto plan = city.buildings[j];
        if (!plan.floors || plan.minaret() || plan.course == BuildingPlan::Construction ||
            city.localStops.count(j) || city.apartmentGates.count(j) || city.shopHouses.count(j)) continue;
        const int district = city.nearestDistrict(s.point);
        if (district < 0 || (s.point-city.places[district].spawn).length() > 350*Units) continue;
        auto use = areas[district];
        const bool lane = (offices && use == Area::Offices) || (study && use == Area::Study);
        const bool stand = use == Area::Interchange && interchange && s.model <= 7 && s.w >= 2.2f && s.d >= 2.4f;
        if (!lane && !stand) continue;
        auto road = HistoricCore::frontage(city,s);
        if (!road) continue;
        if (lane && road->width < .48f)
        {
            // Stay in the district core and off the corner splays.
            V2 face = s.point-forward(s.yaw)*(.5f*s.d);
            float t = (face-road->start).dot(road->along);
            if ((face-city.places[district].spawn).length() <= 300*Units &&
                std::min(t,road->length-t) >= 15*Units)
                lanes.insert(j);
        }
        else if (use == Area::Offices && offices && s.model == 8 && plan.floors >= 12 &&
                 (landmark < 0 || city.sites[landmark].h < s.h))
            landmark = j;
        else if (stand && road->width >= .9f)
        {
            float base = city.meshes.at(s.model).size.Y;
            float height = base*s.h/(base+3.2f*plan.floors+city.meshes.at(plan.roof()).size.Y);
            if (height < .58f) continue;
            for (auto part : decks)
            {
                V2 delta = s.point-part->origin.flat();
                V2 axis = forward(part->yaw);
                V2 toward = axis*std::clamp(delta.dot(axis),-.5f*part->length,.5f*part->length)-delta;
                if (toward.length() <= 60*Units && toward.unit().dot(forward(s.yaw)) < -.85f)
                    bays.insert(j);
            }
        }
    }
    if (landmark >= 0 && !city.meshes.count(Glass)) city.meshes.emplace(Glass,officeRibbon());
    if (!lanes.empty() && !city.meshes.count(Shutters)) city.meshes.emplace(Shutters,serviceFront(false));
    if (!bays.empty() && !city.meshes.count(Stand)) city.meshes.emplace(Stand,serviceFront(true));
    if (!decks.empty() && !city.meshes.count(Shade)) city.meshes.emplace(Shade,flyoverShade());
}

void Lakeside::Pass::fit(City& city)
{
    fronts.clear();
    if (rail && !city.meshes.contains(Reflectors))
    {
        // Repaint just the existing upper tube and cap band. Leave the
        // open wave panels, brass lilies, post tops and perches intact.
        Mesh edge = city.meshes.at(LakeRail);
        for (size_t i = 0; i < edge.verts.size(); ++i)
        {
            if (edge.verts[i].Y < .98f) continue;
            auto& c = edge.colors[i];
            int colour = (c.R << 16) | (c.G << 8) | c.B;
            if (colour == Palette::Saffron) c = rgb(0x79512c,0);
            if (colour == Palette::Peacock && edge.verts[i].Y > 1.09f) c = rgb(0x365854,0);
        }
        city.meshes.emplace(Reflectors,std::move(edge));
    }
    if (!entrances) return;
    vector<Area> areas;
    for (const auto& p : city.places) areas.push_back(area(p.name));
    for (int j = 0; j < int(city.buildings.size()); ++j)
    {
        const auto& s = city.sites[j];
        const auto plan = city.buildings[j];
        const bool home = (s.model >= 11 && s.model <= 13) || (study && s.model == 6);
        const bool office = s.model == 8 || s.model == 9;
        if ((!home && !office) || !plan.floors || plan.minaret() || plan.course == BuildingPlan::Construction) continue;
        const int district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        auto use = areas[district];
        if (use == Area::Outside || use == Area::Lake || (use == Area::Study && !study) ||
            (use == Area::Offices && !office) || (use == Area::Mixed && s.model == 6)) continue;
        if ((s.point-city.places[district].spawn).length() > 350*Units ||
            city.localStops.count(j) || city.apartmentGates.count(j) || city.shopHouses.count(j)) continue;
        const auto* road = HistoricCore::frontage(city,s);
        if (!road) continue;
        const bool tower = road->width >= .48f && plan.floors >= 6 && s.model != 6;
        if (!tower && !(home && road->width < .48f && plan.floors <= 6)) continue;
        const int id = tower ? Tower : Court;
        if (!city.meshes.contains(id)) city.meshes.emplace(id,lakesideFront(tower));
        fronts.emplace(j,id);
    }
}

void Central::Pass::fit(City& city)
{
    fronts.clear();
    if (!shopping && !freight) return;
    vector<Area> areas;
    for (const auto& p : city.places) areas.push_back(area(p.name));
    for (int j = 0; j < int(city.buildings.size()); ++j)
    {
        const auto& s = city.sites[j];
        const auto plan = city.buildings[j];
        if (!study && s.model != 4 && s.model != 5 && s.model != 7) continue;
        if (!plan.floors || plan.minaret() || plan.course == BuildingPlan::Construction ||
            city.localStops.count(j) || city.apartmentGates.count(j) || city.shopHouses.count(j)) continue;
        int district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        const auto use = areas[district];
        int id = 0;
        if (use == Area::Nilkhet && shopping)
        {
            // The tea stop and both textile fronts share the same side
            // of the Nilkhet approach. Do not fence other tea shops.
            if (s.model == 5 && (s.point - V2{-1391.57f,7494.75f}*Units).length() < 16*Units) id = Fence;
            if (s.model == 4 && (s.point-city.places[district].spawn).length() < 320*Units) id = Fabrics;
        }
        if (use == Area::Wholesale && freight && s.model == 7) id = Loading;
        if (study && use == Area::Workshop && freight && s.model >= 14 && s.model <= 16) id = Repair;
        if (study && use == Area::Study)
        {
            if (shopping && s.model == 4) id = Fabrics;
            if (shopping && (s.model == 9 || (s.model >= 11 && s.model <= 13))) id = Fence;
            if (freight && s.model == 7) id = Loading;
        }
        if (!id || !HistoricCore::frontage(city,s)) continue;
        if (!city.meshes.contains(id))
            city.meshes.emplace(id, centralFront(id,city.meshes.at(id == Fence ? 5 : s.model).size.Y));
        fronts.emplace(j,id);
    }
}

void Western::Pass::fit(City& city)
{
    fronts.clear();
    if (!gardens && !trading) return;
    vector<Area> areas;
    for (const auto& p : city.places) areas.push_back(area(p.name));
    for (int j = 0; j < int(city.buildings.size()); ++j)
    {
        const auto& s = city.sites[j];
        const auto plan = city.buildings[j];
        const bool garden = gardens && s.model >= 11 && s.model <= 13;
        const bool corner = trading && (s.model == 5 || (study && s.model == 6));
        const bool frame = trading && study && s.model == 7 && plan.course == BuildingPlan::Construction;
        if ((!garden && !corner && !frame) || !plan.floors || plan.minaret() ||
            (!frame && plan.course == BuildingPlan::Construction) || city.localStops.count(j) ||
            city.apartmentGates.count(j) || city.shopHouses.count(j)) continue;
        const int district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        const auto use = areas[district];
        if (s.model == 6 && use != Area::Study) continue;
        if (!(study && use == Area::Study) &&
            use != (garden ? Area::Garden : corner ? Area::Trade : Area::Frame)) continue;
        const auto* road = HistoricCore::frontage(city, s);
        if (!road) continue;
        if (garden && (road->divided || road->width > .48f)) continue;
        if (corner)
        {
            const auto face = s.point-forward(s.yaw)*(.5f*s.d);
            const float t = (face-road->start).dot(road->along);
            if (std::min(t,road->length-t) > 24*Units) continue;
            // A bend can also split a link. Only promote a shop beside
            // a real junction (three or more arms, see Navigation.cpp).
            if (use == Area::Trade && road->setback[t > road->length*.5f] == 0) continue;
        }
        const int id = garden ? GardenWall : corner ? CornerShop : OpenSlab;
        if (!city.meshes.contains(id)) city.meshes.emplace(id, westernFront(id));
        fronts.emplace(j, id);
    }
}

void Northwest::Pass::fit(City& city)
{
    screened.clear();
    beams.clear();
    stairs.clear();
    yard = false;
    if (!balconies && !spans) return;
    vector<Area> areas;
    for (const auto& place : city.places) areas.push_back(area(place.name));
    auto region = [&](V2 point)
    {
        const int index = city.nearestDistrict(point);
        return index < 0 ? Area::Outside : areas[index];
    };
    if (balconies)
    {
        for (int i = 0; i < int(city.buildings.size()); ++i)
        {
            const auto& s = city.sites[i];
            const auto& plan = city.buildings[i];
            if (s.model > 16 || plan.floors < 2 || plan.minaret() || plan.course >= BuildingPlan::Construction ||
                city.localStops.count(i) || city.apartmentGates.count(i) || city.shopHouses.count(i) ||
                s.treeSeed()%3 || s.d > 2 || s.w < 1.05f) continue;
            const auto a = region(s.point);
            if (a != Area::Lane && a != Area::Junction && !(study && a == Area::Study)) continue;
            const int family = plan.course/4;
            if (family != 1 && family != 6 && !(study && a == Area::Study && (family == 3 || family == 5))) continue;
            const auto f = forward(s.yaw);
            const V2 face = s.point - f*(s.d*.5f);
            const float depth = s.d*.13f;
            const Site extension{face-f*(depth*.5f),s.yaw,s.w,s.h,depth,Screen};
            if (clearPad(city,extension,i) && !isAsphalt(city.streetHeight(face-f*depth)))
                screened.insert(i);
        }
        if (!screened.empty() && !city.meshes.count(Screen)) city.meshes.emplace(Screen, screenedBay());
    }
    if (!spans) return;
    // Read only after fitSkyline has finished populating the block vectors.
    for (const auto& [key, block] : city.blocks)
        for (const auto& part : block.spans)
            if (part.model == MetroDeck)
            {
                const auto a = region(part.origin.flat());
                if (a == Area::Junction || a == Area::Rail || (study && a == Area::Study))
                    beams.insert(&part);
            }
    if (!beams.empty() && !city.meshes.count(Soffit)) city.meshes.emplace(Soffit, boxGirder());
    if (!study) return;
    for (int i = int(city.buildings.size()); i < int(city.sites.size()); ++i)
        if (city.sites[i].model == BridgeStairs && region(city.sites[i].point) == Area::Study)
            stairs.insert(i);
    if (!stairs.empty() && !city.meshes.count(StairRoof)) city.meshes.emplace(StairRoof, stairShade());
    yard = region(Yard) == Area::Yard && clearPad(city,{Yard,0,Apron,1,Apron,Transformer});
    for (int x = -45; yard && x <= 45; ++x)
        for (int y = -45; y <= 45; ++y)
        {
            V2 p = Yard + V2{x*.1f,y*.1f};
            if (city.streetHeight(p) != TerrainHeight || !walkableGround(city,p)) yard = false;
        }
    if (yard && !city.meshes.count(ApronMesh)) city.meshes.emplace(ApronMesh, departureApron());
}

void HistoricCore::Pass::fit(City& city)
{
    fronts.clear();
    if (!lanes && !workshops) return;
    vector<Area> areas;
    for (const auto& p : city.places) areas.push_back(area(p.name));
    std::map<std::pair<int, const Street*>, vector<int>> rows;
    for (int j = 0; j < int(city.buildings.size()); ++j)
    {
        const auto& s = city.sites[j];
        const auto plan = city.buildings[j];
        if (s.model < 1 || s.model > 4 || !plan.floors || plan.minaret() ||
            plan.course >= BuildingPlan::Construction || city.localStops.count(j) ||
            city.shopHouses.count(j) || city.apartmentGates.count(j)) continue;
        int district = city.nearestDistrict(s.point);
        if (district < 0) continue;
        Area use = areas[district];
        if (use == Area::Outside || (use == Area::Study && !study)) continue;
        if (const auto* road = frontage(city, s))
            rows[{district, road}].push_back(j);
    }
    for (const auto& [key, lots] : rows)
    {
        const auto use = areas[key.first];
        const auto& road = *key.second;
        const bool wide = road.divided || road.width > .48f;
        const bool work = use == Area::Workshop || (use == Area::Study && wide);
        if (lots.size() < 2 || (work ? !workshops : !lanes)) continue;
        if (wide && !work && use != Area::Shutter) continue;
        for (int j : lots)
        {
            // A long link can contain unrelated shops at opposite ends.
            const auto& s = city.sites[j];
            if (std::none_of(lots.begin(), lots.end(), [&](int other) {
                return other != j && std::abs((city.sites[other].point - s.point).dot(road.along)) < 44*Units;
            })) continue;
            bool alternate = (s.treeSeed() & 8) != 0;
            int id = work ? (alternate ? Bench : Rack) : (alternate ? Tray : Rail);
            if (use == Area::Folding) id = LaneFold;
            if (use == Area::Shutter) id = wide ? MarketApproach : LaneShutter;
            // Stage::ReadGeometry releases the original CPU vertices.
            // Copy the lane shell now, before any renderer can upload it.
            if (!city.meshes.contains(id))
                city.meshes.emplace(id, historicShop(city, id));
            fronts.emplace(j, id);
        }
    }
}

#include "VehicleArt.inl"

void Scene::drawVehicle(int model, V2 point, V2 dir, float scale, const Driver& driver, int riders,
                        bool roadsideStop, bool riverPanel)
{
    bool bus = model >= 30 && model <= 35;
    V3 origin = at(point, std::max(.025f, city.streetHeight(point)));
    float yaw = dir.yaw();
    V3 size{scale, scale, scale};
    bool distant = (point - avatar.center).length() > 14 || avatar.zoom >= 10;
    int meshId = distant ? model : 600 + model;
    if (model == 21 && riverPanel)
        meshId = distant ? CycleRiverDistant : CycleRiver;
    auto& body = draw(meshId, origin, yaw, size);
    if (bus || (model >= 37 && model <= 42))
        body.Texture = 30; // shared livery and number plate atlas
    if (distant)
        return;

    // Fit each rigid axle to the ground under its tyres. Only the sprung
    // body pitches under braking, so wheel spin never moves the contact patch.
    struct AxlePose { float z, floor, bank; };
    AxlePose pose[2];
    for (int i : {0, 1})
    {
        const auto& wheels = city.meshes.at(axleMesh(model, i));
        float z = wheels.pivot.Z * scale, track = halfTrack(wheels) * scale;
        V2 hub = point + dir * z;
        float leftHeight = city.streetHeight(hub - dir.side() * track);
        float rightHeight = track > .01f ? city.streetHeight(hub + dir.side() * track) : leftHeight;
        pose[i] = {z, (leftHeight + rightHeight) * .5f - wheels.pivot.Y * scale,
                   track > .01f ? std::atan2(rightHeight - leftHeight, 2 * track) : 0.f};
    }
    float wheelbase = pose[1].z - pose[0].z;
    float slope = std::abs(wheelbase) > .01f ? (pose[1].floor - pose[0].floor) / wheelbase : 0;
    origin.Y = pose[0].floor - slope * pose[0].z;
    float bank = (pose[0].bank + pose[1].bank) * .5f;
    float pitch = std::atan(slope);
    if (model != 21)
        pitch += driver.acceleration * (bus ? .005f : .009f);
    V3 horizontal = at(dir.side() * scale), vertical{0, scale, 0}, level = at(dir * scale);
    V3 lateral = horizontal * std::cos(bank) + vertical * std::sin(bank);
    V3 normal = vertical * std::cos(bank) - horizontal * std::sin(bank);
    V3 ahead = level * std::cos(pitch) + normal * std::sin(pitch);
    V3 up = normal * std::cos(pitch) - level * std::sin(pitch);
    body.Origin = origin;
    body.X = lateral;
    body.Y = up;
    body.Z = ahead;
    for (int i : {0, 1})
    {
        int id = axleMesh(model, i);
        const auto& mesh = city.meshes.at(id);
        float radius = .5f * mesh.size.Y;
        float angle = driver.rolling / (scale * radius);
        V3 hub = mesh.pivot + V3{0, radius, 0};
        V3 centre = at(point + dir * pose[i].z, pose[i].floor + hub.Y * scale);
        float roll = pose[i].bank;
        V3 upright = vertical * std::cos(roll) - horizontal * std::sin(roll);
        V3 across = horizontal * std::cos(roll) + vertical * std::sin(roll);
        auto wheel = [&](int part, float offset, float steer)
        {
            auto& axle = draw(part, origin, yaw, size);
            V3 rolling = level * std::cos(steer) + across * std::sin(steer);
            axle.X = across * std::cos(steer) - level * std::sin(steer);
            axle.Y = upright * std::cos(angle) + rolling * std::sin(angle);
            axle.Z = rolling * std::cos(angle) - upright * std::sin(angle);
            axle.Origin = centre + (across - axle.X) * offset - axle.Y * hub.Y - axle.Z * hub.Z;
        };
        if (model == 38 && i == 1 && driver.steering != 0)
        {
            wheel(SedanLeftWheel, -halfTrack(mesh), driver.steering);
            wheel(SedanRightWheel, halfTrack(mesh), driver.steering);
        }
        else
            wheel(id, 0, 0);
    }
    // All body-mounted parts use the same basis, including the lit lenses.
    auto mounted = [&](int id, V3 p, V3 dimensions, float turn = 0.f)
    {
        auto& part = draw(id, origin + lateral * p.X + up * p.Y + ahead * p.Z);
        float c = std::cos(turn * Rad), s = std::sin(turn * Rad);
        part.X = (lateral * c - ahead * s) * dimensions.X;
        part.Y = up * dimensions.Y;
        part.Z = (ahead * c + lateral * s) * dimensions.Z;
    };
    constexpr V3 full{1, 1, 1};

    // Ambient buses use the left kerb. A player's transfer controls the
    // actual boarding side on a playable service.
    if (bus)
    {
        const auto& t = avatar.transfer;
        bool boarding = (t.phase == Transfer::EnterBus || t.phase == Transfer::ExitBus) &&
                        (point - t.vehicle).length() < .001f;
        float u = boarding ? std::clamp((t.progress() - .05f) / .31f, 0.f, 1.f) : 0;
        if (roadsideStop)
            u = std::clamp((driver.dwell - .75f) / .75f, 0.f, 1.f);
        float slide = -.224f * u * u * (3 - 2 * u);
        bool left = roadsideStop || t.side < 0;
        mounted(907, {0, 0, left ? slide : 0}, full);
        mounted(908, {0, 0, left ? 0 : slide}, full);

        // Match the six rows in transit_cabin, leaving the stepwell clear.
        constexpr float rows[] = {.444f, .006f, -.154f, -.314f, -.474f, -.634f};
        mounted(44, {.117f, .423f, .657f}, full);
        for (int i = 0; i < std::min(12, riders); ++i)
        {
            unsigned seed = weatherSeed(model * 31 + i);
            float eye = .424f + .006f * (seed % 5);
            mounted(45 + (seed >> 8) % 2, {i % 2 ? -.15f : .15f, eye, rows[i / 2]},
                    full, int((seed >> 12) % 17) - 8);
        }
    }
    else if (model == 39 && driver.schoolRun)
    {
        if (!city.meshes.count(SchoolBoard))
            city.meshes.emplace(SchoolBoard, schoolBoard());
        mounted(SchoolBoard, {0, .433f, .076f}, full);
        for (int i = 0; i < std::min(2, riders); ++i)
            mounted(45 + i, {i ? .087f : -.087f, .337f, -.337f}, {.82f, .82f, .82f});
    }
    else if (model == 36)
    {
        mounted(44, {0, .318f, .083f}, full);
        mounted(45, {-.05f, .358f, -.137f}, full);
    }
    else if (model == 21)
    {
        if (riders > 0)
            mounted(49, {0, .444f, -.21f}, full);
        return; // pedal rickshaws have no electric indicators
    }

    // Local lens centres on the imported bodies.
    struct Lamps
    {
        V3 brake, rearTurn, frontTurn;
        float width, height;
    };
    static constexpr Lamps lenses[] = {
        {{.200f,.182f,-.834f}, {.200f,.227f,-.834f}, {.181f,.158f,.833f}, .038f,.036f}, // bus
        {{.119f,.170f,-.288f}, {.119f,.200f,-.288f}, {.119f,.200f,.255f}, .052f,.021f}, // CNG
        {{0.1083f,0.1518f,-0.4260f}, {0.1433f,0.1578f,-0.4260f}, {0.1433f,0.1338f,0.4260f}, .052f,.021f}, // taxi
        {{0.1091f,0.1506f,-0.4410f}, {0.1444f,0.1566f,-0.4410f}, {0.1444f,0.1326f,0.4410f}, .052f,.021f}, // sedan
        {{0.1130f,0.1964f,-0.4710f}, {0.1496f,0.2024f,-0.4710f}, {0.1496f,0.1784f,0.4710f}, .052f,.021f}, // van
        {{0.1138f,0.1804f,-0.4475f}, {0.1507f,0.1864f,-0.4475f}, {0.1507f,0.1624f,0.4475f}, .052f,.021f}, // suv
        {{0.1194f,0.2288f,-0.5110f}, {0.1580f,0.2348f,-0.5110f}, {0.1580f,0.2108f,0.5110f}, .052f,.021f}, // delivery
        {{0.1066f,0.1463f,-0.3995f}, {0.1411f,0.1523f,-0.3995f}, {0.1411f,0.1283f,0.3995f}, .052f,.021f}, // hatchback-sports
        {{.011f,.175f,-.212f}, {.033f,.172f,-.190f}, {.032f,.208f,.143f}, .021f,.016f}, // bike
    };
    static_assert(std::size(lenses) == TrafficMotorcycle - 35 + 1);
    const Lamps& lamps = lenses[bus ? 0 : model - 35];
    bool blink = driver.indicator && std::fmod(seconds, .8f) < .4f;
    for (int side : {-1, 1})
    {
        auto lens = [&](V3 p) { return V3{side * p.X, p.Y, p.Z}; };
        if (model == 38 && driver.velocity < -.01f)
        {
            if (!city.meshes.count(ReverseLamp))
            {
                Mesh lamp;
                lamp.size = {.025f, .018f, .006f};
                appendBox(lamp, lamp.size * -.5f, lamp.size.X, lamp.size.Y, lamp.size.Z, 0xffffff);
                std::fill(lamp.colors.begin(), lamp.colors.end(), rgb(0xf2fbff, 0));
                city.meshes.emplace(ReverseLamp, std::move(lamp));
            }
            mounted(ReverseLamp, lens({.066f, lamps.brake.Y, lamps.brake.Z}), full);
        }
        if (driver.braking)
            mounted(47, lens(lamps.brake), {lamps.width, lamps.height, .006f});
        if (blink && driver.indicator == side)
        {
            V3 lamp{bus ? .038f : .019f, .018f, .006f};
            mounted(48, lens(lamps.rearTurn), lamp);
            mounted(48, lens(lamps.frontTurn), lamp);
        }
    }
}

void Scene::drawSignals()
{
    if (city.signalAxis.empty())
        return;
    int bx = int(std::floor(avatar.center.X / 16)), by = int(std::floor(avatar.center.Y / 16));
    // Show the next controlled junction beyond Road 5 on both street views.
    const bool online = actions.game.shops.teaDistrict >= 0;
    int span = online ? 2 : 1;
    for (int x = bx - span; x <= bx + span; ++x)
        for (int y = by - span; y <= by + span; ++y)
        {
            auto it = city.blocks.find({x, y});
            if (it == city.blocks.end())
                continue;
            for (const auto& post : it->second.signals)
            {
                if ((post.point - avatar.center).length() > (online ? 24 : 15) || (post.point - camera.Position.flat()).length() < .85f)
                    continue;
                Signal phase = city.signalAt(post.node, post.approach, (sim.clock % 1440 + sim.fraction) * 60);
                int model = 900 + int(phase) - 1;
                if (!city.meshes.count(model))
                    city.meshes.emplace(model, signalHead(model - 900));
                draw(model, at(post.point, PavingHeight), post.approach.yaw() + 180);
            }
        }
}

// Unnamed residents use a local pavement for their visible trip. Cache only
// active IDs in the nine surrounding tiles, independent of camera direction.
void Scene::refreshWalkers()
{
    int x = int(std::floor(avatar.center.X / 16)), y = int(std::floor(avatar.center.Y / 16));
    if (crowdMinute == sim.clock && crowdX == x && crowdY == y)
        return;
    crowdMinute = sim.clock;
    crowdX = x;
    crowdY = y;
    walkers.clear();
    vector<int> edges;
    for (int i = x - 1; i <= x + 1; ++i)
        for (int j = y - 1; j <= y + 1; ++j)
        {
            auto it = city.blocks.find({i, j});
            if (it != city.blocks.end())
                edges.insert(edges.end(), it->second.edges.begin(), it->second.edges.end());
        }
    std::sort(edges.begin(), edges.end());
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    const auto events = city.events(sim);
    for (int edge : edges)
    {
        int street = edge / 3;
        float delay = city.crowdDelay(street, events);
        auto slots = city.footfall[street];
        if (!slots.count)
            continue;
        int district = city.districtByStreet[street];
        const auto& d = city.districts[district];
        for (int i = 0; i < slots.count; ++i)
        {
            auto [home, local] = d.personAt(slots.start + i);
            const auto& origin = city.districts[home];
            int id = origin.first + local;
            auto seed = weatherSeed(id);
            Activity a = population.localActivity(home, local);
            // Some longer journeys are in vehicles. Shopping and visiting
            // include indoor time, so only a fraction are out on the street.
            int chance = a == Travel ? 78 : a == Shopping ? 45 : a == Visiting ? 16 : 0;
            // People coming outside for the gathering share the pavement
            // placement and collision checks with the regular walkers.
            if (delay > 1 && (a == Home || a == Visiting || a == Shopping))
            {
                chance = std::max(chance, delay > 2 ? 40 : 20);
                if (a == Home)
                    a = Visiting;
            }
            if (int(seed % 100) >= chance)
                continue;
            walkers.push_back({street, id, seed, a, origin.profiles[local % origin.profiles.size()]});
            // Pair two existing travellers on this pavement. Each retains
            // their own identity, outfit and gait through a shared walk.
            int index = int(walkers.size()) - 1;
            if (index && (a == Travel || (delay > 1 && a == Visiting)) && (seed >> 12) % 4 == 0)
            {
                auto& neighbour = walkers[index - 1];
                if (neighbour.street == street && neighbour.activity == a && neighbour.friendIndex < 0)
                {
                    neighbour.friendIndex = index;
                    walkers[index].friendIndex = index - 1;
                }
            }
        }
    }
}

// The support carries the fitted pavement scale and pivot. Copy it before
// adding any draws, since a new instance can reallocate the draw list.
void Scene::drawNature(const Site& s, Draw support)
{
    const unsigned seed = s.treeSeed();
    auto mount = [&](int id, float x, float height, float z, float turn, float stretch = 1.f)
    {
        V3 foot = support.Origin + support.X * x + support.Y * height + support.Z * z;
        float k = support.Y.Y;
        draw(id, foot, s.yaw + turn, {k, k * stretch, k}).Texture = Frontage;
    };
    float t = seconds + (seed % 97) * .81f;
    if (s.model == BenchPot)
    {
        float breath = 1 + .025f * std::sin(2.8f * t);
        if (seed % 4 == 0)
            mount(SleepingDog, 0, 0, 0, 0, breath);
        else if (seed % 4 == 3 && sim.weather.rain < .4f)
        {
            mount(Tabby, -.32f, .481f, 0, 0, breath);
            mount(TabbyHead, -.32f, .481f + .321f * breath, -.056f,
                  32 * std::sin(t * .83f) + 11 * std::sin(t * 2.23f));
        }
    }
    if (s.model == CourtyardPots &&
        (sim.weather.season == Season::Monsoon || sim.weather.season == Season::PostMonsoon))
        for (int i : {-1, 0, 1})
            if ((seed + i) % 3)
                mount(Canna, 1.09f * i, 1.32f, 0, 71 * i, 1.f + .13f * i);
    if (Atmosphere::perched(s, sim))
    {
        bool rail = s.model == LakeRail;
        float glance = std::tanh(4.f * std::sin(t * 2.1f));
        mount(Myna, rail ? 2.06f : -.545f, rail ? 1.29f : .86f, 0,
              (seed & 16 ? 48 : -48) + 18 * glance, 1 + .055f * std::sin(t * 7));
    }
}

// Fit a small patch beside the trunk. On a kerb, bias it towards level
// paving so the flowers cannot hang in the air above the road.
static void drawVerge(Scene& scene, V2 p, float yaw, int kind, float pixels)
{
    const Street* street = nullptr;
    float floor = scene.city.streetHeight(p, &street);
    if (floor != TerrainHeight && floor != PavingHeight)
        return;
    const bool flowers = kind == Krishnachura;
    const V2 side = street ? street->along.side() : V2{1,0};
    const float radius = flowers ? .23f : .145f;
    auto fits = [&](V2 centre)
    {
        for (float x : {-radius, radius})
            for (float y : {-radius, radius})
                if (scene.city.streetHeight(centre + side*x + side.side()*y) != floor)
                    return false;
        return true;
    };
    if (!fits(p))
    {
        if (!street) return;
        if (fits(p + side*radius)) p = p + side*radius;
        else if (fits(p - side*radius)) p = p - side*radius;
        else return;
    }
    float scale = (flowers ? .133f : .16f) * std::min(1.f, (pixels - 125) / 80);
    scene.draw(flowers ? FallenFlowers : Verge, at(p, floor), yaw, {scale,scale,scale});
}

void Scene::street()
{
    bool wide = avatar.zoom >= 10;
    bool followingIndoors = avatar.tracked >= 0 && population.people[avatar.tracked].activity != Travel && !wide;
    V2 lot = {std::round(avatar.center.X / 5.4f) * 5.4f, std::round(avatar.center.Y / 5.4f) * 5.4f};
    float pitch = wide ? 90 : std::min(76.f, followingIndoors ? 22.f : 10 + avatar.zoom * 7);
    bool followingBus = avatar.tracked >= 0 && population.people[avatar.tracked].journey.leg == JourneyStage::OnBus;
    V3 pivot = at(avatar.center, wide ? 0 : followingIndoors ? .48f :
                  avatar.bus >= 0 || followingBus ? .58f : .33f);
    view(pivot, wide ? 0 : avatar.yaw, pitch, followingBus ? std::max(1.65f, avatar.zoom) : avatar.zoom, wide);
    if (avatar.transfer)
    {
        V2 side = avatar.transfer.dir.side() * avatar.transfer.side;
        V2 focusPoint = avatar.transfer.vehicle + side * .23f;
        if (avatar.transfer.phase == Transfer::EnterBus || avatar.transfer.phase == Transfer::ExitBus)
            focusPoint = focusPoint + avatar.transfer.dir * .22f;
        pivot = at(focusPoint, .26f);
        view(pivot, (side * -1 + avatar.transfer.dir * .39f).yaw(), 12, .42f, false);
    }
    else if (avatar.onFoot())
    {
        followCamera();
        pivot = at(avatar.center, city.streetHeight(avatar.center) + .29f + .023f * avatar.shoulderTight);
    }
    else
        avatar.armLength = 100;
    if (!wide && camera.Position.Y > 1.79f && !avatar.onFoot())
        clearOverhead(at(avatar.center, avatar.bus >= 0 || followingBus ? .58f : .33f));
    travelCamera(pivot);
    auto& land = draw(26, at({102.4f, 166.4f}, TerrainHeight), 0, {1280, 1, 1280});
    land.Ground = 1;
    land.Texture = avatar.zoom > 28 ? -1 : -2;
    if (avatar.zoom > 28)
        return;
    if (followingIndoors)
    {
        auto& c = population.people[avatar.tracked];
        int id = c.current.route ? int(c.current.purpose) : 0;
        draw(110 + id, at(lot));
    }
    V2 eye = camera.Position.flat();
    float radius = wide ? std::min(54.f, avatar.zoom * 2.4f) : std::min(42.f, 24 + avatar.zoom * 4);
    const V2 ahead = camera.Forward.flat().unit();
    auto visible = [&](V2 p, float margin)
    {
        V2 diff = p - eye;
        if ((p - avatar.center).length() > radius + margin)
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
            V2 subject = avatar.transfer ? avatar.transfer.vehicle : avatar.center;
            V2 delta = subject + (eye - subject) * t - point;
            // Stay inside the walker's .071 collision margin at the counter.
            if (std::abs(delta.dot(f)) < d * .5f + .06f && std::abs(delta.dot(r)) < w * .5f + .06f)
                return true;
        }
        return false;
    };
    auto site = [&](int model, V2 point, float angle, V3 dimensions, int level = 0)
    {
        auto& mesh = city.meshes.at(model);
        V3 scale = {dimensions.X / std::max(.001f, mesh.size.X), dimensions.Y / std::max(.001f, mesh.size.Y),
                    dimensions.Z / std::max(.001f, mesh.size.Z)};
        auto& d = draw(model, at(point), angle, scale);
        // Keep the original atlas, pivot and scale even when small parts vanish.
        for (; model <= 20 && level > 0; --level)
        {
            int variant = 600 + level * 100 + model;
            if (city.meshes.count(variant))
            {
                d.Id = variant;
                break;
            }
        }
        auto pivot = mesh.pivot;
        d.Origin = d.Origin - d.X * pivot.X - d.Y * pivot.Y - d.Z * pivot.Z;
    };
    for (int i = 0; i < int(city.places.size()); ++i)
        if (city.meshes.count(200 + i))
        {
            V2 p = city.places[i].point * Units;
            if (!visible(p, 8))
                continue;
            V3 size = city.meshes.at(200 + i).size;
            float k = std::min({.195f, 8 / size.X, 7 / size.Z});
            if (!blocked(p, size.X * k, size.Z * k, 0))
                site(200 + i, p, 0, {size.X * k, size.Y * .195f, size.Z * k});
        }
    // Train spacing is measured along the guideway. Sample both bogies
    // so each car turns independently through a bend. The game clock
    // freezes and restores the service without extra save state.
    if (!wide && sim.clock % 1440 >= 360 && sim.clock % 1440 < 1320)
        for (const auto& route : city.viaducts)
        {
            auto position = [&](float metres)
            {
                auto it = std::upper_bound(route.cumulative.begin(), route.cumulative.end(), metres);
                int k = std::clamp(int(it - route.cumulative.begin()), 1, int(route.nodes.size()) - 1);
                V2 a = city.nodes[route.nodes[k-1]], b = city.nodes[route.nodes[k]];
                return (a + (b-a).unit() * (metres - route.cumulative[k-1])) * Units;
            };
            // Stagger trains on opposite tracks, with a short dwell and
            // a reversal at each terminus. Both ends carry a driving cab.
            constexpr float spacing = 2.08f / Units, end = spacing * 2;
            float run = route.length() - 2 * end;
            for (int side : {-1, 1})
            {
                float phase = std::fmod((sim.clock % 1440 + sim.fraction) * 216 + (side > 0 ? run : 0), 2*run + 144);
                float lead = end + std::clamp(std::min(phase, 2*run + 72 - phase), 0.f, run);
                if (!visible(position(lead), 6))
                    continue;
                for (int car = 0; car < 4; ++car)
                {
                    float distance = lead + (car-1.5f)*spacing;
                    V2 dir = (position(distance+8.5f) - position(distance-8.5f)).unit();
                    V2 pos = position(distance) + dir.side() * (.305f * side);
                    draw(car == 0 || car == 3 ? MetroCab : MetroCoach, at(pos, DeckHeight + .282f),
                         dir.yaw() + (car == 0 ? 180 : 0)).Texture = Frontage;
                }
            }
        }
    const auto calendar = sim.today();
    const bool serving = sim.openNow();
    float counterFocus = 0;
    Gathering festival;
    if (!wide && calendar.festival.live(sim.clock % 1440))
        festival = city.gathering(calendar.festival, avatar.center);
    int minute = sim.clock % 1440;
    float time = minute + sim.fraction;
    vector<V2> occupied;
    vector<PavementObstacle> obstacles;
    auto personAt = [&](V2 p, float radius)
    {
        obstacles.push_back({p, {1, 0}, radius, radius});
    };
    if (avatar.onFoot())
        personAt(avatar.center, avatar.shoulderTight > .1f ? .235f : .123f);
    // Reserve the same space for visitors as for the local player. Let
    // decorative walkers pass around a close greeting on the pavement.
    for (const auto& other : visitors)
    {
        personAt(other.position, .123f);
        V2 between = other.position - avatar.center;
        if (between.length() < 1.2f && between.length() > .12f)
            obstacles.push_back({avatar.center + between * .5f, between.unit(), .13f, between.length() * .5f});
    }
    auto roomFor = [&](Role role, V2 pos)
    {
        if (!visible(pos, 1) || (pos - avatar.center).length() > 12 || occupied.size() >= crowdLimit ||
            (pos - avatar.center).length() < (role == Role::Walker ? .14f : .28f))
            return false;
        for (auto other : occupied)
            if ((other - pos).length() < (role == Role::Walker ? .145f : .21f))
                return false;
        return role != Role::Walker || city.streetHeight(pos) == PavingHeight;
    };
    auto extra = [&](ActorKey key, int seed, V2 pos, float angle, Clip clip, float height,
                     int profile = -1, Performance act = {}, bool sheltering = false)
    {
        if (!roomFor(key.first, pos))
            return;
        if (key.first == Role::Walker)
            height = PavingHeight + .004f;
        occupied.push_back(pos);
        personAt(pos, .074f);
        if (key.first == Role::Walker)
            actions.offer(Target::Walker, key.second, pos);
        const bool vendor = key.first == Role::Shop && key.second % 2 == 0;
        // Keep a walker's build independent of their outfit and ground contact.
        const float scale = streetActorScale(seed);
        auto& person = actor(key, vendor ? FirstVendor + seed % 2 : outfits[seed % 16],
                             at(pos, height), angle, scale, clip,
                             profile < 0 ? seed % int(population.people.size()) : profile, act);
        if (key.first == Role::Walker)
        {
            const float build = .89f + .014f * ((weatherSeed(seed) >> 8) % 16);
            person.X = person.X * build;
            person.Z = person.Z * build;
        }
        const bool underCover = sheltering && city.underAwning(pos);
        if (underCover)
            Monsoon::shelterPose(animations.at(key), seed, seconds, sim.weather.rain);
        if (key.first == Role::Walker && sim.weather.rain >= .17f && weatherSeed(seed) % 10 < 6 &&
            !underCover && !city.underAwning(pos))
        {
            animations.at(key).carry = Carry::Umbrella;
            draw(903 + weatherSeed(seed + 73) % 4, at(pos, height)).actorKey = key;
        }
    };
    const bool roadFive = !originalEdges && (avatar.center - Banasree::street(55, 0)).length() < 26;
    roadFrame = ++city.roadFrame;
    int span = int(std::ceil(radius / 16));
    for (int x = -span; x <= span; ++x)
        for (int y = -span; y <= span; ++y)
        {
            auto it = city.blocks.find(
                {int(std::floor(avatar.center.X / 16)) + x, int(std::floor(avatar.center.Y / 16)) + y});
            if (it == city.blocks.end())
                continue;
            auto& b = it->second;
            if (!wide && !followingIndoors)
                for (const auto& post : b.signals)
                    obstacles.push_back({post.point, post.approach, .04f, .04f});
            if (!wide)
                for (const auto& part : b.spans)
                    if (visible(part.origin.flat(), part.length * .5f + .8f))
                    {
                        draw(part.model, part.origin, part.yaw, {1, 1, part.length}).Texture = Frontage;
                        if (part.model == FlyoverDeck && southeast.decks.contains(&part))
                            draw(Southeast::Shade, part.origin, part.yaw, {1,1,part.length}).Texture = Frontage;
                        if (part.model == MetroDeck && northwest.beams.count(&part))
                            draw(Northwest::Soffit, part.origin, part.yaw, {1,1,part.length}).Texture = Frontage;
                    }
            if (!wide)
                if (auto row = northern.medians.find(&b); row != northern.medians.end())
                    for (const auto& section : row->second)
                        if (visible(section.centre,.25f))
                            draw(section.model, at(section.centre,PavingHeight), section.axis.yaw()).Texture = Frontage;
            for (Block* owner : b.roadOwners)
                if (owner->lastDraw != roadFrame)
                {
                    owner->lastDraw = roadFrame;
                    if (!owner->road)
                    {
                        city.roadMesh(*owner);
                        cachedRoads.push_back(owner);
                    }
                    draw(owner->road, {});
                }
            for (int j : b.sites)
            {
                auto& s = city.sites[j];
                if (!wide && !followingIndoors && (s.point - avatar.center).length() < 13 + s.w + s.d)
                    streetFootprints(city, s, [&](V2 p, V2 axis, float w, float d)
                    {
                        obstacles.push_back({p, axis, w, d});
                    });
                // Keep the apron visible underfoot when the follow camera
                // cuts away the wall. Only the recessed tread goes behind it.
                if (roadFive && s.model >= 5 && s.model <= 7)
                {
                    auto entry = city.apartmentGates.find(j);
                    auto edge = RoadEdges::approach(s, entry == city.apartmentGates.end() ? 0 : entry->second);
                    if (edge.id && visible(edge.kerb, 1.4f))
                    {
                        if (!city.meshes.count(edge.id))
                            city.meshes.emplace(edge.id, entranceSurface(city, edge));
                        draw(edge.id, at(edge.kerb), edge.inward.yaw()).Texture = Frontage;
                    }
                }
                const Storefront* busy = household.solo() && !wide && serving && s.model <= 16
                    ? actions.game.shops.busyStop(j, sim) : nullptr;
                if (busy && busy->staffed && !followingIndoors && avatar.zoom <= 3 && (s.point - avatar.center).length() < 9.2f)
                {
                    V2 side = forward(s.yaw).side();
                    const int seed = s.shopSeed();
                    V2 door = busy->handoff, seller = busy->seller, buyer = busy->buyer;
                    const float beat = handoffBeat(seconds, j);
                    const bool shopping = ShopActivity::window(city, j, *busy);
                    const auto visit = ShopActivity::visit(beat);
                    if (shopping)
                        buyer = buyer + side * visit.distance;
                    const float sellerBase = city.streetHeight(seller) + .004f;
                    const float buyerBase = city.streetHeight(buyer) + .004f;
                    const float plane = (sellerBase + buyerBase) * .5f + .247f;
                    bool pair = roomFor(Role::Shop, seller) && roomFor(Role::Shop, buyer) &&
                                occupied.size() + 2 <= crowdLimit;
                    // Frame an actual exchange, including the paving adjustment.
                    // Let the player look or walk away without steering their yaw.
                    if (pair && (!shopping || !visit.distance) && avatar.onFoot() && avatar.shoulder && !avatar.walking)
                    {
                        V2 toDoor = door - avatar.center;
                        float near = std::clamp((.60f - toDoor.length()) / .20f, 0.f, 1.f);
                        float facing = std::clamp((toDoor.unit().dot(forward(avatar.yaw)) - .85f) / .13f, 0.f, 1.f);
                        counterFocus = std::max(counterFocus, near * facing);
                        // Route pavement walkers around the queue instead
                        // of threading them between the player and the cup.
                        if (near * facing > 0)
                            obstacles.push_back({avatar.center + toDoor * .5f, toDoor.unit(),
                                                 .19f, toDoor.length() * .5f});
                    }
                    const bool away = shopping && visit.clip != Clip::StandTalk;
                    Performance offer{side, j, true}, take{side * -1, j};
                    offer.servingPlane = take.servingPlane = plane;
                    if (!pair || away)
                    {
                        offer = {};
                        take = {};
                    }
                    take.groceries = shopping;
                    extra({Role::Shop, 2 * j}, seed, seller, s.yaw - 90,
                          pair && !away ? Clip::StandTalk : Clip::Idle, sellerBase, -1, offer);
                    extra({Role::Shop, 2 * j + 1}, seed + 7, buyer, s.yaw + (away ? visit.turn : 90),
                          away ? visit.clip : pair ? Clip::StandTalk : Clip::Idle, buyerBase, -1, take);
                    float size = Serving::visible(beat);
                    if (pair && size > 0)
                    {
                        float scale = size * (busy->tea ? .33f : .195f);
                        draw(busy->tea ? RoomLayout::Cup : FoodBox, at(door, plane), s.yaw,
                             {scale, scale, scale}).actorKey = {Role::Shop, 2 * j};
                    }
                }
                else if (!busy && !followingIndoors && serving && avatar.zoom <= 3 &&
                    (s.point - avatar.center).length() < 9.2f && (s.model <= 7 || s.model == 19))
                {
                    int seed = s.shopSeed();
                    if (seed % 4)
                    {
                        auto f = forward(s.yaw);
                        V2 spot = s.shopSpot();
                        float floor = city.streetHeight(spot) + .004f;
                        auto customer = std::find_if(population.nearby.begin(), population.nearby.end(),
                                                     [j](auto& entry) { return entry.second.shop == j; });
                        // A resident's order always takes precedence over a decorative pair.
                        if (customer != population.nearby.end())
                            extra({Role::Shop, 2 * j}, seed, spot, customer->second.facing.yaw(),
                                  Clip::Order, floor, -1, {customer->second.facing * -1, j, true});
                        else if (!ShopActivity::quiet(s))
                        {
                            V2 rest;
                            if (seed % 3 == 1 && roomFor(Role::Shop, spot) &&
                                occupied.size() + 2 <= crowdLimit && ShopActivity::shade(city, j, rest) &&
                                roomFor(Role::Shop, rest))
                            {
                                // Rest against the shaded side of the display. Let the
                                // eyes follow a passer without swivelling the feet.
                                V2 toKeeper = (spot - rest).unit();
                                float beat = std::fmod(seconds + seed % 17, 8.f);
                                float glance = Serving::smooth(beat - 2) * Serving::smooth(6 - beat);
                                V2 look = toKeeper * (1 - glance) - f * glance;
                                extra({Role::Shop, 2 * j}, seed, spot, (spot - rest).yaw(),
                                      Clip::StandTalk, floor, -1, {rest - spot, j, true});
                                extra({Role::Shop, 2 * j + 1}, seed + 7, rest, (f - toKeeper * .65f).yaw(),
                                      Clip::Idle, floor, -1, {look}, sim.weather.rain > .4f);
                            }
                            else
                            {
                                bool arranging = std::fmod(seconds + seed % 13, 9.f) < 2.6f;
                                extra({Role::Shop, 2 * j}, seed, spot,
                                      s.yaw + (arranging ? 8 : 180 + (seed % 5 - 2) * 19),
                                      arranging ? Clip::Order : Clip::Idle, floor);
                            }
                        }
                    }
                }
                if (!wide && s.model == 20)
                {
                    // The lamp head hangs toward local +X, away from the pole.
                    V2 head = s.point + forward(s.yaw).side() * (.32f * s.w);
                    if ((head - avatar.center).length() < 12)
                        lights.push_back({at(head, s.h * .96f), 3.85f, Fixture::Street});
                }
                if (!wide && (s.model == 19 || s.model <= 16))
                {
                    // The lamp stays with its canopy when the last customers
                    // leave. Moving it to the lot centre would jump the pool.
                    const Storefront* canopy = nullptr;
                    if (household.solo())
                    {
                        auto stops = city.localStops.find(j);
                        if (stops != city.localStops.end() && !stops->second.empty())
                            canopy = &stops->second.front();
                    }
                    V2 door = canopy ? city.guideDoor(*canopy).point - forward(s.yaw) * .13f
                                     : s.point - forward(s.yaw) * (.5f * s.d + .22f);
                    if ((door - avatar.center).length() < 12)
                        lights.push_back({at(door, s.model >= 8 && s.model <= 16 ? .75f : .59f), 2.85f,
                                          Fixture::Shop, s.model, canopy && canopy->staffed ? 1.f : s.awning() ? .83f : .55f,
                                          forward(s.yaw) * -1});
                }
                if (!visible(s.point, std::max(s.w, s.d)) || (followingIndoors && (s.point - lot).length() < 4.2f))
                    continue;
                if (wide && s.model > 18)
                    continue;
                // A crown can overhang the car while its trunk is still well
                // ahead. Keep it casting shade and cut away only the foliage
                // between the chase camera and the car in the tree material.
                const bool drivingTree = avatar.driving && (s.model == 17 || s.model == 18);
                if (!drivingTree && s.model != 21 && !pavementSurface(s.model) && (!avatar.onFoot() || avatar.armLength < .09f) &&
                    blocked(s.point, s.w, s.d, s.yaw))
                    continue;
                if (avatar.onFoot() && menus.panel == Panel::None)
                    actions.offerSite(j);
                if (streetAddition(s.model) && !skylineBase(s.model) && (s.point - avatar.center).length() > 12)
                    continue;
                if (s.model == 22)
                {
                    // Keep the two original pole bases. The old distant mesh
                    // includes full-length lines, so only use it outside the pilot.
                    V2 axis = forward(s.yaw);
                    float along = std::clamp((eye - s.point).dot(axis), -.5f * s.d, .5f * s.d);
                    const bool pilot = !originalUtilities && Utilities::feedPoles(s);
                    const bool close = (eye - s.point - axis * along).length() < 10;
                    if (pilot || close)
                    {
                        for (float end : {-.5f, .5f})
                            draw(UtilityPole, at(s.point + axis * (end * s.d), PavingHeight), s.yaw,
                                 {.18f, .18f, .18f}).Texture = Frontage;
                        if (city.transformers.count(j))
                            draw(Transformer, at(s.point + axis * (.5f*s.d), PavingHeight), s.yaw,
                                 {.18f, .18f, .18f}).Texture = Frontage;
                        if (pilot && !city.meshes.count(ServiceLines))
                            fitUtilities(city, s);
                        if (pilot && city.meshes.count(MeterBanks))
                        {
                            draw(ServiceLines, at(s.point)).Texture = Frontage;
                            if (close) draw(MeterBanks, at(s.point)).Texture = Frontage;
                        }
                        else
                            draw(CableSpan, at(s.point, PavingHeight), s.yaw, {.18f, .18f, s.d / 6}).Texture = Frontage;
                    }
                    else
                        draw(22, at(s.point), s.yaw, {1, 1, s.d / 6});
                }
                else if (s.parkedCar())
                    drawVehicle(s.model, s.point, forward(s.yaw), Vehicle::scaleFor(s.model), {}, 0);
                else if (s.model == 21)
                {
                    // The boarding pass draws this particular cycle with its riders.
                    if (avatar.transfer.phase != Transfer::EnterRickshaw ||
                        (s.point - avatar.transfer.vehicle).length() > .001f)
                    {
                        size_t body = draws.size();
                        drawVehicle(21, s.point, forward(s.yaw), Rickshaw::Scale, {}, 0);
                        if (!wide && (s.point - eye).length() < 14)
                            VehicleArt::attach(*this, body, VehicleArt::Hire);
                    }
                }
                else
                {
                    float depth = (at(s.point, s.h * .5f) - camera.Position).dot(camera.Forward);
                    // A tall roof can project behind a downward-facing lens.
                    // Bound its apparent size by the distance to the footprint
                    // so a sliver at the edge cannot request full detail.
                    float range = (s.point - eye).length();
                    float spanY = wide ? 2 * avatar.zoom : .82842712f * std::max({.01f, depth, .75f * range});
                    float pixels = screen.Y * std::max(s.w, s.d) / spanY;
                    city.siteDetail[j] = detailLevel(pixels, city.siteDetail[j]);
                    if (s.model <= 16)
                    {
                        // Stagger hardware along rows of identical lots. Keep
                        // the existing near view and shelter runoff at the kerb.
                        float cutoff = 235 + float(s.treeSeed() % 36);
                        drawBuilding(s, city.buildings[j], city.siteDetail[j], pixels,
                                     !wide && pixels >= cutoff && range < 14, j);
                        if (!wide && serving && pixels >= cutoff && southeast.bays.contains(j))
                        {
                            V2 axis = forward(s.yaw);
                            V2 seller = s.point + axis.side()*(s.w*.33f) - axis*(s.d*.33f);
                            actor({Role::Shop, 6*int(city.sites.size())+j}, FirstVendor + j%2, at(seller,.025f),
                                  s.yaw+180, streetActorScale(s.shopSeed()), Clip::Order);
                        }
                        // These shoppers stay inside the solid shop volume.
                        // They contribute no sidewalk obstacles or prompts.
                        if (!wide && serving && pixels >= cutoff && s.model == 4 &&
                            central.fronts.contains(j) && central.fronts.at(j) == Central::Fabrics)
                        {
                            auto f = forward(s.yaw);
                            const auto plan = city.buildings[j];
                            float step = s.h*.1f/(3.6f+3.2f*plan.floors+city.meshes.at(plan.roof()).size.Y);
                            for (int i = 0; i < 3; ++i)
                            {
                                const int seed = s.shopSeed()+7*i;
                                constexpr float side[] = {-3.89f,-2.14f,3.87f};
                                V2 pos = s.point - f*(s.d*.42f) + f.side()*(side[i]*s.w/15);
                                actor({Role::Shop, 2*int(city.sites.size())+3*j+i}, outfits[seed%16],
                                      at(pos,step), s.yaw+(i == 0 ? -55 : 55), streetActorScale(seed),
                                      i == 1 ? Clip::Idle : Clip::Browse);
                            }
                        }
                        // Camera study only. Pose a seller in the recess
                        // between the original market and its produce trays.
                        if (western.study && !wide && pixels >= cutoff && western.fronts.contains(j) &&
                            western.fronts.at(j) == Western::OpenSlab)
                        {
                            const auto facing = forward(s.yaw);
                            const auto position = s.point - facing*(s.d*.33f) + facing.side()*(s.w*.23f);
                            const float height = s.h*.13f/(3.65f+3.2f*city.buildings[j].floors+
                                                        city.meshes.at(city.buildings[j].roof()).size.Y);
                            actor({Role::Shop, 2 * (int(city.sites.size()) + j)}, FirstVendor + j%2, at(position,height), s.yaw+180,
                                  streetActorScale(s.shopSeed()), Clip::Order);
                        }
                        if (household.solo() && !wide)
                            drawCanopies(*this, j);
                        if (s.model <= 7 && pixels > 100 && festival.contains(s.point))
                        {
                            int style = calendar.ramadan || (calendar.holiday && !festival.event.venue) ? 1 :
                                        calendar.holiday ? 2 : 0;
                            int id = 996 + style;
                            if (!city.meshes.count(id))
                                city.meshes.emplace(id, garland(style));
                            V2 hook = s.point - forward(s.yaw) * (s.d * .5f + .25f);
                            draw(id, at(hook, .825f), s.yaw, {s.w * .96f, 1, 1});
                        }
                    }
                    else if (s.model == 17 || s.model == 18)
                    {
                        // Keep the trunk at its planted site. Use a position hash
                        // independent of visibility, bake order and detail level.
                        const auto seed = s.treeSeed();
                        int kind = city.treeKind[j];
                        const float yaw = s.yaw + float((seed >> 8) % 360);
                        float breadth = .83f+.017f*((seed >> 17) % 11);
                        if (!originalUtilities && s.model == 17)
                            Utilities::plant(s.point, kind, breadth);
                        if (outer.shade.contains(j))
                        {
                            // Link overlapping fruit crowns with the taller palm
                            // silhouettes. Keep the same trunk bases at every LOD.
                            kind = s.model == 18 ? Coconut : (seed >> 12)%3 ? MangoTree : Bakul;
                            breadth = 1.04f + .014f*((seed >> 17)%8);
                        }
                        const float stature = .92f+.015f*((seed >> 22) % 11);
                        const auto size = city.meshes.at(s.model).size;
                        auto& tree = draw(s.model, at(s.point), yaw,
                                         {s.w*breadth/size.X,s.h*stature/size.Y,s.d*breadth/size.Z});
                        const int level = city.siteDetail[j];
                        if (kind >= 0)
                            tree.Id = TreeMeshes[kind] + level;
                        else if (level)
                            tree.Id += 600 + 100*level;
                        if (!wide && pixels > 125)
                            drawVerge(*this, s.point, yaw, kind, pixels);
                    }
                    else
                        site(s.model, s.point, s.yaw, {s.w, s.h, s.d}, city.siteDetail[j]);
                    if (!wide && pixels > 85 && (s.model == 18 || s.model == 19 ||
                        (s.model <= 16 && city.buildings[j].course == BuildingPlan::Construction)))
                    {
                        auto plot = eastern.lots.find(j);
                        if ((plot != eastern.lots.end() && plot->second.cover) ||
                            (s.model == 19 && (northern.covers.contains(j) || river.covers.contains(j))))
                        {
                            if (!city.meshes.count(EasternHomes::Flysheet))
                                city.meshes.emplace(EasternHomes::Flysheet, stallCover());
                            draw(EasternHomes::Flysheet, at(s.point), s.yaw, {s.w,s.h,s.d}).Texture = Frontage;
                        }
                        if (plot != eastern.lots.end())
                        {
                            unsigned seed = s.treeSeed();
                            for (V2 p : plot->second.weeds)
                            {
                                seed = weatherSeed(seed);
                                float k = .13f + .012f*(seed%10);
                                draw(Verge, at(p, TerrainHeight), float(seed%360), {k,.19f+.048f*((seed>>8)%9),k});
                            }
                        }
                    }
                    if (streetAddition(s.model))
                    {
                        draws.back().Texture = Frontage;
                        draws.back().Origin.Y += s.model == GarageRamp ? PavingHeight - s.h : PavingHeight;
                        if (s.model == LakeRail && lakeside.rail &&
                            city.neighbourhoods.at(city.nearestDistrict(s.point)).edge == LakeRail)
                            draws.back().Id = Lakeside::Reflectors;
                        if (s.model == BridgeStairs && northwest.stairs.count(j))
                        {
                            const auto support = draws.back();
                            draw(Northwest::StairRoof, support.Origin, s.yaw).Texture = Frontage;
                        }
                        if (s.model == Bicycle && s.treeSeed() % 3 && !wide && range < 14)
                            VehicleArt::attach(*this, draws.size() - 1, VehicleArt::Parcel + int(s.treeSeed() % 3) - 1);
                        if ((s.model == BenchPot || s.model == LakeRail || s.model == CourtyardPots) &&
                            (s.point - eye).length() < 6)
                            drawNature(s, draws.back());
                    }
                }
            }
        }
    if (!wide && northwest.yard && visible(Northwest::Yard, 7))
    {
        draw(Northwest::ApronMesh, at(Northwest::Yard)).Texture = Frontage;
        for (int row : {-1,1})
            for (int j = 0; j < 6; ++j)
            {
                // Two departures leave visible breaks in the rows.
                if (j == (row > 0 ? 1 : 4)) continue;
                drawVehicle(30+(j*5+row+6)%6, Northwest::bay(row,j), forward(row > 0 ? 0 : 180), 1, {}, 0);
            }
    }
    // Fade to zero before the thirteenth fixture replaces the last slot.
    // Include lamps behind the camera so turning cannot switch them off.
    auto distance = [&](const Fixture& light) { return (light.position.flat() - avatar.center).length(); };
    std::sort(lights.begin(), lights.end(), [&](const auto& a, const auto& b) { return distance(a) < distance(b); });
    const float cutoff = lights.size() > 12 ? distance(lights[12]) : 12.f;
    if (lights.size() > 12)
        lights.resize(12);
    for (auto& light : lights)
    {
        float t = std::clamp((cutoff - distance(light)) / 1.6f, 0.f, 1.f);
        light.fade *= t * t * (3 - 2 * t);
    }
    if (followingIndoors)
        lights.push_back({at(lot, 1.64f), 4});
    if (!wide)
    {
        drawSignals();
        for (const auto& car : transport.traffic)
        {
            if (!visible(car.pos, 1))
                continue;
            if (avatar.inVehicle())
            {
                V3 size = city.meshes.at(car.model).size * car.scale();
                if (blocked(car.pos, size.X, size.Z, car.dir.yaw()))
                    continue;
            }
            auto body = draws.size();
            drawVehicle(car.model, car.pos, car.dir, car.scale(), car.driver, car.model == 21 && car.route < Transit::StreetBase ? 1 : car.riders,
                        car.bus() && car.driver.dwell > 0 && car.distance > 0 &&
                        car.distance < population.corridorRoute(car.route).length(),
                        car.model == 21 && (weatherSeed(car.route) & 1));
            VehicleArt::traffic(*this, body, car.model, weatherSeed(car.route), car.driver.schoolRun);
            if (car.model == 21)
            {
                V2 saddle = Rickshaw::mount(draws[body], Rickshaw::Saddle).flat();
                if (car.route == Transit::StreetBase + Transit::Cycle || roomFor(Role::Rider, saddle))
                {
                    occupied.push_back(saddle);
                    personAt(saddle, .074f);
                    Rickshaw::rider(*this, body, {Role::Rider, car.route}, outfits[car.route % 16], Clip::Pedal,
                                    car.route % int(population.people.size()));
                }
            }
        }
    }
    if (!wide && !followingIndoors && occupied.size() < crowdLimit)
    {
        refreshWalkers();
        for (int i : population.travellers)
        {
            const auto& person = population.people[i];
            if ((person.pos - avatar.center).length() < 13 && person.journey.leg != JourneyStage::OnBus &&
                person.journey.leg != JourneyStage::Rickshaw)
                personAt(person.pos, .085f);
        }
        if (avatar.zoom <= 3)
            for (int x = crowdX - 1; x <= crowdX + 1; ++x)
                for (int y = crowdY - 1; y <= crowdY + 1; ++y)
                    if (auto it = groupsByBlock.find({x, y}); it != groupsByBlock.end())
                        for (int index : it->second)
                        {
                            const auto& group = streetGroups[index];
                            if ((group.centre - avatar.center).length() < 9 && visible(group.centre, 1.6f)
                                && groupActive(group))
                                drawGroup(index, occupied, obstacles, crowdLimit);
                        }
        if (avatar.zoom <= 3)
        {
            fitStops();
            for (size_t i = 0; i < stopGroups.size(); ++i)
            {
                const auto& group = stopGroups[i];
                if ((group.centre - avatar.center).length() < 9 && visible(group.centre, 1.6f) && groupActive(group))
                    drawGroup(int(streetGroups.size() + i), occupied, obstacles, crowdLimit);
            }
        }
        const size_t fixedObstacles = obstacles.size();
        struct Candidate
        {
            float distance;
            const Walker* walker;
            V2 point, facing, beside;
            Clip clip;
            bool sheltering;
        };
        vector<Candidate> candidates;
        vector<V2> reserved;
        WalkCache paths;
        for (const auto& w : walkers)
        {
            const Walker* companion = w.friendIndex < 0 ? nullptr : &walkers[w.friendIndex];
            if (companion && companion < &w)
                continue;
            const auto& s = city.streets[w.street];
            if ((avatar.center - s.start).length() > 14 + s.length)
                continue;
            float begin = std::min(s.length * .35f, s.setback[0] + .22f);
            float end = s.length - std::min(s.length * .35f, s.setback[1] + .22f);
            float length = end - begin;
            float speed = 1.81f + .81f * float((w.seed >> 8) % 101) / 100;
            float pace = population.people[w.profile].walkingPace();
            if (companion)
                pace = std::min(pace, population.people[companion->profile].walkingPace());
            speed *= pace;
            float pause = w.activity == Travel ? .32f : 1.3f;
            float half = length + pause;
            float phase = std::fmod(time * speed + half * (w.seed >> 16) / 32768.f, 2 * half);
            bool back = phase >= half;
            float along = back ? phase - half : phase;
            float t = back ? end - std::min(along, length) : begin + std::min(along, length);
            V2 widths = s.widths[0] + (s.widths[1] - s.widths[0]) * (t / s.length);
            bool rightSide = s.divided ? widths.Y >= widths.X : (w.seed & 256) != 0;
            float lane = (back == rightSide ? .21f : .47f) + .012f * ((w.seed >> 10) % 6);
            if (companion)
                lane = .23f;
            float offset = rightSide ? widths.Y + lane : -widths.X - lane;
            V2 point = s.start + s.along * t + s.along.side() * offset;
            float dist = (point - avatar.center).length();
            if (dist > 12 || !visible(point, .35f))
                continue;
            V2 facing = s.along * (back ? -1 : 1);
            Clip clip = Clip::Walk;
            bool sheltering = false;
            if (along >= length)
            {
                facing = s.along.side() * (rightSide ? 1 : -1);
                clip = w.activity == Shopping ? Clip::Browse : Clip::Idle;
            }
            point = transport.avoidPuddle(point, facing, &paths);
            // Use the existing pause at the end of a walk for a round trip
            // under cover. The next leg still begins on the original path.
            if (along >= length && !companion && sim.weather.rain > .55f && dist < 9)
            {
                V2 shelter;
                if (transport.findShelter(point, shelter, reserved, &paths) && city.streetHeight(shelter) == PavingHeight)
                {
                    reserved.push_back(shelter);
                    float phaseAtStop = (along - length) / pause;
                    float approach = std::min(1.f, 4 * std::min(phaseAtStop, 1 - phaseAtStop));
                    V2 offsetToCover = shelter - point;
                    point = point + offsetToCover * approach;
                    facing = offsetToCover.unit() * (phaseAtStop < .25f ? 1 : -1);
                    sheltering = approach >= 1;
                    clip = sheltering ? Clip::Idle : Clip::Walk;
                }
            }
            V2 beside = s.along.side() * (rightSide ? .225f : -.225f);
            candidates.push_back({dist, &w, point, facing, beside, clip, sheltering});
        }
        // Reserve the last valid position of each returning walker before
        // admitting newcomers. A change in distance order must not let two
        // people trade places in one frame.
        std::map<int, V2> waiting;
        for (const auto& [key, motion] : animations)
            if (key.first == Role::Walker)
                waiting.emplace(key.second, motion.origin.flat());
        for (auto& c : candidates)
            if (waiting.count(c.walker->id) ||
                (c.walker->friendIndex >= 0 && waiting.count(walkers[c.walker->friendIndex].id)))
                c.distance -= 2;
        std::sort(candidates.begin(), candidates.end(),
                  [](const auto& a, const auto& b) { return a.distance < b.distance; });
        for (const auto& c : candidates)
        {
            const Walker& w = *c.walker;
            Performance act;
            act.groceries = w.activity == Shopping && population.people[w.profile].age >= 12;
            V2 outward = c.beside.unit();
            auto place = [&](int id, V2& p)
            {
                auto last = waiting.extract(id);
                V2 origin = last.empty() ? p : last.mapped();
                float previous = (origin - p).dot(outward);
                bool found = passOnPavement(city, obstacles, p, outward, previous);
                auto available = [&](V2 point)
                {
                    if (!roomFor(Role::Walker, point) ||
                        (avatar.onFoot() && avatar.shoulderTight > .1f && (point - avatar.center).length() < .30f))
                        return false;
                    for (const auto& entry : waiting)
                        if ((entry.second - point).length() < .145f)
                            return false;
                    return true;
                };
                if (last.empty() || frameDt <= 0)
                    return found && available(p);

                // Walk toward a new opening, or wait instead of jumping
                // across another pedestrian when a lane closes.
                V2 delta = p - origin;
                float limit = std::min(.08f, frameDt * .58f);
                if (delta.length() > limit)
                    delta = delta.unit() * limit;
                auto canStep = [&](V2 point)
                {
                    if (!available(point))
                        return false;
                    // The straight line to a passing lane can cut through
                    // a bollard or the corner of a shop.
                    for (size_t n = 0; n < fixedObstacles; ++n)
                    {
                        const auto& o = obstacles[n];
                        V2 d = point - o.point;
                        if (std::abs(d.dot(o.axis)) < o.depth + .056f &&
                            std::abs(d.dot(o.axis.side())) < o.width + .056f)
                            return false;
                    }
                    return true;
                };
                if (found && canStep(origin + delta))
                {
                    p = origin + delta;
                    return true;
                }
                // Try the two diagonals before giving up the previous spot.
                V2 side = delta.side();
                for (float turn : {1.f, -1.f})
                {
                    p = origin + delta * .6f + side * (.8f * turn);
                    if (canStep(p))
                        return true;
                }
                p = origin;
                return available(p);
            };
            V2 point = c.point;
            bool placed = place(w.id, point);
            if (w.friendIndex >= 0 && (!placed || occupied.size() + 2 <= crowdLimit))
            {
                const Walker& companion = walkers[w.friendIndex];
                V2 other = c.point + c.beside;
                if (placed)
                {
                    personAt(point, .074f);
                    occupied.push_back(point);
                }
                bool together = place(companion.id, other);
                if (placed)
                {
                    occupied.pop_back();
                    obstacles.pop_back();
                }
                if (together)
                {
                    if (placed && sim.weather.rain < .17f && c.clip == Clip::Walk && (other - point).length() < .36f)
                        act = {other - point, w.id};
                    auto reply = act;
                    reply.lookAt = act.lookAt * -1;
                    reply.replies = true;
                    extra({Role::Walker, companion.id}, int(companion.seed % 100003), other,
                          c.facing.yaw() + 180, c.clip, 0, companion.profile, reply);
                }
            }
            if (placed)
                extra({Role::Walker, w.id}, int(w.seed % 100003), point,
                      c.facing.yaw() + 180, c.clip, 0, w.profile, act, c.sheltering);
            if (occupied.size() == crowdLimit)
                break;
        }
    }
    for (const auto& berth : river.berths)
        if (visible(berth.centre,berth.radius))
            draw(berth.model,at(berth.centre),berth.yaw).Texture = Frontage;
    for (int i = 0; i < 18; ++i)
    {
        auto p = ferryPosition(i, time);
        if (visible(p, 3))
        {
            float k = .067f + .014f * (i % 4);
            draw(23, at(p, .03f), i % 2 ? 213 : 33, {k, k, k});
        }
    }
    const auto& sedan = player.sedan;
    if (sedan.model && visible(sedan.pos, 1) &&
        (avatar.hire.nodes.empty() || !blocked(sedan.pos, .32f, .78f, sedan.dir.yaw())))
    {
        auto body = draws.size();
        drawVehicle(sedan.model, sedan.pos, sedan.dir, sedan.scale(), sedan.driver, 0);
        if (avatar.onFoot() && !wide && sedan.model == 38)
            VehicleArt::attach(*this, body, VehicleArt::Car);
    }
    if (!avatar.transfer && !avatar.hire.nodes.empty())
    {
        Driver motion;
        motion.rolling = avatar.travelled * Units;
        V2 dir = forward(avatar.yaw);
        auto body = draws.size();
        drawVehicle(21, avatar.center, dir, Rickshaw::Scale, motion, 0);
        Rickshaw::rider(*this, body, {Role::Rider, -1}, Rickshaw::HireDriver, Clip::Pedal);
        Rickshaw::rider(*this, body, {Role::Player, household.selected}, household.selected, Clip::Sit);
    }
    for (int j = 0; j < int(transport.buses.size()); ++j)
    {
        auto& b = transport.buses[j];
        V2 f{};
        auto p = city.busPosition(b, f);
        if (visible(p, 2) && (!avatar.inVehicle() || !blocked(p, .606f, 1.688f, f.yaw())))
        {
            bool aboard = avatar.bus == j && avatar.riding >= 0 && !avatar.transfer;
            auto body = draws.size();
            drawVehicle(30 + j % 6, p, f, 1, b.driver, b.riders + int(aboard));
            bool stopped = b.driver.dwell > 0 || (b.trips == 0 && b.distance == 0);
            if (!wide)
                VehicleArt::service(*this, body, b, stopped && b.riders + transport.passengers(j) < Bus::Capacity);
            if (stopped)
                actions.offer(Target::Bus, j, p + f * std::clamp((avatar.center - p).dot(f), -.78f, .78f));
        }
    }
    if (wide)
        return;
    // Only the follow-room view also renders residents at their seats.
    int count = followingIndoors ? int(population.people.size()) : int(population.travellers.size());
    for (int index = 0; index < count; ++index)
    {
        int i = followingIndoors ? index : population.travellers[index];
        auto& c = population.people[i];
        const auto remote = streetPeople.find(i);
        const StreetPerson* pose = remote == streetPeople.end() ? nullptr : &remote->second;
        bool moving = c.activity == Travel;
        if (i != avatar.tracked && (!visible(c.pos, .5f) || (c.pos - avatar.center).length() > 12))
            continue;
        if (!moving && (!followingIndoors || std::abs(c.pos.X - lot.X) > 2.7f || std::abs(c.pos.Y - lot.Y) > 2.7f))
            continue;
        if (c.journey.leg == JourneyStage::OnBus)
            continue;
        if (c.journey.leg == JourneyStage::Rickshaw || c.journey.leg == JourneyStage::Bargain)
        {
            bool riding = c.journey.leg == JourneyStage::Rickshaw;
            V2 dir = c.dir, bike = c.pos;
            if (!riding && pose)
            {
                bike = pose->bike;
                dir = pose->bikeDir;
            }
            else if (!riding)
                bike = city.followStreet(c.journey.path(), c.journey.direction() > 0 ? 0 : c.journey.path().length(),
                                         c.journey.direction(), TravelWay::Lane, dir);
            Driver motion;
            motion.rolling = riding ? c.journey.distance * Units : 0;
            auto body = draws.size();
            drawVehicle(21, bike, dir, Rickshaw::Scale, motion, 0, false, i % 2);
            VehicleArt::traffic(*this, body, 21, weatherSeed(i), false);
            int driver = int(population.people.size()) * 2 + i;
            // Pedal advances with travel, holding the driver's pose during a fare negotiation.
            Rickshaw::rider(*this, body, {Role::Rider, driver}, outfits[i % 16], Clip::Pedal, i);
            if (riding)
            {
                Rickshaw::rider(*this, body, {Role::Resident, i}, c.design, Clip::Sit, i);
                continue;
            }
        }
        auto action = pose ? ResidentAction{pose->clip, "", pose->gesture, pose->progress}
                           : population.residentAction(i, player.actorId);
        Clip clip = action.clip;
        float k = .195f * (i % 2 ? 1.012f : .955f) *
                  (c.age < 16    ? .56f + .44f * c.age / 16
                   : c.age >= 65 ? .96f
                                 : 1);
        V3 pos = at(c.pos, moving ? city.streetHeight(c.pos) + .004f : .28f);
        if (!moving)
        {
            draw(120 + c.activity, pos, 0, {k, k, k});
            if (clip == Clip::Sleep)
                pos = pos + V3{0, .64f * k, -.9f * k};
        }
        // Keep the follow camera aligned with the route when a pedestrian turns to look.
        V2 facing = c.dir;
        if (!pose && moving && clip != Clip::Walk)
        {
            auto state = population.nearby.find(c.companion >= 0 ? c.companion : i);
            if (state != population.nearby.end())
                facing = state->second.facing;
        }
        if (moving)
            actions.offer(Target::Resident, i, c.pos);
        Performance act;
        act.gesture = action.gesture;
        act.progress = action.progress;
        actor({Role::Resident, i}, c.design, pos, moving ? 180 + facing.yaw() : 0, k, clip, i, act);
        if (moving && (pose ? pose->umbrella : population.residentUmbrella(i)))
        {
            animations.at({Role::Resident, i}).carry = Carry::Umbrella;
            draw(903 + weatherSeed(i + 73) % 4, pos).actorKey = {Role::Resident, i};
        }
    }
    drawVisitors();
    if (avatar.onFoot())
    {
        clearCrowd();
        // Use this frame's visible pair to ease the next camera sweep.
        counterView += (counterFocus - counterView) * (1 - std::exp(-9 * frameDt));
        if (counterView < .001f) counterView = 0;
    }
    if (avatar.transfer)
        drawTransfer();
    else if (!avatar.ride && !avatar.inVehicle() && avatar.tracked < 0 && avatar.bus < 0 && (!avatar.onFoot() || avatar.armLength > .102f))
    {
        bool acting = !avatar.walking && seconds < avatar.gestureUntil;
        actor({Role::Player, household.selected}, household.selected,
              at(avatar.center, city.streetHeight(avatar.center) + .004f),
              (acting ? avatar.gestureYaw : avatar.heading) + 180, .195f,
              avatar.walking ? Clip::Walk
              : acting       ? avatar.gesture
                             : Clip::Idle);
    }
}
// Work in the shell's local frame so the brackets follow bent streets and
// narrow parcels. Only the first occupied floor gets a fitting. All later
// setbacks, the lintel below and the walking surface stay clear.
static int drawDistrictBays(Scene& scene, const Site& lot, BuildingPlan plan, const Draw& shell,
                             float base, unsigned seed, const Neighbourhood& area, int site)
{
    if (plan.minaret() || plan.course >= BuildingPlan::Construction)
        return 0;
    const int id = area.fitting(lot.treeSeed());
    if (!id)
        return 0;
    const V2 viewer = (scene.camera.Position - shell.Origin).flat();
    const float sx = lot.w / 15, sz = lot.d / 15, sy = shell.Y.Y;
    const float across = viewer.dot(shell.X.flat()) / (sx*sx);
    const float along = viewer.dot(shell.Z.flat()) / (sz*sz);
    const float hand = seed % 2 ? -1.f : 1.f;
    auto mount = [&](float x, float y, float z, float turn, bool side, int finish)
    {
        V3 anchor = shell.Origin + shell.X*x + shell.Y*y + shell.Z*z;
        float width = side ? sz : sx;
        float depth = std::min({side ? sx : sz, width, .19f});
        scene.draw(finish, anchor, lot.yaw + turn, {width, std::min(sy, width * 1.45f), depth}).Texture = Frontage;
    };

    if (along < -7.5f)
    {
        // The sloped canvas rises .096 above its front rail. Put window
        // boxes above its high edge. A gallery rail cannot move, so leave
        // its cloth off if the guide canopy occupies that mounting point.
        float clear = 0;
        auto stops = scene.city.localStops.find(site);
        if (stops != scene.city.localStops.end())
            for (const auto& stop : stops->second)
                clear = std::max(clear, (stop.rail + .11f) / sy);
        // The gallery has laundry on one half and a hanging sign at the
        // far end of the other. Use its free rail, above the sign bracket.
        if (plan.frontage == Streetscape::Old && clear <= base*3.895f/3.65f)
            mount(hand*3.4f, base*3.895f/3.65f, -8.82f, 0, false, id);
        else if (plan.frontage == Streetscape::Gulshan && clear <= base*3.83f/3.65f)
            mount(0, base*3.83f/3.65f, -9.15f, 0, false, id);
        else if (plan.frontage == Streetscape::Mixed)
        {
            // Mixed shopfronts sometimes carry a washing line. Keep
            // the other half free of the condenser at the outer jamb.
            bool washing = lot.model <= 7 && seed % 3 == 0;
            const float sill = std::max(base + .12f, clear);
            if (sill + scene.city.meshes.at(id).size.Y < base + 3.2f)
                mount(washing ? -hand*2.7f : 0, sill, -7.5f, 0, false, id);
        }
        // Mirpur's hoardings and Dhanmondi's planters fill the front.
    }
    if (along > 7.5f)
        mount(hand*2.8f, base+.12f, 7.5f, 180, false, id);
    if (std::abs(across) > 7.5f && plan.frontage != Streetscape::Mirpur)
    {
        // Outer bays flank the central air conditioning unit.
        float sign = across > 0 ? 1.f : -1.f;
        mount(sign*7.5f, base+.12f, 4.7f*hand, -90*sign, true, id);
        // Each display spans the outer window and part of its neighbour.
        // Reserve that half of the first row, including the shutter runners.
        if (area.coverage >= 80 && (seed & 8))
        {
            int alternate = int(area.kit) + (id == int(area.kit));
            mount(sign*7.5f, base+.12f, -4.7f*hand, -90*sign, true, alternate);
            return 0b1111;
        }
        return hand > 0 ? 0b1100 : 0b0011;
    }
    return 0;
}

// Copy the shell transform before drawing. Each new instance can reallocate draws.
void Scene::drawBuilding(const Site& s, BuildingPlan plan, int level, float pixels, bool fittings, int site)
{
    // Use the same sockets at all distances. A deeper canopy must never
    // displace a door, or change the spacing between a floor and its roof.
    float base = city.meshes.at(s.model).size.Y;
    float deck = base + 3.2f * plan.floors;
    float unit = s.h / (deck + city.meshes.at(plan.roof()).size.Y);
    // Shorten the stack after finding the original unit. Keep the
    // counter, awning and first gallery at their normal heights.
    if (outer.low.contains(site))
    {
        plan.floors = 1;
        deck = base + 3.2f;
    }
    V3 scale{s.w / 15, unit, s.d / 15};
    const auto entry = city.apartmentGates.find(site);
    const auto fitted = eastern.lots.find(site);
    const auto* detail = fitted == eastern.lots.end() ? nullptr : &fitted->second;
    const int gate = entry != city.apartmentGates.end() ? entry->second : detail ? detail->gate : 0;
    const auto market = city.shopHouses.find(site);
    int house = market == city.shopHouses.end() ? 0 : market->second;
    if (auto row = historic.fronts.find(site); row != historic.fronts.end())
        house = row->second;
    const int shop = s.model + (level ? 600 + level * 100 : 0);
    const auto west = western.fronts.find(site);
    const auto centralLot = central.fronts.find(site);
    const auto lake = lakeside.fronts.find(site);
    const bool stand = southeast.bays.contains(site);
    const int inset = northern.shops.contains(site) ? Northern::VanBay :
                      stand ? Southeast::Stand : southeast.lanes.contains(site) ? Southeast::Shutters :
                      lake != lakeside.fronts.end() ? lake->second :
                      centralLot != central.fronts.end() ? centralLot->second : 0;
    const int shell = inset ? inset : west != western.fronts.end() ? west->second : house ? house : gate;
    if (inset) scale.Y *= base / city.meshes.at(inset).size.Y;
    auto groundFloor = draw(shell ? shell : shop, at(s.point), s.yaw, scale);
    draws.back().Texture = shell ? Frontage : s.model;
    if (inset == Northern::VanBay)
    {
        draw(shop, groundFloor.Origin - groundFloor.Z*3.29f, s.yaw,
             {scale.X*.43f, unit*.91f, scale.Z*.53f}).Texture = s.model;
        V2 axis = forward(s.yaw);
        int model = site%2 ? 39 : 41;
        drawVehicle(model, s.point-axis.side()*(s.w*.342f)-axis*(s.d*.27f),
                    axis*(-1), Vehicle::scaleFor(model), {}, 0);
    }
    else if (stand || inset == Southeast::Shutters)
    {
        draw(shop, groundFloor.Origin - groundFloor.Z*(stand ? 4.15f : 3.42f), s.yaw,
             {scale.X*(stand ? .24f : .4f), unit*(stand ? .71f : .91f), scale.Z*.18f}).Texture = s.model;
        if (stand)
        {
            // Set dressing only. No route, passengers, driver or boarding target.
            V2 axis = forward(s.yaw);
            drawVehicle(32, s.point+axis*(s.d*.12f)+axis.side()*(s.w*.13f), axis.side(), .8f, {}, 0);
            for (float offset : {-.35f,-.195f})
                drawVehicle(21, s.point+axis.side()*(offset*s.w)-axis*(s.d*.315f), axis, Rickshaw::Scale, {}, 0);
        }
    }
    else if (lake != lakeside.fronts.end())
    {
        draw(shop, groundFloor.Origin - groundFloor.Z*.85f, s.yaw,
             {scale.X*(inset == Lakeside::Tower ? .76f : .56f), unit*.91f, scale.Z*.32f}).Texture = s.model;
    }
    else if (inset)
    {
        // Preserve the two shop axes on the textile row and leave the
        // original address visible behind the cart or the gate.
        float width = inset == Central::Fence ? .29f : .94f;
        draw(shop, groundFloor.Origin - groundFloor.Z*.68f, s.yaw,
             {scale.X*width, unit*.90f, scale.Z*.32f}).Texture = s.model;
    }
    if (west != western.fronts.end())
    {
        // Reuse the named entrance, signs and stock at all three levels.
        // Back the counter into the bay, leaving its original aisle clear.
        const bool garden = shell == Western::GardenWall;
        const float width = garden ? .32f : shell == Western::CornerShop ? .87f : .65f;
        const float offset = garden ? -4.23f : shell == Western::CornerShop ? -2.69f : -.85f;
        draw(shop, groundFloor.Origin + groundFloor.Z*offset, s.yaw,
             {scale.X*width, unit*.91f, scale.Z*.4f}).Texture = s.model;
    }
    if (house)
        draw(FirstMarketSign + s.model - 1, at(s.point), s.yaw, scale).Texture = s.model;
    if (gate)
    {
        // Keep the original trading face. When both doors share it,
        // put the gate over the ramp and the shop within its prompt span.
        const float offset = (gate - FirstGate) % 4 == 0 ? 4.05f : 0.f;
        draw(shop, groundFloor.Origin + groundFloor.X * offset - groundFloor.Z * 4.28f, s.yaw,
             {scale.X * .36f, unit * .8f, scale.Z * .4f}).Texture = s.model;
    }
    // Keep the rear edge over the podium. Carry the same recess through
    // the original upper setback, roof and roof planting at every LOD.
    float towerRecess = 0;
    auto part = [&](int id, float y, float width)
    {
        V2 centre = s.point;
        if (towerRecess) centre = centre + forward(s.yaw)*(.5f*s.d*towerRecess);
        draw(id, at(centre, y * unit), s.yaw, {scale.X * width, unit, scale.Z * width*(1-towerRecess)}).Texture = Frontage;
    };
    if (fittings && plan.course != BuildingPlan::Construction && sim.weather.wetness > 0)
    {
        // buildings.py places the front stack at (-7.28, -7.78).
        // Where the upper floors end, spill from its foot onto the apron.
        // A single-storey shell drains directly from the slab edge.
        V2 f = forward(s.yaw);
        V2 lip = s.point - f.side() * (7.28f * scale.X) - f * (7.78f * scale.Z);
        Monsoon::collect(runoff, city, sim.weather, avatar.center, at(lip, base * unit),
                         f * -1, seconds, s.shopSeed());
    }
    float width = 1;
    for (int i = 0; i < plan.floors; ++i)
    {
        float y = base + 3.2f * i;
        if (inset == Lakeside::Tower && i == 1 + int(s.treeSeed()%2))
        {
            part(SetbackSlab, y - .01f, 1);
            towerRecess = .16f + .055f*((s.treeSeed() >> 8)%3);
        }
        if (plan.floors >= 4 && i == plan.floors * 3 / 4 && plan.setback())
        {
            part(SetbackSlab, y - .01f, 1);
            width -= .10f * plan.setback();
        }
        // The first gallery meets the shop lintel. All higher floors
        // retain their district rhythm, setback, roof and weathering.
        if (!i && house && house != MarketApproach && house != HistoricCore::Bench && house != HistoricCore::Rack)
            part(house == LaneFold || house == HistoricCore::Rail ? GalleryWood : GalleryIron, y, width);
        else
            part(site >= 0 && site == southeast.landmark ? int(Southeast::Glass) : plan.row(level, i), y, width);
    }
    // Keep the original roof socket for scaling. The open frame has its
    // own slab, with no finished parapet or wall fittings on the scaffold.
    if (plan.course == BuildingPlan::Construction)
    {
        part(plan.roofDetail(level), deck, width);
        return;
    }
    part(plan.roof() + (level == 2 ? 10 : 0), deck, width);
    if (int id = plan.roofDetail(level))
        part(id, deck + .22f, width);
    if (plan.minaret())
    {
        V2 f = forward(s.yaw);
        V2 corner = s.point + f.side() * (.31f * s.w) - f * (.31f * s.d);
        draw(Minaret, at(corner, deck * unit), s.yaw).Texture = Frontage;
    }
    if (inset || house || west != western.fronts.end())
        return; // stocked openings, gates and shutters are already fitted
    if (pixels >= 125 && northwest.screened.count(site))
    {
        const bool three = (plan.course/4 == 1) == (plan.course%4 >= 2);
        const float span = three ? 5.f : 3.75f;
        const float hand = s.treeSeed() & 1 ? 1.f : -1.f;
        const V2 f = forward(s.yaw), face = s.point-f*(s.d*.5f);
        draw(Northwest::Screen, at(face+f.side()*(hand*(7.5f-span*.5f)*scale.X), (base+3.2f)*unit),
             s.yaw, {scale.X*span/3.75f,unit,scale.Z}).Texture = Frontage;
        if (s.treeSeed() & 4)
            draw(BalconyCloth, at(face-f.side()*(hand*3.6f*scale.X), (base-.45f)*unit),
                 s.yaw, scale).Texture = Frontage;
    }
    if (detail && pixels >= 125 && (detail->vent || detail->screen || detail->cloth))
    {
        const int turn = gate ? (gate - FirstGate) % 4 : 0;
        const float yaw = s.yaw - 90.f*turn;
        const V2 f = forward(yaw);
        const float sx = turn % 2 ? scale.Z : scale.X, sz = turn % 2 ? scale.X : scale.Z;
        if (detail->vent)
        {
            if (!city.meshes.count(EasternHomes::Vent))
                city.meshes.emplace(EasternHomes::Vent, gateVent());
            float x = !turn ? -5.48f : -4.45f;
            draw(EasternHomes::Vent, at(s.point + f.side()*(x*sx) - f*(7.37f*sz), 1.02f*unit),
                 yaw, {sx,unit,sz}).Texture = Frontage;
        }
        const bool garden = plan.course >= BuildingPlan::Planted || plan.course / 4 == 5;
        const bool three = garden ? plan.course % 4 < 2 : plan.course % 4 >= 2;
        float span = !turn && three ? 5.f : 3.75f;
        float depth = turn ? .52f : garden ? 1.42f : .86f;
        float hand = s.treeSeed() & 1 ? 1.f : -1.f;
        const V2 face = s.point - f*(7.5f*sz);
        if (detail->screen)
            draw(BalconyCage, at(face + f.side()*(hand*(7.5f-span*.5f)*sx) - f*(depth*sz),
                                 (base+3.2f)*unit), yaw, {sx*span/3.75f,unit,sz*depth/1.42f}).Texture = Frontage;
        if (detail->cloth)
            draw(BalconyCloth, at(face - f.side()*(hand*3.6f*sx), (base-.45f)*unit),
                 yaw, {sx,unit,sz*(depth+.16f)/1.56f}).Texture = Frontage;
    }
    if (gate)
    {
        // Attach to the street face, which need not be the trading face.
        // The side and rear use four Return bays. Garden and Courtyard
        // fronts have either three or four bays in buildings.py.
        if (pixels >= 95)
        {
            const int turn = (gate - FirstGate) % 4;
            const float yaw = s.yaw - 90.f * turn;
            const float sx = turn % 2 ? scale.Z : scale.X, sz = turn % 2 ? scale.X : scale.Z;
            const V2 f = forward(yaw);
            const int course = plan.course >= BuildingPlan::Planted ? 20 + plan.course - BuildingPlan::Planted : plan.course;
            const bool garden = course / 4 == 5;
            const bool threeBays = garden ? course % 4 < 2 : course % 4 >= 2;
            const float span = !turn && threeBays ? 5.f : 3.75f;
            const unsigned pattern = s.treeSeed();
            const float hand = pattern & 1 ? 1.f : -1.f;
            const V2 face = s.point - f * (7.5f * sz);
            const float depth = turn ? .52f : garden ? 1.42f : .86f;
            if (pattern % 3 || gate == FirstGate)
                draw(BalconyCage, at(face + f.side() * (hand * (7.5f - span*.5f) * sx) - f * (depth*sz),
                                     base * unit), yaw, {sx*span/3.75f, unit, sz*depth/1.42f}).Texture = Frontage;
            if (pattern & 4 || gate == FirstGate)
            {
                const int floor = plan.floors > 1 && (pattern & 8) ? 1 : 0;
                draw(BalconyCloth, at(face - f.side() * (hand * 3.6f * sx), (base-3.65f+floor*3.2f)*unit),
                     yaw, {sx, unit, sz*(depth+.16f)/1.56f}).Texture = Frontage;
            }
        }
        // The gate replaces the old counter furniture and side shutters.
        return;
    }
    if (pixels < 95 || s.w <= 1 || s.d <= 1)
        return;
    unsigned seed = weatherSeed(s.shopSeed());
    auto style = plan.frontage;
    const Neighbourhood* area = nullptr;
    auto district = [&]() -> const Neighbourhood&
    {
        if (!area)
            area = &city.neighbourhoods[city.nearestDistrict(s.point)];
        return *area;
    };
    // The retail counters keep their address and bilingual fascia. Office
    // and residential wings take a separate window opposite the notice post.
    // Fit the projection inside the lot, leaving the central lobby clear.
    if (s.model <= 7 && level != 2)
        draw(FirstCounter + s.model - 1, groundFloor.Origin, s.yaw, scale).Texture = Frontage;
    else if (s.model >= 8 && s.model <= 13 && (s.model <= 10 || seed % 3 == 0))
    {
        const float x = seed % 2 ? 4.96f : -4.96f;
        // Split on a bit independent of the lobby side and the trade
        // index. Half retain their citywide mix, including the G13 views.
        const int window = (seed & 0x80) ? FirstShopWindow + (seed >> 8) % (FirstCounter - FirstShopWindow)
                                         : district().trade(seed >> 8);
        // Clear the office louvres or the shallower apartment screens.
        // The front edge of the tin sheet is .62 units from its back wall.
        const float recess = s.model <= 10 ? .36f : .73f;
        const auto origin = groundFloor.Origin + groundFloor.X * x - groundFloor.Z * (7.5f - recess);
        draw(window, origin, s.yaw, {scale.X, unit, scale.Z * (recess / .63f)}).Texture = Frontage;
    }
    if (fittings)
    {
        int occupiedBays = drawDistrictBays(*this, s, plan, groundFloor, base, seed, district(), site);
        drawWallFittings(s, groundFloor, style, seed, plan.floors, occupiedBays);
    }
    V2 f = forward(s.yaw);
    if (style != Streetscape::Mixed || (s.model <= 7 && seed % 3 == 0))
    {
        int id = Frontage + 4 * int(style) + int(seed % 4);
        draw(id, at(s.point - f * (.5f * s.d)), s.yaw, {scale.X, unit * base / 3.65f, scale.Z}).Texture = Frontage;
    }
    // Frame roofs have a clear deck for the unfinished storey. Keep tanks
    // on the front half, clear of the rear stair head and sawtooth monitors.
    if (plan.minaret() || plan.roofDetail(level))
        return;
    int roof = plan.crown & 15;
    bool frame = roof == 6 && (seed >> 3) % 3 != 0;
    if (frame || ((roof == 0 || roof == 1 || roof == 8 || roof == 9) && (seed >> 6) % 3 == 0))
    {
        V2 center = s.point;
        if (!frame)
            center = center + f.side() * (s.w * width * (seed % 2 ? .26f : -.26f)) - f * (s.d * width * .21f);
        draw(frame ? Extension : Tank, at(center, (deck + .22f) * unit), s.yaw,
             {scale.X * width, unit, scale.Z * width}).Texture = Frontage;
    }
}

void Scene::drawWallFittings(const Site& site, Draw shell, Streetscape style, unsigned seed, int stories, int occupiedBays)
{
    int model = site.model;
    auto position = [&](float x, float y, float z)
    {
        return shell.Origin + shell.X * x + shell.Y * y + shell.Z * z;
    };
    float sx = shell.X.flat().length(), sy = shell.Y.Y, sz = shell.Z.flat().length();
    bool old = model <= 4, mill = model >= 14;
    int unit = (old || mill) && seed % 3 != 0 ? RustedCondenser : Condenser;
    // Mirpur's concrete frame and masonry panels already occupy the lower bays.
    bool framed = style == Streetscape::Mirpur;
    if (!framed && (model <= 7 || mill))
    {
        // Match the shop lintel and conduit in facades.py. Keep signs below clear.
        float face = -7.5f;
        float lintel = old ? 3.6f : mill ? 4.2f : 3.65f;
        float x = (model - (old ? 1 : mill ? 14 : 5)) % 2 ? 5.82f : -5.82f;
        draw(unit, position(x, lintel + .76f, face - .29f), site.yaw, {1.45f * sx, 1.32f * std::min(sy, sx), 1.4f * sz});
    }

    // The tea shops and florist have counters at the same height, but
    // different setbacks. Keep the ceramic pieces round on stretched lots.
    if (model == 1 || model == 5 || model == 6)
    {
        using namespace RoomLayout;
        float z = old ? -8.24f : -7.48f;
        V2 delta = (camera.Position - position(0, 1, z)).flat();
        if (delta.dot(shell.Z.flat()) < 0 && delta.length() < 5)
        {
            float propScale = std::min({sx, sy, sz});
            auto display = [&](int id, float x, float turn, float scale)
            {
                float k = propScale * scale;
                draw(id, position(x, 1.001f, z), site.yaw + turn, {k, k, k});
            };
            if (model == 6)
            {
                display(Succulent, -5.3f, 25, 2.4f);
                display(CeramicVase, -4.65f, 0, 1.3f);
                display(Succulent, 3.22f, 160, 1.9f);
            }
            else
            {
                float x = old ? 4.6f : -4.5f;
                display(Teapot, x, 90, 2.25f);
                display(Cup, x - .57f, 15, 2.2f);
                display(Cup, x + .56f, 90, 2.2f);
                display(Jug, x + 1.12f, 0, 1.85f);
            }
        }
    }

    // The roller shutter sits behind the painted jambs in facades.py.
    if (mill && (camera.Position - shell.Origin).flat().dot(shell.Z.flat()) < -6.9f * sz * sz)
        draw(ServiceDoor, position(0, .255f, -6.99f), site.yaw, {3.56f * sx, 1.33f * sy, sz});

    // Only dress the exposed side facing the viewer. Local X becomes depth
    // after a quarter turn, so swap the two horizontal scale factors.
    float side = (camera.Position - shell.Origin).flat().dot(shell.X.flat()) / (sx * sx);
    if (std::abs(side) < 7.44f)
        return;
    float sign = side > 0 ? 1.f : -1.f;
    float yaw = site.yaw - sign * 90;
    // Tall lots stretch the shell. Preserve the aspect ratio of wall hardware.
    float height = std::min(sy, sz * 1.12f);
    auto wall = [&](int id, float y, float z, float width)
    {
        draw(id, position(sign * (id == ServiceDoor ? 7.32f : 7.535f), y, z), yaw, {width * sz, height, sx});
    };
    if (!framed && (mill || model <= 7))
        wall(ServiceDoor, .06f, 3.8f, mill ? 2.7f : 1.25f);
    int floors = std::min(stories, 2);
    int first = framed ? 1 : 0;
    for (int floor = first; floor < floors; ++floor)
    {
        float bottom = (mill ? 5.45f : model >= 8 && model <= 10 ? 4.75f : 3.65f) + .76f + floor * 3.2f;
        int shutter = (seed >> (floor + 4)) & 1 ? WideShutter : NarrowShutter;
        for (int bay = 0; bay < 4; ++bay)
            if ((floor || !(occupiedBays & (1 << bay))) && ((seed >> (8 + floor * 4 + bay)) & 1))
                wall(shutter, bottom, (bay - 1.5f) * 3.75f, 1);
        if (floor == first)
            draw(unit, position(sign * 7.69f, bottom + .41f, 0), yaw, {1.13f * sz, 1.13f * height, 1.2f * sx});
    }
}

void Scene::drawHall()
{
    const auto& h = avatar.home;
    // Shared unit blocks use the same vertex-colour material as traffic signals.
    constexpr int plaster = 991, jade = 992, brass = 993, iron = 994, wood = 995;
    constexpr int colors[] = {Palette::Cream, Palette::Bottle, Palette::Mango, Palette::Ink, Palette::Chai};
    auto block = [&](int id, float x, float y, float z, float width, float height, float depth) -> Draw&
    {
        if (!city.meshes.count(id))
        {
            Mesh mesh;
            mesh.size = {1, 1, 1};
            appendBox(mesh, {}, 1, 1, 1, colors[id - plaster]);
            city.meshes.emplace(id, std::move(mesh));
        }
        return draw(id, {x, y, z}, 0, {width, height, depth});
    };
    auto detail = [&](int id, V3 origin, auto build)
    {
        if (!city.meshes.count(id))
            (Apartment::Trim(city.meshes[id]).*build)();
        draw(id, origin);
    };
    // The cutaway wall and door also close the back of the household diorama.
    bool shoulder = avatar.shoulder && (!household.family[household.selected].current() || h.hall());
    bool across = household.solo() && !shoulder && (camera.Position.Z - 4) * (h.pos.Z - 4) < 0;
    if (!across)
    {
        for (float x : {-6.13f, .77f})
        {
            float width = x < 0 ? 5.7f : 5.36f;
            block(plaster, x, 0, 3.91f, width, 2.74f, .18f);
            block(wood, x, 0, 3.8f, width, .23f, .11f);
        }
        block(plaster, -.43f, 2.3f, 3.91f, 1.2f, .44f, .18f);
        block(wood, -6.17f, 2.74f, 3.88f, 12.34f, .08f, .24f);
        detail(Apartment::Windows, {}, &Apartment::Trim::windows);
        for (float x : Apartment::WindowCentres)
            lights.push_back({{x, 2.26f, 3.53f}, 3.65f, Fixture::Window});
    }
    if (!across || std::abs(h.pos.Z - 4) < .5f)
    {
        float door = household.solo() && h.door ? -1.64f : -.43f;
        block(wood, door, 0, 3.9f, 1.2f, 2.3f, .17f);
        detail(Apartment::Door, {door, 0, 3.9f}, &Apartment::Trim::door);
        for (float x : {-.53f, .77f})
            block(iron, x, 0, 3.7f, .1f, 2.4f, .45f);
        block(iron, -.53f, 2.3f, 3.7f, 1.4f, .1f, .45f);
    }
    if (!household.solo())
        return;
    detail(Apartment::Skyline, {}, &Apartment::Trim::skyline);
    // Ground the cutaway on a paved forecourt with a kerb beyond the gate.
    block(iron, -15, -3.65f, -8, 30, .26f, 30);
    block(plaster, -15, -3.39f, -8, 30, .36f, 25);
    block(jade, -6.13f, -3.06f, -4, 12.26f, 2.9f, 8);
    block(iron, -.95f, -3.05f, 4, 4.2f, 2.86f, 4);
    block(iron, 1.05f, -3.06f, 8, .15f, 3.06f, 2);
    block(iron, 1.2f, -3.1f, 8, 2.05f, .1f, 2);
    for (int i = -7; i <= 7; ++i)
    {
        block(iron, 2.f * i, -3.04f, 15.2f, .025f, .02f, 1.8f);
        block(i % 2 ? plaster : iron, 2.f * i, -3.25f, 17, 2, .22f, .23f);
        block(plaster, 2.f * i, -3.39f, 19, 1, .02f, .1f);
    }
    block(plaster, -.95f, -.18f, 3.9f, 4.2f, .18f, 4.1f);
    block(jade, -.95f, -3.18f, 13, 4.2f, .18f, 2.2f);
    block(plaster, 1.2f, -3.18f, 10, 2.05f, .18f, 3);
    for (int i = 0; i < Stairs::Count; ++i)
    {
        float z = Stairs::edge(i), y = Stairs::height(i);
        block(plaster, -.95f, y - .18f, z, 2, .18f, Stairs::Depth);
        block(jade, -.95f, y, z, 2, .012f, .04f);
        for (float x : {-.86f, 1.f})
            block(iron, x, y, z, .05f, 1.08f, .05f);
    }
    for (float x : {-.86f, 1.f})
    {
        auto& rail = block(brass, x, .88f, 8, .065f, .06f, 5);
        rail.Y = {0, .06f, .036f};
        rail.Z = {0, -3, 5};
    }
    // Open-sided lift with opposite exits on the two landings.
    block(iron, 1.2f, h.lift - .16f, 8, 2.05f, .16f, 2);
    detail(Apartment::Lift, {0, h.lift, 0}, &Apartment::Trim::lift);
    for (float x : {1.2f, 3.15f})
    {
        for (float z : {8.f, 9.9f})
            block(iron, x, -3, z, .1f, 5.4f, .1f);
        block(jade, x, h.lift, 8, .1f, 1.1f, 2);
    }
    for (float x : {-.99f, 3.25f})
    {
        block(plaster, x, -3.3f, 4, .1f, 3.85f, 11);
        block(jade, x, .55f, 4, .1f, .08f, 11);
    }
    // Cut away the street-facing wall when looking back into the lobby.
    if (shoulder || camera.Position.Z < 15)
    {
        block(plaster, -1, -3, 15, .1f, 2.35f, .16f);
        block(plaster, 1, -3, 15, 2.3f, 2.35f, .16f);
        float gate = h.gate ? 1.1f : -.9f;
        for (int i = 0; i <= 12; ++i)
            block(iron, gate + i * .15f, -3, 14.89f, .055f, 2.1f, .08f);
        detail(Apartment::Gate, {gate, -3, 14.89f}, &Apartment::Trim::gate);
        for (float y : {-2.9f, -1.95f, -1.f})
            block(jade, gate, y, 14.86f, 1.9f, .1f, .13f);
    }
    lights.push_back({{0, 2, 6}, 5});
    lights.push_back({{1, -.6f, 13}, 5});
    lights.push_back({{-.65f, .55f, (Stairs::Top + Stairs::Bottom) * .5f}, 4.4f, Fixture::Stair});
}

void Scene::drawWorld()
{
    actions.prompt = {};
    if (!avatar.onFoot() || menus.panel == Panel::Wardrobe)
    {
        counterView = 0;
        shoulderTuck = 0;
    }
    if (avatar.inside || avatar.room || menus.panel == Panel::Wardrobe)
        travelBlend = {};
    runoff.clear();
    if (avatar.inside || avatar.room || avatar.zoom >= 10 || menus.panel == Panel::Wardrobe ||
        (sim.weather.wetness <= 0 && sim.weather.puddles <= 0))
        splashes.clear();
    for (auto& splash : splashes)
        splash.age += frameDt / Monsoon::Splash::Life;
    std::erase_if(splashes, [](const auto& splash) { return splash.age >= 1; });
    draws.clear();
    lights.clear();
    release.clear();
    if (menus.panel == Panel::Wardrobe)
    {
        draw(24, {});
        if (menus.setup.step != CharacterSetup::Address)
            actor({Role::Preview, household.selected}, household.selected, {-.55f, 0, -1.6f}, 0, 1, Clip::Idle);
        view({-.05f, .92f, -1.6f}, 0, 4, 1.12f, false);
        lights = {{{-1, 2, -3}, 4}};
    }
    else if (avatar.room)
        drawRoom();
    else if (avatar.inside)
        apartment();
    else
        street();
    if ((avatar.room || avatar.onFoot()) && menus.panel != Panel::Wardrobe)
        frameSpeaker();
    else
        conversationAngles = {};
    if (auto prompt = actions.game.homePrompt(); prompt.kind != Target::None)
        actions.prompt = prompt;
    else if (household.solo() && avatar.onFoot() && menus.panel == Panel::None &&
             (actions.prompt.kind == Target::None || actions.prompt.kind == Target::Walker))
    {
        int club = menus.nearestClub();
        if (club >= 0 && (city.places[club].spawn - avatar.center).length() <= Match::Radius)
            actions.prompt = {Target::Club, club, -1, city.places[club].spawn, 0, city.places[club].name + " sports club"};
    }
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
            city.meshes.erase(block.road);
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
