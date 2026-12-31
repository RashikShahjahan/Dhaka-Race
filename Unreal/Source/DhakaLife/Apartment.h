#pragma once
#include "InteriorKit.h"
#include "Palette.h"

// Local metres, +Z towards the hall. Build the room around the existing
// walking clearances in Home.h and activity poses in Scene::apartment.
namespace Dhaka::Apartment
{
using namespace Palette;
constexpr int model(int palette, int upgrades)
{
    // Four decor purchases, packed in their original Studio order.
    return 500 + 16 * palette + (upgrades & 3) + ((upgrades & 24) >> 1);
}
constexpr int Windows = 548, Door = 549, Lift = 550, Gate = 551, Skyline = 999;
constexpr int Teak = 0x8f5039, Honey = 0xe59b5e, Walnut = 0x633832, Brass = 0xf6b756;

constexpr float WindowCentres[] = {-3.59f, 2.16f, 5.12f};

struct Joinery : InteriorKit
{
    using InteriorKit::InteriorKit;

    // Eight pointed petals and a contrasting centre on cloth and wood.
    void flower(V3 p, V3 u, V3 v, V3 normal, int light, int dark)
    {
        auto ray = [&](float angle) { return u * std::cos(angle * Rad) + v * std::sin(angle * Rad); };
        for (int i = 0; i < 8; ++i)
        {
            auto r = ray(45 * i);
            quad(p + r * .12f, p + ray(45 * i + 19) * .55f, p + r, p + ray(45 * i - 19) * .55f,
                 normal, i % 2 ? light : dark);
        }
        V3 c = p + normal * .002f;
        quad(c + u * .24f, c - v * .24f, c - u * .24f, c + v * .24f, normal, Mango);
    }
};

// These pieces move or cut away independently of the fixed furnishing mesh.
// The wall, door leaf and gate bars retain their original camera blockers.
struct Trim : Joinery
{
    using Joinery::Joinery;

    // Behind the river diorama, overlap two rows of distant roofs all
    // around the landing. The bottom must reach below the ground floor.
    void skyline()
    {
        constexpr int haze[] = {0x98a9ad, 0xa7b6b4, 0x93a6ac, 0xb6c0b9};
        for (int side = 0; side < 4; ++side)
            for (int i = -7; i <= 7; ++i)
            {
                unsigned seed = weatherSeed(1 + 15 * side + i + 7);
                V2 f = forward(90.f * side);
                V2 centre = f * (60.f + (i % 2) * 2) + f.side() * (9.f * i);
                float roof = 3.2f + .65f * (seed % 6);
                auto block = [&](float offset, float y, float width, float h, float depth, int colour)
                {
                    V2 p = centre + f.side() * offset;
                    box(p.X, y, -p.Y, side % 2 ? depth : width, h, side % 2 ? width : depth, colour);
                };
                block(0, (roof - 13) * .5f, 9.2f, roof + 13, 1.5f, haze[(seed >> 8) % 4]);
                block(0, roof, 9.4f, .19f, 1.7f, 0xc3cdc5);
                if (seed & 128)
                    block(2, roof + .59f, 1.3f, 1.1f, 1.2f, 0x778c90);
            }
    }

    void windows()
    {
        for (float x : WindowCentres)
        {
            roundbox(x, 1.82f, 3.87f, 1.62f, 1.55f, .12f, .05f, Teak);
            box(x, 1.82f, 3.79f, 1.38f, 1.35f, .05f, Sky, 202);
            for (int i = -2; i <= 2; ++i)
                tube({x + i * .26f, 1.14f, 3.74f}, {x + i * .26f, 2.48f, 3.74f}, .018f, Teak);
            for (float y : {1.36f, 2.25f})
                tube({x - .7f, y, 3.74f}, {x + .7f, y, 3.74f}, .02f, Honey);
            roundbox(x, 1.09f, 3.73f, 1.77f, .09f, .28f, .04f, Honey);
            // Gather the curtains below a short scalloped valance.
            tube({x - .92f, 2.61f, 3.6f}, {x + .92f, 2.61f, 3.6f}, .024f, Brass, 75);
            for (int i = -4; i <= 4; ++i)
                roundbox(x + i * .18f, 2.5f, 3.58f, .188f, .26f, .15f, .072f, i % 2 ? Butter : Papaya);
            for (float sign : {-1.f, 1.f})
            {
                float px = x + .72f * sign;
                round(px, 1.14f, 3.64f, .14f, .075f, .48f, Papaya);
                round(px, 1.62f, 3.64f, .075f, .17f, .9f, Peach);
                round(px, 1.59f, 3.64f, .09f, .09f, .08f, Mango, 75);
            }
        }
        // Framed, block-printed water lily over the bed.
        roundbox(3.64f, 2.02f, 3.84f, 1.04f, .94f, .11f, .05f, Teak);
        box(3.64f, 2.02f, 3.77f, .94f, .84f, .04f, Butter);
        box(3.64f, 2.02f, 3.74f, .8f, .71f, .025f, Peacock);
        flower({3.64f, 2.02f, 3.72f}, {.34f, 0, 0}, {0, .31f, 0}, {0, 0, -1}, Cream, Blush);
    }

