#include "Life.h"
#include "RoomLayout.h"

namespace Dhaka
{
using RoomLayout::islandX;
using RoomLayout::islandZ;
namespace
{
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

bool waitingRoom(Layout layout)
{
    return layout == Layout::Bank || layout == Layout::Travel || layout == Layout::Lobby || layout == Layout::Salon;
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

    void round(float x, float y, float z, float base, float top, float height, int colour, int finish = 255,
               int n = 12)
    {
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

    void island(float x, Layout layout, int accent)
    {
        float z = islandZ;
        if (layout == Layout::Tea || layout == Layout::Restaurant || waitingRoom(layout))
            return;
        box(x, .43f, z, 1.32f, .86f, 2.62f, wood);
        box(x, .9f, z, 1.39f, .09f, 2.7f, honey);
        for (int k = -1; k <= 1; ++k)
        {
            float pos = z + k * .83f;
            if (layout == Layout::Flowers)
                continue;
            if (layout == Layout::Jewellery)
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
            else if (k != 0)
                box(x, .98f, pos, 1.16f, .11f, .78f, dark);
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
        if (!cafe)
            for (int i = 0; i < 3; i++)
                box(-1.74f, 1.06f + .07f * i, 1.67f, .62f, .065f, .41f, goods[i]);
    }
};
} // namespace

const Store& Interactions::venue() const
{
    return game.city.shopAt(game.avatar.room.site, game.avatar.room.sign);
}

void Interactions::enterBuilding()
{
    game.avatar.velocity = {};
    game.avatar.room = {prompt.id, prompt.sign};
    game.avatar.indoorArm = game.avatar.armLength = 100;
    auto& plan = game.population.dinner;
    if (plan.at(prompt.id, prompt.sign) && plan.player < 0)
        plan.player = game.sim.clock;
    game.avatar.heading = game.avatar.gestureUntil = 0;
    game.menus.open(Panel::None);
    game.notices.news = "Walk up to the counter";
    if (auto it = game.shops.customers.find({game.household.selected, game.avatar.room.site, game.avatar.room.sign});
        it != game.shops.customers.end())
        game.notices.news = game.city.keeper(game.avatar.room.site, game.avatar.room.sign) +
                            (it->second.invited(game.sim.clock)          ? "   “Join me for tea today!”"
                             : it->second.regular(game.sim.clock / 1440) ? "   “Your usual order?”"
                                                                         : "   “Welcome back!”");
    game.notices.sound("chime");
}

void Interactions::exitBuilding()
{
    game.avatar.room = {};
    game.avatar.velocity = {};
    game.avatar.heading = game.avatar.yaw;
    game.avatar.gestureUntil = 0;
    game.menus.open(Panel::None);
    game.notices.news = "Back on the street";
}

void Scene::drawRoom()
{
    using namespace RoomLayout;
    auto& shop = actions.venue();
    Layout layout = layoutOf(shop);
    int id = 910 + int(layout);
    if (!city.meshes.count(id))
        Fittings{city.meshes[id]}.build(layout);
    draw(id, {});
    const bool cafe = layout == Layout::Tea || layout == Layout::Restaurant;
    // The pot and leaves have distinct textures but share a floor pivot.
    for (float side : {-1.f, 1.f})
    {
        for (float z : {-3.28f, 1.92f})
        {
            float yaw = side * (z > 0 ? 35 : 145);
            for (int part : {Planter, Foliage})
                draw(part, {side * 4.23f, 0, z}, yaw, {1.15f, 1.15f, 1.15f});
        }
        float x = side * islandX;
        if (cafe)
            draw(TeaTable, {x, 0, islandZ});
        if (waitingRoom(layout))
        {
            // Face the central aisle within the existing collision footprint.
            float yaw = 90 * side;
            if (layout == Layout::Lobby)
                draw(Sofa, {x, 0, islandZ}, yaw, {.94f, .94f, .94f});
            else if (layout == Layout::Travel)
                draw(Bench, {x, 0, islandZ}, yaw);
            else
                draw(Settee, {x, 0, islandZ}, yaw, {1.28f, 1.22f, 1.22f});
        }
        if (layout == Layout::Flowers)
            for (int k = -1; k <= 1; ++k)
            {
                float z = islandZ + k * .83f;
                draw(Succulent, {x - side * .26f, .945f, z}, k * 115, {2.4f, 2.4f, 2.4f});
                draw(k == 0 ? BrassVase : CeramicVase, {x + side * .25f, .945f, z}, k * 54, {1.4f, 1.4f, 1.4f});
            }
    }
    draw(Succulent, {2.68f, 1.02f, 1.67f}, 35, {1.9f, 1.9f, 1.9f});
    if (waitingRoom(layout) || layout == Layout::Jewellery)
        draw(layout == Layout::Jewellery ? BrassVase : CeramicVase, {-2.55f, 1.02f, 1.65f});
    // Match the clerk's hand height and the existing seated poses.
    constexpr V3 cupScale{1.75f, 1.75f, 1.75f};
    if (cafe)
    {
        for (float x : {-islandX, islandX})
            for (float side : {-1.f, 1.f})
            {
                draw(Chair, {x, 0, islandZ + side * seatOffset}, side > 0 ? 0 : 180, {1, 1.12f, 1});
                draw(Cup, {x - side * .19f, .83f, islandZ + side * .32f}, side * 72, cupScale);
            }
        for (int i = 0; i < 3; ++i)
            draw(Cup, {-1.8f + i * .38f, 1.02f, 1.52f}, 110, cupScale);
        draw(Jug, {-2.96f, 1.02f, 1.57f}, 18, {1.25f, 1.25f, 1.25f});
        draw(Teapot, {-2.39f, 1.02f, 1.62f}, 105, {2, 2, 2}).Texture = Cup;
    }
    else if (layout == Layout::Market)
        for (float x : {-islandX, islandX})
        {
            draw(Crate, {x, .945f, islandZ}, 90, {1.85f, 1.85f, 1.85f});
            // Stack the lemons inside the lattice. Vary orientation and size across each tray.
            auto fruit = [&](int id, float z, float y, int cols, int rows, float spacing, float size)
            {
                for (int i = 0; i < cols; ++i)
                    for (int j = 0; j < rows; ++j)
                    {
                        float angle = 137.5f * (i * rows + j) + y * 290 + x * 17;
                        float scale = size * (1 + .045f * std::sin(angle * Rad));
                        float px = x + (i - (cols - 1) * .5f) * spacing;
                        float pz = z + (j - (rows - 1) * .5f) * spacing;
                        draw(id, {px, y, pz}, angle, {scale, scale, scale});
                    }
            };
            fruit(Apple, islandZ - .83f, 1.035f, 6, 4, .18f, 1.78f);
            fruit(Lime, islandZ + .83f, 1.035f, 7, 5, .153f, 2.4f);
            for (int layer = 0; layer < 3; ++layer)
                fruit(Lemon, islandZ, .965f + layer * .181f, 4, 3, .155f, 2.05f);
        }
    lights = {{{-2.1f, 2.72f, 1.7f}, 5}, {{2.1f, 2.72f, 1.7f}, 5}, {{0, 2.8f, -1.8f}, 5}};
    V2 pos = avatar.room.pos;
    bool serving = std::abs(pos.X) < 2.7f && pos.Y < .22f;
    bool acting = !avatar.walking && seconds < avatar.gestureUntil;
    if (avatar.room.table)
        actor({Role::Player, household.selected}, household.selected, {avatar.room.table * islandX, 0, islandZ - seatOffset},
              180, 1, Clip::Sit);
    else
        actor({Role::Player, household.selected}, household.selected, at(pos),
              (acting ? avatar.gestureYaw : avatar.heading) + 180, 1,
              avatar.walking ? Clip::Walk
              : acting       ? avatar.gesture
                             : Clip::Idle);
    int patron = -1;
    if (sim.openNow())
    {
        int seed = city.sites[avatar.room.site].shopSeed();
        const ActorKey clerk{Role::Clerk, 0};
        V2 customer = pos - V2{0, -2.33f};
        bool handingOver = serving && acting && avatar.counterReach;
        float angle = serving ? std::clamp(std::remainder(customer.yaw() - 180, 360.f), -48.f, 48.f) : 0;
        actor(clerk, cafe ? FirstVendor + seed % 2 : 4 + seed % 12, {0, 0, 2.33f}, angle, 1,
              handingOver ? Clip::Order : serving ? Clip::StandTalk : Clip::Idle, -1,
              {serving ? customer : V2{}});
        auto& staff = animations.at(clerk);
        if (handingOver)
        {
            staff.reach = std::clamp(staff.elapsed * 2.6f, 0.f, 1.f) *
                          std::clamp((avatar.gestureUntil - seconds) * 3, 0.f, 1.f);
            staff.hand = {.13f, 1.14f, -.55f};
            staff.smile = .82f;
        }
        if (!shop.stock.empty())
        {
            // Keep the display where it was when a customer interrupted.
            constexpr int package = 922;
            if (!cafe && !city.meshes.count(package))
            {
                Fittings goods{city.meshes[package]};
                goods.box(0, .085f, 0, .18f, .17f, .14f, 0xb74927);
                goods.box(0, .09f, 0, .182f, .07f, .142f, 0xffd980);
                goods.box(0, .18f, 0, .19f, .02f, .15f, 0x31796b);
            }
            if (!serving)
                staff.sortingTime += animationDt;
            float t = std::fmod(staff.sortingTime, 8.f);
            auto smooth = [](float u)
            {
                u = std::clamp(u, 0.f, 1.f);
                return u * u * (3 - 2 * u);
            };
            float x = .08f + .31f * (smooth((t - .6f) / 1.1f) - smooth((t - 4.6f) / 1.1f));
            // Slide the item under the outstretched hand. Leave it on the
            // customer's side until the clerk resumes tidying the counter.
            V2 display{x, -1.9f};
            // Keep the fingers alongside the handle rather than over the tea.
            const float grip = cafe ? .135f : .045f;
            if (handingOver)
            {
                V2 f = forward(staff.yaw);
                V2 offer = V2{0, -2.33f} + f.side() * (staff.hand.X - grip) + f * (staff.hand.Z - .12f);
                staff.counterOffset = staff.counterOffset + (offer - display - staff.counterOffset) *
                                      (1 - std::exp(-18 * animationDt * staff.reach));
            }
            if (!serving)
            {
                float beat = std::fmod(t, 4.f);
                staff.reach = smooth(beat / .55f) * smooth((2.35f - beat) / .6f);
                staff.counterOffset = staff.counterOffset * std::exp(-7 * animationDt * staff.reach);
                staff.hand = {x + staff.counterOffset.X + grip, 1.14f, -.33f - staff.counterOffset.Y};
                staff.lean = .18f * staff.reach;
                staff.headPitch = -.39f * staff.reach;
                staff.headYaw = -std::atan2(x + staff.counterOffset.X, .48f) * staff.reach;
            }
            V3 position = at(display + staff.counterOffset, 1.02f);
            if (cafe)
                draw(Cup, position, 90, cupScale);
            else
                draw(package, position);
        }
        if (cafe)
        {
            patron = population.customer(avatar.room.site, avatar.room.sign);
            avatar.room.patron = population.dinner.at(avatar.room.site, avatar.room.sign) ? -1 : patron;
            if (patron >= 0)
                actor({Role::Customer, patron}, population.people[patron].design,
                      {-islandX, 0, islandZ + seatOffset}, 0, 1, Clip::Sit, patron);
            else if (!population.dinner.at(avatar.room.site, avatar.room.sign))
                actor({Role::Customer, 0}, 17 + seed % 8, {-islandX, 0, islandZ + seatOffset}, 0, 1, Clip::Sit);
        }
        else if (layout == Layout::Market || layout == Layout::Fabric || layout == Layout::Flowers)
            actor({Role::Customer, 0}, 19 + seed % 8, {islandX, 0, 2.63f}, 180, 1, Clip::Browse);
    }
    if (menus.panel == Panel::None)
    {
        if (std::abs(pos.X) < 1.28f && pos.Y > 2.72f)
            actions.prompt = {Target::Exit, avatar.room.site, avatar.room.sign, {0, 4}, 0, "Exit to street"};
        else if (serving && sim.openNow())
        {
            const auto& room = avatar.room;
            string title = household.parcel.at(room.site, room.sign) ? "Hand over parcel" :
                           household.solo() && shop.kind == "tea" ? "Tea counter and work" : "Talk to staff";
            actions.prompt = {Target::Store, room.site, room.sign, {0, -2.64f}, 0, title};
        }
        else if (sim.openNow() && !shop.stock.empty() && std::abs(pos.X) > 1.35f && pos.Y > .22f && pos.Y < 2.8f)
        {
            V2 display{pos.X < 0 ? -islandX : islandX, -islandZ};
            actions.prompt = {cafe ? Target::Table : Target::Store,    avatar.room.site, avatar.room.sign, display, 0,
                              cafe ? "Order at table" : "Browse goods"};
            if (cafe && pos.X < 0 && patron >= 0)
                actions.prompt.title = "Order or talk to " + population.people[patron].name;
        }
    }
    float follow = std::clamp(1.f - (avatar.room.zoom - 1.7f) * .42f, .26f, 1.f);
    if (household.solo() && avatar.shoulder && !avatar.room.table)
        interiorCamera(id, at(pos), avatar.room.angle, avatar.room.zoom * .75f);
    else
        view(at(pos * follow, 1.04f), avatar.room.angle, 26, avatar.room.zoom, false);
}
} // namespace Dhaka
