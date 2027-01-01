#pragma once
#include "RoadEdges.h"

namespace Dhaka::Utilities
{
// The service poles are the two existing collision bases at 22 and 122 m.
// Local X runs along the wall and positive Z goes into the building.
inline bool feedPoles(const Site& s)
{
    return s.model == 22 && (s.point - Banasree::street(72, -7.55f)).length() < .001f &&
           std::abs(s.d - 100 * Units) < .001f && forward(s.yaw).dot(Banasree::axis(1)) < -.999f;
}

struct Feed
{
    V2 origin, face;
    V3 pin, hook;
    float sag;
    int meters;
    bool branch = false;
    int steps() const { return sag < .1f ? 10 : 18; }
    V3 vertex(int i) const { return world(point(float(i)/steps())); }
    V3 point(float t) const
    {
        return pin + (hook - pin)*t - V3{0, 4*sag*t*(1-t), 0};
    }
    V3 world(V3 v) const { return at(origin + face.side()*v.X + face*v.Z, v.Y); }
};

inline Feed service(const Site& poles, const Site& lot, const RoadEdges::Approach& edge)
{
    const bool garden = edge.id == RoadEdges::Garden, stair = edge.id == RoadEdges::Stair;
    // entrances.py has a 15-unit shell. Mount on the uninterrupted plaster
    // at -7.37, clear of the reveal, ventilation course and retained shop.
    const float width = stair ? lot.d : lot.w, depth = stair ? lot.w : lot.d;
    const float bay = stair ? 4.45f : garden ? -4.7f : -5.25f;
    const V2 wall = lot.point + edge.face.side()*(bay*width/15) - edge.face*(7.37f*depth/15);
    const V2 axis = forward(poles.yaw);
    // Lower crossarm on each pole, upper arm for the longer west drop.
    const V2 pin = poles.point + axis*((garden ? -.5f : .5f)*poles.d) +
                   axis.side()*(.18f*(garden ? -.41f : stair ? .41f : -.73f));
    const V2 delta = pin - wall;
    return {wall, edge.face, {delta.dot(edge.face.side()), PavingHeight+.18f*(garden || stair ? 6.08f : 8.61f),
                              delta.dot(edge.face)},
            {0, garden ? .53f : stair ? .64f : .596f, garden ? -.19f : stair ? -.126f : -.204f},
            garden ? .137f : stair ? .066f : .15f, garden ? 2 : stair ? 3 : 4};
}

// Resolve the three addresses before joining any cables. The stair feed
// taps a real vertex on the longer west run. If the tiled wall is missing
// it can still take its own drop from the lower crossarm.
inline std::array<Feed, 3> network(const City& city, const Site& poles)
{
    std::array<Feed, 3> feeds{};
    for (const auto& [id, gate] : city.apartmentGates)
    {
        const auto& lot = city.sites[id];
        const auto edge = RoadEdges::approach(lot, gate);
        if (edge.id >= RoadEdges::Tiled && edge.id <= RoadEdges::Garden)
            feeds[edge.id - RoadEdges::Tiled] = service(poles, lot, edge);
    }
    auto& tiled = feeds[0];
    auto& stair = feeds[1];
    if (tiled.meters && stair.meters)
    {
        const auto joint = tiled.vertex(tiled.steps()/3);
        V2 offset = joint.flat()-stair.origin;
        stair.pin = {offset.dot(stair.face.side()), joint.Y, offset.dot(stair.face)};
        stair.branch = true;
    }
    return feeds;
}

// Keep the root positions and the flowering landmark at Shital. A compact
// crown breaks the double row opposite it. Leave the junction unchanged.
inline void plant(V2 p, int& kind, float& breadth)
{
    using namespace Banasree;
    if (std::abs(p.X - Junction.X*Units) > 11 || std::abs(p.Y - Junction.Y*Units) > 5) return;
    if ((p - street(83.84f, -5.28f)).length() < .001f)
    {
        kind = Banyan; // planted gate and pots
        breadth = .94f;
    }
    else if ((p - street(90.13f, 4.89f)).length() < .001f)
        breadth = 1.03f; // shade the queue and cart, keep the fascia clear
    else if ((p - street(105.40f, -10.05f)).length() < .001f)
    {
        kind = Mahogany;
        breadth = .72f;
    }
    else if ((p - street(125.42f, -11.52f)).length() < .001f)
        breadth = .78f;
}
}
