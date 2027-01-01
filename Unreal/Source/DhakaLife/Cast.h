#pragma once
#include "LifeTypes.h"
#include "Palette.h"
#include "Proportions.h"

// Original character geometry. Work in standing centimetres with Y up and
// the face looking along -Z. Only the joint layout is shared with Studio.
namespace Dhaka::Cast
{
using namespace Palette;
constexpr float Circle = 360 * Rad;
constexpr int Gold = 0xffbc4e;
constexpr int HairDyes[] = {0, 0x151319, 0x92442c, 0xbcb8b0};
enum Finish
{
    Plain,
    Skin,
    Face,
    Hair,
    Main,
    Trim,
    Metal,
    Apron,
    Border,
    Cotton,
    Saree,
    Scarf,
    Placket,
    Sleeve,
    Lungi,
    Abaya
};

// Optional adult street layers. No new design numbers or saved looks.
// Each combination is an art study pending review by local contributors.
enum class Cut { Original, Cycle, Polo, TwinOrna, Shirt, Print, Office, Covered, Sari, Wrap };
constexpr Cut everyday(int design)
{
    switch (design)
    {
        case 5: return Cut::Cycle;
        case 9: return Cut::Polo;
        case 10: return Cut::TwinOrna;
        case 15: return Cut::Shirt;
        case 18: return Cut::Print;
        case 21: return Cut::Office;
        case 22: return Cut::Covered;
        case 24: return Cut::Sari;
        case 29: return Cut::Wrap;
        default: return Cut::Original;
    }
}

constexpr bool streetLayers(Role role, int age)
{
    return role == Role::Rider || (age >= 18 && (role == Role::Walker || role == Role::Resident ||
           role == Role::Customer || role == Role::Shop || role == Role::StreetLife));
}
struct Paint
{
    int colour;
    Finish finish = Plain;
    int detail = 0;
};
struct Binding
{
    int first;
    int second = 0;
    float blend = 0;
    int third = 0;
    float share = 0;
    // Split the second weight with the third bone (hips), and the
    // first with the fourth when the cloth crosses both knees.
    int fourth = 0;
    float firstShare = 0;
};
inline float smooth(float a, float b, float x)
{
    float u = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return u * u * (3 - 2 * u);
}
inline V3 normal(V3 v)
{
    return v * (1.f / std::sqrt(std::max(1.e-24f, v.dot(v))));
}
inline V3 cross(V3 a, V3 b)
{
    return {a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X};
}

// Details like a parting or a cuff need more control sections
// than a straight sleeve. Sample a smooth curve between each pair of keys.
inline V3 curve(const vector<V3>& keys, float t)
{
    int last = int(keys.size()) - 1;
    float s = std::clamp(t, 0.f, 1.f) * last;
    int i = std::min(last - 1, int(s));
    float f = s - i;
    V3 a = keys[std::max(0, i - 1)], b = keys[i], c = keys[i + 1], d = keys[std::min(last, i + 2)];
    return b + ((c - a) + ((a * 2 - b * 5 + c * 4 - d) + (b * 3 - a - c * 3 + d) * f) * f) * (.5f * f);
}

struct Character
{
    Mesh mesh;
    bool man, vendor, distant;
    int look;
    Cut cut;
    Paint skin, hair, fabric, edging;

    explicit Character(int id, bool farAway = false, bool street = false)
        : man(id % 2), vendor(id >= FirstVendor), distant(farAway), look(id / 2),
          cut(street ? everyday(id) : Cut::Original)
    {
        constexpr int tones[] = {0xc47a50, 0xa85a3b, 0xe39965, 0x914b36, 0xb66746, 0xce8056, 0x85432f};
        constexpr int colours[] = {Hibiscus, Peacock, Plum,  River,  Saffron, Jade, Rose,
                                   Indigo,   Bottle,  Coral, Lagoon, Lilac,   Lime, Chai};
        constexpr int piping[] = {Butter, Mint, Peach, Mango, Cream, Blush, Sky};
        skin = {tones[(id + look * 3) % 7], Skin};
        hair = {look % 4 == 2 ? 0x42252b : 0x291d2a, Hair};
        fabric = {colours[(look + man * 7) % 14], Main, look % 4};
        edging = {piping[(look + man * 3) % 7], Trim};
        if (cut != Cut::Original)
            fabric.detail = cut == Cut::Cycle ? 4 : cut == Cut::Print ? 5 : 0;
        if (!look || vendor)
        {
            fabric = {man ? 0x243564 : 0xc8293e, Main, man ? 2 : 1};
            edging = {man ? 0x8bbdcc : 0xffbe4f, Trim};
        }
    }

    // Counter the two joint offsets at import. Blend the same offsets as
    // the skin weights so the seam stays continuous at the collar.
    void vertex(V3 p, V3 n, Paint paint, Binding binding)
    {
        auto drop = [](int joint)
        {
            return joint == 2 ? Proportions::NeckDrop : joint >= 4 && joint <= 9 ? Proportions::ShoulderDrop : 0.f;
        };
        int w = int(std::round(2047 * binding.blend));
        p.Y += (drop(binding.first) * (2047 - w) + drop(binding.second) * w) / 2047;
        mesh.verts.push_back(p * .01f);
        mesh.normals.push_back(n);
        mesh.colors.push_back(rgb(paint.colour));
        mesh.dye.push_back({float(paint.finish), float(paint.detail)});
        const int split = int(std::round(w * binding.share));
        const int other = int(std::round((2047 - w) * binding.firstShare));
        mesh.weights.push_back({uint16_t(binding.first * 2048 + 2047 - w - other),
                                uint16_t(binding.second * 2048 + w - split),
                                uint16_t(binding.third * 2048 + split), uint16_t(binding.fourth * 2048 + other)});
    }

