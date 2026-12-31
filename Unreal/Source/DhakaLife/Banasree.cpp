#include "Banasree.h"
#include <stdexcept>

namespace Dhaka
{
using namespace Banasree;

const char* StreetReplay::name() const
{
    constexpr const char* names[] = {"apartment", "gate", "walk", "handoff", "counter", "leave",
                                    "corner", "dining", "board", "drive", "return", "done"};
    return names[leg];
}

void StreetReplay::begin(Game& g, const string& condition)
{
    g.menus.setup.begin(g);
    g.menus.setup.finish(g);
    if (g.city.places[g.city.home].name != "Banasree")
        throw std::runtime_error("Missing Banasree home");
    for (int i = 0; i < int(g.city.sites.size()); ++i)
    {
        const auto& s = g.city.sites[i];
        if (s.model == 10 && (s.point - Restaurant * Units).length() < .001f)
            restaurant = i;
    }
    if (restaurant < 0)
        throw std::runtime_error("Missing Road 5 restaurant");
    // Walking downstairs advances the apartment clock by about 46 minutes.
    if (condition == "day") g.sim.clock = 431;
    else if (showcase && condition == "noon") g.sim.clock = 672;
    else if (condition == "sunset") g.sim.clock = 1052;
    else if (condition == "night") g.sim.clock = 1172;
    else if (condition == "rain") g.sim.clock = 67149;
    // The benchmark rain falls in the afternoon. Use a separate storm
    // just after sunset, while the tea counter is still serving.
    else if (showcase && condition == "rain-evening") g.sim.clock = 68768;
    else throw std::runtime_error("Unknown Road 5 replay condition");
    g.sim.weather = weatherAt(g.sim.clock);
    // The fresh game already has 08:00 commuters. Never carry those trips
    // across a clock jump (especially backwards into the early morning).
    for (auto& person : g.population.people)
    {
        person.journey = {};
        person.commute = {};
    }
    g.transport.hired.clear();
    g.population.planDay();
    g.transport.commuteMinute(true);
    g.population.updatePeople();
    g.avatar.homeYaw = 0;
    auto& car = g.player.sedan;
    car.pos = street(-65, -2);
    car.dir = axis(-1);
    g.sim.speed = 0;
}

void StreetReplay::input(Game& g, Request& r)
{
    const bool afterDriver = shot && string(shot) == "driver";
    shot = nullptr;
    ++frame;
    ++elapsed;
    r.Horizontal = r.Vertical = 0;
    r.Dt = .05f;
    auto& a = g.avatar;
    auto& car = g.player.sedan;
    const auto& tea = g.city.guideDoor({g.city.home, true});
    auto key = [&](int k) { g.event({r.Width, r.Height, 1, k}); };
    auto next = [&]() { leg = Leg(leg + 1); elapsed = 0; };
    auto check = [&](bool ok)
    {
        if (!ok)
            throw std::runtime_error(string("Banasree replay failed at ") + name() + " frame " + to_string(frame));
    };
    check(elapsed <= 600);
    auto walk = [&](V2 target)
    {
        r.Dt = .1f;
        auto delta = target - a.center;
        if (delta.length() < .035f)
            return true;
        a.yaw = delta.yaw();
        r.Vertical = 1;
        return false;
    };
    const float along = (a.center - Junction * Units).dot(axis(1)) / Units;
    switch (leg)
    {
    case Apartment:
    {
        if (shoulders)
        {
            if (elapsed == 1)
            {
                key(18);
                if (fixedShoulder < 0) key(18);
                a.homeYaw = -33;
                a.homeZoom = 1.15f;
            }
            if (elapsed == 16) shot = "portrait";
            if (elapsed == 17)
            {
                a.homeYaw = 0;
                a.homeZoom = 2.65f;
            }
            if (elapsed == 126) shot = "door";
            if (elapsed == 206) shot = "stairs";
        }
        if (elapsed == 28) shot = "apartment";
        int t = elapsed - 35;
        if (t <= 0) break;
        g.sim.speed = 1;
        if (t <= 19) r.Horizontal = 1;
        else if (t <= 74) r.Vertical = 1;
        else if (t <= 81) r.Horizontal = -1;
        else r.Vertical = 1;
        if (!a.home.door && g.homePrompt().title == "Open apartment door") key(6);
        if (!a.home.gate && g.homePrompt().title == "Open street gate") key(6);
        if (!a.inside)
        {
            r.Vertical = 0;
            next();
        }
        break;
    }
    case Gate:
        if (gateWalk && elapsed <= 24)
        {
            a.yaw = axis(1).yaw() - 120;
            if (elapsed == 20) shot = "turn";
            break;
        }
        a.yaw = axis(1).yaw() + 32;
        if (elapsed == (gateWalk ? 29 : 24)) shot = "gate";
        if (elapsed == 30) next();
        break;
    case Walk:
        if (gateWalk && !passedNeighbour)
        {
            if (elapsed == 36) shot = "neighbour";
            passedNeighbour = walk(street(79, -8.5f));
            break;
        }
        if (walk(tea.point - forward(g.city.sites[tea.id].yaw) * .34f))
            next();
        break;
    case Handoff:
        a.yaw = g.city.sites[tea.id].yaw;
        if (!shoulders) a.shoulder = 1;
        if (elapsed == 1 && leftHandoff) key(18);
        if (elapsed == 1) g.scene.seconds += 7 - handoffBeat(g.scene.seconds, tea.id);
        if (elapsed == 22) shot = "handoff";
        if (elapsed == 46)
        {
            check(g.actions.prompt.id == tea.id);
            if (!shoulders) a.shoulder = 0;
            key(6);
            check(a.room.site == tea.id);
            next();
        }
        break;
    case Counter:
        if (elapsed <= 39) r.Vertical = 1;
        if (elapsed == 42)
        {
            const int item = g.city.suppliers[g.city.home].drink;
            const int before = g.shops.remainingStock(tea, item);
            const int cash = g.household.budget.funds;
            key(6);
            auto& options = g.actions.menu.actions;
            auto it = std::find_if(options.begin(), options.end(), [&](const Choice& c)
                                   { return c.verb == Verb::Pack && c.index == item; });
            check(it != options.end());
            paid = it->price;
            g.actions.choose(int(it - options.begin()));
            check(paid > 0 && g.household.budget.funds == cash - paid && g.shops.remainingStock(tea, item) == before - 1);
        }
        if (elapsed == 56) shot = "counter";
        if (elapsed == 74) next();
        break;
    case Leave:
    case Dining:
        if (leg == Dining && elapsed == 20) shot = "dining";
        if (leg == Dining && elapsed <= 26) break;
        if (g.actions.prompt.kind == Target::Exit)
        {
            key(6);
            check(!a.room);
            next();
        }
        else r.Vertical = -1;
        break;
    case Corner:
        // Make up the longer pavement walk on the way to the restaurant.
        // Reach the parked car in the original daylight traffic window.
        if (gateWalk) r.Jog = elapsed <= 35;
        if (elapsed == 1 && shoulders && !leftHandoff && !fixedShoulder) key(18);
        if (showcase && elapsed == 155) shot = "junction";
        if (elapsed == 65) shot = "pavement";
        if (along > 12) walk(street(11, 7));
        else if (along > -9) walk(street(-10, 7));
        else if (!walk(g.city.shopDoor(restaurant, 0) - axis(-1).side() * .15f))
        {
            // Face the entrance while sidestepping the final few metres.
            auto toward = forward(a.yaw);
            a.yaw = g.city.sites[restaurant].yaw;
            r.Vertical = toward.dot(forward(a.yaw));
            r.Horizontal = toward.dot(forward(a.yaw).side());
        }
        else
        {
            check(g.actions.prompt.kind == Target::Store && g.actions.prompt.id == restaurant);
            key(6);
            check(a.room.site == restaurant);
            next();
        }
        break;
    case Board:
        if (along > -25) walk(street(-26, -7));
        else if (walk(street(-65, -7)))
        {
            check(g.player.besideCar());
            key(8);
            check(a.driving);
            next();
        }
        break;
    case Drive:
    {
        float distance = (car.pos - Junction * Units).dot(axis(along)) / Units;
        // On the narrow stretch, move towards the left kerb before
        // meeting oncoming traffic. Follow the usual line back to the bay.
        float offset = -2;
        for (const auto& other : g.transport.traffic)
        {
            V2 delta = other.pos - car.pos;
            float ahead = delta.dot(car.dir);
            if (other.dir.dot(car.dir) < -.9f && ahead > -1 && ahead < 3 &&
                std::abs(delta.dot(car.dir.side())) < .65f)
                offset = -2.6f;
        }
        V2 aim = street(distance + 12, offset) - car.pos;
        r.Horizontal = std::clamp(std::remainder(aim.yaw() - car.dir.yaw(), 360.f) / 40, -1.f, 1.f);
        float remaining = 135 - distance;
        if (remaining > .3f)
            r.Vertical = std::min(.82f, std::sqrt(7 * remaining) / (16 * g.sim.weather.trafficFactor()));
        else if (car.driver.velocity <= .5f)
        {
            key(8);
            check(!a.driving && std::abs(remaining) < 1);
            next();
        }
        if (lastDistance < -36 && distance >= -36) shot = "driver";
        if (afterDriver) shot = "driver-next";
        if (lastDistance < 58 && distance >= 58) shot = "drive";
        lastDistance = distance;
        break;
    }
    case Return:
        if (gateWalk && elapsed == 160) shot = "return";
        if (along > 95) walk(street(94, -6));
        else if (along > 64) walk(street(63, -9));
        else if (walk(g.household.profile.entrance))
        {
            key(6);
            check(a.inside);
            next();
        }
        break;
    case Done:
        if (elapsed == 16) g.quit = true;
        break;
    }
}

void StreetReplay::camera(Game& g) const
{
    if (fixedShoulder) return;
    if (leg == Handoff && !shoulders)
    {
        const auto& tea = g.city.guideDoor({g.city.home, true});
        g.scene.view(at(tea.point, .24f), g.city.sites[tea.id].yaw, 5, .127f, false);
    }
    if (leg != Drive || lastDistance > 0) return;
    // Right-hand driver eye just behind the windshield.
    auto& car = g.player.sedan;
    g.scene.view(at(car.pos, .23f), car.dir.yaw(), 3, 1, false);
    g.scene.camera.Position = at(car.pos + car.dir.side() * .07f + car.dir * .08f,
                                 g.city.streetHeight(car.pos) + .21f);
}
}
