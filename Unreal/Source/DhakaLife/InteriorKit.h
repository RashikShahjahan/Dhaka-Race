#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
// Vertex-painted fittings for both homes and shops. All dimensions are in
// metres, Y up. Build each finished room once, including its rounded edges.
struct InteriorKit
{
    Mesh& m;
    explicit InteriorKit(Mesh& mesh) : m(mesh) {}

    void quad(V3 a, V3 b, V3 c, V3 d, V3 normal, int colour, int finish = 255)
    {
        int start = int(m.verts.size());
        m.verts.insert(m.verts.end(), {a, b, c, d});
        m.colors.insert(m.colors.end(), 4, rgb(colour, finish));
        m.normals.insert(m.normals.end(), 4, normal);
        m.uv.insert(m.uv.end(), {{0, 0}, {1, 0}, {1, 1}, {0, 1}});
        join(start, start + 1, start + 2, start + 3);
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

    // Loft a rounded rectangle between two flat faces. Adjacent arcs share
    // their end normals, including the bevel where the sides meet the top.
    void roundbox(float x, float y, float z, float w, float h, float depth, float radius, int colour,
                  int finish = 255, int segments = 2)
    {
        float r = std::min(radius, .49f * std::min({w, h, depth}));
        int previous = 0;
        const int stride = segments + 1;
        for (int row = -stride; row <= stride; ++row)
        {
            if (!row)
                continue;
            bool cap = std::abs(row) == stride;
            float angle = (row - (row < 0 ? -1 : 1)) * (90 * Rad / segments);
            int start = int(m.verts.size());
            for (int corner = 0; corner < 4; ++corner)
            {
                float cx = (w / 2 - r) * (corner == 0 || corner == 3 ? 1 : -1);
                float cz = (depth / 2 - r) * (corner < 2 ? 1 : -1);
                float cy = (h / 2 - r) * (row < 0 ? -1 : 1);
                for (int j = 0; j < (cap ? 1 : stride); ++j)
                {
                    float a = (corner + float(j) / segments) * (90 * Rad);
                    V3 normal{std::cos(a) * std::cos(angle), std::sin(angle), std::sin(a) * std::cos(angle)};
                    V3 p = V3{cx, cy, cz} + normal * r;
                    vertex(V3{x, y, z} + p, normal, colour, finish,
                           {.5f + p.X / w, .5f + (h < depth ? p.Z / depth : p.Y / h)});
                }
            }
            if (cap)
                join(start, start + 1, start + 2, start + 3);
            if (row != -stride)
                for (int i = 0; i < 4 * stride; ++i)
                {
                    int next = (i + 1) % (4 * stride);
                    bool base = row == -segments;
                    join(previous + (base ? i / stride : i), start + (cap ? i / stride : i),
                         start + (cap ? next / stride : next), previous + (base ? next / stride : next));
                }
            previous = start;
        }
    }

    void round(float x, float y, float z, float base, float top, float height, int colour,
               int finish = 255, int n = 12)
    {
        spindle({x, y, z}, {x, y + height, z}, base, top, colour, finish, n);
    }

    void tube(V3 a, V3 b, float radius, int colour, int finish = 255, int n = 10)
    {
        spindle(a, b, radius, radius, colour, finish, n);
    }

    void oval(V3 centre, V3 radii, int colour, int finish = 255, int n = 12)
    {
        const int rows = std::max(2, n / 2);
        int previous = 0;
        for (int j = 0; j <= rows; ++j)
        {
            float lat = (180.f * j / rows - 90) * Rad;
            bool pole = j == 0 || j == rows;
            int start = int(m.verts.size());
            for (int i = 0; i < (pole ? 1 : n); ++i)
            {
                V3 u = at(forward(i * 360.f / n) * std::cos(lat), std::sin(lat));
                vertex(centre + V3{u.X * radii.X, u.Y * radii.Y, u.Z * radii.Z},
                       unit({u.X / radii.X, u.Y / radii.Y, u.Z / radii.Z}), colour, finish);
            }
            if (j)
                for (int i = 0; i < n; ++i)
                {
                    int k = (i + 1) % n;
                    join(previous + (j == 1 ? 0 : i), start + (pole ? 0 : i), start + (pole ? 0 : k),
                         previous + (j == 1 ? 0 : k));
                }
            previous = start;
        }
    }

  private:
    static V3 unit(V3 v) { return v * (1 / std::max(.000001f, std::sqrt(v.dot(v)))); }
    void vertex(V3 p, V3 normal, int colour, int finish, V2 uv = {})
    {
        m.verts.push_back(p);
        m.normals.push_back(normal);
        m.colors.push_back(rgb(colour, finish));
        m.uv.push_back(uv);
    }
    // Each strip narrows to a triangle at the end caps.
    void join(int a, int b, int c, int d)
    {
        if (b != c)
            m.tris.insert(m.tris.end(), {a, b, c});
        if (a != d)
            m.tris.insert(m.tris.end(), {a, c, d});
    }
    void spindle(V3 a, V3 b, float base, float top, int colour, int finish, int n)
    {
        V3 axis = unit(b - a);
        V3 u = std::abs(axis.Y) > .99999f ? V3{1, 0, 0} : unit({axis.Z, 0, -axis.X});
        V3 v{axis.Y * u.Z, axis.Z * u.X - axis.X * u.Z, -axis.Y * u.X};
        int start = int(m.verts.size());
        for (int i = 0; i < n; ++i)
        {
            float angle = i * (360 * Rad / n);
            V3 outward = u * std::cos(angle) + v * std::sin(angle);
            V3 normal = unit(outward * (b - a).dot(axis) + axis * (base - top));
            V3 p = a + outward * base, q = b + outward * top;
            vertex(p, normal, colour, finish);
            vertex(q, normal, colour, finish);
            vertex(p, axis * -1, colour, finish);
            vertex(q, axis, colour, finish);
            int j = start + 4 * i, k = start + 4 * ((i + 1) % n);
            join(j, j + 1, k + 1, k);
            if (i > 0 && i + 1 < n)
                m.tris.insert(m.tris.end(), {start + 2, j + 2, k + 2, start + 3, k + 3, j + 3});
        }
    }
};
} // namespace Dhaka
