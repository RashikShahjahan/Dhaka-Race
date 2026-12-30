#pragma once
#include "LifeTypes.h"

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
// Shital's single shop bay. Tie the fittings to the lot, independently
// of the player's home, current camera and order in the baked city.
inline constexpr int TeaScreen = 959;
inline bool teaHouse(const Site& site)
{
    return site.model == 5 && (site.point - street(79.60f, 25.29f)).length() < .01f;
}
}
}