    template <class Surface, class Weights>
    void patch(int sides, int rows, Paint paint, Surface point, Weights weights, bool loop = true)
    {
        int start = int(mesh.verts.size()), stride = loop ? sides : sides + 1;
        auto triangle = [&](int a, int b, int c)
        {
            V3 v = cross(mesh.verts[b] - mesh.verts[a], mesh.verts[c] - mesh.verts[a]);
            if (v.dot(v) > 1.e-18f)
                mesh.tris.insert(mesh.tris.end(), {a, b, c});
        };
        for (int j = 0; j <= rows; ++j)
            for (int i = 0; i < stride; ++i)
            {
                float u = float(i) / sides, t = float(j) / rows;
                V3 p = point(u, t);
                // Evaluate just inside the two poles of closed shapes.
                float v = std::clamp(t, .001f, .999f);
                V3 du = point(u + .0005f, v) - point(u - .0005f, v);
                V3 dv = point(u, v + .0005f) - point(u, v - .0005f);
                vertex(p, normal(cross(dv, du)), paint, weights(p));
                // UV1 follows the sweep, including around the seam. Paint the
                // strands and nails in rest space so they follow articulation.
                // Open panels have two distinct selvages. Preserve both.
                mesh.uv.push_back({loop ? std::sin(Circle * u) : u, t});
                if (!j || !i)
                    continue;
                int a = start + j * stride + i, b = a - 1;
                triangle(b - stride, b, a);
                triangle(b - stride, a, a - stride);
            }
        if (loop)
            for (int j = 1; j <= rows; ++j)
            {
                int a = start + j * stride, b = a + stride - 1;
                triangle(b - stride, b, a);
                triangle(b - stride, a, a - stride);
            }
    }

    void oval(V3 centre, V3 radii, Paint paint, int joint, int sides = 12, int rows = 8)
    {
        patch(
            distant ? std::max(4, sides / 3) : sides, distant ? std::max(3, rows / 3) : rows, paint,
            [&](float u, float v)
            {
                float a = Circle * u, b = 180 * Rad * (v - .5f), r = std::cos(b);
                return centre + V3{radii.X * r * std::sin(a), radii.Y * std::sin(b), -radii.Z * r * std::cos(a)};
            },
            [&](V3) { return Binding{joint}; });
    }

    // A section specifies horizontal radius, height, depth radius. Use one
    // continuous surface across bends so a seated knee has no open edge.
    template <class Weights>
    void loft(float x, float z, Paint paint, const vector<V3>& rings, Weights weights, int sides = 18,
              int subdivisions = 2)
    {
        // Retain every authored ring at joints and seams. Even side counts
        // keep the centre of the hem bound to both thighs at either LOD.
        if (distant)
        {
            sides = std::max(6, 2 * (sides / 5));
            subdivisions = 1;
        }
        patch(
            sides, subdivisions * (int(rings.size()) - 1), paint,
            [&](float u, float t)
            {
                V3 r = curve(rings, t);
                return V3{x + r.X * std::sin(Circle * u), r.Y, z - r.Z * std::cos(Circle * u)};
            },
            weights);
    }

    // Sweep an elliptical section along a curl, seam, bangle or spectacle rim.
    void strand(Paint paint, int joint, const vector<V3>& path, float radius, float depth, bool tapered = false,
                V3 guide = {0, 0, 1}, int sides = 10)
    {
        patch(
            distant ? 4 : sides, (distant ? 1 : 4) * (int(path.size()) - 1), paint,
            [&](float u, float t)
            {
                V3 centre = curve(path, t);
                V3 axis = normal(curve(path, t + .002f) - curve(path, t - .002f));
                V3 across = normal(cross(axis, guide)), out = cross(across, axis);
                float size = tapered ? .035f + .965f * std::pow(std::max(0.f, std::sin(t * 180 * Rad)), .61f) : 1;
                return centre +
                       (across * (radius * std::sin(Circle * u)) - out * (depth * std::cos(Circle * u))) * size;
            },
            [&](V3) { return Binding{joint}; });
    }

    void flower(V3 centre, float radius, int joint)
    {
        for (int i = 0; i < 6; ++i)
        {
            float a = Circle * i / 6;
            oval(centre + V3{.64f * radius * std::cos(a), .64f * radius * std::sin(a), 0},
                 {.4f * radius, .4f * radius, .28f * radius}, {Cream}, joint, 7, 4);
        }
        oval(centre + V3{0, 0, -.24f * radius}, {.38f * radius, .38f * radius, .27f * radius}, {Mango, Metal},
             joint, 8, 5);
    }

