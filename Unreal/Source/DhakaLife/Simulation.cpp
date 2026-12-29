#include "Simulation.h"

namespace Dhaka
{
PlayerState::PlayerState(CitySimulation& session, bool offline)
    : world(session), actorId(session.nextId++), city(session.city), sim(session.sim),
      household(city, sim, notices, session.shops), offlineView(offline)
{
    if (!offline && !city.places.empty())
    {
        avatar.dest = city.home;
        avatar.center = city.places[avatar.dest].spawn;
        avatar.yaw = city.places[avatar.dest].yaw;
        household.profile.district = city.nearestDistrict(avatar.center);
        household.profile.entrance = avatar.center;
        household.autonomy = false;
    }
    world.players.emplace(actorId, this);
    world.transport.refreshIn = 0;
}

PlayerState::~PlayerState()
{
    if (dinner.guest >= 0)
        world.population.scheduleMinute = -1;
    world.players.erase(actorId);
    world.transport.refreshIn = 0;
}

bool Population::reserved(int resident) const
{
    return resident >= 0 && std::any_of(players.begin(), players.end(), [resident](const auto& entry)
    {
        return entry.second->dinner.guest == resident;
    });
}

void CitySimulation::start(const string& data)
{
    city.loadData(data, population.people);
    sim.culture = true;
    startDay();
    transport.publicService(city.places[city.home].spawn);
    population.updatePeople();
}

void CitySimulation::startDay()
{
    auto lives = population.initialLives();
    for (size_t i = 0; i < lives.size(); ++i)
        population.people[i].life = std::move(lives[i]);
    population.planDay();
    // Start with real journeys already in progress at 08:00.
    int morning = sim.clock;
    const int midnight = morning / 1440 * 1440;
    for (sim.clock = midnight; sim.clock <= morning; ++sim.clock)
    {
        sim.weather = weatherAt(sim.clock);
        if (sim.clock != midnight)
            transport.moveRickshaws(60);
        transport.commuteMinute(sim.clock == midnight);
    }
    sim.clock = morning;
}

void CitySimulation::minute(bool moveBuses, PlayerId worker, int onShift)
{
    if (moveBuses)
        transport.advanceTraffic(60, false);
    ++sim.clock;
    sim.weather = weatherAt(sim.clock);
    if (sim.clock % 1440 == 0)
    {
        population.finishResidentDay();
        shops.sold.clear();
        for (auto& [key, actor] : players)
            if (!actor->leasedHousing)
                actor->household.closeDay();
        population.planDay();
        ++completedDays;
    }
    transport.commuteMinute();
    for (auto& [key, actor] : players)
        if (actor->household.solo())
            actor->household.utilityMinute();
    if (shops.teaDistrict >= 0 && sim.clock % 60 == 0)
        shops.sold.erase(shops.teaKey());
    population.supplyMinute();
    for (auto& [key, actor] : players)
        if (actor->household.pending() < 0)
            actor->minute(key == worker ? onShift : -1);
}

void PlayerState::minute(int onShift)
{
    household.advance(onShift);
    if (household.solo())
    {
        const auto calendar = sim.today();
        int now = sim.clock % 1440;
        for (int prayer : calendar.prayers())
            if (now == prayer)
                notices.news = calendar.ramadan && now == calendar.sunset ? "Sunset   /   Iftar" : "Azaan   /   Prayer time";
        if (calendar.pause.start == now && calendar.pause.end)
            notices.news = sim.service();
        if (calendar.festival.start == now && calendar.festival.end)
            notices.news = string(calendar.festival.name) + "   /   P  ·  Calendar";
        socialMinute();
        if (household.parcel.site >= 0 && (now == 0 || now > calendar.closes))
        {
            expiredParcel = household.parcel;
            household.parcel = {};
            notices.news = "Delivery expired at closing   /   No pay";
        }
        businessMinute();
    }
}

void PlayerState::updateExposure(float minutes, bool riding)
{
    for (int i : {0, 1})
    {
        auto& member = household.family[i];
        bool outside = i == household.selected && pedestrian() && !riding;
        float rain = 0;
        if (outside && sim.weather.rain > 0 && !city.underAwning(origin()))
        {
            // Umbrellas deflect most vertical rain but not wind-driven rain.
            bool umbrella = sim.weather.rain >= .17f && (avatar.walking || !gesturing);
            rain = sim.weather.rain * (umbrella ? .18f + .25f * sim.weather.wind.length() : 1);
        }
        member.clothes.advance(minutes, rain, 0, 0, !outside);
        if (outside && member.clothes.wet > .6f)
            member.joy = std::max(0.f, member.joy - minutes * .25f);
    }
}

// Elapsed time is supplied once by the city owner. Never infer it from
// the number of clients, their frame rates, menus or indoor locations.
void CitySimulation::advance(float minutes, const std::function<bool()>& interrupt)
{
    sim.weather = weatherAt(sim.clock + double(sim.fraction));
    transport.syncTraffic();
    bool local = std::any_of(players.begin(), players.end(), [](const auto& entry)
                             { return entry.second->outdoors(); });
    while (minutes > 0)
    {
        float part = std::min(minutes, 1 - sim.fraction);
        for (auto& [key, actor] : players)
            actor->updateExposure(part);
        transport.advanceTraffic(part * 60, local);
        minutes -= part;
        sim.fraction += part;
        if (sim.fraction >= 1)
        {
            sim.fraction = 0;
            minute(false);
            if (interrupt && interrupt())
                break;
        }
    }
    sim.weather = weatherAt(sim.clock + double(sim.fraction));
    population.updatePeople();
    population.updateResidents(transport);
}
} // namespace Dhaka
