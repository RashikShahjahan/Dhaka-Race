#include "Life.h"
#include "RoomLayout.h"
#include "InteriorKit.h"
#include "Palette.h"
#include "Food.h"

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
constexpr V2 pendants[] = {{2.18f, 1.84f}, {3.06f, -.85f}};

struct Fittings : InteriorKit
{
    using InteriorKit::InteriorKit;
    static constexpr int wood = Palette::Chai, dark = 0x5a382f, honey = 0xe6a563;
    static constexpr int cream = Palette::Cream, brass = Palette::Mango;
    static constexpr int goods[] = {Palette::Hibiscus, Palette::Mango, Palette::Peacock, Palette::Jade,
                                    Palette::Butter, Palette::Indigo, Palette::Rose};

    // Five painted petals echo the blossom on the rickshaw and tea table.
    void flower(float x, float y, float z, float radius, int colour)
    {
        for (int i = 0; i < 5; ++i)
        {
            V2 dir = forward(180 + i * 72.f);
            auto point = [&](float t, float w)
            {
                V2 p = (dir * t + dir.side() * w) * radius;
                return V3{x + p.X, y + p.Y, z};
            };
            quad(point(.08f, 0), point(.67f, .3f), point(1, 0), point(.67f, -.3f), {0, 0, -1}, colour);
        }
        tube({x, y, z}, {x, y, z - .004f}, radius * .25f, brass, 245, 8);
    }