    void head()
    {
        auto skull = [](V3) { return Binding{2}; };
        // The upper bits also select eye and mouth shapes in the material
        // and on the phone. Keep the same landmarks at both resolutions.
        const int shape = (look * 3 + man + look / 4) % 4;
        constexpr float jaw[] = {-.075f, .097f, -.13f, .045f};
        constexpr float cheeks[] = {.028f, -.034f, -.008f, .048f};
        constexpr float bridge[] = {.78f, 1.18f, .96f, 1.08f};
        const vector<V3> profile = {{.01f, 134.4f, .01f}, {7, 135.2f, 8},      {13, 137.9f, 14},
                                    {17.1f, 142, 17},     {18.8f, 147, 18.4f}, {18.5f, 153, 18.8f},
                                    {18.3f, 159, 18.5f},  {16.3f, 165, 16},    {11.8f, 169.6f, 11.8f},
                                    {6, 172, 6},          {.01f, 173, .01f}};
        int features = (man ? 1 : 0) | (man && (!look || (look % 3 == 2 && look % 4 != 2)) ? 2 : 0) |
                       (!man && (vendor || look % 2 == 0) ? 4 : 0) | (shape << 3);
        patch(
            distant ? 24 : 80, distant ? 10 : 50, {skin.colour, Face, features},
            [&](float u, float t)
            {
                V3 r = curve(profile, t);
                // Spend more samples on the front, especially around the nose.
                float a = Circle * u - .48f * std::sin(Circle * u);
                float lower = 1 - smooth(139, 148, r.Y);
                float cheek = smooth(139, 145, r.Y) * (1 - smooth(145, 155, r.Y));
                float x = r.X * std::sin(a) * (1 + .012f * (look % 4 - 1) + jaw[shape] * lower + cheeks[shape] * cheek);
                float z = -r.Z * std::cos(a) - 1.8f * (1 - smooth(134, 155, r.Y));
                if (z < -7)
                {
                    auto bump = [&](float centre, float height, float w, float h)
                    {
                        float dx = (std::abs(x) - centre) / w, dy = (r.Y - height) / h;
                        return std::exp(-dx * dx - dy * dy);
                    };
                    float nose = 2.06f * bump(0, 147.2f, 1.78f, 1.54f) +
                                 bridge[shape] * bump(0, 149, 1.36f, 3.8f) + .53f * bump(1.62f, 146.6f, .83f, .85f);
                    float orbit = .53f * bump(7.4f, 156, 4.2f, 1.8f) - .68f * bump(7.4f, 151.6f, 4.1f, 2.85f);
                    float lips = .52f * bump(0, 142, 4.2f, 1.6f) + .37f * bump(0, 138.2f, 4.1f, 1.3f);
                    z -= smooth(7, 13, -z) * (nose + orbit + lips + .98f * bump(9.5f, 146, 5.1f, 3.4f));
                }
                return V3{x, r.Y, z};
            },
            skull);
        loft(0, 0, skin, {{6, 123, 6}, {5.8f, 128, 5.8f}, {5.6f, 135, 5.6f}, {6, 140, 6}},
             [](V3 p) { return Binding{1, 2, smooth(130, 139, p.Y)}; });
        for (float s : {-1.f, 1.f})
        {
            oval({18.1f * s, 147, -.9f}, {3.8f, 4.55f, 2.76f}, skin, 2, 18, 12);
            oval({19.2f * s, 147, -2.53f}, {1.85f, 2.4f, 1.05f}, {0xab543c, Skin}, 2);
            if (!man)
            {
                oval({19 * s, 143.7f, -3}, {.9f, .9f, .82f}, {Gold, Metal}, 2);
                oval({19 * s, 142.5f, -3}, {.29f, .93f, .29f}, {Gold, Metal}, 2, 8, 5);
                loft(19 * s, -3, {Gold, Metal},
                     {{.1f, 139.9f, .1f}, {1.73f, 140.3f, 1.73f}, {1.3f, 141, 1.3f}, {.1f, 141.9f, .1f}}, skull,
                     12);
                oval({19 * s, 139.85f, -3}, {.5f, .55f, .5f}, {Butter, Metal}, 2, 8, 5);
            }
        }
        if (!vendor && look && (look % 4 == 1 || look == 7 || (man && look % 4 == 2)))
            glasses();
        hairstyle();
    }

    void glasses()
    {
        Paint frame{0x302033};
        for (float s : {-1.f, 1.f})
        {
            vector<V3> rim;
            for (int i = 0; i <= 16; ++i)
            {
                float a = i * Circle / 16;
                float x = 7.6f + 6.22f * std::cos(a);
                rim.push_back({s * x, 151 + 6.12f * std::sin(a), -20.6f + .021f * x * x});
            }
            strand(frame, 2, rim, .38f, .42f, false, {0, 0, 1}, 6);
            strand(frame, 2, {{s * 13.65f, 151.4f, -16.7f}, {s * 17, 151.4f, -13}, {s * 19, 151, -1}}, .39f, .43f,
                   false, {0, 1, 0}, 6);
        }
        strand(frame, 2, {{-1.46f, 151.4f, -20.6f}, {0, 152, -20.9f}, {1.46f, 151.4f, -20.6f}}, .4f, .42f);
    }

