#include "Life.h"

namespace Dhaka
{
void Game::loadData(const string& data)
{
    city.loadData(data, population.people);
    scene.fitStreetLife();
}

void Game::start(const string& data, const string& savePath, bool apartmentMode, bool createPlayer)
{
    loadData(data);
    city.buildUmbrellas();
    household.family[1].food = 74;
    household.family[1].social = 66;
    household.family[1].joy = 55;
    saves.saveFile = savePath;
    explore(city.home);
    bool loaded = !saves.saveFile.empty() && restore();
    if (!loaded)
    {
        auto lives = population.initialLives();
        for (size_t i = 0; i < lives.size(); ++i)
            population.people[i].life = std::move(lives[i]);
        notices.news = "A new morning by the Buriganga";
    }
    avatar.inside = apartmentMode || (loaded && household.solo() && avatar.inside);
    if (household.pending() >= 0)
        avatar.inside = true;
    if (avatar.inside)
    {
        avatar.room = {};
        if (household.solo())
            avatar.center = household.profile.entrance;
    }
    if (!loaded)
    {
        population.planDay();
        // Start with real journeys already in progress at 08:00.
        int morning = sim.clock;
        for (sim.clock = 0; sim.clock <= morning; ++sim.clock)
        {
            sim.weather = weatherAt(sim.clock);
            if (sim.clock)
                transport.moveRickshaws(60);
            transport.commuteMinute(sim.clock == 0);
        }
        sim.clock = morning;
    }
    sim.weather = weatherAt(sim.clock);
    population.updatePeople();
    if (household.pending() >= 0)
        menus.open(Panel::Encounter);
    if (!loaded && createPlayer && !savePath.empty())
        menus.setup.begin(*this);
    if (music)
        notices.sound("music", Audio::Score, true);
}

void Game::clearParcel()
{
    auto& job = household.parcel;
    if (job.site >= 0 && (menus.waypoint - city.shopDoor(job.site, job.sign)).length() < .001f)
        menus.waypointName.clear();
    job = {};
}

void Game::answer(bool chat)
{
    if (household.pending() < 0)
        return;
    household.answer(chat);
    menus.open(household.pending() < 0 ? Panel::None : Panel::Encounter);
}

void Game::updateExposure(float minutes, bool riding)
{
    for (int i : {0, 1})
    {
        auto& member = household.family[i];
        bool outside = i == household.selected && avatar.onFoot() && !riding;
        float rain = 0;
        if (outside && sim.weather.rain > 0 && !city.underAwning(avatar.center))
        {
            // Umbrellas deflect most vertical rain but not wind-driven rain.
            bool umbrella = sim.weather.rain >= .17f && (avatar.walking || scene.seconds >= avatar.gestureUntil);
            rain = sim.weather.rain * (umbrella ? .18f + .25f * sim.weather.wind.length() : 1);
        }
        member.clothes.advance(minutes, rain, 0, 0, !outside);
        if (outside && member.clothes.wet > .6f)
            member.joy = std::max(0.f, member.joy - minutes * .25f);
    }
}

void Game::minute(bool moveBuses, int onShift)
{
    if (household.pending() >= 0)
        return;
    if (moveBuses)
        transport.advanceTraffic(60, false);
    ++sim.clock;
    sim.weather = weatherAt(sim.clock);
    if (sim.clock % 1440 == 0)
    {
        population.finishResidentDay();
        shops.sold.clear();
        household.closeDay();
        population.planDay();
    }
    transport.commuteMinute();
    if (household.solo())
    {
        household.utilityMinute();
        population.supplyMinute();
    }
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
        population.socialMinute();
        if (household.parcel.site >= 0 && (now == 0 || now > calendar.closes))
        {
            clearParcel();
            notices.news = "Delivery expired at closing   /   No pay";
        }
        population.businessMinute();
    }
    if (household.pending() >= 0)
    {
        // An outing can start mid-drive or while following a bus. Leave
        // street controls behind before switching to the encounter scene.
        if (!avatar.inside)
            toggleHome();
        menus.open(Panel::Encounter);
    }
}

void Game::tick(const Request& input)
{
    scene.screen = {float(input.Width), float(input.Height)};
    menus.ui = std::min(scene.screen.X / 1180, scene.screen.Y / 700);
    float dt = std::clamp(input.Dt, 0.f, .25f);
    auto& tap = menus.mapTap;
    if (input.Horizontal || input.Vertical)
        tap = {};
    if (tap.remaining > 0 && (tap.remaining -= dt) <= 0)
    {
        if (tap.resident >= 0 && avatar.zoom >= 10 && menus.panel == Panel::None)
        {
            menus.focus = tap.resident;
            menus.open(Panel::Residents);
        }
        tap = {};
    }
    scene.frameDt = dt;
    if (sim.speed || menus.panel == Panel::Encounter || menus.panel == Panel::Wardrobe)
        scene.faceTime += dt;
    bool active = !avatar.transfer &&
                  (menus.panel == Panel::None || menus.panel == Panel::Residents || menus.panel == Panel::Day);
    scene.animationDt =
        (sim.speed && active) || avatar.transfer || menus.panel == Panel::Encounter || menus.panel == Panel::Wardrobe
            ? dt
            : 0;
    sim.weather = weatherAt(sim.clock + double(sim.fraction));
    transport.syncTraffic();
    if (sim.speed && active)
    {
        constexpr float town[] = {0, .125f, 1, 5}, flat[] = {0, 4, 12, 32};
        scene.seconds += dt;
        float remaining = dt * (avatar.inside ? flat : town)[sim.speed];
        while (remaining > 0 && household.pending() < 0)
        {
            float part = std::min(remaining, 1 - sim.fraction);
            updateExposure(part);
            transport.advanceTraffic(part * 60, !avatar.inside && !avatar.room && avatar.zoom < 10);
            remaining -= part;
            sim.fraction += part;
            if (sim.fraction >= 1)
            {
                sim.fraction = 0;
                minute(false);
            }
        }
        if (household.pending() >= 0)
            sim.fraction = 0;
        sim.weather = weatherAt(sim.clock + double(sim.fraction));
        scene.moveFamily(dt * (avatar.inside ? flat[sim.speed] / 4 : 1));
        population.updatePeople();
        population.updateResidents(transport);
    }
    if (menus.panel == Panel::Match)
        menus.updateMatch(dt);
    navigate(input);
    float splash = transport.updateSpray();
    if (splash > 0 && avatar.onFoot() && sim.speed && active)
    {
        auto& clothes = household.family[household.selected].clothes;
        clothes.wet = std::min(1.f, clothes.wet + splash * dt * 1.6f);
    }
    scene.drawWorld();
    if (notices.news != menus.lastNotice)
    {
        menus.lastNotice = notices.news;
        menus.noticeTime = 3.5f;
    }
    menus.noticeTime = std::max(0.f, menus.noticeTime - dt);
    menus.hud();
    saves.autosave += dt;
    if (saves.autosave >= 30 && !saves.saveFile.empty())
    {
        if (!save())
            notices.news = "Could not save this household";
        saves.autosave = 0;
    }
}
} // namespace Dhaka
