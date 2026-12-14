#include "Life.h"
namespace Dhaka
{
void Game::open(Panel next)
{
    panel = next;
    hits.clear();
    page = 0;
    if (panel == Panel::Search)
        query.clear();
    if (panel == Panel::Encounter && pending() >= 0)
    {
        int i = pending(), k = places[family[i].current()->target].contact;
        selected = i;
        sound("Voices/story" + to_string(contacts[k].voice), 2);
    }
}
void Game::toggleHome()
{
    room = {};
    inside = !inside;
    tracked = bus = firstStop = -1;
    planning = false;
    preview = {};
    open(Panel::None);
    if (!inside)
        zoom = .56f;
}
void Game::explore(int place)
{
    room = {};
    center = places[place].spawn;
    yaw = places[place].yaw;
    zoom = .56f;
    inside = planning = false;
    bus = tracked = firstStop = -1;
    preview = {};
    dest = place;
    open(Panel::None);
}
void Game::mapClick(V2 p, bool twice)
{
    if (inside)
    {
        constexpr V3 spots[] = {{-3, 1, 3.42f},        {3.85f, .8f, 2.36f},   {-5.27f, 1, .28f},
                                {-3.1f, .88f, -2.49f}, {5.34f, .91f, -.87f},  {-.56f, .78f, .42f},
                                {.27f, 1, 3.94f},      {3.56f, .64f, -3.54f}, {1.42f, 0, -2.08f}};
        constexpr Task tasks[] = {Cook, Sleep, Shower, Read, Work, Meal, Trip, Garden, Call};
        float best = screen.Y * .13f;
        int id = -1;
        for (int i = 0; i < 9; ++i)
        {
            float d = (project(spots[i]) - p).length();
            if (d < best)
            {
                best = d;
                id = i;
            }
        }
        if (id == 6)
            open(Panel::Search);
        else if (id >= 0)
            add(selected, make(tasks[id]));
        return;
    }
    V2 point = ground(p);
    if (planning)
    {
        int node = closest(point * (1 / Units));
        if (firstStop < 0)
        {
            firstStop = node;
            news = "Pick a second stop at least 300 m away";
            return;
        }
        preview = path(firstStop, node);
        if (preview.nodes.empty() || preview.length() < 300)
        {
            preview = {};
            news = "Choose a farther connected stop";
        }
        else
            news = to_string(int(preview.length())) + " m   /   " + to_string(demand(firstStop)) + " riders";
    }
    else if (twice && zoom >= 10)
    {
        center = nearestSidewalk(point);
        zoom = .56f;
        tracked = bus = -1;
    }
    else
    {
        int id = -1;
        float best = 25 * ui;
        for (int i = 0; i < int(people.size()); ++i)
        {
            auto& c = people[i];
            if (c.activity != Travel)
                continue;
            float delta = (project(at(c.pos, zoom >= 10 ? 0 : .22f)) - p).length();
            if (delta < best)
            {
                id = i;
                best = delta;
            }
        }
        if (id >= 0)
        {
            focus = id;
            open(Panel::Residents);
        }
    }
}
void Game::event(const Request& e)
{
    if (e.Kind == 2)
    {
        press = {e.X, e.Y};
        drag = false;
    }
    else if (e.Kind == 3)
    {
        if ((V2{e.X, e.Y} - press).length() > 4)
            drag = true;
        if (!drag || panel != Panel::None)
            return;
        if (room)
            room.angle = std::clamp(room.angle + e.Dx * .18f, -22.f, 22.f);
        else if (inside)
            homeYaw += e.Dx * .3f;
        else if (zoom < 10)
            yaw += e.Dx * .26f;
        else
        {
            center = center - V2{e.Dx, e.Dy} * (2 * zoom / std::max(1.f, screen.Y));
            tracked = bus = -1;
        }
    }
    else if (e.Kind == 4 && !e.Button && !drag)
    {
        for (auto it = hits.rbegin(); it != hits.rend(); ++it)
            if (it->box.contains({e.X, e.Y}))
            {
                auto action = it->click;
                action();
                return;
            }
        if (panel == Panel::None && !room)
            mapClick({e.X, e.Y}, e.Clicks > 1);
    }
    else if (e.Kind == 5 && panel == Panel::None)
    {
        float factor = std::pow(1.1f, e.Dy);
        if (room)
            room.zoom = std::clamp(room.zoom * factor, 1.7f, 4.2f);
        else if (inside)
            homeZoom = std::clamp(homeZoom * factor, .58f, 8.f);
        else
            zoom = std::clamp(zoom * factor, planning ? 10.f : .44f, 1480.f);
    }
    else if (e.Kind == 6 && panel == Panel::Search)
    {
        if (e.Key == 8)
        {
            if (!query.empty())
                query.pop_back();
        }
        else if (query.size() < 30)
            query.push_back(char(e.Key));
        page = 0;
    }
    else if (e.Kind == 1 && panel != Panel::Encounter)
    {
        if (e.Key == 7)
        {
            if (panel != Panel::None)
                open(Panel::None);
            else if (planning)
            {
                planning = false;
                firstStop = -1;
                preview = {};
            }
            else if (riding >= 0)
                leaveBus();
            else if (tracked >= 0 || bus >= 0)
                tracked = bus = -1;
            else
                open(Panel::Settings);
            return;
        }
        if (panel == Panel::Search)
            return;
        if (room && (e.Key == 5 || e.Key == 9 || e.Key == 10))
        {
            news = "Return to the street first";
            return;
        }
        auto toggle = [&](Panel p) { open(panel == p ? Panel::None : p); };
        switch (e.Key)
        {
        case 1:
            if (inside)
                toggle(Panel::Activities);
            break;
        case 2:
        case 3:
        case 4:
            speed = e.Key - 1;
            break;
        case 5:
            if (!inside)
                toggle(Panel::Lines);
            break;
        case 6:
            interact();
            break;
        case 15:
            if (panel == Panel::Bag)
                open(Panel::None);
            else if (panel == Panel::None)
                openBag();
            break;
        case 8:
            if (room)
            {
                room.angle = 0;
                room.zoom = 3.1f;
            }
            else if (inside)
            {
                homeZoom = 2.65f;
                homeYaw = -12;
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
            speed = speed ? 0 : 1;
            break;
        case 14:
            selected = 1 - selected;
            if (panel == Panel::Interact)
                interact();
            break;
        default:
            break;
        }
    }
}
// Substep the footprint so a slow frame cannot carry the walker through a shop.
V2 Game::walk(V2 start, V2 delta) const
{
    int steps = std::max(1, int(std::ceil(delta.length() / .055f)));
    V2 p = start;
    for (int step = 0; step < steps; ++step)
    {
        V2 trial = p + delta * (1.f / steps);
        auto resolve = [&](V2 origin, V2 f, float halfWidth, float halfDepth)
        {
            V2 d = trial - origin;
            if (d.dot(d) > 36)
                return;
            V2 r = f.side();
            float x = d.dot(r), z = d.dot(f);
            float side = std::abs(x) - halfWidth, end = std::abs(z) - halfDepth;
            constexpr float skin = .071f;
            if (side >= skin || end >= skin)
                return;
            V2 a = r * (x < 0 ? -1.f : 1.f), b = f * (z < 0 ? -1.f : 1.f);
            if (side > 0 && end > 0)
            {
                V2 corner = a * side + b * end;
                if (corner.length() < skin)
                    trial = trial + corner.unit() * skin - corner;
            }
            else
                trial = trial + (side > end ? a * (skin - side) : b * (skin - end));
        };
        for (int pass = 0; pass < 2; ++pass)
        {
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                {
                    auto it = blocks.find({int(std::floor(p.X / 16)) + x, int(std::floor(p.Y / 16)) + y});
                    if (it == blocks.end())
                        continue;
                    for (const auto& post : it->second.signals)
                        resolve(post.point, post.approach, .04f, .04f);
                    for (int j : it->second.sites)
                    {
                        auto& s = sites[j];
                        if (s.model <= 16 || s.model == 19 || s.model == 21)
                            resolve(s.point, forward(s.yaw), s.w * .5f, s.d * .5f);
                    }
                }
            // Use live positions, including traffic outside the camera frustum.
            for (const auto& car : traffic)
            {
                auto size = meshes.at(car.model).size * (.5f * car.scale());
                resolve(car.pos, car.dir, size.X, size.Z);
            }
            for (const auto& service : buses)
            {
                V2 dir;
                V2 pos = busPosition(service, dir);
                resolve(pos, dir, .303f, .844f);
            }
        }
        int tx = int((.46f + trial.X / 2560) * 4096), ty = int((.435f + trial.Y / 2560) * 4096);
        if (tx < 0 || ty < 0 || tx >= 4096 || ty >= 4096)
            break;
        if (water[(4095 - ty) * 4096 + tx] > 148 && streetHeight(trial) == TerrainHeight)
            break;
        p = trial;
    }
    return p;
}

void Game::navigate(const Request& input)
{
    walking = false;
    if (room)
    {
        if (panel == Panel::None)
            walkRoom(input);
        return;
    }
    if (bus < 0)
        riding = -1;
    else if (riding >= 0 && (buses[bus].trips != riding ||
                            (panel == Panel::None && (input.Horizontal || input.Vertical))))
        leaveBus();
    if (panel == Panel::None)
    {
        if (inside)
            homeYaw += input.Turn * input.Dt * 90;
        else
        {
            yaw += input.Turn * input.Dt * 90;
            auto f = forward(zoom >= 10 ? 0 : yaw);
            V2 move = f * input.Vertical + f.side() * input.Horizontal;
            if (move.length() > .01f)
            {
                tracked = bus = -1;
                gestureUntil = 0;
                walking = true;
                V2 before = center;
                V2 delta = move.unit() * (std::min(input.Dt, .1f) * (zoom < 2 ? .43f : zoom * 1.25f));
                center = zoom < 2 ? walk(center, delta) : center + delta;
                walking = (before - center).length() > .00001f;
                if (walking)
                    heading = move.yaw();
            }
        }
    }
    if (!walking)
        heading = yaw;
    if (tracked >= 0)
    {
        auto& c = people[tracked];
        center = c.pos;
        if (c.activity == Travel && input.Turn == 0 && !drag)
            yaw += std::remainder(c.dir.yaw() - yaw, 360.f) * std::min(1.f, input.Dt * 3);
    }
    else if (bus >= 0)
    {
        auto& b = buses[bus];
        V2 dir{};
        center = busPosition(b, dir);
        if (input.Turn == 0 && !drag)
            yaw += (std::remainder(dir.yaw() - yaw, 360.f)) * std::min(1.f, input.Dt * 3);
    }
    center.X = std::clamp(center.X, -1177.f, 1382.f);
    center.Y = std::clamp(center.Y, -1113.f, 1446.f);
}
void Game::tick(const Request& input)
{
    screen = {float(input.Width), float(input.Height)};
    ui = std::min(screen.X / 1180, screen.Y / 700);
    float dt = std::clamp(input.Dt, 0.f, .25f);
    bool active = panel == Panel::None || panel == Panel::Residents || panel == Panel::Day;
    animationDt = speed && active ? dt : 0;
    syncTraffic();
    if (speed && active)
    {
        constexpr float town[] = {0, .125f, 1, 5}, flat[] = {0, 4, 12, 32};
        seconds += dt;
        float remaining = dt * (inside ? flat : town)[speed];
        while (remaining > 0 && pending() < 0)
        {
            float part = std::min(remaining, 1 - fraction);
            advanceTraffic(part * 60, !inside && !room && zoom < 10);
            remaining -= part;
            fraction += part;
            if (fraction >= 1)
            {
                fraction = 0;
                minute(false);
            }
        }
        if (pending() >= 0)
            fraction = 0;
        moveFamily(dt * (inside ? flat[speed] / 4 : 1));
        updatePeople();
        updateResidents();
    }
    navigate(input);
    drawWorld();
    hud();
    autosave += dt;
    if (autosave >= 30 && !saveFile.empty())
    {
        if (!save())
            news = "Could not save this household";
        autosave = 0;
    }
}
} // namespace Dhaka
