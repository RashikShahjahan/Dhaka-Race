#include "Life.h"

namespace Dhaka
{
namespace
{
// Interior coordinates are metres. The entrance is at -Z, the shopkeeper at +Z.
// The two display islands leave a clear central aisle aligned with the doorway.
constexpr float counterFront = 1.25f, islandX = 3.12f, islandZ = -.95f;
enum class Layout
{
    Tea,
    Restaurant,
    Market,
    Flowers,
    Fabric,
    Jewellery,
    Salon,
    Bank,
    Travel,
    Mill,
    Lobby
};

Layout layoutOf(const Store& shop)
{
    if (shop.kind == "home")
        return Layout::Lobby;
    if (shop.kind == "tea")
        return Layout::Tea;
    if (shop.kind == "hotel")
        return Layout::Restaurant;
    if (shop.kind == "work")
        return Layout::Mill;
    if (shop.kind == "salon")
        return Layout::Salon;
    if (shop.kind == "transit")
        return Layout::Travel;
    if (shop.kind == "bank")
        return Layout::Bank;
    if (shop.name == "PHULBAGAN")
        return Layout::Flowers;
    if (shop.name == "PADMA TEXTILES")
        return Layout::Fabric;
    if (shop.name == "SONAR BANGLA JEWELLERS")
        return Layout::Jewellery;
    return Layout::Market;
}

// Batch each fitted room into one immutable, vertex-painted mesh. Stage owns
// its buffers after first use, so a city of shops only costs one mesh per layout.
struct Fittings
{
    Mesh& m;
    void quad(V3 a, V3 b, V3 c, V3 d, V3 normal, int colour, int finish = 255)
    {
        int start = int(m.verts.size());
        m.verts.insert(m.verts.end(), {a, b, c, d});
        m.colors.insert(m.colors.end(), 4, rgb(colour, finish));
        m.normals.insert(m.normals.end(), 4, normal);
        m.uv.insert(m.uv.end(), {{0, 0}, {1, 0}, {1, 1}, {0, 1}});
        m.tris.insert(m.tris.end(), {start, start + 1, start + 2, start, start + 2, start + 3});
    }

    void box(float x, float y, float z, float w, float h, float depth, int colour, int finish = 255)
    {
        V3 centre{x, y, z}, u{w / 2, 0, 0}, v{0, h / 2, 0}, t{0, 0, depth / 2};
        auto face = [&](V3 p, V3 a, V3 b, V3 n)
        { quad(p - a - b, p + a - b, p + a + b, p - a + b, n, colour, finish); };
        for (float side : {-1.f, 1.f})
        {
            face(centre + u * side, t, v, {side, 0, 0});
            face(centre + v * side, u, t, {0, side, 0});
            face(centre + t * side, u, v, {0, 0, side});
        }
    }

    void round(float x, float y, float z, float base, float top, float height, int colour, int finish = 255)
    {
        constexpr int n = 12;
        V3 a{x, y, z}, b{x, y + height, z};
        for (int i = 0; i < n; ++i)
        {
            V3 r = at(forward(i * 360.f / n)), s = at(forward((i + 1) * 360.f / n));
            quad(a + r * base, a + s * base, b + s * top, b + r * top, at(forward((i + .5f) * 360.f / n)), colour,
                 finish);
            if (i % 2 == 0)
            {
                V3 next = at(forward((i + 2) * 360.f / n));
                quad(b, b + r * top, b + s * top, b + next * top, {0, 1, 0}, colour, finish);
                quad(a, a + r * base, a + s * base, a + next * base, {0, -1, 0}, colour, finish);
            }
        }
    }

    static constexpr int wood = 0x874931, dark = 0x492f2b, honey = 0xd68f50, cream = 0xffe9be, brass = 0xf7b643;
    static constexpr int goods[] = {0xd84937, 0xf8bb41, 0x247975, 0x89af66, 0xefe1bb, 0x434979, 0xcd6a7e};

    void plant(float x, float y, float z, bool flowers = false)
    {
        round(x, y, z, .17f, .23f, .34f, 0xba5936);
        round(x, y + .31f, z, .25f, .25f, .07f, 0xec8651);
        for (int i = 0; i < 9; ++i)
        {
            V3 r = at(forward(i * 40.f));
            float h = .46f + .16f * (i % 3);
            V3 base{x, y + .36f, z}, tip = base + r * .36f + V3{0, h, 0};
            V3 mid = base + r * .28f + V3{0, h * .8f, 0}, side = at(forward(i * 40.f + 90)) * .13f;
            quad(base, mid - side, tip, mid + side, {0, 1, 0}, i % 2 ? 0x61a55c : 0x278263);
            if (flowers)
                round(tip.X, tip.Y, tip.Z, .06f, .105f, .115f, goods[i % 2]);
        }
    }

