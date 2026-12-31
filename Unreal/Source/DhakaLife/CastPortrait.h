#pragma once
#include "Cast.h"

namespace Dhaka::Cast
{
// A small orthographic pass over the actual head and collar. Keep the
// silhouettes and dyes of the mesh, with simplified ink at phone scale.
inline Tint portraitInk(float x, float y, int features, Tint skin, Tint hair)
{
    x = std::abs(x);
    if ((features & 2) && y < 138 + 6 * smooth(3, 17, x))
        return hair;
    if ((features & 4) && x * x + (y - 158) * (y - 158) < 1.4f)
        return rgb(0xb31c2b);
    const int shape = features >> 3;
    const float spacing = shape == 2 ? -.48f : shape == 3 ? .38f : 0.f;
    constexpr float lift[] = {.43f, .16f, .62f, -.17f};
    float u = x - 7.4f - spacing, v = y - 151 - lift[shape] * u / 3.6f;
    if (std::abs(u) < 3.9f && std::abs(v - 6 + .064f * u * u) < .84f)
        return rgb(0x37212b);
    if (u * u + 1.2f * v * v < 15)
    {
        if ((u + 1) * (u + 1) + (v - 1) * (v - 1) < .75f)
            return rgb(0xffffff);
        if (u * u + .82f * v * v < 7.7f)
            return rgb(v < -1.2f ? 0x623021 : 0x21141c);
        return rgb(v > 2.5f ? 0x281923 : 0xfff5e5);
    }
    if (x < (shape == 1 ? 5.22f : shape == 3 ? 4.29f : 4.7f) && y < 142 + .05f * x * x && y > 139 + .18f * x * x)
        return rgb(y > 141 + .07f * x * x ? 0xfff6ec : 0x872231);
    return skin;
}

inline Image portrait(int member, Look look, Tint fabric, Tint trim)
{
    Character person(member + look.design * 2);
    person.head();
    person.clothes();
    const Mesh& m = person.mesh;
    const Tint hair = rgb(look.hair ? HairDyes[look.hair] : person.hair.colour);
    constexpr int n = 192;
    constexpr float zoom = n / 58.f;
    Image result{n, vector<uint8_t>(n * n * 4)};
    vector<float> depth(n * n, 100);
    vector<V3> screen;
    screen.reserve(m.verts.size());
    for (size_t i = 0; i < m.verts.size(); ++i)
    {
        V3 p = m.verts[i] * 100;
        for (auto weight : m.weights[i])
            if ((weight >> 11) == 2)
                p.Y -= Proportions::NeckDrop * (weight & 2047) / 2047;
        screen.push_back({n * .5f + p.X * zoom, (p.Y - 126) * zoom, p.Z});
    }
    for (size_t i = 0; i < m.tris.size(); i += 3)
    {
        int a = m.tris[i], b = m.tris[i + 1], c = m.tris[i + 2];
        V3 p = screen[a], q = screen[b], r = screen[c];
        V3 e = q - p, f = r - p;
        float det = e.X * f.Y - e.Y * f.X;
        if (std::abs(det) < .0001f)
            continue;
        int x0 = std::max(0, int(std::min({p.X, q.X, r.X})));
        int x1 = std::min(n - 1, int(std::max({p.X, q.X, r.X})));
        int y0 = std::max(0, int(std::min({p.Y, q.Y, r.Y})));
        int y1 = std::min(n - 1, int(std::max({p.Y, q.Y, r.Y})));
        int part = int(m.dye[a].X);
        Tint base = m.colors[a];
        if (part == Hair)
            base = hair;
        int style = int(m.dye[a].Y);
        if (fabric.A && (part == Main || part == Border || part == Saree || part == Placket ||
                         (part == Scarf && style == 1)))
            base = fabric;
        if (trim.A && (part == Trim || (part == Scarf && style != 1)))
            base = trim;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
            {
                float dx = x + .5f - p.X, dy = y + .5f - p.Y;
                float u = (dx * f.Y - dy * f.X) / det, v = (dy * e.X - dx * e.Y) / det;
                if (u < 0 || v < 0 || u + v > 1)
                    continue;
                int k = y * n + x;
                float z = p.Z + e.Z * u + f.Z * v;
                if (z >= depth[k])
                    continue;
                depth[k] = z;
                V3 normal = m.normals[a] * (1 - u - v) + m.normals[b] * u + m.normals[c] * v;
                float light = .89f + .23f * normal.dot({-.35f, .6f, -.72f});
                Tint ink = part == Face ? portraitInk((x + .5f - n * .5f) / zoom, 126 + (y + .5f) / zoom,
                                                      int(m.dye[a].Y), base, hair)
                                        : base;
                auto channel = [&](uint8_t t) { return uint8_t(std::min(255.f, t * light + 3)); };
                result.bytes[4 * k] = channel(ink.R);
                result.bytes[4 * k + 1] = channel(ink.G);
                result.bytes[4 * k + 2] = channel(ink.B);
                result.bytes[4 * k + 3] = 255;
            }
    }
    return result;
}
} // namespace Dhaka::Cast