    void door()
    {
        for (float side : {-1.f, 1.f})
        {
            float z = .085f + side * .096f;
            roundbox(.6f, 1.14f, z, 1.08f, 2.16f, .045f, .02f, Bottle, 245);
            for (float y : {.5f, 1.66f})
            {
                roundbox(.6f, y, z + side * .025f, .87f, .73f, .044f, .02f, Brass);
                roundbox(.6f, y, z + side * .037f, .83f, .69f, .042f, .02f, Peacock);
            }
            flower({.6f, 1.66f, z + side * .062f}, {.26f, 0, 0}, {0, .26f, 0}, {0, 0, side}, Butter, Mango);
            roundbox(1, 1.09f, z + side * .044f, .13f, .27f, .075f, .035f, Brass, 75);
            oval({1, 1.11f, z + side * .11f}, {.074f, .074f, .069f}, Mango, 75);
        }
    }

    void lift()
    {
        box(2.225f, .005f, 9, 1.85f, .01f, 1.8f, Honey);
        box(2.225f, .012f, 9, 1.7f, .01f, 1.69f, Mint);
        flower({2.225f, .02f, 9}, {.54f, 0, 0}, {0, 0, .54f}, {0, 1, 0}, Jade, Peacock);
        for (float x : {1.25f, 3.2f})
        {
            tube({x, 1.11f, 8.08f}, {x, 1.11f, 9.92f}, .055f, Brass, 75);
            for (float z : {8.28f, 9.72f})
            {
                roundbox(x, 1.23f, z, .12f, .47f, .22f, .045f, Ink);
                for (float y : {1.15f, 1.32f})
                    oval({x, y, z}, {.098f, .053f, .053f}, y > 1.2f ? Mango : Mint, 245);
            }
        }
    }

    void gate()
    {
        for (int i = 0; i < 6; ++i)
        {
            float x = .18f + .3f * i;
            for (float sign : {-1.f, 1.f})
            {
                tube({x, 1.94f, .04f}, {x + sign * .15f, 1.53f, .04f}, .021f, Brass, 75);
                tube({x, 1.11f, .04f}, {x + sign * .15f, 1.53f, .04f}, .021f, Brass, 75);
            }
            oval({x, 1.53f, .04f}, {.056f, .076f, .056f}, Mango, 75);
        }
        tube({.12f, .69f, -.05f}, {.12f, 1.35f, -.05f}, .04f, Brass, 75);
    }
};

struct Furnishings : Joinery
{
    int cloth, shade, light, contrast;
    Furnishings(Mesh& mesh, int palette) : Joinery(mesh)
    {
        constexpr int fabrics[][4] = {
            {Jade, Bottle, Mint, Coral}, {Hibiscus, Plum, Blush, Lagoon}, {Indigo, Ink, Lilac, Saffron}};
        const auto& colours = fabrics[palette];
        cloth = colours[0];
        shade = colours[1];
        light = colours[2];
        contrast = colours[3];
    }

    void rug(float x, float z, float width, float depth, int colour, int edge)
    {
        box(x, .009f, z, width, .016f, depth, edge);
        box(x, .017f, z, width - .09f, .008f, depth - .09f, Cream);
        box(x, .022f, z, width - .14f, .006f, depth - .14f, colour, 120);
        for (float side : {-1.f, 1.f})
            for (int i = -5; i <= 5; ++i)
                box(x + side * (width / 2 + .035f), .012f, z + i * depth / 12,
                    .08f, .009f, depth * .04f, i % 2 ? Cream : edge);
    }