    void cup(float x, float y, float z)
    {
        round(x, y, z, .14f, .15f, .024f, cream);
        round(x, y + .024f, z, .062f, .095f, .145f, 0xfffcdf);
        round(x, y + .169f, z, .082f, .082f, .004f, 0x874224);
        box(x + .095f, y + .105f, z, .08f, .068f, .031f, cream);
    }

    void rack(float x, Layout layout)
    {
        box(x, 1.54f, 3.8f, 2.65f, 2.94f, .32f, dark);
        for (float sign : {-1.f, 1.f})
            box(x + sign * 1.3f, 1.54f, 3.56f, .095f, 3, .56f, wood);
        if (layout == Layout::Salon)
        {
            // Vanity mirror with a strip of bulbs on each side.
            box(x, 1.97f, 3.48f, 2.22f, 1.83f, .15f, brass);
            box(x, 1.97f, 3.36f, 1.82f, 1.65f, .12f, 0x97cad0, 201);
            for (int i = 0; i < 6; i++)
                for (float side : {-1.f, 1.f})
                    box(x + side * 1.01f, 1.27f + i * .28f, 3.35f, .13f, .14f, .08f, 0xffe5ac, 0);
            box(x, .84f, 3.5f, 2.65f, .16f, .78f, honey);
            for (int i = -2; i <= 2; i++)
            {
                round(x + i * .32f, .92f, 3.28f, .095f, .087f, .23f, goods[i + 2]);
                round(x + i * .32f, 1.15f, 3.28f, .047f, .045f, .07f, cream);
            }
            return;
        }
        if (layout == Layout::Bank || layout == Layout::Lobby)
        {
            for (int i = -2; i <= 2; ++i)
                for (int j = 0; j < 6; ++j)
                {
                    float px = x + i * .48f, y = .41f + j * .43f;
                    box(px, y, 3.55f, .45f, .4f, .24f, layout == Layout::Bank ? 0x657888 : wood);
                    box(px, y + .07f, 3.42f, .18f, .056f, .045f, cream);
                    box(px, y - .05f, 3.4f, .08f, .08f, .07f, brass, 75);
                }
            return;
        }
        if (layout == Layout::Travel)
        {
            box(x, 1.86f, 3.48f, 2.38f, 1.93f, .12f, cream);
            for (int i = 0; i < 4; i++)
            {
                float y = 1.31f + .34f * i;
                box(x, y, 3.39f, 1.95f, .052f, .05f, goods[i]);
                for (int j = -2; j <= 2; ++j)
                    box(x + .44f * j, y, 3.34f, .12f, .12f, .05f, dark);
            }
            return;
        }
        for (int j = 0; j < 5; ++j)
        {
            float y = .42f + j * .51f;
            box(x, y, 3.51f, 2.6f, .075f, .55f, honey);
            for (int i = 0; i < 6; ++i)
            {
                float px = x - 1.03f + i * .41f, ph = .2f + .045f * ((i * 7 + j * 5) % 4);
                int col = goods[(i / 2 + j * 2) % 7];
                if (layout == Layout::Tea || layout == Layout::Restaurant)
                {
                    round(px, y + .04f, 3.48f, .145f, .145f, ph, col);
                    round(px, y + .04f + ph, 3.48f, .15f, .15f, .04f, brass);
                    box(px, y + .04f + ph * .5f, 3.334f, .152f, .1f, .02f, cream);
                }
                else if (layout == Layout::Fabric)
                {
                    for (int k = 0; k < 3; k++)
                        box(px, y + .1f + k * .12f, 3.46f, .39f, .11f, .4f, goods[(i + j + k) % 7]);
                }
                else
                {
                    if (layout == Layout::Mill)
                        col = honey;
                    box(px, y + .04f + ph / 2, 3.45f, .34f, ph, .34f, col);
                    box(px, y + .08f + ph / 2, 3.27f, .25f, .065f, .022f, cream);
                }
            }
        }
    }

