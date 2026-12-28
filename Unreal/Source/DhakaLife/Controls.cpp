#include "Life.h"
namespace Dhaka
{
void Game::cityView()
{
    if (household.solo())
        avatar.beginPreview();
    avatar.room = {};
    avatar.inside = false;
    avatar.tracked = avatar.bus = avatar.riding = -1;
    if (avatar.zoom >= 10 && !avatar.planning)
    {
        if (avatar.previewing)
            avatar.endPreview();
        else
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
    avatar.endPreview();
    avatar.driving = false;
    avatar.hire = {};
    transport.sedan.driver.velocity = 0;
    avatar.velocity = {};
    avatar.transfer = {};
    avatar.indoorArm = avatar.armLength = 100;
    avatar.home = {};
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
    if (avatar.inside && household.solo())
        avatar.center = household.profile.entrance;
    if (leaving)
    {
        if (household.solo())
        {
            explore(city.home);
            avatar.center = household.profile.entrance;
            notices.news = city.places[city.home].name + "   /   E at your gate to enter";
        }
        avatar.zoom = .56f;
    }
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
        if (household.solo() && avatar.home.hall())
            return;
        if (id == 6)
            menus.open(Panel::Search);
        else if (household.solo() && (id == 0 || id == 5))
            actions.openKitchen();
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
        menus.mapTap = {};
        if (household.solo())
        {
            menus.waypoint = point;
            menus.waypointName = "Map pin";
            avatar.endPreview();
        }
        else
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
        // A traveller can be directly under the destination. Remember the
        // person under the first click, but give a second click priority.
        if (avatar.zoom >= 10)
            menus.mapTap = {p, .32f, id};
        else if (id >= 0)
        {
            menus.focus = id;
            menus.open(Panel::Residents);
        }
    }
}
void Game::event(const Request& e)
{
    if (e.Kind == 1 || e.Kind == 5 || (e.Kind == 2 && e.Button))
        menus.mapTap = {};
    if (avatar.transfer)
        return;
    if (menus.panel == Panel::Match && e.Kind == 1)
    {
        if (e.Key == 7)
            menus.open(Panel::None);
        else if (e.Key == 13)
            menus.match.play();
        else if (e.Key >= 2 && e.Key <= 4)
            menus.match.swing(e.Key - 2);
        return;
    }
    if (menus.setup.step != CharacterSetup::Off)
    {
        if (e.Kind == 6)
            menus.setup.type(*this, e.Key);
        if (e.Kind == 1)
            return;
    }
    if (avatar.inVehicle() && menus.panel != Panel::None && e.Kind == 1 && e.Key != 7)
        return;
    if (avatar.inVehicle() && menus.panel == Panel::None)
    {
        if (e.Kind == 1 && e.Key == 8 && avatar.driving)
        {
            auto& car = transport.sedan;
            if (std::abs(car.driver.velocity) > .5f)
            {
                notices.news = "Slow down before parking";
                return;
            }
            avatar.driving = false;
            car.driver = {};
            avatar.center = transport.nearestSidewalk(car.pos);
            avatar.yaw = (car.pos - avatar.center).yaw();
            avatar.zoom = .56f;
            notices.news = "Car parked   /   M to locate it";
            return;
        }
        if (e.Kind == 1 && e.Key == 7 && !avatar.hire.nodes.empty())
        {
            avatar.hire = {};
            avatar.center = transport.nearestSidewalk(avatar.center);
            avatar.zoom = .56f;
            notices.news = "Left the rickshaw early";
            return;
        }
        if (e.Kind != 1 || (e.Key != 7 && e.Key != 13 && (e.Key < 2 || e.Key > 4)))
            return;
    }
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
        menus.mapTap = {};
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
        {
            V2 pixel{e.X, e.Y};
            const auto& tap = menus.mapTap;
            mapClick(pixel, tap.remaining > 0 && (tap.pixel - pixel).length() <= 6 * menus.ui);
        }
    }
    else if (e.Kind == 5 && (menus.panel == Panel::None || menus.panel == Panel::Photo))
    {
        float factor = std::pow(1.1f, e.Dy);
        if (avatar.room)
            avatar.room.zoom = std::clamp(avatar.room.zoom * factor, 1.7f, 4.2f);
        else if (avatar.inside)
            avatar.homeZoom = std::clamp(avatar.homeZoom * factor, .58f, 8.f);
        else
        {
            avatar.zoom = std::clamp(avatar.zoom * factor, avatar.planning ? 10.f : .44f,
                                     avatar.riding >= 0 ? 1.95f : menus.panel == Panel::Photo ? 9.f : 1480.f);
            if (household.solo() && avatar.zoom >= 2)
                avatar.beginPreview();
            else if (avatar.onFoot())
                avatar.endPreview();
        }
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
            if (avatar.inside && !household.solo())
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
            if (menus.panel == Panel::None && (avatar.onFoot() ||
                (household.solo() && (avatar.inside || avatar.room))))
                avatar.shoulder = avatar.shoulder == 0 ? 1 : avatar.shoulder == 1 ? -1 : 0;
            break;
        case 20:
            if (menus.panel == Panel::None && (avatar.onFoot() || avatar.room))
            {
                if (actions.talk.kind != Target::None)
                    actions.converse(actions.talk);
                else
                {
                    notices.news = "Walk closer and face someone to talk";
                    menus.noticeTime = 3.5f;
                }
            }
            break;
        case 19:
            if (menus.panel == Panel::None || menus.panel == Panel::Wardrobe)
                toggle(Panel::Wardrobe);
            break;
        case 16:
            toggle(Panel::Budget);
            break;
        case 8:
            if (menus.panel == Panel::None && transport.besideCar())
            {
                avatar.driving = true;
                avatar.velocity = {};
                avatar.center = transport.sedan.pos;
                avatar.yaw = transport.sedan.dir.yaw();
                avatar.zoom = 1.55f;
                actions.prompt = {};
                notices.news = "W accelerate   /   S brake or reverse   /   A D steer";
            }
            else if (avatar.room)
            {
                if (household.solo()) avatar.shoulder = 0;
                avatar.room.angle = 0;
                avatar.room.zoom = 3.1f;
            }
            else if (avatar.inside)
            {
                if (household.solo()) avatar.shoulder = 0;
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
            if (household.solo())
                break;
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
    if (!avatar.hire.nodes.empty())
        avatar.transfer = {};
    else if (avatar.transfer.phase == Transfer::EnterRickshaw)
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
    if (avatar.inside && household.solo())
    {
        walkHome(input);
        return;
    }
    if (avatar.transfer)
    {
        advanceTransfer(scene.frameDt);
        return;
    }
    if (avatar.inVehicle())
    {
        if (menus.panel != Panel::None || !sim.speed)
            return;
        if (avatar.driving)
            transport.drive(input);
        else
        {
            constexpr float secondsPerSecond[] = {0, 7.5f, 60, 300};
            avatar.travelled += scene.frameDt * secondsPerSecond[sim.speed] * avatar.hireSpeed;
            V2 dir;
            avatar.center = city.followStreet(avatar.hire, avatar.travelled, 1, TravelWay::Lane, dir);
            avatar.yaw = dir.yaw();
            avatar.zoom = 1.28f;
            if (avatar.travelled >= avatar.hire.length())
            {
                V2 vehicle = avatar.center;
                avatar.hire = {};
                avatar.center = transport.nearestSidewalk(vehicle);
                avatar.zoom = .56f;
                avatar.startTransfer(Transfer::ExitRickshaw, vehicle, dir);
                notices.news = "Arrived near " + city.places[avatar.dest].name;
            }
        }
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
    if (avatar.onFoot())
        avatar.endPreview();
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
                if (avatar.zoom < 2)
                    avatar.endPreview();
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

namespace Dhaka
{
namespace
{
enum HomeAction { EnterGate = 100, Door, Gate, CallLift, RideLift, LiftOff };
}

Prompt Game::homePrompt() const
{
    if (!household.solo() || menus.panel != Panel::None)
        return {};
    auto offer = [](int action, string title, V3 marker = {})
    { return Prompt{Target::Home, action, -1, {}, 0, title, marker}; };
    if (!avatar.inside)
    {
        if (avatar.onFoot() && (avatar.center - household.profile.entrance).length() < .42f)
            return offer(EnterGate, "Enter home gate");
        return {};
    }
    if (household.family[household.selected].current() && !avatar.home.hall())
        return {};
    const auto& h = avatar.home;
    float x = h.pos.X, z = h.pos.Z;
    if (std::abs(z - h.threshold) < 1.55f && std::abs(x - .17f) < 1 && std::abs(z - h.threshold) >= .35f)
        return offer(Door, h.door ? "Close apartment door" : "Open apartment door", {.17f, 2.3f, 3.81f});
    if (z > 13.45f && z < 14.68f && std::abs(x) < 1.2f)
        return offer(Gate, h.gate ? "Close street gate" : "Open street gate", {0, -.78f, 14.9f});
    const V3 lift{2.25f, h.pos.Y + 1.4f, 9};
    if (!household.liftOn() && x > 1.45f && z > 6.6f && z < 11.4f && !h.moving())
        return offer(LiftOff, "Power cut   /   Use stairs", lift);
    if (h.riding() && !h.moving())
        return offer(RideLift, h.lift == 0 ? "Lift to ground floor" : "Lift to apartment", lift);
    if (x > 1.45f && z > 6.6f && z < 11.4f && !h.moving() && h.lift != h.pos.Y)
        return offer(CallLift, "Call lift", lift);
    if (h.hall())
        return {};
    struct Station { float x, z; Task task; const char* title; V3 marker; };
    constexpr Station stations[] = {
        {-3, 3.42f, Cook, "Cook at stove", {-3.32f, 1.2f, 3.3f}},
        {3.5f, 2, Sleep, "Sleep in bed", {3.42f, 1.28f, 2.2f}},
        {-5.27f, .28f, Shower, "Take shower", {-5.62f, 2.2f, .39f}},
        {-3.1f, -2.49f, Read, "Read on sofa", {-3, 1.21f, -2.4f}},
        {5.34f, -.87f, Work, "Work at desk", {5.34f, 1.62f, -.87f}},
        {3.56f, -3.54f, Garden, "Tend plants", {3.56f, 1.13f, -3.54f}}};
    for (auto s : stations)
        if ((V2{x, z} - V2{s.x, s.z}).length() < 1.65f)
            return offer(s.task, s.title, s.marker);
    return {};
}

void Game::useHome()
{
    auto prompt = homePrompt();
    if (prompt.kind == Target::None)
        return;
    auto& h = avatar.home;
    switch (prompt.id)
    {
    case EnterGate:
        resetView();
        avatar.inside = true;
        avatar.center = household.profile.entrance;
        avatar.homeYaw = 180;
        h.pos = {0, h.ground, 14.5f};
        h.gate = true;
        notices.news.clear();
        break;
    case Cook: actions.openKitchen(); break;
    case Door: h.door = !h.door; break;
    case Gate: h.gate = !h.gate; break;
    case LiftOff: menus.open(Panel::Services); break;
    case CallLift: h.destination = h.pos.Y; break;
    case RideLift: h.destination = h.lift == 0 ? h.ground : 0; break;
    default: household.add(household.selected, household.make(Task(prompt.id))); break;
    }
    actions.prompt = {};
}

void Game::walkHome(const Request& input)
{
    auto& h = avatar.home;
    if (menus.panel != Panel::None)
    {
        avatar.velocity = {};
        return;
    }
    avatar.homeYaw += input.Turn * input.Dt * 90;
    if (h.moving())
    {
        float step = 1.5f * scene.frameDt;
        h.lift += std::clamp(h.destination - h.lift, -step, step);
        if (h.riding())
            h.pos.Y = h.lift;
    }
    if ((h.moving() && h.riding()) || (household.family[household.selected].current() && !h.hall()))
    {
        avatar.velocity = {};
        return;
    }
    V2 f = forward(avatar.homeYaw);
    V2 delta = avatar.footStep(f * input.Vertical + f.side() * input.Horizontal, input);
    V3 before = h.pos;
    // Subdivide sprints to keep narrow door jambs and lift edges solid.
    int count = 1 + int(delta.length() / .06f);
    for (int i = 0; i < count; ++i)
    {
        float x = h.pos.X + delta.X / count, z = h.pos.Z - delta.Y / count;
        if (h.clear(x, h.pos.Z))
            h.pos.X = x;
        if (h.clear(h.pos.X, z))
            h.pos.Z = z;
        h.pos.Y = h.riding() ? h.lift : h.pos.X >= 1.5f ? (h.pos.Z < 8 ? 0 : h.ground)
                    : std::clamp((8 - h.pos.Z) * .6f, h.ground, 0.f);
        if (h.pos.Z >= h.exit)
        {
            toggleHome();
            return;
        }
    }
    auto moved = (h.pos - before).flat();
    avatar.walking = moved.length() > .00001f;
    if (avatar.walking)
        h.facing = moved.yaw() + 180;
}
}
