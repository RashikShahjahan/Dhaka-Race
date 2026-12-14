#include "Life.h"
namespace Dhaka
{
void Game::open(Panel next)
{
    // Keep Back tied to the entry point. Several apps share the same pages.
    auto app = [](Panel p)
    {
        return p != Panel::None && p != Panel::Phone && p != Panel::Interact && p != Panel::Bag &&
               p != Panel::Wardrobe && p != Panel::Settings && p != Panel::Encounter;
    };
    if (!app(next) || !app(panel))
        phoneTrail.clear();
    else if (next != panel)
    {
        auto it = std::find(phoneTrail.begin(), phoneTrail.end(), next);
        if (it == phoneTrail.end())
            phoneTrail.push_back(panel);
        else
            phoneTrail.erase(it, phoneTrail.end());
    }
    if (next != Panel::None)
        velocity = {};
    panel = next;
    menu.feedback.clear();
    hits.clear();
    page = 0;
    if (panel == Panel::Search)
        query.clear();
    if (panel == Panel::Budget || panel == Panel::Lines)
    {
        menu = {};
        if (panel == Panel::Budget)
            listBanking();
        else
        {
            line = std::clamp(line, 0, std::max(0, int(buses.size()) - 1));
            if (onFoot())
                listFares();
        }
    }
    if (panel == Panel::Acquaintances)
        listAcquaintances();
    if (panel == Panel::Businesses || panel == Panel::Careers)
        listBusinesses();
    if (panel == Panel::Encounter && pending() >= 0)
    {
        int i = pending(), k = places[family[i].current()->target].contact;
        selected = i;
        sound("Voices/story" + to_string(contacts[k].voice), 2);
    }
}
void Game::cityView()
{
    room = {};
    inside = false;
    tracked = bus = riding = -1;
    if (zoom >= 10 && !planning)
    {
        center = nearestSidewalk(center);
        zoom = .56f;
    }
    else
    {
        center = {102.4f, 166.4f};
        zoom = 1480;
    }
    open(Panel::None);
}
void Game::resetView()
{
    velocity = {};
    transfer = {};
    armLength = 100;
    room = {};
    inside = planning = false;
    tracked = bus = riding = firstStop = -1;
    preview = {};
    open(Panel::None);
}
void Game::toggleHome()
{
    bool leaving = inside;
    resetView();
    inside = !leaving;
    if (leaving)
        zoom = .56f;
}
void Game::explore(int place)
{
    resetView();
    center = places[place].spawn;
    yaw = places[place].yaw;
    zoom = .56f;
    dest = place;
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
        {
            int riders = demand(firstStop);
            int payout = Economy::payoutMilliTaka(preview.length(), riders);
            news = to_string(int(preview.length())) + " m   /   " + to_string(riders) + " riders   /   Tk " +
                   to_string(payout / 1000) + "." + to_string(payout / 100 % 10) + " first trip";
        }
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
    if (transfer)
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
        if (!drag || (panel != Panel::None && panel != Panel::Photo))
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
    else if (e.Kind == 5 && (panel == Panel::None || panel == Panel::Photo))
    {
        float factor = std::pow(1.1f, e.Dy);
        if (room)
            room.zoom = std::clamp(room.zoom * factor, 1.7f, 4.2f);
        else if (inside)
            homeZoom = std::clamp(homeZoom * factor, .58f, 8.f);
        else
            zoom = std::clamp(zoom * factor, planning ? 10.f : .44f, panel == Panel::Photo ? 9.f : 1480.f);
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
        if (e.Key == 17)
        {
            open(panel == Panel::None ? Panel::Phone : Panel::None);
            return;
        }
        if (panel == Panel::Photo)
        {
            if (e.Key == 13)
                photoRequested = true;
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
        case 18:
            if (panel == Panel::None && onFoot())
                shoulder = shoulder == 0 ? 1 : shoulder == 1 ? -1 : 0;
            break;
        case 19:
            if (panel == Panel::None || panel == Panel::Wardrobe)
                toggle(Panel::Wardrobe);
            break;
        case 16:
            toggle(Panel::Budget);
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
            if (panel == Panel::Acquaintances)
                open(panel);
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

// Author movement in character metres per second. Both street and interior
// collision consume the same displacement, scaled once at the call site.
V2 Game::footStep(V2 direction, const Request& input)
{
    float dt = std::clamp(input.Dt, 0.f, .1f);
    float pace = input.Sprint ? 5.65f : input.Jog ? 3.15f : 1.65f;
    V2 difference = direction.unit() * pace - velocity;
    float limit = (direction.length() < .01f ? 15.f : 11.f) * dt;
    velocity = velocity + difference * std::min(1.f, limit / std::max(.00001f, difference.length()));
    return velocity * dt;
}

void Game::navigate(const Request& input)
{
    walking = false;
    if (transfer)
    {
        advanceTransfer(frameDt);
        return;
    }
    if (panel != Panel::None || (!room && !onFoot()) || (!speed && !input.Horizontal && !input.Vertical))
        velocity = {};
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
    {
        leaveBus();
        return;
    }
    if (panel == Panel::None)
    {
        if (inside)
            homeYaw += input.Turn * input.Dt * 90;
        else
        {
            yaw += input.Turn * input.Dt * 90;
            auto f = forward(zoom >= 10 ? 0 : yaw);
            V2 move = f * input.Vertical + f.side() * input.Horizontal;
            V2 delta = zoom < 2 ? footStep(move, input) * .195f
                                : move.unit() * (std::min(input.Dt, .1f) * zoom * 1.25f);
            if (delta.length() > .000001f)
            {
                tracked = bus = -1;
                gestureUntil = 0;
                V2 before = center;
                center = zoom < 2 ? walk(center, delta) : center + delta;
                walking = (before - center).length() > .00001f;
                if (walking)
                    heading = (center - before).yaw();
                else
                    velocity = {};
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
    frameDt = dt;
    if (speed || panel == Panel::Encounter || panel == Panel::Wardrobe)
        faceTime += dt;
    bool active = !transfer && (panel == Panel::None || panel == Panel::Residents || panel == Panel::Day);
    animationDt = (speed && active) || transfer || panel == Panel::Encounter || panel == Panel::Wardrobe ? dt : 0;
    weather = weatherAt(clock + double(fraction));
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
        weather = weatherAt(clock + double(fraction));
        moveFamily(dt * (inside ? flat[speed] / 4 : 1));
        updatePeople();
        updateResidents();
    }
    navigate(input);
    drawWorld();
    if (news != lastNotice)
    {
        lastNotice = news;
        noticeTime = 3.5f;
    }
    noticeTime = std::max(0.f, noticeTime - dt);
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
