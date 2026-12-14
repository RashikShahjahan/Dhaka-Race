#include "Life.h"
namespace Dhaka
{
void Game::cityView()
{
    avatar.room = {};
    avatar.inside = false;
    avatar.tracked = avatar.bus = avatar.riding = -1;
    if (avatar.zoom >= 10 && !avatar.planning)
    {
        avatar.center = transport.nearestSidewalk(avatar.center);
        avatar.zoom = .56f;
    }
    else
    {
        avatar.center = {102.4f, 166.4f};
        avatar.zoom = 1480;
    }
    menus.open(Panel::None);
}
void Game::resetView()
{
    avatar.velocity = {};
    avatar.transfer = {};
    avatar.armLength = 100;
    avatar.room = {};
    avatar.inside = avatar.planning = false;
    avatar.tracked = avatar.bus = avatar.riding = transport.firstStop = -1;
    transport.preview = {};
    menus.open(Panel::None);
}
void Game::toggleHome()
{
    bool leaving = avatar.inside;
    resetView();
    avatar.inside = !leaving;
    if (leaving)
        avatar.zoom = .56f;
}
void Game::explore(int place)
{
    resetView();
    avatar.center = city.places[place].spawn;
    avatar.yaw = city.places[place].yaw;
    avatar.zoom = .56f;
    avatar.dest = place;
}
void Game::mapClick(V2 p, bool twice)
{
    if (avatar.inside)
    {
        constexpr V3 spots[] = {{-3, 1, 3.42f},        {3.85f, .8f, 2.36f},   {-5.27f, 1, .28f},
                                {-3.1f, .88f, -2.49f}, {5.34f, .91f, -.87f},  {-.56f, .78f, .42f},
                                {.27f, 1, 3.94f},      {3.56f, .64f, -3.54f}, {1.42f, 0, -2.08f}};
        constexpr Task tasks[] = {Cook, Sleep, Shower, Read, Work, Meal, Trip, Garden, Call};
        float best = scene.screen.Y * .13f;
        int id = -1;
        for (int i = 0; i < 9; ++i)
        {
            float d = (scene.project(spots[i]) - p).length();
            if (d < best)
            {
                best = d;
                id = i;
            }
        }
        if (id == 6)
            menus.open(Panel::Search);
        else if (id >= 0)
            household.add(household.selected, household.make(tasks[id]));
        return;
    }
    V2 point = scene.ground(p);
    if (avatar.planning)
    {
        int node = city.closest(point * (1 / Units));
        if (transport.firstStop < 0)
        {
            transport.firstStop = node;
            notices.news = "Pick a second stop at least 300 m away";
            return;
        }
        transport.preview = city.path(transport.firstStop, node);
        if (transport.preview.nodes.empty() || transport.preview.length() < 300)
        {
            transport.preview = {};
            notices.news = "Choose a farther connected stop";
        }
        else
        {
            Bus candidate{transport.preview};
            candidate.indexStops(city);
            int matches = 0;
            for (const auto& person : population.people)
            {
                auto served = [&](const Visit& v)
                {
                    if (!person.choosesTransport(v))
                        return false;
                    auto a = candidate.catchment.find(v.route->nodes.front());
                    auto b = candidate.catchment.find(v.route->nodes.back());
                    return a != candidate.catchment.end() && b != candidate.catchment.end() &&
                           a->second.stop != b->second.stop;
                };
                matches += served(person.first) || served(person.second);
            }
            notices.news = to_string(int(transport.preview.length())) + " m   /   " +
                           to_string(candidate.stops.size()) + " stops   /   " + to_string(matches) +
                           " residents within walking distance at both ends";
        }
    }
    else if (twice && avatar.zoom >= 10)
    {
        avatar.center = transport.nearestSidewalk(point);
        avatar.zoom = .56f;
        avatar.tracked = avatar.bus = -1;
    }
    else
    {
        int id = -1;
        float best = 25 * menus.ui;
        for (int i = 0; i < int(population.people.size()); ++i)
        {
            auto& c = population.people[i];
            if (c.activity != Travel)
                continue;
            float delta = (scene.project(at(c.pos, avatar.zoom >= 10 ? 0 : .22f)) - p).length();
            if (delta < best)
            {
                id = i;
                best = delta;
            }
        }
        if (id >= 0)
        {
            menus.focus = id;
            menus.open(Panel::Residents);
        }
    }
}
void Game::event(const Request& e)
{
    if (avatar.transfer)
        return;
    if (e.Kind == 2)
    {
        press = {e.X, e.Y};
        drag = false;
    }
    else if (e.Kind == 3)
    {
        if ((V2{e.X, e.Y} - press).length() > 4)
            drag = true;
        if (!drag || (menus.panel != Panel::None && menus.panel != Panel::Photo))
            return;
        if (avatar.room)
            avatar.room.angle = std::clamp(avatar.room.angle + e.Dx * .18f, -22.f, 22.f);
        else if (avatar.inside)
            avatar.homeYaw += e.Dx * .3f;
        else if (avatar.zoom < 10)
            avatar.yaw += e.Dx * .26f;
        else
        {
            avatar.center = avatar.center - V2{e.Dx, e.Dy} * (2 * avatar.zoom / std::max(1.f, scene.screen.Y));
            avatar.tracked = avatar.bus = -1;
        }
    }
    else if (e.Kind == 4 && !e.Button && !drag)
    {
        for (auto it = menus.hits.rbegin(); it != menus.hits.rend(); ++it)
            if (it->box.contains({e.X, e.Y}))
            {
                auto action = it->click;
                action();
                return;
            }
        if (menus.panel == Panel::None && !avatar.room)
            mapClick({e.X, e.Y}, e.Clicks > 1);
    }
    else if (e.Kind == 5 && (menus.panel == Panel::None || menus.panel == Panel::Photo))
    {
        float factor = std::pow(1.1f, e.Dy);
        if (avatar.room)
            avatar.room.zoom = std::clamp(avatar.room.zoom * factor, 1.7f, 4.2f);
        else if (avatar.inside)
            avatar.homeZoom = std::clamp(avatar.homeZoom * factor, .58f, 8.f);
        else
            avatar.zoom = std::clamp(avatar.zoom * factor, avatar.planning ? 10.f : .44f,
                                     menus.panel == Panel::Photo ? 9.f : 1480.f);
    }
    else if (e.Kind == 6 && menus.panel == Panel::Search)
    {
        if (e.Key == 8)
        {
            if (!menus.query.empty())
                menus.query.pop_back();
        }
        else if (menus.query.size() < 30)
            menus.query.push_back(char(e.Key));
        menus.page = 0;
    }
    else if (e.Kind == 1 && menus.panel != Panel::Encounter)
    {
        if (e.Key == 7)
        {
            if (menus.panel != Panel::None)
                menus.open(Panel::None);
            else if (avatar.planning)
            {
                avatar.planning = false;
                transport.firstStop = -1;
                transport.preview = {};
            }
            else if (avatar.riding >= 0)
                actions.leaveBus();
            else if (avatar.tracked >= 0 || avatar.bus >= 0)
                avatar.tracked = avatar.bus = -1;
            else
                menus.open(Panel::Settings);
            return;
        }
        if (menus.panel == Panel::Search)
            return;
        if (e.Key == 17)
        {
            menus.open(menus.panel == Panel::None ? Panel::Phone : Panel::None);
            return;
        }
        if (menus.panel == Panel::Photo)
        {
            if (e.Key == 13)
                menus.photoRequested = true;
            return;
        }
        auto toggle = [&](Panel p) { menus.open(menus.panel == p ? Panel::None : p); };
        switch (e.Key)
        {
        case 1:
            if (avatar.inside)
                toggle(Panel::Activities);
            break;
        case 2:
        case 3:
        case 4:
            sim.speed = e.Key - 1;
            break;
        case 5:
            toggle(Panel::Lines);
            break;
        case 6:
            actions.interact();
            break;
        case 15:
            if (menus.panel == Panel::Bag)
                menus.open(Panel::None);
            else if (menus.panel == Panel::None)
                actions.openBag();
            break;
        case 18:
            if (menus.panel == Panel::None && avatar.onFoot())
                avatar.shoulder = avatar.shoulder == 0 ? 1 : avatar.shoulder == 1 ? -1 : 0;
            break;
        case 19:
            if (menus.panel == Panel::None || menus.panel == Panel::Wardrobe)
                toggle(Panel::Wardrobe);
            break;
        case 16:
            toggle(Panel::Budget);
            break;
        case 8:
            if (avatar.room)
            {
                avatar.room.angle = 0;
                avatar.room.zoom = 3.1f;
            }
            else if (avatar.inside)
            {
                avatar.homeZoom = 2.65f;
                avatar.homeYaw = -12;
            }
            break;
        case 9:
            toggle(Panel::Residents);
            break;
        case 10:
            toggle(Panel::Search);
            break;
        case 11:
            toggleHome();
            break;
        case 13:
            sim.speed = sim.speed ? 0 : 1;
            break;
        case 14:
            household.selected = 1 - household.selected;
            if (menus.panel == Panel::Acquaintances)
                menus.open(menus.panel);
            if (menus.panel == Panel::Interact)
                actions.interact();
            break;
        default:
            break;
        }
    }
}
void Game::advanceTransfer(float dt)
{
    avatar.transfer.elapsed += dt;
    if (avatar.transfer.elapsed < 1.35f)
        return;
    if (avatar.transfer.phase == Transfer::EnterRickshaw)
    {
        explore(avatar.transfer.destination);
        V2 dir = forward(avatar.yaw);
        avatar.startTransfer(Transfer::ExitRickshaw, avatar.center - dir.side() * .41f + dir * .07f, dir);
    }
    else
        avatar.transfer = {};
}

void Game::navigate(const Request& input)
{
    avatar.walking = false;
    if (avatar.transfer)
    {
        advanceTransfer(scene.frameDt);
        return;
    }
    if (menus.panel != Panel::None || (!avatar.room && !avatar.onFoot()) ||
        (!sim.speed && !input.Horizontal && !input.Vertical))
        avatar.velocity = {};
    if (avatar.room)
    {
        if (menus.panel == Panel::None)
            avatar.walkRoom(input);
        return;
    }
    if (avatar.bus < 0)
        avatar.riding = -1;
    else if (avatar.riding >= 0 && (transport.buses[avatar.bus].trips != avatar.riding ||
                            (menus.panel == Panel::None && (input.Horizontal || input.Vertical))))
    {
        actions.leaveBus();
        return;
    }
    if (menus.panel == Panel::None)
    {
        if (avatar.inside)
            avatar.homeYaw += input.Turn * input.Dt * 90;
        else
        {
            avatar.yaw += input.Turn * input.Dt * 90;
            auto f = forward(avatar.zoom >= 10 ? 0 : avatar.yaw);
            V2 move = f * input.Vertical + f.side() * input.Horizontal;
            V2 delta = avatar.zoom < 2 ? avatar.footStep(move, input) * .195f
                                : move.unit() * (std::min(input.Dt, .1f) * avatar.zoom * 1.25f);
            if (delta.length() > .000001f)
            {
                avatar.tracked = avatar.bus = -1;
                avatar.gestureUntil = 0;
                V2 before = avatar.center;
                if (avatar.zoom < 2)
                {
                    float depth = city.waterDepth(before, sim.weather);
                    delta = delta * (1 - std::min(.62f, depth * .032f));
                    avatar.center = transport.walk(before, delta);
                    if (depth > 0)
                    {
                        auto& member = household.family[household.selected];
                        float mud = member.clothes.mud;
                        member.clothes.advance(0, 0, depth, (avatar.center - before).length() / .195f, false);
                        member.clean = std::max(0.f, member.clean - 12 * (member.clothes.mud - mud));
                    }
                }
                else
                    avatar.center = avatar.center + delta;
                avatar.walking = (before - avatar.center).length() > .00001f;
                if (avatar.walking)
                    avatar.heading = (avatar.center - before).yaw();
                else
                    avatar.velocity = {};
            }
        }
    }
    if (!avatar.walking)
        avatar.heading = avatar.yaw;
    if (avatar.tracked >= 0)
    {
        auto& c = population.people[avatar.tracked];
        avatar.center = c.pos;
        if (c.activity == Travel && input.Turn == 0 && !drag)
            avatar.yaw += std::remainder(c.dir.yaw() - avatar.yaw, 360.f) * std::min(1.f, input.Dt * 3);
    }
    else if (avatar.bus >= 0)
    {
        auto& b = transport.buses[avatar.bus];
        V2 dir{};
        avatar.center = city.busPosition(b, dir);
        if (input.Turn == 0 && !drag)
            avatar.yaw += (std::remainder(dir.yaw() - avatar.yaw, 360.f)) * std::min(1.f, input.Dt * 3);
    }
    avatar.center.X = std::clamp(avatar.center.X, -1177.f, 1382.f);
    avatar.center.Y = std::clamp(avatar.center.Y, -1113.f, 1446.f);
}
} // namespace Dhaka