    // Layered leaves, folded along their spines and bent down at the tips.
    void plant(float x, float y, float z, float size, int colour)
    {
        round(x, y, z, .21f * size, .3f * size, .51f * size, colour);
        round(x, y + .42f * size, z, .32f * size, .32f * size, .077f * size, Butter);
        round(x, y + .508f * size, z, .255f * size, .255f * size, .012f * size, Walnut);
        for (int i = 0; i < 13; ++i)
        {
            V2 dir = forward(i * 137.5f);
            // The two tall indoor palms have a spray of drooping fronds.
            // Balcony plants sit lower, against the lip of each pot.
            bool palm = size > 1;
            V3 base{x, y + .51f * size, z};
            float spread = (palm ? .478f : .56f) - .022f * i;
            float rise = (palm ? .41f : .18f) + .059f * i;
            auto edge = [&](float t)
            {
                float width = std::max(.016f, std::sin(t * 180 * Rad)) * size;
                return at(dir.side() * (.108f * width), -.054f * width);
            };
            V3 spine = base, rim = edge(0);
            for (int j = 1; j <= 6; ++j)
            {
                float t = j / 6.f;
                float bend = (palm ? .42f : .158f) * 4 * t * (1 - t);
                V3 next = base + at(dir * (spread * t), rise * t + bend) * size;
                V3 other = edge(t);
                for (float side : {-1.f, 1.f})
                {
                    auto fold = [&](V3 e) { return V3{e.X * side, e.Y, e.Z * side}; };
                    float slope = (next.Y - spine.Y) * 6 / (spread * size);
                    V3 normal = at(dir * -slope + dir.side() * (.5f * side), 1);
                    int leaf = side < 0 ? (i % 3 ? Leaf : Bottle) : (i % 3 ? Lime : Jade);
                    quad(spine, spine + fold(rim), next + fold(other), next,
                         normal * (1 / std::sqrt(normal.dot(normal))), leaf);
                }
                rim = other;
                spine = next;
            }
        }
    }

    void lamp(float x, float y, float z)
    {
        round(x, y, z, .14f, .105f, .06f, Brass, 75);
        oval({x, y + .17f, z}, {.14f, .16f, .14f}, contrast, 245);
        round(x, y + .26f, z, .036f, .03f, .17f, Brass, 75);
        round(x, y + .38f, z, .258f, .148f, .28f, Butter, 255, 20);
        round(x, y + .37f, z, .265f, .258f, .034f, Honey, 255, 20);
        round(x, y + .36f, z, .228f, .228f, .026f, Cream, 0, 20);
        oval({x, y + .68f, z}, {.042f, .037f, .042f}, Brass, 75);
    }

