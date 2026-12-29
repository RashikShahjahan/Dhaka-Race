#include "Life.h"

namespace Dhaka
{
Game::Game(CitySimulation& shared) : world(shared)
{
    if (!city.meshes.contains(903))
        city.buildUmbrellas();
    scene.fitStreetLife();
}

void Game::loadData(const string& data)
{
    if (!offline)
        return;
    city.loadData(data, population.people);
    scene.fitStreetLife();
}

void Game::start(const string& data, const string& savePath, bool apartmentMode, bool createPlayer)
{
    if (!offline)
        return;
    loadData(data);
    city.buildUmbrellas();
    household.family[1].food = 74;
    household.family[1].social = 66;
    household.family[1].joy = 55;
    saves.saveFile = savePath;
    explore(city.home);
    bool loaded = !saves.saveFile.empty() && restore();
    if (!loaded)
        notices.news = "A new morning by the Buriganga";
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
        world.startDay();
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
    if (offline)
    {
        player.gesturing = scene.seconds < avatar.gestureUntil;
        player.updateExposure(minutes, riding);
    }
}

void Game::minute(bool moveBuses, int onShift)
{
    if (!offline || household.pending() >= 0)
        return;
    world.minute(moveBuses, player.actorId, onShift);
    syncNotices();
}

// Time skips discard old local queues after the jump. A shared view
// must never fast-forward the clock or clear another street's drivers.
void Game::skipMinutes(int minutes, int workingMember, int shelteredFrom)
{
    if (!offline || minutes <= 0)
        return;
    for (int i = 0; i < minutes; ++i)
    {
        updateExposure(1, i >= shelteredFrom);
        minute(true, workingMember);
        population.updatePeople();
    }
    population.nearby.clear();
    transport.traffic.clear();
    transport.refreshIn = 0;
}

void Game::syncNotices()
{
    auto& expired = player.expiredParcel;
    if (expired.site >= 0)
    {
        if ((menus.waypoint - city.shopDoor(expired.site, expired.sign)).length() < .001f)
            menus.waypointName.clear();
        expired = {};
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
    if (sim.speed && active)
    {
        constexpr float town[] = {0, .125f, 1, 5}, flat[] = {0, 4, 12, 32};
        scene.seconds += dt;
        if (offline)
        {
            // Offline outings can interrupt a fast frame at a minute boundary.
            player.gesturing = scene.seconds < avatar.gestureUntil;
            world.advance(dt * (avatar.inside ? flat : town)[sim.speed],
                          [this]() { return household.pending() >= 0; });
        }
        syncNotices();
        scene.moveFamily(dt * (avatar.inside ? flat[sim.speed] / 4 : 1));
    }
    else if (offline)
    {
        sim.weather = weatherAt(sim.clock + double(sim.fraction));
        transport.syncTraffic();
    }
    if (menus.panel == Panel::Match)
        menus.updateMatch(dt);
    navigate(input);
    float splash = player.updateSpray();
    if (offline && splash > 0 && avatar.onFoot() && sim.speed && active)
    {
        auto& clothes = household.family[household.selected].clothes;
        clothes.wet = std::min(1.f, clothes.wet + splash * dt * 1.6f);
    }
    present(dt);
    if (!offline)
        return;
    saves.autosave += dt;
    if (saves.autosave >= 30 && !saves.saveFile.empty())
    {
        if (!save())
            notices.news = "Could not save this household";
        saves.autosave = 0;
    }
}

void Game::present(float dt)
{
    scene.drawWorld();
    if (notices.news != menus.lastNotice)
    {
        menus.lastNotice = notices.news;
        menus.noticeTime = 3.5f;
    }
    menus.noticeTime = std::max(0.f, menus.noticeTime - dt);
    menus.hud();
}
} // namespace Dhaka