    void hairstyle()
    {
        auto skull = [](V3) { return Binding{2}; };
        float flip = look % 2 ? -1.f : 1.f;
        // Cap with a curved hairline, dipping behind the ears into the nape.
        patch(
            distant ? 16 : 44, distant ? 6 : 18, hair,
            [&](float u, float t)
            {
                float a = Circle * u;
                float edge = -.84f + 1.29f * smooth(-.12f, .86f, std::cos(a)) + .05f * std::sin(3 * a);
                float b = edge + (1.569f - edge) * t;
                float tuft = .36f * std::cos(11 * a + 3 * b) * std::cos(b);
                return V3{(20.1f + tuft) * std::sin(a) * std::cos(b), 155.8f + 19.7f * std::sin(b),
                          .82f - (20.62f + tuft) * std::cos(a) * std::cos(b)};
            },
            skull);
        if (cut == Cut::Covered)
        {
            // A tucked hair mass inside a folded scarf. The crown and
            // face opening turn with the head, the bib stays on the chest.
            patch(distant ? 20 : 48, distant ? 9 : 28, edging,
                  [](float u, float t)
                  {
                      float a = Circle * u, front = smooth(.39f, .86f, std::cos(a));
                      float h = 126 + 37 * front;
                      float y = h + t * (178 - h);
                      float r = std::sqrt(std::max(0.f, 1 - std::pow(std::max(0.f, (y-154)/24), 2.f)));
                      float fold = (1 - smooth(127, 159, y)) * (.8f * std::sin(10*a) - 3);
                      return V3{(23.6f*r+fold)*std::sin(a), y, 1-(24*r+fold)*std::cos(a)};
                  }, skull);
            // Taper the side folds under the chin and fan them out
            // across the front, leaving one corner hanging lower.
            patch(distant ? 18 : 44, distant ? 6 : 20, edging,
                  [](float u, float t)
                  {
                      const float a = Circle*u, x = std::sin(a);
                      const float front = smooth(-.2f, .94f, std::cos(a));
                      const float low = 125 - front*(16 + 10*x);
                      const float fold = std::sin(5*a + 12*t);
                      const float width = 18 + 2*std::sin(3.14f*t) - 3*t*t;
                      const float depth = 16 + 2*t + .74f*fold;
                      return V3{width*x, low + (137.5f-low)*t, -depth*std::cos(a)};
                  }, [](V3 p) { return Binding{1, 2, smooth(125, 140, p.Y)}; });
            return;
        }
        for (float s : {-1.f, 1.f})
            strand(hair, 2,
                   {{15 * s, 167, -8}, {18 * s, 159, -6.2f}, {17.6f * s, 152, -5.9f}, {17.3f * s, 148.5f, -5}},
                   2.3f, 2.62f, true);
        auto curl = [&](vector<V3> path, float radius, float depth)
        {
            for (auto& p : path)
                p.X *= flip;
            strand(hair, 2, path, radius, depth, true, {0, 0, 1}, 14);
        };
        // Smaller locks break the edge of each large mass. The distant
        // cap and fringe keep their full silhouette without these wisps.
        auto wisp = [&](const vector<V3>& path, float radius)
        {
            if (!distant)
                curl(path, radius, radius * .82f);
        };
        const bool bun = !man && (vendor || look % 3 == 0);
        if (cut == Cut::Cycle)
        {
            // Tuck the wave under the peak, keeping the low fringe.
            curl({{-14,158,-9}, {-10,162,-14}, {-3,164,-16}, {6,164,-16}, {15,160,-9}}, 3, 3);
            return;
        }
        if (man && look % 3 == 1)
        {
            // Two staggered rows keep the round fringe full in profile.
            for (int i = -3; i <= 3; ++i)
            {
                float d = i * i;
                oval({5.6f * i, 172.8f - 1.33f * d, -5.5f + .34f * d}, {6.5f, 6.4f, 7.2f}, hair, 2, 14, 10);
                oval({5.48f * i, 165.7f - .63f * d + .77f * std::sin(4.f * i), -14.f + .78f * d},
                     {5.35f, 5.94f, 6.3f}, hair, 2, 14, 10);
                if (std::abs(i) < 3)
                {
                    float x = 5.48f * i, y = 165.7f - .63f * d, z = -14.f + .78f * d;
                    wisp({{x-4,y+2,z-3}, {x-1,y+4,z-5}, {x+3,y+1,z-5.3f},
                          {x+2,y-4,z-5}, {x-1,y-5,z-4}, {x-2,y-2,z-5}}, 1.46f);
                }
            }
        }
        else if (man && look % 3 == 2)
        {
            // Cropped sides below a lifted wave.
            curl({{-18, 158, -4}, {-13, 166, -9}, {-5, 170, -12}, {5, 172, -10}, {15, 170, -6}, {19, 163, -3}},
                 6.75f, 7);
            curl({{-16, 159, -9}, {-9, 164, -14}, {0, 166, -15}, {9, 168, -14}, {17, 173, -11}}, 3.35f, 4.45f);
            curl({{5, 165, -13}, {12, 165, -12}, {17, 162, -9}, {19, 154, -4}}, 3.63f, 4.73f);
            wisp({{-16, 158, -10}, {-8, 162, -18}, {2, 163, -19}, {13, 169, -16}, {17, 174, -12}}, 1.26f);
            wisp({{-8, 172, -12}, {0, 177, -9}, {12, 177, -5}, {18, 170, -2}}, 1.58f);
        }
        else if (bun || (!man && look % 3 == 1))
        {
            // Centre part with two low arcs sweeping back behind the ears.
            for (float s : {-1.f, 1.f})
            {
                curl({{0, 166, -14}, {6 * s, 169, -13}, {14 * s, 165, -8}, {19 * s, 156, -3}, {19 * s, 149, 3}},
                     5.24f, 6.f);
                curl({{0, 168, -13}, {4 * s, 164, -16}, {11 * s, 161, -14}, {17 * s, 157, -9}, {18 * s, 151, -4}},
                     2.87f, 3.48f);
                wisp({{0,166,-15}, {4*s,163,-19}, {12*s,159,-17}, {16*s,155,-12}, {17*s,150,-8}}, 1.13f);
                wisp({{2*s,170,-15}, {8*s,170,-18}, {16*s,164,-12}, {20*s,155,-6}}, 1.46f);
                wisp({{16*s,158,-8}, {19*s,154,-8}, {18*s,149,-7}, {19*s,146,-6}}, .89f);
            }
        }
        else
        {
            // Rafi's offset part, swept forelock and short loose curl.
            curl({{7, 166, -10}, {2, 171, -11}, {-7, 171, -10}, {-16, 166, -7}, {-19, 157, -2}}, 5.3f, 6.6f);
            curl({{6, 167, -12}, {1, 167, -15.3f}, {-8, 164, -15.2f}, {-15, 161, -11}, {-19, 156, -5}}, 3.62f,
                 4.28f);
            curl({{5, 165, -11}, {10, 168, -12}, {16, 164, -9}, {19, 157, -4}, {18, 152, -2}}, 4.6f, 5.3f);
            curl({{0, 167, -15}, {-4, 164, -17}, {-9, 162, -16.4f}, {-12, 159, -15}}, 1.17f, 1.53f);
            wisp({{5,166,-15}, {-2,164,-19}, {-7,160,-18}, {-9,157,-16}}, 1.42f);
            wisp({{7,166,-13}, {0,171,-17}, {-11,169,-15}, {-18,161,-8}}, 1.72f);
            wisp({{6,166,-13}, {11,164,-17}, {16,159,-12}, {18,151,-7}}, 1.25f);
            wisp({{-12,170,-9}, {-4,176,-10}, {4,177,-9}, {8,174,-8}}, .98f);
        }
        if (bun)
        {
            // Jasmine along one edge of a high coiled bun.
            oval({-13 * flip, 169.5f, 10}, {11, 10.2f, 10.6f}, hair, 2, 24, 16);
            curl({{-21, 166, 6}, {-22, 174, 7}, {-16, 179, 9}, {-9, 178, 11}, {-4, 171, 13}}, 2.93f, 4.2f);
            for (int j = 0; j < 5; ++j)
                flower({(-22.6f + 1.76f * j) * flip, 162.6f + 2.58f * j, 1.4f}, j == 2 ? 2.27f : 1.91f, 2);
            flower({16.4f * flip, 160, -12.6f}, 2.53f, 2);
            flower({18.6f * flip, 157.4f, -10.1f}, 1.55f, 2);
        }
        else if (!man)
        {
            for (float s : {-1.f, 1.f})
            {
                if (look % 3 == 1)
                    curl({{13 * s, 164, 4},
                          {18 * s, 156, 6},
                          {19 * s, 144, 5},
                          {18 * s, 136, 7},
                          {13 * s, 131, 10}},
                         5.15f, 7.6f);
                else
                    curl({{13 * s, 164, 4},
                          {17 * s, 156, 6},
                          {19 * s, 149, 6},
                          {17 * s, 139, 7},
                          {23 * s, 134, 4},
                          {27 * s, 136, 2}},
                         6.54f, 8);
            }
            oval({0, 146, 12}, {18, 16, 9}, hair, 2, 24, 14);
        }
    }