    void table(float x, float z, int accent)
    {
        round(x, .02f, z, .38f, .29f, .09f, dark);
        round(x, .1f, z, .095f, .08f, .64f, dark);
        round(x, .74f, z, .66f, .66f, .09f, honey);
        cup(x + .24f, .83f, z - .22f);
        cup(x - .24f, .83f, z + .22f);
        for (float direction : {-1.f, 1.f})
        {
            float seat = z + direction * 1.01f;
            for (float dx : {-.21f, .21f})
                for (float dz : {-.18f, .18f})
                    box(x + dx, .22f, seat + dz, .065f, .44f, .065f, wood);
            box(x, .46f, seat, .56f, .095f, .54f, accent);
            box(x, .77f, seat + .25f * direction, .56f, .61f, .07f, wood);
            box(x, .86f, seat + .25f * direction, .45f, .28f, .08f, honey);
        }
    }

    void island(float x, Layout layout, int accent)
    {
        float z = islandZ;
        if (layout == Layout::Tea || layout == Layout::Restaurant)
        {
            table(x, z, accent);
            return;
        }
        if (layout == Layout::Bank || layout == Layout::Travel || layout == Layout::Lobby ||
            layout == Layout::Salon)
        {
            float side = x < 0 ? -1 : 1;
            box(x, .25f, z, 1.04f, .42f, 2.43f, dark);
            box(x + side * .46f, .68f, z, .22f, .91f, 2.5f, accent);
            for (int i = -1; i <= 1; i++)
            {
                box(x, .48f, z + i * .79f, .91f, .16f, .76f, accent);
                box(x + side * .33f, .82f, z + i * .79f, .18f, .55f, .76f, accent);
            }
            for (float end : {-1.f, 1.f})
                box(x, .49f, z + end * 1.24f, 1.05f, .67f, .16f, wood);
            return;
        }
        box(x, .43f, z, 1.32f, .86f, 2.62f, wood);
        box(x, .9f, z, 1.39f, .09f, 2.7f, honey);
        for (int k = -1; k <= 1; ++k)
        {
            float pos = z + k * .83f;
            if (layout == Layout::Flowers)
                plant(x, .95f, pos, true);
            else if (layout == Layout::Jewellery)
            {
                box(x, .98f, pos, 1.18f, .08f, .78f, accent);
                for (int i = -1; i <= 1; i++)
                {
                    round(x + i * .36f, 1.02f, pos, .16f, .15f, .04f, brass);
                    round(x + i * .36f, 1.06f, pos, .118f, .118f, .01f, accent);
                }
            }
            else if (layout == Layout::Fabric || layout == Layout::Mill)
            {
                for (int i = 0; i < 4; i++)
                {
                    box(x, 1.03f + i * .17f, pos, 1.1f, .16f, .72f,
                        layout == Layout::Mill ? honey : goods[i + k + 1]);
                    box(x + .24f, 1.03f + i * .17f, pos, .065f, .165f, .73f, cream);
                }
            }
            else
            {
                box(x, .98f, pos, 1.16f, .11f, .78f, dark);
                for (int i = -2; i <= 2; i++)
                    for (int j = -1; j <= 1; j++)
                    {
                        float px = x + i * .21f, pz = pos + j * .23f;
                        round(px, 1.02f, pz, .075f, .105f, .12f, goods[k + 1]);
                        round(px, 1.14f, pz, .105f, .055f, .065f, goods[k + 1]);
                    }
            }
        }
    }

