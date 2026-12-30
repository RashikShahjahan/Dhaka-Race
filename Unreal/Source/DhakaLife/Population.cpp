#include "Simulation.h"

namespace Dhaka
{
void Population::planDay()
{
    scheduleMinute = -1;
    shops.planSupply(sim);
    int day = sim.clock / 1440;
    const auto calendar = sim.today();
    const auto festival = calendar.festival.venue ? city.gathering(calendar.festival, V2{}) : Gathering{};
    // Sample each ten-minute departure window once for the whole population.
    std::array<Weather, 288> forecast;
    for (int i = 0; i < int(forecast.size()); ++i)
        forecast[i] = weatherAt((day - 1) * 1440 + i * 10 + 5);
    auto outlook = [&](int start, int d) -> const Weather&
    {
        return forecast[(d == day ? 144 : 0) + start / 10];
    };
    for (int pass = 0; pass < 2; ++pass)
        for (auto& p : people)
        {
            if ((p.companion >= 0) != bool(pass))
                continue;
            int id = int(&p - people.data()), phase = int((id * 7919LL + day * 1723LL + p.family * 241LL) % 10007);
            int shift = (id * 47 + p.family * 11) % 105 + phase % 29;
            bool weekend = day % 7 >= 5 || calendar.holiday;
            auto stop = [&](const Route& route, Activity purpose, int start, int stay, int d) {
                // A primary commute has an arrival target. Only the journey
                // state determines how fast the person actually moves.
                bool commute = &route == &p.primary && route.length() >= 1000;
                float pace = commute ? 102 : 75 * p.walkingPace();
                int travel = std::max(5, int(std::ceil(route.length() / pace)) + (commute ? 10 : 3));
                const auto& conditions = outlook(start, d);
                float delay = commute ? 1 / conditions.trafficFactor() - 1
                                      : .14f * conditions.rain + .10f * conditions.fog;
                int extra = std::clamp(int(std::round(travel * delay)), 0, 24);
                return Visit{&route, purpose, start, travel + extra, stay, extra >= 2};
            };
            auto optional = [&](const Route& route, Activity purpose, int start, int stay, int latest)
            {
                bool stormConflict = false;
                for (int shift : {0, 30, 60, 90})
                {
                    if (start + shift >= latest)
                        break;
                    auto visit = stop(route, purpose, start + shift, stay, day);
                    if (visit.end() > latest)
                        break;
                    const auto& conditions = outlook(visit.start, day);
                    const auto& returning = outlook(visit.end() - visit.travel, day);
                    if (std::max(conditions.rain, returning.rain) < .72f &&
                        std::max(conditions.storm, returning.storm) < .35f)
                    {
                        visit.weatherDelay |= shift > 0;
                        return visit;
                    }
                    stormConflict = true;
                }
                p.cancelledByWeather |= stormConflict;
                return Visit{};
            };
            auto overnight = [&](int d)
            { return (d + id + 7) % 7 == 0 ? Visit{} : stop(p.primary, Working, 1240 + id % 87, 465 + id % 36, d); };
            const auto& cat = p.primary.category;
            p.first = p.second = p.previous = {};
            p.cancelledByWeather = false;
            p.escortsChild = p.missedOuting = false;
            p.dinner = 1140 + (p.family * 13 + day * 7) % 91;
            p.nights = p.role == 2 && (((cat == "Hospital" || cat == "Hotel") && id % 3 == 0) ||
                                       (cat == "Pharmacy" && id % 9 == 0));
            if (p.nights)
            {
                p.previous = overnight(day - 1);
                p.previous.start -= 1440;
                p.first = overnight(day);
                p.bed = std::max(405, p.previous.end() + 25);
                p.wake = p.bed + 440;
                p.dinner = 1130 + phase % 70;
                continue;
            }
            if (pass)
            {
                p.wake = 405 + phase % 60;
                p.bed = std::max(p.dinner + 32, 1230);
                auto extra = people[p.companion].second;
                p.cancelledByWeather = people[p.companion].cancelledByWeather;
                if (extra.route && extra.end() < p.bed)
                {
                    p.second = extra;
                    people[p.companion].escortsChild = true;
                }
                continue;
            }
            if (p.role == 1 && !weekend)
                p.first = stop(p.primary, School, 390 + shift * 2 / 3, 295 + id % 75, day);
            else if (p.role == 2 && (!weekend || (id + day) % 5 == 0))
            {
                int start = cat == "Market" || cat == "Bakery" || cat == "Groceries"     ? 280
                            : (cat == "Restaurant" || cat == "Fast food") && id % 2 == 0 ? 700
                                                                                         : 410;
                int hours = 390 + id % 95;
                if (calendar.ramadan && start == 410)
                    hours -= 75;
                p.first = stop(p.primary, Working, start + shift, hours, day);
                p.first.stay -= std::max(0, p.first.end() - 1380);
            }
            else if (p.role == 0 && phase % 4)
                p.first = optional(p.primary, Shopping, 405 + phase % 285, 27 + id % 55, 1325);
            if (!p.first.route || phase % 5 < 3)
            {
                int start = !p.first.route ? 540 + phase % 550 : std::max(p.first.end() + 36, 975 + phase % 175);
                p.second = optional(p.local, p.leisure ? Visiting : Shopping, start, 30 + phase % 68,
                                    p.age < 16 ? 1229 : 1339);
            }
            if (sim.culture && p.age >= 16)
            {
                // Use the resident’s own neighbourhood route, never teleport
                // a household to a landmark across town.
                if (calendar.ramadan && p.family % 4)
                {
                    p.dinner = calendar.sunset;
                    if (p.second.route && p.second.end() > p.dinner - 35)
                        p.second = {};
                }
                else if (festival.contains(p.seat[2]) && phase % 3)
                {
                    int start = std::max(p.first.end() + 20, festival.event.start + phase % 120);
                    auto visit = optional(p.local, Visiting, start, 60, festival.event.end);
                    if (visit.route)
                        p.second = visit;
                }
                else if (phase % 4 == 0 && (!p.first.route || p.first.end() < 1040))
                {
                    int start = (calendar.holiday ? 1040 : 1080) + phase % 55;
                    auto visit = optional(p.local, Visiting, start, 45, 1290);
                    if (visit.route)
                        p.second = visit;
                }
            }
            p.wake = p.first.route ? std::min(455, p.first.start - 32 - phase % 30) : 415 + phase % 110;
            p.dinner = std::max(p.dinner, std::max(p.first.end(), p.second.end()) + 5);
            p.bed = std::max(p.dinner + 32, (p.age < 16 ? 1230 : 1305) + phase % 93);
        }
}
// Both the timetable and local decisions sample the same sidewalk and door approaches.
// Elapsed is measured from the start of this leg, including on the return journey.
void Population::travelPosition(Citizen& p, float elapsed, bool returning, Crossing* crossing) const
{
    const Visit& v = p.current;
    float minutes = returning ? v.travel - elapsed : elapsed;
    constexpr float door = .42f;
    float distance = std::clamp(minutes, door, v.travel - door) / v.travel * v.route->length();
    V2 walk = city.followStreet(*v.route, distance, returning ? -1 : 1, TravelWay::Sidewalk, p.dir, crossing);
    p.pos = walk;
    if (minutes < door)
        p.pos = p.seat[0] + (walk - p.seat[0]) * (minutes / door);
    else if (minutes > v.travel - door)
        p.pos = walk + (p.seat[p.station()] - walk) * ((minutes - v.travel + door) / door);
}
namespace
{
constexpr int phases = 61;
// Keep family members on the same shifted timetable, including overnight work.
// Minute zero is safe to sample on either side because previous holds the night shift.
int shiftedMinute(int t, int family, int row)
{
    return row ? t + (family + row - 1) % phases - phases / 2 : t;
}

Visit visitAt(const Citizen& p, int t)
{
    return p.previous.contains(t) ? p.previous
        : p.first.contains(t)     ? p.first
        : p.second.contains(t)    ? p.second
                                  : Visit{};
}

// When counting shifted schedules, report the first minute that could
// change this answer. A new visit can override a meal or a night shift.
Activity activityAt(const Citizen& p, const Visit& v, int t, int* until = nullptr)
{
    auto boundary = [&](int minute)
    {
        if (until && minute > t)
            *until = std::min(*until, minute);
    };
    if (until)
        for (const Visit* stop : {&p.previous, &p.first, &p.second})
            if (stop->route)
                boundary(stop->start);
    if (!v.route)
    {
        boundary(p.bed);
        boundary(p.wake);
        boundary(p.dinner);
        boundary(p.dinner + 30);
        boundary(p.wake + 10);
        boundary(p.wake + 30);
        bool rest = p.nights ? t >= p.bed && t < p.wake : t < p.wake || t >= p.bed;
        bool meal = (t >= p.dinner && t < p.dinner + 30) || (t >= p.wake + 10 && t < p.wake + 30);
        return rest ? Sleeping : meal ? Eating : Home;
    }
    boundary(v.start + v.travel);
    boundary(v.end() - v.travel);
    boundary(v.end());
    if (t < v.start + v.travel || t >= v.end() - v.travel)
        return Travel;
    int lunch = v.start + v.travel + v.stay / 2;
    boundary(lunch);
    boundary(lunch + 25);
    if ((v.purpose == School || v.purpose == Working) && t >= lunch && t < lunch + 25)
        return Eating;
    return v.purpose;
}
} // namespace

Activity Population::localActivity(int district, int localId) const
{
    const auto& profiles = city.districts[district].profiles;
    const auto& p = people[profiles[localId % profiles.size()]];
    if (localId < int(profiles.size()))
        return p.activity;
    int t = shiftedMinute(sim.clock % 1440, p.family, localId / int(profiles.size()));
    return activityAt(p, visitAt(p, t), t);
}

void Population::updatePeople()
{
    int t = sim.clock % 1440;
    // Visits and activity totals change only on integer minutes. Keep IDs in
    // resident order so picking, conversation pairing and drawing stay stable.
    if (scheduleMinute != sim.clock)
    {
        scheduleMinute = sim.clock;
        travellers.clear();
        std::fill_n(totals, 8, 0);
        for (auto& p : people)
        {
            p.current = visitAt(p, t);
            p.activity = activityAt(p, p.current, t);
            const auto& j = p.journey;
            if (j.leg != JourneyStage::None)
            {
                p.current = j.visit;
                p.current.start -= sim.clock - t;
                if (j.leg == JourneyStage::AtVenue)
                {
                    p.activity = activityAt(p, p.current, t);
                    if (p.activity == Travel)
                        p.activity = p.current.purpose;
                }
                else
                    p.activity = Travel;
            }
            else if (p.choosesTransport(p.current))
            {
                p.current = {};
                p.activity = activityAt(p, {}, t);
            }
            if (j.leg != JourneyStage::OnBus && j.leg != JourneyStage::Queue)
                p.pos = p.seat[p.station()];
            for (const auto& [id, player] : players)
            {
                const auto& dinner = player->dinner;
                if (dinner.seated(sim.clock) && &p == &people[dinner.guest])
                {
                    p.pos = city.sites[dinner.site].point;
                    p.activity = Visiting;
                    break;
                }
            }
            if (p.activity == Travel)
                travellers.push_back(int(&p - people.data()));
            ++totals[p.activity];
        }
        // Rows cycle through 61 successive minutes. Count each uninterrupted
        // activity once, splitting at the wrap and weighting incomplete cycles.
        std::copy_n(totals, 8, fullTotals.begin());
        for (const auto& d : city.districts)
        {
            int n = int(d.profiles.size());
            for (int j = 0; j < n; ++j)
            {
                const auto& p = people[d.profiles[j]];
                int rows = (d.count - 1 - j) / n;
                const int limit = std::min(rows, phases);
                for (int row = 1; row <= limit;)
                {
                    int minute = shiftedMinute(t, p.family, row);
                    int until = std::min(t + phases / 2 + 1, minute + limit - row + 1);
                    auto activity = activityAt(p, visitAt(p, minute), minute, &until);
                    int span = until - minute;
                    int extra = std::clamp(rows % phases - row + 1, 0, span);
                    fullTotals[activity] += span * (rows / phases) + extra;
                    row += span;
                }
            }
        }
    }
    // Always restore the scheduled position before applying local waits.
    for (int id : travellers)
    {
        auto& p = people[id];
        if (p.journey.leg != JourneyStage::None)
        {
            journeyPosition(p);
            continue;
        }
        const auto& v = p.current;
        bool returning = t >= v.end() - v.travel;
        travelPosition(p, t - (returning ? v.end() - v.travel : v.start) + sim.fraction, returning);
    }
}

const Route& Population::corridorRoute(int index) const
{
    const auto& person = people[index / 2];
    return index % 2 ? person.local : person.primary;
}
} // namespace Dhaka
