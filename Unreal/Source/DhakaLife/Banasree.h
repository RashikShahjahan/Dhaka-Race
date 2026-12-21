#pragma once
#include "Life.h"

namespace Dhaka
{
// Map metres east and south of the city origin. The two streets meet
// at this junction, with a slight bend in the road towards the west.
namespace Banasree
{
inline constexpr V2 Junction{3114, 4231};
// Road 5 endpoints from dhaka.bin. The restaurant point is the Delic Dish
// record in venues.json. Its art and service are the game's fictional hotel.
inline constexpr V2 West{2882, 4139}, East{3254, 4275}, Restaurant{3093, 4240};
inline V2 axis(float metres) { return (metres < 0 ? Junction - West : East - Junction).unit(); }
inline V2 street(float metres, float right)
{
    auto f = axis(metres);
    return (Junction + f * metres + f.side() * right) * Units;
}
}

// Deterministic player inputs shared by the packaged capture and native test.
struct StreetReplay
{
    enum Leg { Apartment, Gate, Walk, Handoff, Counter, Leave, Corner, Dining, Board, Drive, Return, Done };
    Leg leg = Apartment;
    bool shoulders = false;
    int frame = 0, elapsed = 0;
    int restaurant = -1, paid = 0;
    float lastDistance = -65;
    const char* shot = nullptr;
    const char* name() const;
    void begin(Game& game, const string& condition);
    void input(Game& game, Request& request);
    void camera(Game& game) const;
};
}
