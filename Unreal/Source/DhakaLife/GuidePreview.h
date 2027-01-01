#pragma once
#include "Life.h"

namespace Dhaka
{
// Back away from the exchange along a walkable path. A fixed offset can
// put the player inside the opposite building on narrow lanes. Try a
// diagonal approach before accepting a shorter view.
inline void frameCounter(Game& game, const Storefront& stop, bool opposite = false, float distance = .54f)
{
    const auto& door = game.city.guideDoor(stop);
    float yaw = game.city.sites[door.id].yaw;
    auto& a = game.avatar;
    a.dest = stop.district;
    a.zoom = .56f;
    a.center = stop.handoff;
    game.transport.syncTraffic();
    float best = -1;
    for (float angle : {0.f, -25.f, 25.f, -50.f, 50.f, -70.f, 70.f, -90.f, 90.f})
    {
        V2 out = forward(yaw + angle) * -1;
        V2 p = game.transport.walk(stop.handoff, out * distance);
        V2 delta = stop.handoff - p;
        float score = delta.length() - std::abs(angle) * .001f;
        if ((p - stop.seller).length() < .29f || (p - stop.buyer).length() < .29f)
            score -= .5f;
        if (score > best)
        {
            best = score;
            a.center = p;
            a.heading = a.yaw = delta.yaw();
            a.shoulder = angle < 0 ? -1 : 1;
        }
        if (best > distance - .01f)
            break;
    }
    if (opposite)
        a.shoulder *= -1;
    a.armLength = 100;
    a.shoulderOffset = float(a.shoulder);
    a.shoulderTight = 1;
    game.scene.counterView = 0;
    game.scene.seconds = 8.1f - door.id % 11;
    game.menus.waypoint = door.point;
    game.menus.waypointName = door.title;
}
}
