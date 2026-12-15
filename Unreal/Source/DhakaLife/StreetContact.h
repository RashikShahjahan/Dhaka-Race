#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
// A moving window snapped to the map grid. One byte per texel, shared by
// all road tiles. Overlapping footprints take the strongest occlusion.
struct StreetContact
{
    static constexpr int Side = 512;
    static constexpr float Span = 8.f, Density = Side / Span;
    V2 centre;
    std::array<uint8_t, Side * Side> pixels{};

    explicit StreetContact(V2 focus)
        : centre{std::round(focus.X * Density) / Density, std::round(focus.Y * Density) / Density} {}

    void stamp(V2 pos, V2 axis, float across, float along, float opacity)
    {
        V2 p = (pos - centre) * Density + V2{Side * .5f - .5f, Side * .5f - .5f};
        V2 extent{std::abs(axis.X) * along + std::abs(axis.Y) * across,
                  std::abs(axis.Y) * along + std::abs(axis.X) * across};
        extent = extent * Density;
        int x0 = std::max(0, int(std::ceil(p.X - extent.X)));
        int x1 = std::min(Side - 1, int(p.X + extent.X));
        int y0 = std::max(0, int(std::ceil(p.Y - extent.Y)));
        int y1 = std::min(Side - 1, int(p.Y + extent.Y));
        if (x0 > x1 || y0 > y1)
            return;
        V2 u = axis.side() * (1 / (across * Density)), v = axis * (1 / (along * Density));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
            {
                V2 d{x - p.X, y - p.Y};
                float a = d.dot(u), b = d.dot(v);
                float weight = std::max(0.f, 1 - a * a - b * b);
                auto& pixel = pixels[y * Side + x];
                pixel = std::max(pixel, uint8_t(255 * opacity * weight * weight));
            }
    }
};
} // namespace Dhaka