    void arm(int side)
    {
        float s = side ? 1.f : -1.f, x = 18.7f * s;
        int upper = 4 + side, forearm = 6 + side, hand = 8 + side;
        auto bend = [&](V3 p) { return Binding{forearm, upper, smooth(90, 104, p.Y)}; };
        float cuff = cut == Cut::Covered ? 74 : cut == Cut::Cycle ? 108 :
                     cut == Cut::Shirt ? 81 : vendor ? 102 : look % 3 == 1 ? 111 : 92;
        // End the skin just inside the cuff. A buried forearm can otherwise
        // cut through the bent sleeve when the player carries a bag.
        vector<V3> arm = {{2.9f, 68, 3.3f}, {3.78f, 73, 4.13f}};
        if (cuff > 85)
            arm.push_back({4.77f, 85, 4.89f});
        if (cuff > 98)
            arm.push_back({5.29f, 96, 5.52f});
        arm.push_back({5.36f, cuff + 1, 5.52f});
        arm.push_back({3.1f, cuff + 3, 3.1f});
        loft(x, 0, skin, arm, bend);
        loft(x, 0, {fabric.colour, Sleeve, fabric.detail},
             {{5.6f, cuff - .3f, 5.6f},
              {6.57f, cuff, 6.7f},
              {6.8f, cuff + 2, 7},
              {7.3f, 117, 7.47f},
              {7.05f, 124, 7.26f},
              {5.1f, 128, 5.1f},
              {.01f, 130, .01f}},
             bend);
        loft(x, 0, {edging.colour, Trim, 1},
             {{6.6f, cuff, 6.8f},
              {7.03f, cuff + .43f, 7.21f},
              {7.12f, cuff + 2.84f, 7.32f},
              {6.75f, cuff + 3.2f, 6.9f}},
             bend);
        if (!man && cut != Cut::Covered)
            for (int i = 0; i < 2; ++i)
            {
                float y = 75.5f + i * 1.7f;
                loft(x, 0, {Gold, Metal}, {{4.14f, y - .58f, 4.8f}, {4.68f, y, 5.04f}, {4.25f, y + .58f, 4.8f}},
                     bend, 14);
            }
        // Keep the heel of the palm at the old wrist. The inner pads
        // support the dish 3 cm above the pivot when rolled palm up.
        loft(x, -1.4f, skin, {{0,59.8f,0}, {2.37f,61,3.82f}, {3,63.8f,4.67f},
                              {3.09f,66.4f,4.58f}, {2.91f,70,3.7f}, {2.7f,72,3.12f}},
             [hand](V3) { return Binding{hand}; }, 16);
        oval({x - 1.32f*s, 65.5f, -3.45f}, {1.88f, 3.87f, 2.38f}, skin, hand);
        for (int i = 0; i < 4; ++i)
        {
            float z = -4.58f + 2.13f * i, y = 55.72f + .43f * (i - 1) * (i - 1);
            float width = i == 3 ? .88f : 1.f;
            // Rounded pads, two knuckles and a shallow relaxed curl. UV1
            // runs from the fingertip to the web between the fingers.
            const vector<V3> rings = {{0,y,0}, {.87f,y+.58f,.91f}, {.98f,y+1.48f,.97f},
                                      {.95f,y+2.1f,.94f}, {1.09f,60.36f,1.02f}, {1.34f,62.5f,1.09f},
                                      {.85f,64.4f,.82f}};
            patch(distant ? 4 : 10, distant ? 4 : 12, {skin.colour, Skin, i + 1},
                  [&](float u, float t)
                  {
                      V3 r = curve(rings, t);
                      float bend = 1 - smooth(y, 62.5f, r.Y);
                      return V3{x - s * (1.22f * bend + .14f * i) + r.X * width * std::sin(Circle*u),
                                r.Y, z - r.Z * width * std::cos(Circle*u)};
                  }, [hand](V3) { return Binding{hand}; });
        }
        strand({skin.colour, Skin, 5}, hand,
               {{x, 69, -3}, {x - .94f * s, 66, -5.12f}, {x - 1.7f * s, 63, -6.25f},
                {x - 2.72f * s, 61, -6.3f}, {x - 3.23f * s, 60.5f, -6}}, 1.61f, 1.51f, true);
    }