    void rack(float x, Layout layout)
    {
        roundbox(x, 1.54f, 3.8f, 2.65f, 2.94f, .32f, .14f, dark);
        roundbox(x, 3.04f, 3.57f, 2.81f, .14f, .74f, .065f, honey);
        for (float sign : {-1.f, 1.f})
            roundbox(x + sign * 1.3f, 1.54f, 3.56f, .095f, 3, .56f, .04f, wood);
        if (layout == Layout::Salon)
        {
            // Vanity mirror with a strip of bulbs on each side.
            roundbox(x, 1.97f, 3.48f, 2.22f, 1.83f, .15f, .073f, brass, 75);
            roundbox(x, 1.97f, 3.36f, 1.82f, 1.65f, .12f, .055f, Palette::Sky, 201);
            for (int i = 0; i < 6; i++)
                for (float side : {-1.f, 1.f})
                    oval({x + side * 1.01f, 1.27f + i * .28f, 3.39f}, {.07f, .07f, .07f}, Palette::Butter, 0, 8);
            roundbox(x, .84f, 3.5f, 2.65f, .16f, .78f, .06f, honey);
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
                    roundbox(px, y, 3.55f, .45f, .4f, .24f, .036f,
                             layout == Layout::Bank ? Palette::River : wood, 255, 1);
                    box(px, y + .07f, 3.42f, .18f, .056f, .045f, cream);
                    tube({px, y - .05f, 3.43f}, {px, y - .05f, 3.36f}, .044f, brass, 75, 8);
                }
            return;
        }
        if (layout == Layout::Travel)
        {
            roundbox(x, 1.86f, 3.48f, 2.38f, 1.93f, .12f, .058f, cream);
            for (int i = 0; i < 4; i++)
            {
                float y = 1.31f + .34f * i;
                box(x, y, 3.39f, 1.95f, .052f, .05f, goods[i]);
                for (int j = -2; j <= 2; ++j)
                    tube({x + .44f * j, y, 3.4f}, {x + .44f * j, y, 3.34f}, .069f, Palette::Ink);
            }
            return;
        }
        for (int j = 0; j < 5; ++j)
        {
            float y = .42f + j * .51f;
            roundbox(x, y, 3.51f, 2.6f, .075f, .55f, .036f, honey);
            for (int i = 0; i < 6; ++i)
            {
                float px = x - 1.03f + i * .41f, ph = .2f + .045f * ((i * 7 + j * 5) % 4);
                int col = goods[(i / 2 + j * 2) % 7];
                if (layout == Layout::Tea || layout == Layout::Restaurant)
                {
                    round(px, y + .04f, 3.48f, .125f, .147f, ph, col, 245, 10);
                    round(px, y + .04f + ph, 3.48f, .152f, .126f, .04f, brass, 75, 10);
                    round(px, y + .08f + ph, 3.48f, .036f, .036f, .035f, wood, 255, 8);
                    box(px, y + .04f + ph * .5f, 3.334f, .152f, .1f, .02f, cream);
                }
                else if (layout == Layout::Fabric)
                {
                    for (int k = 0; k < 3; k++)
                        roundbox(px, y + .1f + k * .12f, 3.46f, .39f, .11f, .4f, .041f,
                                 goods[(i + j + k) % 7], 255, 1);
                }
                else
                {
                    if (layout == Layout::Mill)
                        col = honey;
                    roundbox(px, y + .04f + ph / 2, 3.45f, .34f, ph, .34f, .038f, col, 255, 1);
                    box(px, y + .08f + ph / 2, 3.27f, .25f, .065f, .022f, cream);
                }
            }
        }
    }

    void bouquet(V3 lip, bool roses)
    {
        // The stems meet inside the narrow neck, above the glass display.
        for (int i = 0; i < 4; ++i)
        {
            V3 ray = at(forward(120.f * i + lip.Z * 30));
            V3 bud = lip + ray * (i ? .159f : 0.f) + V3{0, i ? .232f : .347f, 0};
            tube(lip - V3{0, .025f, 0}, bud, .009f, Palette::Leaf, 255, 5);
            V3 leaf = (lip + bud) * .5f;
            V3 width = at(ray.flat().side() * .045f);
            quad(leaf, leaf + ray * .08f + width, leaf + ray * .168f + V3{0, .06f, 0},
                 leaf + ray * .08f - width, {0, 1, 0}, Palette::Jade);
            if (roses)
            {
                oval(bud, {.081f, .084f, .081f}, Palette::Hibiscus, 255, 8);
                oval(bud + V3{0, .05f, 0}, {.059f, .049f, .059f}, Palette::Rose, 255, 8);
            }
            else
            {
                for (int j = 0; j < 6; ++j)
                {
                    V3 petal = at(forward(60.f * j + 13 * i), .57f);
                    V3 mid = bud + petal * .067f, edge = at(petal.flat().side() * .042f);
                    quad(bud, mid + edge, bud + petal * .12f, mid - edge, {0, 1, 0}, cream);
                }
                oval(bud + V3{0, .029f, 0}, {.034f, .04f, .034f}, brass, 255, 8);
            }
        }
    }

    void island(float x, Layout layout, int accent)
    {
        float z = islandZ;
        if (layout == Layout::Tea || layout == Layout::Restaurant || waitingRoom(layout))
            return;
        roundbox(x, .43f, z, 1.32f, .86f, 2.62f, .123f, accent);
        roundbox(x, .9f, z, 1.39f, .09f, 2.7f, .044f, honey);
        roundbox(x, .108f, z, 1.33f, .17f, 2.64f, .072f, wood);
        flower(x, .524f, z - 1.314f, .22f, cream);
        for (int k = -1; k <= 1; ++k)
        {
            float pos = z + k * .83f;
            for (float s : {-1.f, 1.f})
            {
                float edge = x + .661f * s;
                roundbox(edge, .48f, pos, .038f, .454f, .697f, .018f, honey);
                roundbox(edge + .03f * s, .56f, pos, .061f, .054f, .212f, .024f, brass, 75);
            }
            if (layout == Layout::Flowers)
            {
                // Brass and porcelain rims at the 1.4× display scale.
                bouquet({x + std::copysign(.25f, x), k ? 1.506f : 1.686f, pos}, k == 0);
                continue;
            }
            if (layout == Layout::Jewellery)
            {
                roundbox(x, .98f, pos, 1.18f, .08f, .78f, .039f, accent, 120);
                for (int i = -1; i <= 1; i++)
                {
                    round(x + i * .36f, 1.02f, pos, .16f, .15f, .04f, brass, 75, 16);
                    round(x + i * .36f, 1.06f, pos, .118f, .118f, .01f, accent);
                    oval({x + i * .36f, 1.095f, pos - .115f}, {.052f, .045f, .052f}, goods[i + 2], 245, 8);
                }
            }
            else if (layout == Layout::Fabric || layout == Layout::Mill)
            {
                for (int i = 0; i < 4; i++)
                {
                    roundbox(x, 1.03f + i * .17f, pos, 1.1f, .16f, .72f, .077f,
                             layout == Layout::Mill ? honey : goods[i + k + 1], 120);
                    box(x + .24f, 1.03f + i * .17f, pos, .065f, .165f, .73f, cream);
                }
            }
            else if (k != 0)
                roundbox(x, .98f, pos, 1.16f, .11f, .78f, .05f, dark);
        }
    }

    // A curved transom with a fan of brass bars above a wide open pane.
    void window(float side, float z)
    {
        float x = side * 4.77f;
        box(x + side * .09f, 2.04f, z, .16f, 1.3f, 1.94f, wood);
        box(x, 2.04f, z, .062f, 1.18f, 1.76f, Palette::Sky, 202);
        for (int j = -1; j <= 1; ++j)
        {
            float p = z + j * .44f;
            tube({x - side * .05f, 1.42f, p}, {x - side * .05f, 2.68f, p}, .018f, wood, 255, 6);
        }
        auto arch = [&](float t, float radius)
        {
            float a = t * 180 * Rad;
            return V3{x, 2.64f + .69f * radius * std::sin(a), z + radius * std::cos(a)};
        };
        for (int j = 0; j < 12; ++j)
        {
            float a = j / 12.f, b = (j + 1) / 12.f;
            quad(arch(a, .86f), arch(a, .96f), arch(b, .96f), arch(b, .86f), {-side, 0, 0}, wood);
            quad(arch(a, .08f), arch(a, .86f), arch(b, .86f), arch(b, .08f), {-side, 0, 0}, Palette::Mint, 202);
            if (j % 3 == 0 && j > 0)
                tube(arch(a, 0), arch(a, .91f), .022f, brass, 75, 6);
        }
        roundbox(x - side * .04f, 2.645f, z, .09f, .092f, 1.94f, .038f, wood);
        roundbox(x - side * .04f, 1.38f, z, .31f, .125f, 2.04f, .055f, honey);
        oval({x - side * .09f, 2.645f, z}, {.072f, .105f, .105f}, brass, 75, 8);
    }

    void counter(bool cafe, int accent)
    {
        using namespace RoomLayout;
        // A scalloped apron below the counter repeats the canopy outside.
        // Leave the worktop clear on both sides of the clerk's handoff.
        roundbox(0, .475f, 1.66f, 6.44f, .94f, .76f, .128f, accent, 245, 3);
        roundbox(0, .104f, 1.65f, 6.48f, .19f, .814f, .071f, wood);
        roundbox(0, .195f, 1.64f, 6.46f, .035f, .808f, .016f, honey);
        for (int i = -8; i <= 8; ++i)
        {
            float x = i * .358f;
            roundbox(x, .81f, 1.304f, .354f, .28f, .125f, .06f, i % 2 ? cream : Palette::Butter, 255, 1);
            if (i % 2 == 0)
                flower(x, .427f, 1.274f, i == 0 ? .196f : .11f, cream);
        }
        roundbox(0, counterTop - .059f, 1.66f, 6.63f, .118f, .88f, .057f, honey, 255, 3);
        roundbox(0, .895f, 1.66f, 6.56f, .047f, .856f, .022f, brass, 75);

        // Compact painted register with customer display and receipt slot.
        roundbox(1.24f, 1.086f, 1.63f, .58f, .132f, .41f, .062f, Palette::Peacock, 245);
        roundbox(1.24f, 1.29f, 1.62f, .49f, .33f, .16f, .068f, Palette::Ink, 245);
        roundbox(1.24f, 1.3f, 1.538f, .396f, .215f, .04f, .018f, Palette::Mint, 0);
        box(1.24f, 1.083f, 1.422f, .31f, .032f, .021f, Palette::Ink);
        box(1.24f, 1.078f, 1.408f, .194f, .012f, .06f, cream);
        if (!cafe)
            for (int i = 0; i < 3; ++i)
                roundbox(-1.74f, 1.056f + .07f * i, 1.67f, .62f, .069f, .41f, .028f, goods[i], 120);
    }

    void build(Layout layout)
    {
        const bool cafe = layout == Layout::Tea || layout == Layout::Restaurant;
        using namespace Palette;
        const int accent = layout == Layout::Tea          ? Bottle
                           : layout == Layout::Market     ? Peacock
                           : layout == Layout::Flowers    ? Jade
                           : layout == Layout::Mill       ? Indigo
                           : layout == Layout::Fabric     ? Plum
                           : layout == Layout::Jewellery  ? Ink
                           : layout == Layout::Salon      ? Rose
                           : layout == Layout::Restaurant ? Hibiscus
                                                          : River;
        // Only the upper tile faces are visible from the room. Leave a fine
        // grout line between them, with a border along the clear central aisle.
        box(0, -.24f, 0, 100, .18f, 100, Ink);
        box(0, -.09f, 0, 10.2f, .16f, 8.2f, 0xb38868);
        for (int i = -10; i < 10; ++i)
            for (int j = -8; j < 8; ++j)
            {
                float x = i * .5f, z = j * .5f;
                quad({x, 0, z}, {x + .495f, 0, z}, {x + .495f, 0, z + .495f}, {x, 0, z + .495f},
                     {0, 1, 0}, (i + j) % 2 ? 0xeac99e : 0xf9dfba);
            }
        box(0, 1.94f, 4.04f, 10.2f, 3.9f, .15f, cream);
        box(0, 1.81f, 3.9f, 4.25f, 3.7f, .15f, accent);
        for (float s : {-1.f, 1.f})
        {
            box(s * 5, 1.91f, 0, .15f, 3.84f, 8, cream);
            box(s * 4.9f, .57f, 0, .1f, 1.14f, 8, accent);
            for (int i = 0; i < 16; ++i)
                box(s * 4.84f, .56f, i * .5f - 3.75f, .05f, 1.1f, .032f, wood);
            roundbox(s * 4.84f, 1.16f, 0, .18f, .09f, 8, .041f, honey);
            roundbox(s * 4.84f, 3.59f, 0, .18f, .12f, 8, .05f, wood);
            for (int i = -1; i <= 1; ++i)
                window(s, i * 2.42f);
            roundbox(s * 3.1f, .18f, -3.98f, 3.8f, .36f, .15f, .073f, accent);
            rack(s * 3.45f, layout);
            island(s * islandX, layout, accent);
            for (int i = -5; i <= 2; ++i)
            {
                float x = s * 1.5f, z = i * .5f;
                quad({x, .002f, z - .107f}, {x + .093f, .002f, z}, {x, .002f, z + .107f},
                     {x - .093f, .002f, z}, {0, 1, 0}, i % 2 ? honey : accent);
            }
            // Painted bell shades with glowing porcelain diffusers.
            for (auto shade : pendants)
            {
                float x = s * shade.X, z = shade.Y;
                round(x, 3.14f, z, .016f, .016f, .7f, dark, 255, 6);
                round(x, 3.085f, z, .09f, .064f, .096f, brass, 75);
                round(x, 2.945f, z, .274f, .105f, .16f, accent, 245, 16);
                round(x, 2.823f, z, .332f, .274f, .122f, accent, 245, 16);
                round(x, 2.789f, z, .337f, .337f, .038f, brass, 75, 16);
                oval({x, 2.8f, z}, {.25f, .101f, .25f}, Butter, 203);
            }
        }
        box(0, .007f, -3.36f, 2.23f, .013f, 1.2f, accent, 120);
        for (float z : {-3.85f, -2.87f})
            box(0, .016f, z, 2.17f, .006f, .05f, brass);
        // Woven arrows lead back out through the opening.
        for (float x : {-.72f, 0.f, .72f})
            for (float s : {-1.f, 1.f})
                quad({x, .017f, -3.53f}, {x + s * .26f, .017f, -3.31f}, {x + s * .26f, .017f, -3.2f},
                     {x, .017f, -3.42f}, {0, 1, 0}, cream);
        roundbox(0, 3.66f, 3.78f, 10, .17f, .19f, .063f, wood);
        roundbox(0, 2.64f, 3.72f, 3.85f, 1.24f, .21f, .096f, brass, 75, 3);
        roundbox(0, 2.64f, 3.63f, 3.69f, 1.08f, .119f, .056f, Ink);
        quad({-1.68f, 2.22f, 3.56f}, {1.68f, 2.22f, 3.56f}, {1.68f, 3.06f, 3.56f}, {-1.68f, 3.06f, 3.56f},
             {0, 0, -1}, cream, cafe ? 11 : 16);
        counter(cafe, accent);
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
    auto& plan = game.player.dinner;
    if (plan.at(prompt.id, prompt.sign) && plan.player < 0)
        plan.player = game.sim.clock;
    game.avatar.heading = game.avatar.gestureUntil = 0;
    game.menus.open(Panel::None);
    game.notices.news = "Walk up to the counter";
    if (auto it = game.player.customers.find({game.household.selected, game.avatar.room.site, game.avatar.room.sign});
        it != game.player.customers.end())
        game.notices.news = game.city.keeper(game.avatar.room.site, game.avatar.room.sign) +
                            (it->second.invited(game.sim.clock)          ? "   “Join me for tea today!”"
                             : it->second.regular(game.sim.clock / 1440) ? "   “Your usual order?”"
                                                                         : "   “Welcome back!”");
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
    int grocery = 0;
    if (cafe)
        Food::atCafe(*this, shop);
    else if (layout == Layout::Market)
    {
        grocery = Food::groceries(*this, shop);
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
    }
    // Set the light just below each porcelain shade. Leave the middle
    // aisle in cooler skylight, with a small return off the counter.
    for (float side : {-1.f, 1.f})
        for (auto shade : pendants)
            lights.push_back({{side * shade.X, 2.67f, shade.Y}, 4.6f,
                              shade.Y > 0 ? Fixture::Counter : Fixture::Table});
    lights.push_back({{0, 2.32f, counterFront - .28f}, 3.5f});
    V2 pos = avatar.room.pos;
    bool serving = std::abs(pos.X) < 2.7f && pos.Y < .22f;
    bool acting = !avatar.walking && seconds < avatar.gestureUntil;
    int patron = -1;
    Performance diner, guest;
    if (cafe && sim.openNow())
    {
        patron = player.customer(avatar.room.site, avatar.room.sign);
        bool reserved = player.dinner.at(avatar.room.site, avatar.room.sign);
        avatar.room.patron = reserved ? -1 : patron;
        // A greeting may happen from the aisle. Once seated, keep talking
        // across the left table without swapping out either seated pose.
        bool seated = avatar.room.table == -1;
        bool greeting = !avatar.room.table && acting && avatar.gesture == Clip::Wave && pos.X < 0;
        if (patron >= 0 && (seated || greeting))
        {
            auto memory = player.met.find({household.selected, patron});
            if (reserved || (memory != player.met.end() && memory->second.days))
            {
                V2 chair{-islandX, -islandZ - seatOffset};
                V2 across = chair - (seated ? V2{-islandX, -islandZ + seatOffset} : pos);
                diner = {across, patron};
                guest = {across * -1, patron, true};
            }
        }
    }
    if (avatar.room.table)
        actor({Role::Player, household.selected}, household.selected, {avatar.room.table * islandX, 0, islandZ - seatOffset},
              180, 1, Clip::Sit, -1, diner);
    else
        actor({Role::Player, household.selected}, household.selected, at(pos),
              (acting ? avatar.gestureYaw : avatar.heading) + 180, 1,
              avatar.walking ? Clip::Walk
              : acting       ? avatar.gesture
                             : Clip::Idle, -1, diner);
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
            if (!cafe && !grocery && !city.meshes.count(package))
            {
                Fittings goods{city.meshes[package]};
                goods.roundbox(0, .085f, 0, .18f, .17f, .14f, .024f, Palette::Coral);
                goods.roundbox(0, .09f, 0, .182f, .07f, .142f, .02f, Palette::Butter);
                goods.roundbox(0, .18f, 0, .19f, .027f, .15f, .013f, Palette::Bottle);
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
            V3 position = at(display + staff.counterOffset, counterTop);
            if (handingOver && avatar.room.takeaway)
                draw(FoodBox, position);
            else if (cafe)
                draw(Cup, position, 90, Food::cupScale);
            else
                draw(grocery ? grocery : package, position);
        }
        if (cafe)
        {
            if (patron >= 0)
                actor({Role::Customer, patron}, population.people[patron].design,
                      {-islandX, 0, islandZ + seatOffset}, 0, 1, Clip::Sit, patron, guest);
            else if (!player.dinner.at(avatar.room.site, avatar.room.sign))
                actor({Role::Customer, 0}, 17 + seed % 8, {-islandX, 0, islandZ + seatOffset}, 0, 1, Clip::Sit);
        }
        else if (layout == Layout::Market || layout == Layout::Fabric || layout == Layout::Flowers)
            actor({Role::Customer, 0}, 19 + seed % 8, {islandX, 0, 2.63f}, 180, 1, Clip::Browse);
    }
    if (menus.panel == Panel::None)
    {
        if (std::abs(pos.X) < 1.28f && pos.Y > 2.72f)
            actions.prompt = {Target::Exit, avatar.room.site, avatar.room.sign, {0, 4}, 0, "Exit to street", {0, .1f, -3.71f}};
        else if (serving && sim.openNow())
        {
            const auto& room = avatar.room;
            string title = household.parcel.at(room.site, room.sign) ? "Hand over parcel" :
                           household.solo() && shop.kind == "tea" ? "Tea counter and work" : "Talk to staff";
            actions.prompt = {Target::Store, room.site, room.sign, {0, -2.64f}, 0, title, {-.46f, 1.09f, counterFront}};
        }
        else if (sim.openNow() && !shop.stock.empty() && std::abs(pos.X) > 1.35f && pos.Y > .22f && pos.Y < 2.8f)
        {
            V2 display{pos.X < 0 ? -islandX : islandX, -islandZ};
            actions.prompt = {cafe ? Target::Table : Target::Store,    avatar.room.site, avatar.room.sign, display, 0,
                              cafe ? "Order at table" : "Browse goods",
                              avatar.room.table ? V3{} :
                                  V3{display.X + (pos.X < 0 ? .56f : -.56f), cafe ? .93f : 1.29f, islandZ}};
            if (cafe && pos.X < 0 && patron >= 0)
                actions.prompt.title = "Order or talk to " + population.people[patron].name;
        }
    }
    float follow = std::clamp(1.f - (avatar.room.zoom - 1.7f) * .42f, .26f, 1.f);
    if (avatar.room.table)
    {
        // Look across the tabletop from the aisle, keeping both faces and
        // the plates in view. Stand up to return to the same walking camera.
        float side = float(avatar.room.table);
        view({side * islandX, .86f, islandZ}, side * 78 + avatar.room.angle, 21,
             std::max(.94f, avatar.room.zoom * .36f), false);
    }
    else if (household.solo() && avatar.shoulder)
        interiorCamera(id, at(pos), avatar.room.angle, avatar.room.zoom * .75f);
    else
        view(at(pos * follow, 1.04f), avatar.room.angle, 26, avatar.room.zoom, false);
}
} // namespace Dhaka
