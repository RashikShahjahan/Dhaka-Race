#pragma once
#include "Life.h"

namespace Dhaka::VehicleArt
{
// Chassis-space accessories. The original vehicle IDs still own contacts,
// traffic dimensions, shadows and lamps. Destination names use a separate
// negative range, one per place, away from the road tiles at 1000+.
enum Part
{
    Hood = 380,
    Grille = Hood + 3,
    Repair = Grille + 3,
    Rack = Repair + 6,
    Parcel = Rack + 4,
    Hire = Parcel + 2,
    Door,
    Car
};
inline int board(int place)
{
    return -100 - place;
}
inline bool accessory(int id)
{
    return (id >= Hood && id <= Car) || id <= -100;
}

inline int terminal(const City &city, const Bus &bus)
{
    int end = bus.sign > 0 ? bus.route.nodes.back() : bus.route.nodes.front();
    auto nearest = std::min_element(city.places.begin(), city.places.end(), [&](const Place &a, const Place &b) {
        return (a.point - city.nodes[end]).length() < (b.point - city.nodes[end]).length();
    });
    return int(nearest - city.places.begin());
}

void attach(Scene &scene, size_t body, int part);
void traffic(Scene &scene, size_t body, int model, unsigned seed, bool school);
void service(Scene &scene, size_t body, const Bus &bus, bool available);
} // namespace Dhaka::VehicleArt