    void kitchen(bool pressureCooker)
    {
        // Cream counter, panelled cupboards and an enamel icebox.
        box(-2.94f, .43f, 3.39f, 3.39f, .86f, .81f, shade);
        roundbox(-2.94f, .88f, 3.35f, 3.53f, .12f, .95f, .054f, Cream, 245);
        for (int i = -2; i <= 2; ++i)
        {
            float x = -2.94f + .67f * i;
            roundbox(x, .45f, 2.95f, .646f, .72f, .092f, .043f, cloth, 245);
            roundbox(x, .4f, 2.895f, .54f, .45f, .047f, .02f, shade);
            roundbox(x, .4f, 2.878f, .503f, .416f, .04f, .018f, cloth);
            tube({x - .12f, .71f, 2.853f}, {x + .12f, .71f, 2.853f}, .024f, Brass, 75);
            for (float offset : {-.105f, .105f})
                tube({x + offset, .71f, 2.853f}, {x + offset, .71f, 2.92f}, .018f, Brass, 75);
        }
        roundbox(-5.31f, 1, 3.33f, 1.07f, 2, .92f, .13f, shade, 245, 3);
        for (float y : {.64f, 1.64f})
        {
            roundbox(-5.31f, y, 2.86f, 1.05f, y > 1 ? .68f : 1.26f, .24f, .1f, light, 245, 3);
            roundbox(-4.98f, y, 2.71f, .069f, .42f, .105f, .03f, Brass, 75);
        }
        flower({-5.44f, 1.65f, 2.734f}, {.17f, 0, 0}, {0, .17f, 0}, {0, 0, -1}, contrast, cloth);
        plant(-5.3f, 2, 3.35f, .48f, contrast);

        // Keep the right burner and the preparation area clear for the meal.
        roundbox(-3.63f, .958f, 3.31f, 1.32f, .036f, .71f, .017f, Ink, 245);
        for (float x : {-3.94f, -3.32f})
        {
            round(x, .976f, 3.31f, .25f, .25f, .021f, 0x81939b, 75, 20);
            round(x, .997f, 3.31f, .202f, .202f, .013f, Ink, 255, 20);
            tube({x, .866f, 2.9f}, {x, .866f, 2.811f}, .054f, Ink);
            box(x, .887f, 2.804f, .014f, .04f, .017f, Mango);
        }
        float h = pressureCooker ? .32f : .21f;
        round(-3.94f, 1.01f, 3.31f, .17f, .22f, h, pressureCooker ? 0xb2c6cd : contrast, 245, 24);
        round(-3.94f, 1.01f + h, 3.31f, .234f, .213f, .037f, Brass, 75, 24);
        oval({-3.94f, 1.043f + h, 3.31f}, {.213f, .066f, .213f}, Cream, 245, 16);
        roundbox(-4.2f, .978f + h, 3.31f, .21f, .068f, .1f, .03f, Ink);
        if (pressureCooker)
        {
            roundbox(-3.94f, 1.01f + h, 3.01f, .118f, .078f, .35f, .035f, Ink);
            round(-3.94f, 1.1f + h, 3.31f, .031f, .029f, .086f, Brass, 75);
            round(-3.94f, 1.16f + h, 3.31f, .056f, .053f, .082f, Ink);
        }
        else
            oval({-3.94f, 1.115f + h, 3.31f}, {.064f, .054f, .064f}, Ink);

        // A spice shelf and labelled jars above the free board.
        roundbox(-1.92f, 2.1f, 3.62f, 1.32f, .86f, .5f, .067f, Teak);
        for (int i = -1; i <= 1; ++i)
        {
            float x = -1.92f + .42f * i;
            roundbox(x, 2.1f, 3.35f, .396f, .79f, .106f, .045f, Butter);
            oval({x, 1.84f, 3.28f}, {.039f, .039f, .039f}, Brass, 75);
        }
        for (int i = 0; i < 4; ++i)
        {
            constexpr int jars[] = {Hibiscus, Saffron, Leaf, Chai};
            float x = -2.5f + .28f * i, top = 1.18f + (i % 2) * .088f;
            round(x, .94f, 3.654f, .1f, .097f, top - .94f, jars[i], 245);
            round(x, top, 3.654f, .106f, .106f, .042f, Honey);
            box(x, 1.076f, 3.559f, .1f, .071f, .014f, Cream);
        }
    }

    void bedroom(bool woven)
    {
        // Open slatted screen beside the approach to the bed. The highest
        // rail stays low enough to see across it from the normal follow view.
        roundbox(1.3f, .26f, 2.49f, .28f, .52f, 2.73f, .075f, Teak);
        for (int i = 0; i <= 10; ++i)
        {
            float z = 1.22f + .25f * i, height = .44f + .089f * i;
            round(1.3f, .5f, z, .053f, .053f, height, Honey);
            oval({1.3f, .5f + height, z}, {.078f, .076f, .078f}, i % 2 ? Brass : contrast);
        }
        if (woven)
            rug(2.13f, 2, 1, 2.58f, cloth, contrast);

        roundbox(3.66f, .32f, 2.04f, 2.01f, .49f, 2.61f, .11f, Teak);
        roundbox(3.66f, .79f, 3.39f, 2.06f, 1.57f, .21f, .1f, Teak);
        for (int i = -2; i <= 2; ++i)
            roundbox(3.66f + i * .36f, 1.12f, 3.27f, .35f, .75f, .17f, .08f, shade);
        roundbox(3.66f, .69f, 2, 1.97f, .38f, 2.54f, .155f, Cream, 255, 3);
        for (float x : {3.21f, 4.11f})
            roundbox(x, .934f, 2.83f, .88f, .169f, .59f, .082f, light, 255, 4);
        // A folded kantha with a stitched border, clear of the pillows.
        roundbox(3.66f, .825f, 1.50f, 2.02f, .33f, 1.68f, .15f, contrast, 255, 3);
        roundbox(3.66f, .967f, 2.25f, 2.01f, .109f, .32f, .052f, Butter);
        for (float z : {.875f, 2.02f})
            for (float dz : {-1.f, 1.f})
                box(3.66f, .992f, z + dz * .034f, 1.75f, .005f, .021f, Cream);
        for (int i = -1; i <= 1; ++i)
        {
            float span = i == 0 ? .412f : .182f;
            flower({3.66f + i * .61f, .997f, 1.45f}, {span, 0, 0}, {0, 0, span}, {0, 1, 0}, Cream, shade);
        }
        roundbox(5.19f, .37f, 2.87f, .8f, .74f, .68f, .073f, Honey);
        roundbox(5.19f, .52f, 2.524f, .71f, .29f, .083f, .038f, shade);
        oval({5.19f, .52f, 2.46f}, {.046f, .046f, .031f}, Brass, 75);
        lamp(5.19f, .74f, 2.87f);
    }