    bool saree() const { return !man && !vendor && look % 4 == 0; }
    bool panjabi() const { return man && !vendor && look % 3 != 1; }
    bool wrap() const { return cut == Cut::Cycle || cut == Cut::Wrap; }
    bool longSkirt() const { return saree() || wrap() || cut == Cut::Covered; }
    float hemHeight() const
    {
        if (cut == Cut::Office) return 82;
        if (wrap() || cut == Cut::Shirt) return 75;
        if (cut == Cut::Covered) return 16;
        return vendor ? 71 : saree() ? 16 : look % 3 == 1 ? 79 : man ? 59 : 63;
    }

    Binding drape(V3 p) const
    {
        if (p.Y >= 91)
            return {0, 1, smooth(91, 109, p.Y)};
        // Smoothly bridge the two legs across the front and back pleats.
        // At the knee both sides need independent thigh and calf weights.
        float right = smooth(-8, 8, p.X);
        if (longSkirt() && p.Y <= 61)
            return {12, 10, smooth(42, 61, p.Y), 11, right, 13, right};
        return {0, 10, smooth(91, longSkirt() ? 67 : hemHeight() + 4, p.Y), 11, right};
    }

    void leg(int side)
    {
        float x = side ? 9.3f : -9.3f;
        auto knee = [&](V3 p) { return Binding{12 + side, 10 + side, smooth(42, 61, p.Y)}; };
        auto shoe = [&](V3) { return Binding{14 + side}; };
        constexpr int trousers[] = {0x302d43, 0x293c59, 0x643945, 0x345351, 0xf5ddba};
        Paint cloth{vendor ? trousers[0] : trousers[(look + man * 4) % 5], Cotton};
        // End the hidden portion of each leg inside the tunic. The cloth
        // over the pelvis turns more slowly than a lifted knee.
        const float hem = hemHeight();
        if (wrap())
            loft(x, 0, skin, {{5.4f, 7, 5.4f}, {5.7f, 15, 5.5f}, {6.4f, 29, 6.6f}, {.1f, 33, .1f}}, knee);
        else if (longSkirt())
            loft(x, 0, cloth, {{6.3f, 9, 6.3f}, {6.7f, 13, 6.7f}, {6.4f, 20, 6.4f}, {.01f, 22, .01f}}, knee);
        else
            loft(x, 0, cloth,
                 {{6.3f, 9, 6.3f},
                  {7.17f, 11, 7.15f},
                  {6.85f, 16, 6.93f},
                  {7.6f, 33, 7.8f},
                  {7.27f, 48, 7.68f},
                  {7.64f, 53, 8.13f},
                  {7.75f, hem, 8.6f},
                  {7.4f, hem + 3, 8.3f},
                  {.01f, hem + 6, .01f}},
                 knee);
        loft(x, -4.7f, {0x472736},
             {{.01f, .12f, .01f},
              {7.6f, .2f, 12.68f},
              {8.2f, 1.55f, 13.57f},
              {8.17f, 2.73f, 13.6f},
              {7.6f, 3.61f, 12.8f}},
             shoe);
        loft(x, -4.7f, {0xae633c}, {{8.16f, 2.61f, 13.56f}, {8.29f, 3, 13.73f}, {8, 3.55f, 13.34f}}, shoe);
        if (cut != Cut::Original && cut != Cut::Office && cut != Cut::Polo)
        {
            // Open toe, separate instep and forefoot bands. Both stay
            // rigidly on the sole as the ankle rolls over the pedal.
            loft(x, -4, skin, {{7,3,12.6f}, {7.3f,5,12.7f}, {6.4f,7.4f,11}, {5,9,7}, {.1f,10,.1f}}, shoe);
            for (float z : {-11.f, -4.f})
                strand({0x543037}, 14+side,
                       {{x-7,3,z}, {x-6.3f,7,z}, {x, z < -8 ? 8.9f : 10.1f,z}, {x+6.3f,7,z}, {x+7,3,z}},
                       .87f, 1.85f);
            return;
        }
        loft(x, -4.7f, {cut == Cut::Office ? 0x241f30 : man ? 0x683a31 : 0x8c373c},
             {{7.76f, 3.1f, 13.19f},
              {7.98f, 5.06f, 13.27f},
              {7.23f, 8, 12.1f},
              {6.32f, 10.32f, 9.28f},
              {.01f, 11.75f, .01f}},
             shoe);
        strand(
            {cut == Cut::Office ? 0x443242 : 0xce854e}, 14 + side,
            {{-6 + x, 7.2f, -10}, {x - 3, 9.55f, -11}, {x, 10.05f, -11}, {3 + x, 9.55f, -11}, {6 + x, 7.2f, -10}},
            .45f, 1.26f);
    }

