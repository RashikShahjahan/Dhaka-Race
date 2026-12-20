#include "Culture.h"
#include "Simulation.h"

namespace Dhaka
{
namespace
{
string clockText(int t)
{
    return (t < 600 ? "0" : string{}) + to_string(t / 60) + (t % 60 < 10 ? ":0" : ":") + to_string(t % 60);
}
}

CityDay CityDay::forDay(int day)
{
    CityDay d;
    const int date = (day + 120) % 365;
    d.date = date;
    d.weekend = day % 7 >= 5;
    // Like the climate, this is a fictional year. Movable festivals use
    // representative slots and prayer windows are approximate game times.
    d.sunset = int(std::round(1080 + 44 * std::cos((date + .5f - 172) * 360 * Rad / 365)));
    if (date >= 59 && date < 89) // March 1–30
    {
        d.ramadan = true;
        d.opens = 480;
        d.pause = {"Iftar break", d.sunset - 10, d.sunset + 30};
        d.festival = {"Ramadan iftar", d.sunset - 80, d.sunset + 45, nullptr, "Share iftar", 40, d.sunset};
    }
    else if (date == 89 || date == 90 || date == 158 || date == 159) // March 31 and June 8, two days each
    {
        d.holiday = true;
        d.opens = 660;
        d.festival = {"Eid visits", 600, 1260, nullptr, "Visit neighbours"};
    }
    else if (date >= 276 && date < 281) // October 4–8
        d.festival = {"Durga Puja", 930, 1350, "Dhakeshwari Temple", "Walk the festival route"};
    else if (date == 103) // April 14
    {
        d.holiday = true;
        d.festival = {"Pohela Boishakh", 420, 1140, "Ramna Park", "Join the procession"};
    }
    else if (date == 349) // December 16
    {
        d.holiday = true;
        d.festival = {"Victory Day", 510, 1200, "Suhrawardy Udyan", "Visit the gathering"};
    }
    else if (date >= 31 && date < 59) // February
        d.festival = {"Ekushey Book Fair", 900, 1260, "Bangla Academy", "Browse the books"};
    else if (date >= 334 || date < 31)
        d.festival = {"Winter pitha stalls", 960, 1260, nullptr, "Eat warm pitha", 25};
    if (d.festival.end)
        d.closes = 1380;
    else if (day % 7 == 6)
    {
        constexpr const char* grounds[] = {"Banasree", "Rampura", "Dhanmondi", "Mirpur 1"};
        d.festival = {"Cricket tournament", 840, 1080, grounds[(day / 7) % 4], "Watch cricket", 0, 0, true};
    }
    if (day % 7 == 5 && !d.ramadan)
        d.pause = {"Friday prayers", 750, 810};
    if (d.weekend && !d.holiday && !d.ramadan)
        d.opens = 330;
    return d;
}

string CityDay::dateLabel() const
{
    constexpr int starts[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    constexpr const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int month = 11;
    while (date < starts[month])
        --month;
    return to_string(date - starts[month] + 1) + " " + months[month];
}

string CityDay::hours() const
{
    return clockText(opens) + " – " + clockText(closes);
}

string CityDay::service(int t) const
{
    if (pause.live(t))
        return string(pause.name) + "   /   Back " + clockText(pause.end);
    if (!open(t))
        return "Closed   /   Today " + hours();
    return "Open until " + clockText(t < pause.start ? pause.start : closes);
}

bool CityDay::reserved(int family, int from, int until) const
{
    // Households make different plans. Never infer observance from a name.
    auto overlaps = [=](int a, int b) { return from < b && until > a; };
    if (ramadan && family % 4 && overlaps(sunset - 35, sunset + 45))
        return true;
    if (holiday && family % 3 == 0 && overlaps(1020, 1200))
        return true;
    if (family % 5 == 0)
    {
        if (pause.end && overlaps(pause.start, pause.end))
            return true;
        for (int t : prayers())
            if (overlaps(t, t + 15))
                return true;
    }
    return false;
}

StreetEvent CityDay::local(int t) const
{
    if (festival.live(t) && !festival.venue)
        return festival;
    if (pause.live(t))
        return pause;
    for (int prayer : prayers())
        if (t >= prayer && t < prayer + 15)
            return {"Azaan and prayer", prayer, prayer + 15};
    if (!weekend && !holiday)
    {
        if (t >= 435 && t < 510)
            return {"School run", 435, 510, nullptr, "Buy breakfast", 20};
        if (t >= 510 && t < 585)
            return {"Office rush", 510, 585};
        if (t >= 990 && t < 1080)
            return {"Office commute", 990, 1080};
    }
    if (t >= opens && t < 660)
    {
        int start = weekend || holiday || t < 435 ? opens : 585;
        int end = !weekend && !holiday && t < 435 ? 435 : 660;
        return {"Morning market", start, end, nullptr, "Try a street snack", 15};
    }
    if (t >= 810 && t < 960)
        return {"Street vendors", 810, 960, nullptr, "Try jhalmuri", 15};
    if (t >= 1080 && t < 1290)
        return {"Evening adda", 1080, 1290, nullptr, "Join the conversation"};
    return {};
}

bool Gathering::contains(V2 point) const
{
    V2 delta = point - centre;
    float radius = (event.venue ? 320 : 150) * Units;
    return place >= 0 && delta.dot(delta) < radius * radius;
}

float Gathering::delay(V2 point) const
{
    return contains(point) ? (event.venue ? 3.5f : 2.f) : 1.f;
}

int City::nearestDistrict(V2 origin) const
{
    int result = -1;
    float best = 1e30f;
    for (int i = 0; i < int(places.size()); ++i)
    {
        const auto& p = places[i];
        if (p.kind != "district")
            continue;
        V2 delta = p.spawn - origin;
        if (delta.dot(delta) < best)
        {
            best = delta.dot(delta);
            result = i;
        }
    }
    return result;
}

Gathering City::gathering(StreetEvent event, V2 origin) const
{
    if (!event.end)
        return {};
    if (!event.venue)
    {
        int district = nearestDistrict(origin);
        if (district >= 0)
            return {event, district, places[district].spawn};
    }
    else
        for (int i = 0; i < int(places.size()); ++i)
            if (places[i].name == event.venue)
                return {event, i, places[i].spawn};
    return {};
}

Gathering City::nearbyEvent(const SimulationClock& sim, V2 origin) const
{
    auto active = events(sim);
    if (active.festival.contains(origin))
        return active.festival;
    auto local = gathering(active.local, origin);
    return local.contains(origin) ? local : Gathering{};
}

City::Events City::events(const SimulationClock& sim) const
{
    if (!sim.culture)
        return {};
    auto day = sim.today();
    int t = sim.clock % 1440;
    Events result{day.local(t)};
    result.weather = sim.weather;
    if (day.festival.venue && day.festival.live(t))
        result.festival = gathering(day.festival, {});
    return result;
}

float City::crowdDelay(int street, const Events& active) const
{
    if (!active.local.end && active.festival.place < 0)
        return 1;
    const auto& road = streets[street];
    V2 mid = (road.start + road.end) * .5f;
    if (active.festival.contains(mid))
        return active.festival.delay(mid);
    int district = districtByStreet.empty() ? -1 : districtByStreet[street];
    if (!active.local.end || district < 0)
        return 1;
    return Gathering{active.local, district, places[district].spawn}.delay(mid);
}
} // namespace Dhaka