    void sittingRoom()
    {
        rug(-3, -2.58f, 3.7f, 2.02f, contrast, Butter);
        // The reader's hips are at 61 cm and the book opens towards -Z.
        roundbox(-3, .225f, -2.53f, 3.13f, .29f, 1.07f, .124f, shade);
        for (int i = -1; i <= 1; ++i)
        {
            float x = -3 + .888f * i;
            roundbox(x, .43f, -2.66f, .89f, .217f, .89f, .103f, cloth, 255, 3);
            roundbox(x, .704f, -2.109f, .91f, .933f, .34f, .158f, cloth, 255, 3);
            for (float s : {-1.f, 1.f})
                oval({x + s * .18f, .91f, -2.278f}, {.027f, .027f, .016f}, shade);
        }
        for (float sign : {-1.f, 1.f})
        {
            roundbox(-3 + sign * 1.44f, .58f, -2.54f, .28f, .61f, 1.14f, .131f, shade, 255, 3);
            float x = -3 + sign;
            roundbox(x, .789f, -2.527f, .54f, .535f, .31f, .147f, sign < 0 ? Butter : light, 255, 4);
            flower({x, .789f, -2.687f}, {.151f, 0, 0}, {0, .151f, 0}, {0, 0, -1}, Cream, contrast);
        }
        // A pair of block prints above the sofa.
        for (float z : {-3.08f, -2.12f})
        {
            roundbox(-5.94f, 1.74f, z, .105f, 1.06f, .85f, .051f, Walnut);
            box(-5.871f, 1.74f, z, .053f, .948f, .742f, Cream);
            flower({-5.84f, 1.74f, z}, {0, 0, .287f}, {0, .348f, 0}, {1, 0, 0}, contrast, shade);
        }
    }

    void dining()
    {
        // Padded stools tuck under the rim. Leave both approaches clear of
        // chair backs and support the two seated poses at X = -1.61, .49.
        round(-.56f, 0, .42f, .35f, .29f, .095f, Teak, 255, 24);
        round(-.56f, .08f, .42f, .165f, .106f, .56f, Teak, 255, 24);
        round(-.56f, .62f, .42f, .106f, .37f, .095f, Brass, 75, 24);
        round(-.56f, .684f, .42f, .712f, .777f, .083f, Teak, 255, 36);
        round(-.56f, .765f, .42f, .779f, .76f, .045f, Honey, 255, 36);
        for (float side : {-1.f, 1.f})
        {
            float x = -.56f + .927f * side;
            for (float sx : {-1.f, 1.f})
                for (float sz : {-1.f, 1.f})
                    tube({x + sx * .163f, .004f, .42f + sz * .22f},
                         {x + sx * .125f, .426f, .42f + sz * .175f}, .035f, Teak);
            roundbox(x, .42f, .42f, .419f, .112f, .56f, .052f, shade);
            roundbox(x, .485f, .42f, .408f, .095f, .53f, .045f, contrast);
        }
    }

