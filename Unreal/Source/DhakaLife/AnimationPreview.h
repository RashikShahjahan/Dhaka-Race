#pragma once
#include "Banasree.h"
#include "Apartment.h"
#include "InteriorPreview.h"
#include "RoomLayout.h"

namespace Dhaka::AnimationPreview
{
// Follow the normal Road 5 inputs to the handoff. Then inspect a passenger
// riding through the junction and both turns of a conversation over dinner.
constexpr int Ride = 40;

// Contiguous 20 fps clips with cuts at the landing, counter, cycle and
// dinner table. Skip the walk to the shop and let both diners sit first.
inline bool recording(const StreetReplay& route, int frame)
{
    if (frame)
        return frame <= Ride || (frame >= Ride + 10 && frame < Ride + 110);
    const int n = route.elapsed;
    return (route.leg == StreetReplay::Handoff && n > 0) ||
           (route.leg == StreetReplay::Apartment && ((n >= 150 && n < 174) || (n >= 203 && n < 229)));
}

inline void input(Game& g, Request& r, StreetReplay& route, int& frame)
{
    if (route.leg != StreetReplay::Handoff || route.elapsed < 40)
    {
        route.input(g, r);
        return;
    }
    r.Vertical = r.Horizontal = 0;
    r.Dt = .05f;
    if (++frame == 1)
    {
        g.resetView();
        auto& a = g.avatar;
        for (auto point : {Banasree::West, Banasree::Junction, Banasree::East})
            a.hire.nodes.push_back(g.city.closest(point));
        a.hire.measure(g.city.nodes);
        a.travelled = a.hire.cumulative[1] - 16;
        a.hireSpeed = 2.2f;
    }
    if (frame == Ride + 1)
    {
        InteriorPreview::enter(g, {"Dinner", 10});
        g.sim.speed = 1;
        // Start a little before the first turn so both sit poses settle.
        g.scene.seconds = 9.6f - (g.population.dinner.guest % 79) * .1f - .6f;
    }
    if (frame == Ride + 110)
        g.quit = true;
}

inline const char* compose(Game& g, const StreetReplay& route, int frame)
{
    auto& s = g.scene;
    g.menus.labels.clear();
    const int n = route.elapsed;
    if (frame > Ride)
    {
        const int beat = frame - Ride;
        s.view({-RoomLayout::islandX, 1.13f, RoomLayout::islandZ}, -90, 11, .92f, false);
        if (beat == 24) return "Glance";
        if (beat == 44) return "Smile";
        if (beat == 72) return "Reply";
        if (beat == 92) return "Nod";
    }
    else if (frame)
    {
        s.view(at(g.avatar.center, .21f), g.avatar.yaw - 137, 5, .265f, false);
        if (frame == 12) return "Ride";
        if (frame == 21) return "Turn";
        if (frame == 32) return "Passenger";
    }
    else if (route.leg == StreetReplay::Apartment && n >= 150)
    {
        const auto p = g.avatar.home.pos;
        // The side camera passes through the lift. Cut away its platform,
        // shaft divider and the near rail for a clear line to both shoes.
        std::erase_if(s.draws, [](const Draw& d)
        {
            return d.Id == Apartment::Lift || (d.Id >= 992 && d.Id <= 994 && d.Origin.X >= 1 &&
                                               d.Origin.Z >= 8 && d.Origin.Z < 13);
        });
        if (n < 180)
            s.view(p + V3{0, .88f, 0}, -137, 11, 1.17f, false);
        else
            s.view(p + V3{0, .76f, 0}, -116, 12, 1.14f, false);
        if (n == 156) return "Walk";
        if (n == 160) return "Pass";
        if (n == 204) return "Step";
        if (n == 207) return "Plant";
        if (n == 211) return "Lift";
    }
    else if (route.leg == StreetReplay::Handoff)
    {
        // Stand in the player's place for the two-shot, with enough room
        // above the serving plane to read both expressions.
        const auto& tea = g.city.guideDoor({g.city.home, true});
        std::erase_if(s.draws, [](const Draw& d) { return d.actorKey.first == Role::Player && d.character; });
        s.animations.erase({Role::Player, g.household.selected});
        s.view(at(tea.point, .307f), g.city.sites[tea.id].yaw, 11, .171f, false);
        if (n == 12) return "Offer";
        if (n == 22) return "Saucer";
        if (n == 33) return "Thanks";
    }
    return nullptr;
}
}
