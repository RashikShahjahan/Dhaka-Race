#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
struct StreetEvent
{
    const char* name = "";
    int start = 0, end = 0; // local minutes, end exclusive
    const char* venue = nullptr; // otherwise at each district pin
    const char* action = nullptr;
    int price = 0, serveFrom = 0;
    bool cricket = false;
    static constexpr int Minutes = 15;
    bool available(int t) const { return action && live(t) && t >= serveFrom && t + Minutes <= end; }
    bool live(int t) const { return start <= t && t < end; }
};

// A repeating game calendar, aligned with the weather year (May 1 = day zero).
// No wall clock, location services or saved event queue.
struct CityDay
{
    int date = 0, opens = 375, closes = 1310; // last minute of service
    StreetEvent pause{}, festival{};
    bool holiday = false, ramadan = false, weekend = false;
    int sunset = 1080;
    std::array<int, 5> prayers() const { return {290, 750, 960, sunset, sunset + 85}; }
    bool open(int t) const { return t >= opens && t <= closes && !pause.live(t); }
    bool reserved(int family, int from, int until) const;
    StreetEvent local(int t) const;
    string dateLabel() const;
    string hours() const;
    string service(int t) const;
    static CityDay forDay(int day);
};

struct Gathering
{
    static constexpr float Reach = 12 * Units;
    StreetEvent event{};
    int place = -1;
    V2 centre{}; // world units
    bool contains(V2 point) const;
    float delay(V2 point) const;
};
} // namespace Dhaka