    void clothes()
    {
        const float hem = hemHeight();
        auto dress = [&](V3 p) { return drape(p); };
        auto chest = [](V3) { return Binding{1}; };
        // A single wrap runs from the shoes over both knees into the waist.
        // Keep the same hip, chest and shoulder sections for the overlays.
        if (wrap())
        {
            // Keep the lower wrap continuous across both moving knees.
            // The top lies under the untucked shirt, with no lining disc
            // crossing the thighs as the rider bends forward.
            loft(0, 0, {cut == Cut::Cycle ? 0x549687 : 0x964558, Lungi},
                 {{21,27,12}, {21,31,12}, {20,42,12}, {19,50,12}, {19,56,12},
                  {19,61,12}, {19,69,13}, {19,76,13}, {18,82,12}}, dress, 40, 3);
        }
        vector<V3> shape = saree() || cut == Cut::Covered ?
            vector<V3>{{22, hem, 13}, {21.8f, 21, 12.8f}, {20, 42, 11.4f}, {19, 50, 11.7f},
                       {19.3f, 56, 12}, {19.6f, 61, 12.3f}, {20, 69, 13}, {19.7f, 78, 13.4f}} :
            vector<V3>{{20.2f, hem, 14.73f}, {20.5f, hem + 2.25f, 14.91f}};
        // Keep the spline from doubling back at the narrow braid when
        // the next hip ring would otherwise be more than 25 cm away.
        if (hem < 71 && !longSkirt())
            shape.push_back({20.3f, hem + 10, 14.8f});
        const int hip = int(shape.size());
        shape.insert(shape.end(), {{19.7f, 89, 14.31f}, {17.29f, 101, 13.71f}, {17.78f, 114, 14.03f},
                                   {19.3f, 122, 12.25f}, {18.43f, 126, 10.6f}, {13.54f, 129.5f, 8.48f}, {6, 131, 6}});
        if (cut == Cut::Office)
        {
            shape[0] = {16, hem, 11};
            shape[1] = {17, hem + 2, 12};
            shape[hip] = {18.4f, 89, 13.4f};
        }
        const int sections = int(shape.size()) - 1;
        const int steps = distant ? 1 : 4;
        auto surface = [&](V3 r, float a, float depth)
        {
            float front = smooth(.79f, 1, std::cos(a));
            float pleats = saree() ? front * (1 - smooth(82, 100, r.Y)) *
                                         (1.05f + (distant ? 0.f : .94f * std::cos(20 * a + .012f * r.Y))) : 0;
            float gather = .44f * std::sin(8 * a + .046f * r.Y) * (1 - smooth(hem, 104, r.Y));
            return V3{(r.X + depth + gather) * std::sin(a), r.Y,
                      -(r.Z + depth + gather + pleats) * std::cos(a)};
        };
        const int sides = (saree() || cut == Cut::Covered) ? (distant ? 20 : 64) : (distant ? 12 : 32);
        patch(sides, sections * steps, cut == Cut::Covered ? Paint{fabric.colour, Abaya} :
              saree() ? Paint{fabric.colour, Saree} : fabric,
              [&](float u, float t) { return surface(curve(shape, t), Circle * u, 0); }, dress);
        if (!saree() && cut != Cut::Covered)
        {
            if (cut == Cut::Office)
            {
                // A continuous trouser yoke closes the gap between both
                // thighs. The belt stays above the main hip flexion.
                auto waist = [](V3 p)
                {
                    return Binding{0, 10, smooth(87, 76, p.Y), 11, smooth(-8, 8, p.X)};
                };
                loft(0, 0, {0xf5ddba, Cotton}, {{16,76,9}, {18,79,12}, {19,83,14}, {19,89,14}},
                     waist, 32);
                loft(0, 0, {0x43303a}, {{19,86,14}, {19.7f,87,14.7f}, {19.6f,90,14.7f}, {18,91,13}},
                     [](V3) { return Binding{0}; }, 32);
                oval({0,88,-14.7f}, {3.1f,1.85f,.62f}, {Gold, Metal}, 0);
            }
            else if (!wrap())
                loft(0, 0, {0x372737, Cotton}, {{.01f, hem + 2, .01f}, {19.9f, hem + 2.5f, 14.48f}}, dress, 32);
            if (cut != Cut::Office)
                patch(sides, steps, edging, [&](float u, float t)
                      { return surface(curve(shape, t / sections), Circle * u, .34f); }, dress);
        }
        loft(0, 0, fabric, {{7.6f, 129, 7.45f}, {7.63f, 131, 7.33f}, {7.25f, 132.71f, 7.12f}, {5.62f, 133, 5.58f}},
             chest, 24);
        loft(0, 0, {edging.colour, Trim, 2}, {{7.67f, 131.8f, 7.39f}, {7.5f, 132.45f, 7.31f}, {7.09f, 132.87f, 7.13f}}, chest, 24);
        auto panel = [&](Paint paint, int start, int end, auto edges, float depth)
        {
            patch(
                distant ? 8 : 20, (end - start) * steps, paint,
                [&](float u, float t)
                {
                    V3 r = curve(shape, (start + t * (end - start)) / sections);
                    V2 x = edges(r.Y);
                    float a = x.X + (x.Y - x.X) * u;
                    float fold = paint.finish == Border ? .39f * std::cos(6 * Circle * u + t) : 0;
                    return surface(r, a, depth + fold);
                },
                dress, false);
        };
        if (vendor)
        {
            // Bottle-green apron, neck straps and a flower below the bib.
            for (float s : {-1.f, 1.f})
                strand({Bottle}, 1,
                       {{s * 10, 115, -11},
                        {s * 9.3f, 125, -11},
                        {s * 9.2f, 130.9f, -6},
                        {s * 9, 131.4f, 2},
                        {s * 11, 124, 9}},
                       1.48f, .69f, false, {1, 0, 0});
            panel(
                {Bottle, Apron}, 0, hip + 3,
                [](float h)
                {
                    float width = 1.38f - .72f * smooth(96, 108, h);
                    return V2{-width, width};
                },
                .77f);
            flower({0, 111, -15}, 3.48f, 1);
        }
        else if (saree())
        {
            // A gold-edged pallu travelling diagonally over Maya's shoulder.
            panel(
                {look ? fabric.colour : 0xe13e3b, Border}, hip - 1, hip + 5,
                [](float h)
                {
                    float a = -.69f + 1.68f * smooth(83, 132, h);
                    float width = .81f - .35f * smooth(90, 124, h);
                    return V2{a - width, a + width};
                },
                1.23f);
            strand({Gold, Metal}, 1,
                   {{-7, 130, -5},
                    {-7, 125, -11.7f},
                    {-3, 120, -13.9f},
                    {0, 119, -14.46f},
                    {4, 121, -13.6f},
                    {7, 126, -11},
                    {7, 130, -5}},
                   .38f, .38f);
            oval({0, 118.2f, -14.56f}, {1.14f, 1.41f, .75f}, {Gold, Metal}, 1);
        }
        else if (look % 3 != 1 || cut == Cut::Polo || cut == Cut::Shirt || cut == Cut::Office)
        {
            // A folded button stand sits proud of the front. Its facing
            // follows the chest rings all the way up into the collar.
            panel({fabric.colour, Placket, int(panjabi() && !wrap())},
                  cut == Cut::Polo ? hip + 2 : cut == Cut::Office ? hip :
                  wrap() || cut == Cut::Shirt ? 0 : hip + 1, hip + 5,
                  [](float) { return V2{-.158f, .158f}; }, .48f);
            for (V3 p : {V3{0, 128, -9.89f}, V3{0, 123, -12.1f}, V3{0, 118, -13.7f}, V3{0, 113, -14.11f}})
                oval(p + V3{0, 0, -.52f}, {.69f, .69f, .53f}, {Gold, Metal}, 1, 10, 6);
        }
        else
        {
            // Short everyday shirts have a sewn pocket with a turned lip.
            panel({fabric.colour, Placket, 2}, hip + 2, hip + 3,
                  [](float) { return V2{-.72f, -.27f}; }, .44f);
        }

        if (cut == Cut::Cycle)
        {
            loft(0, 0, {0x263044}, {{21,165,21}, {21.2f,169,21}, {16,176,17}, {9,180,10}, {.1f,181,.1f}},
                 [](V3) { return Binding{2}; }, 32);
            oval({0,166,-17}, {17,1.6f,11}, {0x343d58}, 2, 28, 8);
        }
        if (cut == Cut::Office || cut == Cut::Polo || cut == Cut::Shirt || wrap())
        {
            for (float s : {-1.f,1.f})
                patch(5, 5, edging, [s](float u, float t)
                {
                    return V3{s*(2+8*u+t*(4-5*u)), 131-2*u-t*(10-4*u), -10+2*u-t*(5-2*u)};
                }, chest, false);
        }
        if (cut == Cut::Office)
        {
            // Keep both runs of the strap on the torso. The pouch rides
            // behind the elbow above the fold of the seated hip.
            const Paint leather{0x492936};
            strand(leather, 1, {{-14,96,14}, {1,111,16}, {11,126,10}, {12,131,1}, {10,128,-10},
                   {4,119,-15}, {-6,107,-15}, {-13,98,-10}, {-17.9f,95,0}, {-15,94,11}},
                   1.65f, .7f, false, {0,1,0});
            loft(-13, 13, leather, {{.1f,85,.1f}, {9,86,4}, {10,96,4.4f}, {9,101,4}, {.1f,102,.1f}}, chest);
            oval({-13,97,16}, {9,5,2.2f}, {0x884837}, 1);
            oval({-13,94,18}, {1,1,.6f}, {Gold, Metal}, 1);
        }
        if (!man && !vendor && cut != Cut::Covered && (saree() || look % 2))
        {
            // Fold a pallu or orna over the shoulder. Keep the free end
            // above the hip pivot and inside the elbow line.
            Paint scarf{saree() ? (look ? fabric.colour : 0xe13e3b) : edging.colour, Scarf, int(saree())};
            const vector<V3> inner = {{-3,96,17}, {0,108,16}, {2,120,14.5f}, {4,128,11},
                                      {6,132,5}, {6,132,-4}, {5,129,-10}, {3,124,-13.8f}};
            const vector<V3> outer = {{12,98,14}, {13,108,12.8f}, {14,120,11}, {15,127,8},
                                      {16,131,4}, {16,131,-4}, {15,128,-8}, {13,124,-11}};
            const int tails = cut == Cut::TwinOrna ? 2 : 1;
            for (int i = 0; i < tails; ++i)
                patch(distant ? 6 : 16, distant ? 7 : 28, scarf,
                  [&](float u, float t)
                  {
                      V3 p = curve(inner, t) * (1-u) + curve(outer, t) * u;
                      if (tails == 2)
                          p.X = (i ? -1 : 1) * (6 + .65f*p.X);
                      if (cut == Cut::Print)
                          p.X = -p.X;
                      p.Z += (.58f * std::cos(3 * Circle * u + t) + .72f) * (1 - 2 * smooth(.52f, .79f, t));
                      return p;
                  }, dress, false);
            if (!saree())
            {
                // Gather the other end into a soft cowl across the chest.
                patch(distant ? 10 : 32, distant ? 3 : 8, {edging.colour, Scarf, 2},
                      [](float u, float t)
                      {
                          float x = 2 * u - 1;
                          return V3{x * (10 + 5*t), 116 + 9*t + (14 - 9*t)*x*x,
                                    -16.6f + (10 + 2*t)*x*x - .68f*std::sin(4*Circle*t)};
                      }, chest, false);
            }
        }
    }
};

inline Mesh build(int design, bool distant = false, bool street = false)
{
    Character person(design, distant, street);
    person.head();
    person.clothes();
    for (int side : {0, 1})
    {
        person.arm(side);
        person.leg(side);
    }
    return std::move(person.mesh);
}
} // namespace Dhaka::Cast