    void desk(bool dual)
    {
        // Seat centre (4.57, -.86), wrists at x=5.02 and y=.83.
        for (float z : {-1.77f, .02f})
            roundbox(5.468f, .36f, z, .944f, .721f, .167f, .071f, Teak);
        roundbox(5.46f, .72f, -.87f, 1.064f, .116f, 2.27f, .052f, Honey);
        roundbox(5.054f, .796f, -.87f, .195f, .035f, .482f, .016f, shade);
        for (int k = 0; k < 3; ++k)
            box(5.009f + k * .046f, .816f, -.87f, .03f, .009f, .412f, light);
        round(4.57f, 0, -.86f, .25f, .226f, .058f, Ink);
        round(4.57f, .057f, -.86f, .049f, .049f, .36f, Brass, 75);
        roundbox(4.57f, .454f, -.86f, .531f, .16f, .532f, .076f, cloth);
        roundbox(4.35f, .72f, -.86f, .128f, .622f, .535f, .061f, shade);
        for (int i = 0; i <= int(dual); ++i)
        {
            float z = -.87f + (dual ? .393f * (2 * i - 1) : 0);
            roundbox(5.585f, .801f, z, .231f, .043f, .36f, .021f, Ink);
            box(5.585f, .944f, z, .061f, .285f, .083f, Ink);
            roundbox(5.572f, 1.217f, z, .101f, .52f, .748f, .05f, Ink);
            box(5.516f, 1.217f, z, .018f, .433f, .667f, i ? River : Peacock);
            for (int j = 0; j < 4; ++j)
                box(5.502f, 1.342f - j * .066f, z + .04f * j, .012f, .022f, .49f - .08f * j, j ? Mint : Mango);
        }
        lamp(5.25f, .778f, -.012f);
        for (int i = 0; i < 3; ++i)
            roundbox(5.274f, .819f + i * .08f, -1.725f, .404f, .08f, .315f, .022f, i == 1 ? Butter : contrast);
    }

    void washroom()
    {
        roundbox(-5.25f, .09f, .41f, 1.51f, .18f, 2.46f, .081f, Cream);
        for (int i = -2; i <= 2; ++i)
            for (int j = 0; j < 6; ++j)
                box(-5.97f, .35f + j * .377f, .41f + i * .473f, .092f, .364f, .46f, (i + j) % 2 ? Mint : Lagoon, 245);
        for (float z : {-.83f, 1.65f})
        {
            roundbox(-5.32f, .88f, z, 1.39f, 1.76f, .102f, .049f, Peacock);
            roundbox(-5.32f, 1.766f, z, 1.43f, .061f, .135f, .029f, Brass);
        }
        roundbox(-5.23f, 1.377f, -.932f, .709f, .915f, .084f, .041f, Peach);
        for (int i = 0; i < 3; ++i)
            box(-5.23f, 1.006f + i * .062f, -.978f, .67f, .022f, .012f, contrast);
        tube({-5.818f, .745f, .4f}, {-5.818f, 2.372f, .4f}, .036f, Brass, 75);
        tube({-5.818f, 2.372f, .4f}, {-5.131f, 2.372f, .4f}, .036f, Brass, 75);
        round(-5.131f, 2.222f, .4f, .229f, .041f, .176f, Brass, 75, 18);
        round(-5.131f, 2.21f, .4f, .225f, .225f, .018f, Ink, 255, 18);
        for (float z : {.261f, .539f})
            tube({-5.917f, 1.107f, z}, {-5.68f, 1.107f, z}, .071f, z < .4f ? Coral : River, 245);
    }

    void build(int upgrades)
    {
        box(0, -.147f, 0, 12.26f, .26f, 8, Walnut);
        box(-6.061f, 1.36f, 0, .156f, 2.76f, 8, light);
        roundbox(-6.061f, 2.757f, 0, .217f, .115f, 8.05f, .051f, Teak);
        for (int i = 0; i < 20; ++i)
            for (int j = 0; j < 3; ++j)
            {
                constexpr int timber[] = {0xe4a66e, 0xeab984, 0xeeb27d, 0xedbf92};
                box(-4.08f + j * 4.08f, -.011f, -3.8f + i * .4f, 4.073f, .022f, .395f, timber[(i + 3 * j) % 4]);
            }
        rug(.17f, 3.275f, 1.27f, .735f, shade, Mango);
        kitchen(upgrades & 1);
        bedroom(upgrades & 2);
        sittingRoom();
        if (upgrades & 8)
        {
            plant(-5.38f, 0, -2.45f, 1.33f, contrast);
            plant(5.304f, 0, 1.29f, 1.18f, Cream);
        }
        desk(upgrades & 16);
        dining();
        washroom();
        // Low balcony pots keep the entrance sightline open from the sofa.
        roundbox(3.665f, .197f, -3.54f, 3.351f, .391f, .568f, .081f, Teak);
        for (int i = -2; i <= 2; ++i)
            plant(3.665f + i * .65f, .393f, -3.54f, i % 2 ? .61f : .487f, i % 2 ? Cream : contrast);
        m.size = {12.3f, 3.092f, 8.05f};
        m.pivot = {-.02f, -.277f, 0};
    }
};
} // namespace Dhaka::Apartment
