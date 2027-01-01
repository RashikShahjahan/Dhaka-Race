#pragma once
#include "Pavement.h"
#include "Serving.h"

namespace Dhaka::ShopActivity
{
// Keep the queue and both halves of the serving animation on the original
// seven-second clock. Only the customer moves, along the shop window.
constexpr float Span = .45f, Leave = 2.4f, Display = 3.95f, Return = 5.1f, Arrive = 6.65f;

inline bool window(const City& city, int id, const Storefront& counter)
{
    const auto& site = city.sites[id];
    // Model 10 has only one stocked wing. Never send a shopper to
    // the plain doors opposite it (same side selection as drawBuilding).
    if (site.model == 10 && weatherSeed(site.shopSeed()) % 2 == 0)
        return false;
    V2 f = forward(site.yaw), along = f.side(), start = counter.buyer;
    V2 end = start + along * Span;
    if (counter.tea || !counter.staffed || (end - site.point).dot(along) > site.w * .5f - .11f ||
        !clearPad(city, {start + along * (Span * .5f), along.yaw(), .18f, .4f, Span + .18f, DrainCovers}))
        return false;
    for (size_t sign = 0; sign < city.stores[site.model].size(); ++sign)
    {
        V2 door = city.shopDoor(id, int(sign));
        if ((door - counter.handoff).length() < .1f)
            continue;
        float t = (door - start).dot(along);
        if (t > -.11f && t < Span + .18f)
            return false;
    }
    for (int i = 0; i <= 10; ++i)
        for (float offset : {-.07f, 0.f, .07f})
            if (city.streetHeight(start + along * (Span * i / 10) + f * offset) != PavingHeight)
                return false;
    return true;
}

struct Visit
{
    float distance, turn;
    Clip clip;
};

inline Visit visit(float beat)
{
    if (beat < Leave || beat >= Arrive)
        return {0, 90, Clip::StandTalk};
    if (beat < Display)
    {
        float t = (beat - Leave) / (Display - Leave);
        // Pivot out towards the street, then turn in to inspect the display.
        return {Span * t, 90 - 180 * Serving::smooth(t * 5) - 90 * Serving::smooth((t - .75f) * 4), Clip::Walk};
    }
    if (beat < Return)
        return {Span, 180, Clip::Browse};
    float t = (beat - Return) / (Arrive - Return);
    return {Span * (1 - t), 180 - 90 * Serving::smooth(t * 5), Clip::Walk};
}

// Neighbouring frontages can share a quiet interval. Keep this choice
// spatially stable when the camera moves or an actor leaves the crowd.
inline bool quiet(const Site& site)
{
    int x = int(std::floor(site.point.X / 4)), y = int(std::floor(site.point.Y / 4));
    return weatherSeed(x * 7919 + y) % 4 == 0;
}

// Fit a companion to the same side of the entrance as the keeper. Stay
// under the awning, leaving a continuous approach to every store sign.
inline bool shade(const City& city, int id, V2& spot)
{
    const Site& s = city.sites[id];
    if (!s.awning() || city.apartmentGates.count(id) || city.localStops.count(id))
        return false;
    V2 f = forward(s.yaw), along = f.side(), keeper = s.shopSpot();
    float gap = .24f + .012f * ((s.treeSeed() >> 8) % 6);
    for (float side : {-1.f, 1.f})
    {
        V2 p = keeper + along * (gap * side) + f * .046f;
        if (!s.shelters(p, f) || city.streetHeight(p) != PavingHeight || city.streetHeight(keeper) != PavingHeight)
            continue;
        bool clear = true;
        for (size_t sign = 0; sign < city.stores[s.model].size(); ++sign)
        {
            V2 door = city.shopDoor(id, int(sign));
            float a = (keeper - door).dot(along), b = (p - door).dot(along);
            if (a * b <= 0 || std::min(std::abs(a), std::abs(b)) < .18f)
                clear = false;
        }
        if (clear && clearPad(city, {(keeper + p) * .5f, along.yaw(), .21f, .4f, gap + .18f, DrainCovers}))
        {
            spot = p;
            return true;
        }
    }
    return false;
}
} // namespace Dhaka::ShopActivity
