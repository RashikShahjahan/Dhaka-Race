#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
// A moving window snapped to the map grid. Keep shadow and water
// independent so a passing wave never erases a contact shadow.
struct StreetContact
{
    static constexpr int Side = 512;
    static constexpr float Span = 8.f, Density = Side / Span;
    V2 centre;
    struct Pixel { uint8_t shadow, water; };
    static_assert(sizeof(Pixel) == 2);
    std::array<Pixel, Side * Side> pixels{};

    explicit StreetContact(V2 focus)
        : centre{std::round(focus.X * Density) / Density, std::round(focus.Y * Density) / Density} {}

    // The tight core falls away before the softer penumbra. A raised shoe
    // should lose its contact even when the opposite shoe is on a kerb.
    void shoe(V2 ankle, V2 facing, float scale, float lift)
    {
        V2 sole = ankle + facing * (.045f * scale);
        float ground = std::clamp(1 - 4 * lift, 0.f, 1.f);
        if (!ground) return;
        stamp(sole, facing, (.29f + lift) * scale, (.42f + lift) * scale, .46f * ground);
        stamp(sole, facing, .165f * scale, .265f * scale, .91f * ground * ground);
    }

    void tyre(V2 hub, V2 facing, float radius)
    {
        // A small minimum keeps a bicycle tread wider than one texel.
        float width = std::clamp(.72f * radius, .037f, .085f);
        stamp(hub, facing, width * 1.85f, width * 2.6f, .50f);
        stamp(hub, facing, width, width * 1.55f, .94f);
    }

    // Match the scale, seed and position of the saw cuts in Road.ush.
    // On wet asphalt their aggregate and tar break up the broad mirror.
    void repairs(const Street& street, const Weather& weather)
    {
        const V2 axis = street.along, side = axis.side();
        const V2 offset = centre - street.start;
        const float at = offset.dot(axis), width = street.width;
        constexpr float reach = Span * .707107f;
        if (std::abs(offset.dot(side)) > width + reach || at < -reach || at > street.length + reach)
            return;
        auto frac = [](float x) { return x - std::floor(x); };
        const float seed = street.basinSeed / 255.f;
        const float pitch = 2.1f + 1.24f * seed;
        const int first = int(std::floor((std::max(0.f, at - reach)) / pitch + seed));
        const int last = int(std::floor((std::min(street.length, at + reach)) / pitch + seed));
        for (int n = first; n <= last; ++n)
        {
            const float pick = frac((n + seed) * .618034f);
            if (pick < .17f)
                continue;
            const float y = (n + .5f - seed) * pitch;
            const float length = .23f + .45f * frac(3 * pick);
            if (y - length < street.setback[0] + .48f || y + length > street.length - street.setback[1] - .48f)
                continue;
            const float x = (pick < .5f ? -1.f : 1.f) * width * (.26f + .27f * frac(5 * pick));
            const float span = std::min({width * .43f, .13f + .21f * frac(7 * pick), width - std::abs(x) - .055f});
            if (span < .04f)
                continue;
            const V2 widths = street.widths[0] + (street.widths[1] - street.widths[0]) * (y / street.length);
            const float scale = street.divided ? (widths.X + widths.Y) / (2 * width) : 1.f;
            const float shift = street.divided ? .5f * (widths.Y - widths.X) : 0.f;
            const V2 patch = street.start + axis * y + side * (x * scale + shift);
            const float depth = street.waterDepth(patch, weather);
            const float opacity = .58f * weather.wetness * (1 - .76f * std::clamp(depth / 14.f, 0.f, 1.f));
            // Two transverse cuts and their long edges. Use the same
            // skew as the painted patch, leaving its centre mottled.
            const V2 cut = axis - side * ((pick - .5f) * .16f * scale);
            for (float end : {-1.f, 1.f})
            {
                stamp(patch + cut * (end * length), side, .044f, span * scale + .036f, opacity);
                stamp(patch + side * (end * span * scale), cut.unit(), .039f, length + .036f, opacity);
            }
            stamp(patch, cut.unit(), span * scale, length, .38f * opacity);
        }
    }

    // The moving crest spreads from the original impact, even if a shoe
    // has lifted. A narrow wake follows a tyre, with no per-wheel texture.
    void ring(V2 pos, float age, float strength)
    {
        float radius = .024f + age * (.077f + .105f * strength);
        int extent = int(std::ceil(Density * (radius + .022f)));
        V2 p = (pos - centre) * Density + V2{Side * .5f - .5f, Side * .5f - .5f};
        for (int y = std::max(0, int(p.Y) - extent); y <= std::min(Side-1, int(p.Y) + extent); ++y)
            for (int x = std::max(0, int(p.X) - extent); x <= std::min(Side-1, int(p.X) + extent); ++x)
            {
                float distance = V2{x-p.X, y-p.Y}.length() / Density;
                float crest = std::max(0.f, 1 - std::abs(distance - radius) / .022f);
                auto& water = pixels[y * Side + x].water;
                water = std::max(water, uint8_t(255 * strength * (1-age) * crest));
            }
    }

    void stamp(V2 pos, V2 axis, float across, float along, float opacity, bool water = false)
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
                auto& texel = pixels[y * Side + x];
                auto& pixel = water ? texel.water : texel.shadow;
                pixel = std::max(pixel, uint8_t(255 * opacity * weight * weight));
            }
    }
};
} // namespace Dhaka