    void build(Layout layout)
    {
        const bool cafe = layout == Layout::Tea || layout == Layout::Restaurant;
        const int accent = layout == Layout::Tea          ? 0x13665c
                           : layout == Layout::Market     ? 0x9e4632
                           : layout == Layout::Mill       ? 0x535f69
                           : layout == Layout::Fabric     ? 0x932852
                           : layout == Layout::Salon      ? 0x995670
                           : layout == Layout::Restaurant ? 0xa74125
                                                          : 0x244c62;
        // A tiled apron, painted plaster above wooden wall panelling, and a woven entrance mat.
        box(0, -.24f, 0, 100, .18f, 100, 0x223638);
        box(0, -.09f, 0, 10.2f, .16f, 8.2f, 0x885334);
        for (int i = -10; i < 10; i++)
            for (int j = -8; j < 8; j++)
                box(.25f + .5f * i, -.015f, .25f + .5f * j, .493f, .03f, .493f, (i + j) % 2 ? 0xe5c698 : 0xf1dbb0);
        box(0, 1.94f, 4.04f, 10.2f, 3.9f, .15f, cream);
        box(0, 1.81f, 3.9f, 4.25f, 3.7f, .15f, accent);
        for (float s : {-1.f, 1.f})
        {
            box(s * 5, 1.91f, 0, .15f, 3.84f, 8, cream);
            box(s * 4.9f, .57f, 0, .1f, 1.14f, 8, accent);
            for (int i = 0; i < 20; i++)
                box(s * 4.84f, .56f, i * .4f - 3.8f, .05f, 1.1f, .042f, wood);
            box(s * 4.84f, 1.16f, 0, .18f, .09f, 8, honey);
            box(s * 4.84f, 3.59f, 0, .18f, .12f, 8, wood);
            for (int i = -1; i <= 1; i++)
            {
                float z = i * 2.42f;
                box(s * 4.87f, 2.29f, z, .14f, 1.91f, 1.98f, wood);
                box(s * 4.78f, 2.29f, z, .06f, 1.68f, 1.76f, 0x9ac8cf, 0);
                for (int j = -1; j <= 1; j++)
                    box(s * 4.73f, 2.29f, z + j * .44f, .04f, 1.78f, .04f, dark);
                box(s * 4.73f, 2.4f, z, .05f, .06f, 1.79f, dark);
                box(s * 4.73f, 1.38f, z, .33f, .12f, 2.04f, honey);
            }
            box(s * 3.1f, .18f, -3.98f, 3.8f, .36f, .15f, accent);
            rack(s * 3.45f, layout);
            plant(s * 4.27f, .01f, -3.28f);
            plant(s * 4.21f, .01f, 1.92f, true);
            island(s * islandX, layout, accent);
            // Brass pendant shades with glowing diffusers.
            for (float z : {1.84f, -.85f})
            {
                float x = s * (z > 0 ? 2.18f : 3.06f);
                round(x, 3.04f, z, .016f, .016f, .8f, dark);
                round(x, 2.82f, z, .32f, .084f, .29f, brass);
                round(x, 2.77f, z, .26f, .28f, .06f, 0xffdf9c, 0);
            }
        }
        box(0, .007f, -3.36f, 2.23f, .013f, 1.2f, accent, 120);
        for (float z : {-3.85f, -2.87f})
            box(0, .016f, z, 2.17f, .006f, .05f, brass);
        box(0, 3.66f, 3.78f, 10, .17f, .19f, wood);
        box(0, 2.64f, 3.72f, 3.75f, 1.16f, .16f, brass);
        box(0, 2.64f, 3.61f, 3.63f, 1.04f, .08f, dark);
        quad({-1.68f, 2.22f, 3.56f}, {1.68f, 2.22f, 3.56f}, {1.68f, 3.06f, 3.56f}, {-1.68f, 3.06f, 3.56f},
             {0, 0, -1}, cream, cafe ? 11 : 16);
        // Long counter, fluted front, shelf and point of sale.
        box(0, .475f, 1.66f, 6.44f, .94f, .76f, accent);
        for (int j = -19; j <= 19; j++)
            box(j * .16f, .495f, 1.265f, .049f, .84f, .064f, wood);
        box(0, .12f, 1.23f, 6.45f, .1f, .08f, honey);
        box(0, .97f, 1.66f, 6.63f, .1f, .88f, honey);
        box(0, .88f, 1.22f, 6.56f, .044f, .043f, brass);
        box(1.24f, 1.08f, 1.63f, .58f, .12f, .41f, dark);
        box(1.24f, 1.3f, 1.62f, .47f, .34f, .09f, 0x192c31);
        box(1.24f, 1.3f, 1.56f, .39f, .25f, .04f, 0x7ad3b5, 0);
        if (cafe)
        {
            for (int i = 0; i < 3; i++)
                cup(-1.8f + i * .38f, 1.02f, 1.52f);
            round(-2.5f, 1.02f, 1.62f, .23f, .24f, .52f, brass, 75);
            round(-2.5f, 1.54f, 1.62f, .24f, .08f, .1f, brass);
            round(-2.5f, 1.64f, 1.62f, .04f, .04f, .065f, dark);
        }
        else
            for (int i = 0; i < 3; i++)
                box(-1.74f, 1.06f + .07f * i, 1.67f, .62f, .065f, .41f, goods[i]);
        plant(2.68f, 1.02f, 1.67f, true);
    }
};
} // namespace

int Game::remainingStock(const Prompt& target, int item) const
{
    auto it = sold.find({target.id, target.sign, item});
    const auto& category = catalog[item].category;
    int capacity = category == "apparel" || category == "gifts" || category == "flowers" ? 2 : 5;
    return std::max(0, capacity - (it == sold.end() ? 0 : it->second));
}

void Game::enterBuilding()
{
    velocity = {};
    room = {prompt.id, prompt.sign};
    heading = gestureUntil = 0;
    open(Panel::None);
    news = "Walk up to the counter";
    if (auto it = customers.find({selected, room.site, room.sign}); it != customers.end())
        news = keeper(room.site, room.sign) + (it->second.invited(clock) ? "   “Join me for tea today!”"
                                               : it->second.regular(clock / 1440) ? "   “Your usual order?”"
                                               : "   “Welcome back!”");
    sound("chime");
}

void Game::exitBuilding()
{
    room = {};
    velocity = {};
    heading = yaw;
    gestureUntil = 0;
    open(Panel::None);
    news = "Back on the street";
}

void Game::walkRoom(const Request& input)
{
    float dt = std::clamp(input.Dt, 0.f, .1f);
    room.angle = std::clamp(room.angle + input.Turn * 80 * dt, -22.f, 22.f);
    V2 direction = forward(room.angle);
    V2 motion = direction * input.Vertical + direction.side() * input.Horizontal;
    V2 step = footStep(motion, input);
    if (step.length() < .00001f)
        return;
    room.table = 0;
    V2 before = room.pos;

    auto clear = [](V2 pos)
    {
        float x = std::abs(pos.X);
        if (x > 4.46f || pos.Y < -counterFront + .32f || pos.Y > 3.68f)
            return false;
        if (std::abs(x - islandX) < 1.02f && std::abs(pos.Y + islandZ) < 1.7f)
            return false;
        return x < 3.77f || pos.Y < 2.75f;
    };
    if (clear({room.pos.X + step.X, room.pos.Y}))
        room.pos.X += step.X;
    if (clear({room.pos.X, room.pos.Y + step.Y}))
        room.pos.Y += step.Y;
    walking = (room.pos - before).length() > .0001f;
    if (!walking)
        velocity = {};
    else
    {
        gestureUntil = 0;
        heading = (room.pos - before).yaw();
    }
}

void Game::drawRoom()
{
    auto& shop = venue();
    Layout layout = layoutOf(shop);
    int id = 910 + int(layout);
    if (!meshes.count(id))
        Fittings{meshes[id]}.build(layout);
    draw(id, {});
    lights = {{{-2.1f, 2.72f, 1.7f}, 5}, {{2.1f, 2.72f, 1.7f}, 5}, {{0, 2.8f, -1.8f}, 5}};
    V2 pos = room.pos;
    bool serving = std::abs(pos.X) < 2.7f && pos.Y < .22f;
    bool acting = !walking && seconds < gestureUntil;
    if (room.table)
        actor({Role::Player, selected}, selected, {room.table * islandX, 0, islandZ - 1.01f}, 180, 1, Clip::Sit);
    else
        actor({Role::Player, selected}, selected, at(pos), (acting ? gestureYaw : heading) + 180, 1,
              walking  ? Clip::Walk
              : acting ? gesture
                       : Clip::Idle);
    if (openNow())
    {
        int seed = sites[room.site].shopSeed();
        actor({Role::Clerk, 0}, 4 + seed % 12, {0, 0, 2.64f}, 0, 1, serving ? Clip::StandTalk : Clip::Idle);
        if (layout == Layout::Tea || layout == Layout::Restaurant)
            actor({Role::Customer, 0}, 17 + seed % 8, {-islandX, 0, islandZ + 1.01f}, 0, 1, Clip::Sit);
        else if (layout == Layout::Market || layout == Layout::Fabric || layout == Layout::Flowers)
            actor({Role::Customer, 0}, 19 + seed % 8, {islandX, 0, 2.63f}, 180, 1, Clip::Browse);
    }
    if (panel == Panel::None)
    {
        if (std::abs(pos.X) < 1.28f && pos.Y > 2.72f)
            prompt = {Target::Exit, room.site, room.sign, {0, 4}, 0, "Exit to street"};
        else if (serving && openNow())
            prompt = {Target::Store, room.site, room.sign, {0, -2.64f}, 0, "Talk to staff"};
        else if (openNow() && !shop.stock.empty() && std::abs(pos.X) > 1.35f && pos.Y > .22f && pos.Y < 2.8f)
        {
            bool cafe = layout == Layout::Tea || layout == Layout::Restaurant;
            V2 display{pos.X < 0 ? -islandX : islandX, -islandZ};
            prompt = {cafe ? Target::Table : Target::Store, room.site, room.sign, display, 0, cafe ? "Order at table" : "Browse goods"};
        }
    }
    float follow = std::clamp(1.f - (room.zoom - 1.7f) * .42f, .26f, 1.f);
    view(at(pos * follow, 1.04f), room.angle, 26, room.zoom, false);
}
} // namespace Dhaka
