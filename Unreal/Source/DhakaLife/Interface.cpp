#include "Life.h"
#include <cctype>

namespace Dhaka
{
namespace
{
const char* names[] = {"Maya", "Rafi"};
const char* activities[] = {"At home",  "Sleeping", "School",     "Working",
                            "Shopping", "Visiting", "Travelling", "Eating"};
const char* tasks[] = {"Make dal and rice",    "Power nap",       "Sleep",
                       "Take a shower",        "Read a novel",    "Listen to music",
                       "Design commission",    "Practice design", "Chat together",
                       "Share egg fried rice", "Call a friend",   "Outing",
                       "Tend the garden",      "Delivery"};
string busStatus(const Bus& service)
{
    const auto& driver = service.driver;
    if (driver.dwell > 0)
        return "Boarding passengers";
    string rate = to_string(int(std::round(driver.velocity * 3.6f))) + " km/h";
    switch (driver.brake)
    {
    case Brake::Queue: return rate + "   /   In traffic";
    case Brake::Signal: return rate + "   /   Traffic light";
    case Brake::Junction: return rate + "   /   Giving way";
    case Brake::Pedestrian: return rate + "   /   Crossing";
    case Brake::Stop: return rate + "   /   Arriving";
    default: return rate + "   /   " + to_string(service.riders) + " riders";
    }
}
string timeOf(int m)
{
    m = (m + 1440) % 1440;
    return to_string(m / 60) + (m % 60 < 10 ? ":0" : ":") + to_string(m % 60);
}
constexpr int ink = 0x142e34, teal = 0x14685e, mint = 0xceeddd, paper = 0xfff7e7, gold = 0xffbb61;
} // namespace
void Game::hud()
{
    hits.clear();
    labels.clear();
    const float w = screen.X / ui, h = screen.Y / ui;
    auto rect = [&](Box b, int color, int alpha = 255, float radius = 9)
    {
        Box scaled{b.X * ui, b.Y * ui, b.W * ui, b.H * ui};
        labels.push_back({scaled, rgb(color, alpha), 0, radius * ui});
        return scaled;
    };
    auto label = [&](Box b, string text, float size = 18, int color = ink, bool mid = false)
    {
        labels.push_back({{b.X * ui, b.Y * ui, b.W * ui, b.H * ui},
                          rgb(color),
                          0,
                          0,
                          size * ui,
                          int(mid),
                          0,
                          {},
                          std::move(text)});
    };
    auto button = [&](Box b, string text, std::function<void()> fn, bool hot = false)
    {
        hits.push_back({rect(b, hot ? gold : teal), std::move(fn)});
        label({b.X + 6, b.Y, b.W - 12, b.H}, text, 17, hot ? ink : paper, true);
    };
    auto name = [&](Plan p)
    {
        return p.kind == Trip  ? places[p.target].name
               : p.kind == Tea ? catalog[p.target].name
                               : string(tasks[p.kind]);
    };
    auto schedule = [this](Plan p)
    {
        if (add(selected, p))
        {
            open(Panel::None);
            sound("cup");
        }
    };
    auto follow = [this]()
    {
        tracked = focus;
        inside = planning = false;
        firstStop = bus = -1;
        preview = {};
        zoom = .69f;
        yaw = people[focus].activity == Travel ? people[focus].dir.yaw() : 0;
        open(Panel::None);
    };
    auto walker = [this, follow]()
    {
        float closestDistance = 1e9f;
        for (int i : travellers)
        {
            float distance = (people[i].pos - center).length();
            if (distance < closestDistance)
            {
                closestDistance = distance;
                focus = i;
            }
        }
        if (closestDistance < 1e9f)
            follow();
        else
            news = "No residents are walking right now";
    };
    if (!inside && zoom >= 10)
    {
        if (zoom > 28)
        {
            rect({0, 0, w, h}, 0xa3b99c, 255, 0);
            V2 corner = project(at({-1177.6f, -1113.6f}));
            float span = 2560 * screen.X / camera.Width;
            labels.push_back({{corner.X, corner.Y, span, span}, rgb(0xffffff), 0, 0, 0, 0, -1});
        }
        auto point = [&](V2 p, float size, int color)
        {
            auto q = project(at(p)) * (1 / ui);
            if (q.X > 0 && q.Y > 0 && q.X < w && q.Y < h)
                rect({q.X - size / 2, q.Y - size / 2, size, size}, color, 225, size / 2);
        };
        for (int id : travellers)
            point(people[id].pos, 3, ink);
        if (zoom > 28)
        {
            for (auto& place : places)
            {
                if (place.kind != "district" || (zoom > 500 && place.name != "Gulshan" && place.name != "Uttara" &&
                                                 place.name != "Mirpur" && place.name != "Sadarghat"))
                    continue;
                if (zoom > 125 && zoom <= 500 && int(&place - places.data()) % 6)
                    continue;
                auto pos = project(at(place.point * Units)) * (1 / ui);
                if (pos.X < 68 || pos.X > w - 68 || pos.Y < 100 || pos.Y > h - 140)
                    continue;
                rect({pos.X - 55, pos.Y - 13, 110, 26}, ink, 235);
                label({pos.X - 51, pos.Y - 13, 102, 26}, place.name, 14, paper, true);
            }
        }
        if (firstStop >= 0)
            point(nodes[firstStop] * Units, 15, teal);
        auto route = [&](const Route& r, int color)
        {
            if (r.nodes.empty())
                return;
            auto a = project(at(nodes[r.nodes[0]] * Units));
            for (int j : r.nodes)
            {
                auto b = project(at(nodes[j] * Units));
                V2 d = b - a;
                if (d.length() < 1)
                    continue;
                float length = d.length();
                labels.push_back({{(a.X + b.X - length) / 2, (a.Y + b.Y) / 2 - 2 * ui, length, 4 * ui},
                                  rgb(color),
                                  std::atan2(d.Y, d.X) / Rad});
                a = b;
            }
            point(nodes[r.nodes.front()] * Units, 12, color);
            point(nodes[r.nodes.back()] * Units, 12, color);
        };
        for (auto& b : buses)
        {
            route(b.route, teal);
            V2 direction{};
            point(busPosition(b, direction), 14, gold);
        }
        route(preview, 0xc24e35);
    }
    constexpr const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    rect({20, 18, 490, 62}, ink, 243, 15);
    label({38, 23, 146, 30}, string(days[clock / 1440 % 7]) + "   " + timeOf(clock), 23, paper);
    label({38, 51, 158, 20}, "Tk " + to_string(funds), 16, gold);
    button({203, 29, 82, 40}, speed ? "Pause" : "Play", [this]() { speed = speed ? 0 : 1; }, speed == 0);
    for (int i = 1; i <= 3; ++i)
        button(
            {224.f + i * 70, 29, 62, 40},
            to_string(i == 1   ? 1
                      : i == 2 ? (inside ? 3 : 8)
                               : (inside ? 8 : 40)) +
                "x",
            [this, i]() { speed = i; }, speed == i);
    if (room)
    {
        button({w - 323, 24, 137, 46}, "Reset view   F", [this]() { room.angle = 0; room.zoom = 3.1f; });
        button({w - 176, 24, 156, 46}, "Exit to street", [this]() { exitBuilding(); }, true);
    }
    else
    {
        button({w - 132, 24, 112, 46}, inside ? "Explore 3D" : "Home", [this]() { toggleHome(); }, true);
        button({w - 281, 24, 139, 46}, "Find a place", [this]() { open(Panel::Search); });
        button({w - 420, 24, 129, 46}, "Residents", [this]() { open(Panel::Residents); });
        button({w - 550, 24, 120, 46}, inside ? "Decor" : "Bus lines",
               [this]() { open(inside ? Panel::Decor : Panel::Lines); });
    }
    auto& r = family[selected];
    if (room)
    {
        rect({20, h - 108, 338, 88}, ink, 240, 16);
        label({39, h - 100, 300, 36}, venue().name, 22, paper);
        label({39, h - 64, 300, 32}, openNow() ? "Open until 21:50" : "Closed   /   Reopens at 06:15", 16, mint);
        rect({w - 325, h - 69, 280, 42}, ink, 222, 15);
        label({w - 325, h - 64, 280, 32}, string(names[selected]) + "   /   Tab to switch", 17, paper, true);
    }
    else if (inside)
    {
        rect({20, h - 188, 358, 168}, paper, 246, 18);
        for (int i = 0; i < 2; ++i)
        {
            float x = 30 + 172.f * i;
            button(
                {x, h - 178, 164, 61}, "         " + string(names[i]),
                [this, i]()
                {
                    if (selected == i)
                        homeZoom = 1.13f;
                    selected = i;
                },
                selected == i);
            labels.push_back(
                {{(x + 6) * ui, (h - 174) * ui, 53 * ui, 53 * ui}, rgb(0xffffff), 0, 0, 0, 0, -3 - i});
        }
        int i = 0;
        for (float v : {r.food, r.energy, r.clean, r.social, r.joy})
        {
            constexpr const char* titles[] = {"Food", "Energy", "Clean", "Social", "Fun"};
            float x = 35 + 67.f * i;
            label({x, h - 111, 60, 26}, titles[i++], 14);
            rect({x, h - 83, 55, 7}, 0xd6d3bd);
            rect({x, h - 83, .55f * v, 7}, v < 25 ? 0xc94135 : teal);
        }
        label({35, h - 66, 321, 36},
              waiting(selected) ? "Waiting for furniture"
              : r.current()
                  ? name(*r.current()) + "   " + to_string(r.current()->duration - r.current()->elapsed) + " min"
                  : "Free time",
              18);
        button({w - 177, h - 75, 157, 55}, "Activities", [this]() { open(Panel::Activities); }, true);
        button({w - 324, h - 75, 136, 55}, "Plans   " + to_string(r.queue.size()),
               [this]() { open(Panel::Plans); });
        button({w - 410, h - 75, 76, 55}, "Fit",
               [this]()
               {
                   homeZoom = 5.8f;
                   homeYaw = 0;
               });
    }
    else
    {
        string location = places[dest].name;
        float nearest = 1e30f;
        for (auto& place : places)
        {
            auto d = place.point * Units - center;
            if (d.dot(d) < nearest)
            {
                location = place.name;
                nearest = d.dot(d);
            }
        }
        rect({20, h - 108, 326, 88}, ink, 240, 16);
        label({39, h - 100, 288, 36},
              tracked >= 0  ? people[tracked].name
              : bus >= 0    ? "Bus line " + to_string(bus + 1)
              : zoom >= 500 ? "Greater Dhaka"
                            : location,
              23, paper);
        label({39, h - 64, 288, 32},
              tracked >= 0
                  ? residentAction(tracked).label
                  : bus >= 0 ? busStatus(buses[bus])
                  : to_string(totals[Travel]) + " travelling   /   " + to_string(people.size()) + " residents",
              15, mint);
        if (planning)
        {
            button({w - 360, h - 76, 118, 54}, "Cancel",
                   [this]()
                   {
                       planning = false;
                       preview = {};
                       firstStop = -1;
                   });
            if (!preview.nodes.empty())
                button(
                    {w - 232, h - 76, 212, 54},
                    "Launch   Tk " + to_string(240 + int(std::ceil(preview.length() * .08f))),
                    [this]() { launch(); }, true);
        }
        else
        {
            button(
                {w - 188, h - 76, 168, 54}, tracked >= 0 ? "See day" : "Find a walker",
                [this, walker]()
                {
                    if (tracked >= 0)
                    {
                        focus = tracked;
                        open(Panel::Day);
                    }
                    else
                        walker();
                },
                true);
            button({w - 365, h - 76, 167, 54}, "Run a bus line", [this]() { open(Panel::Lines); });
        }
        button({w - 175, h - 133, 155, 45}, zoom >= 10 && !planning ? "Street" : "Citywide",
               [this]()
               {
                   tracked = bus = -1;
                   if (zoom >= 10 && !planning)
                   {
                       center = nodes[closest(center * (1 / Units))] * Units;
                       zoom = .56f;
                   }
                   else
                   {
                       center = {102.4f, 166.4f};
                       zoom = 1480;
                   }
               });
        for (int i = 0; i < 2; ++i)
            button({w - 74, h * .5f - 56 + i * 60.f, 54, 52}, i ? "-" : "+",
                   [this, i]() { zoom = std::clamp(zoom * (i ? 1.9f : .53f), planning ? 10.f : .44f, 1480.f); });
    }
    if (panel == Panel::None)
    {
        if (onFoot() || inside || room)
            button({20, 94, 146, 38}, "I   Bag   " + to_string(bag.size()) + "/" + to_string(Capacity),
                   [this]() { openBag(); });
        if (prompt.kind != Target::None)
        {
            float left = w * .5f - 144;
            rect({left, h - 134, 288, 54}, ink, 248, 14);
            button({left + 9, h - 125, 38, 36}, "E", [this]() { interact(); }, true);
            bool door = !room && prompt.kind == Target::Store && sites[prompt.id].model != 19;
            string prefix = door ? (openNow() ? "Enter   " : "Closed   ") : "";
            label({left + 61, h - 134, 211, 54}, prefix + prompt.title, 18, paper);
            hits.push_back({{left * ui, (h - 134) * ui, 288 * ui, 54 * ui}, [this]() { interact(); }});
        }
        if (riding >= 0)
            button({w * .5f - 100, h - 134, 200, 46}, "Get off   Esc", [this]() { leaveBus(); }, true);
    }
    rect({w * .5f - 175, h - 66, 350, 42}, ink, 215, 15);
    string status = news;
    if (room && !openNow())
        status = "Closed for today. Exit at the mat.";
    else if (room && room.table)
        status = "Use WASD to stand up";
    else if (room && news == "Walk up to the counter" && prompt.kind != Target::None)
        status = "Tap E or click the prompt";
    label({w * .5f - 163, h - 66, 326, 42}, status, 15, paper, true);
    if (panel == Panel::None)
        return;
    hits.clear();
    if (panel == Panel::Interact || panel == Panel::Bag)
    {
        // Keep the counter and player visible. Pair eat/pack choices in one row.
        const auto& actions = menu.actions;
        int actionRows = 0;
        for (auto& c : actions)
            actionRows += c.verb != Verb::Eat;
        const float height = 220 + 54.f * actionRows;
        const float left = w - 490, top = (h - height) * .5f;
        rect({0, 0, w, h}, 0x081c24, 70, 0);
        rect({left - 20, top, 470, height}, paper, 255, 18);
        label({left, top + 16, 336, 36}, menu.target.title, 23);
        button({left + 350, top + 16, 80, 34}, "Close", [this]() { open(Panel::None); });
        label({left, top + 55, 430, 28}, menu.detail, 16, teal);
        rect({left, top + 92, 430, 38}, mint);
        label({left + 12, top + 92, 405, 38}, string(names[selected]) + "    /    Tk " + to_string(available()) +
              " free    /    Bag " + to_string(bag.size()) + "/" + to_string(Capacity), 16);
        float row = top + 144;
        for (int j = 0; j < int(actions.size()); ++j)
        {
            const auto& c = actions[j];
            string text = c.label;
            if (c.minutes)
                text += "   " + to_string(c.minutes) + " min";
            if (c.price)
                text += "   Tk " + to_string(c.price);
            auto run = [this, j]() { choose(j); };
            if (c.verb == Verb::Eat || c.verb == Verb::Pack)
            {
                int count = remainingStock(menu.target, c.index);
                label({left, row, 188, 24}, c.label, 17);
                label({left, row + 23, 190, 19}, "Tk " + to_string(c.price) + "    /    " +
                      to_string(count) + " left", 14, teal);
                if (!count)
                {
                    label({left + 200, row, 230, 43}, "Sold out", 16, 0x9b4034, true);
                    if (c.verb == Verb::Eat)
                        ++j;
                    row += 54;
                    continue;
                }
            }
            if (c.verb == Verb::Eat)
            {
                bool drink = catalog[c.index].category == "drink";
                button({left + 200, row, 138, 43}, string(drink ? "Drink" : "Eat") + "   " +
                       to_string(c.minutes) + " min", run, true);
                button({left + 346, row, 84, 43}, "Pack", [this, j]() { choose(j + 1); });
                ++j;
            }
            else
            {
                if (c.verb == Verb::Pack)
                {
                    button({left + 200, row, 230, 43}, "Buy", run, true);
                    row += 54;
                    continue;
                }
                if (c.verb == Verb::Use)
                    text = (catalog[bag[c.index]].category == "drink" ? "Drink   " : "Eat   ") + text;
                if (c.verb == Verb::Wear)
                    text = "Apply colours   /   " + text;
                if (c.verb == Verb::Gift)
                    text = "Give " + text + " to " + names[1 - selected];
                button({left, row, 430, 43}, text, run, j == 0);
            }
            row += 54;
        }
        string stats = "Food " + to_string(int(r.food)) + "    Energy " + to_string(int(r.energy)) +
                       "    Social " + to_string(int(r.social));
        label({left, row + 5, 430, 30}, menu.feedback.empty() ? stats : menu.feedback, 16, teal);
        return;
    }
    rect({0, 0, w, h}, 0x081c24, 117, 0);
    float x = (w - 568) * .5f, y = (h - 532) * .5f;
    rect({x - 24, y - 23, 616, 578}, paper, 255, 20);
    if (panel != Panel::Encounter)
        button({x + 496, y, 72, 37}, "Close", [this]() { open(Panel::None); });
    auto title = [&](string s) { label({x, y, 475, 40}, s, 27); };
    auto pages = [&](int count, int perPage)
    {
        page = std::clamp(page, 0, std::max(0, (count - 1) / perPage));
        if (count <= perPage)
            return;
        button({x, y + 385, 98, 35}, "Previous", [this]() { page = std::max(0, page - 1); });
        label({x + 103, y + 385, 362, 35},
              to_string(1 + page) + " / " + to_string((count + perPage - 1) / perPage), 16, ink, true);
        button({x + 470, y + 385, 98, 35}, "Next",
               [this, count, perPage]() { page = std::min(page + 1, (count - 1) / perPage); });
    };
    switch (panel)
    {
    case Panel::Search:
    {
        title("Explore Dhaka");
        rect({x, y + 52, 568, 42}, mint);
        label({x + 12, y + 52, 542, 42}, query.empty() ? "Type a neighbourhood or landmark" : query + "_", 18,
              teal);
        vector<int> match;
        for (int i = 0; i < int(places.size()); ++i)
        {
            string key = places[i].name;
            for (auto& c : key)
                c = char(std::tolower((unsigned char)c));
            if (key.find(query) != string::npos)
                match.push_back(i);
        }
        pages(int(match.size()), 6);
        for (int j = 0; j < 6 && page * 6 + j < int(match.size()); ++j)
        {
            int k = match[page * 6 + j];
            button({x, y + 103 + 46.f * j, 568, 40}, places[k].name, [this, k]() { dest = k; }, k == dest);
        }
        auto trip = make(Trip, dest);
        label({x, y + 426, 568, 36},
              places[dest].name + "   /   " + places[dest].pastime + "   /   " + to_string(trip.duration) +
                  " min   /   Tk " + to_string(trip.cost),
              17);
        button({x, y + 475, 278, 48}, "Plan outing", [schedule, trip]() { schedule(trip); });
        button({x + 290, y + 475, 278, 48}, "Explore 3D", [this]() { explore(dest); }, true);
        break;
    }
    case Panel::Residents:
    case Panel::Day:
    {
        title(panel == Panel::Day ? "Day schedule" : "Residents of Dhaka");
        auto& c = people[focus];
        label({x, y + 60, 550, 36},
              c.name + "   /   " + to_string(c.age) + " years   /   " + places[c.district].name, 23, teal);
        label({x, y + 103, 550, 34},
              string(residentAction(focus).label) + "   /   " + (c.current.route ? c.current.route->name : "At home"),
              18);
        if (panel == Panel::Day)
        {
            int j = 0;
            for (auto& v : {c.previous, c.first, c.second})
                if (v.route)
                {
                    label({x, y + 156 + 51.f * j++, 568, 45},
                          timeOf(v.start) + " - " + timeOf(v.end()) + "   /   " + activities[v.purpose] +
                              "   /   " + v.route->name,
                          17);
                }
            label({x, y + 332, 550, 40},
                  "Wake " + timeOf(c.wake) + "    Dinner " + timeOf(c.dinner) + "    Sleep " + timeOf(c.bed));
        }
        else
        {
            for (int i = 0; i < 8; ++i)
                label({x + 284.f * (i % 2), y + 148 + 38.f * (i / 2), 274, 36},
                      string(activities[i]) + "    " + to_string(totals[i]));
            int col = std::clamp(int((c.seat[0].X / Units - dx) / sx), 0, cols - 1),
                row = std::clamp(int((c.seat[0].Y / Units - dy) / sy), 0, rows - 1);
            label({x, y + 329, 558, 38},
                  "Home density   " + to_string(density[row * cols + col]) + " people / km²", 17);
        }
        button({x, y + 390, 134, 44}, "Previous",
               [this]() { focus = (focus + int(people.size()) - 1) % int(people.size()); });
        button({x + 144, y + 390, 134, 44}, "Next", [this]() { focus = (focus + 1) % int(people.size()); });
        button({x + 288, y + 390, 280, 44}, panel == Panel::Day ? "Overview" : "See day",
               [this]() { open(panel == Panel::Day ? Panel::Residents : Panel::Day); });
        button({x, y + 465, 276, 55}, "Find a walker", walker);
        button({x + 288, y + 465, 280, 55}, "Follow in 3D", follow, true);
        break;
    }
    case Panel::Lines:
    {
        title("Bus lines   " + to_string(buses.size()) + " / 6");
        label({x, y + 60, 568, 45},
              "Available   Tk " + to_string(available()) + "     /     Pick two stops at least 300 m apart", 17);
        if (!buses.empty())
        {
            auto& b = buses[line];
            label({x, y + 123, 568, 45},
                  "Line " + to_string(line + 1) + "     " + to_string(int(b.route.length())) + " m     " +
                      to_string(b.riders) + " riders",
                  23);
            label({x, y + 175, 568, 42},
                  to_string(b.trips) + " arrivals     /     Tk " + to_string(b.earnings) + " earned", 18);
            label({x, y + 208, 568, 26}, busStatus(b), 16);
            button({x, y + 241, 275, 45}, "Next service", [this]() { line = (line + 1) % int(buses.size()); });
            button({x + 289, y + 241, 279, 45}, "Fit route",
                   [this]()
                   {
                       auto& pathNodes = buses[line].route.nodes;
                       center = (nodes[pathNodes.front()] + nodes[pathNodes.back()]) * (Units * .5f);
                       zoom = 10;
                       for (int n : pathNodes)
                           zoom = std::max(zoom, (nodes[n] * Units - center).length() * 1.28f);
                       tracked = bus = -1;
                       open(Panel::None);
                   });
            button({x, y + 300, 275, 45}, "Retire without refund",
                   [this]()
                   {
                       buses.erase(buses.begin() + line);
                       bus = -1;
                       line = 0;
                   });
            button({x + 289, y + 300, 279, 45}, "Follow bus",
                   [this]()
                   {
                       riding = -1;
                       bus = line;
                       tracked = -1;
                       zoom = 1.58f;
                       planning = false;
                       preview = {};
                       firstStop = -1;
                       open(Panel::None);
                   });
        }
        if (buses.size() < 6)
            button(
                {x, y + 452, 568, 60}, "Run a bus line",
                [this]()
                {
                    planning = true;
                    firstStop = tracked = bus = -1;
                    preview = {};
                    zoom = std::max(zoom, 55.f);
                    news = "Pick the first stop";
                    open(Panel::None);
                },
                true);
        break;
    }
    case Panel::Activities:
    {
        title(string(names[selected]) + "   /   Activities");
        int j = 0;
        for (Task kind : {Cook, Nap, Sleep, Shower, Read, Music, Work, Learn, Chat, Meal, Garden, Call})
        {
            auto p = make(kind);
            string text = name(p) + "   " + to_string(p.duration) + " min";
            if (kind == Work)
                text += "   +Tk " + to_string(r.pay());
            if (p.cost)
                text += "   Tk " + to_string(p.cost);
            button({x + 289.f * (j % 2), y + 63 + 57.f * (j / 2), 279, 47}, text,
                   [schedule, p]() { schedule(p); });
            ++j;
        }
        label({x, y + 407, 568, 35}, "Design level " + to_string(r.craft / 3 + 1) + "    /    Bond " +
                                         to_string(bond) + "    /    Tk " + to_string(available()) + " free");
        button({x, y + 460, 275, 55}, "Food delivery", [this]() { open(Panel::Delivery); }, true);
        button({x + 289, y + 460, 279, 55}, "Neighbours", [this]() { open(Panel::Contacts); }, true);
        break;
    }
    case Panel::Delivery:
    case Panel::Contacts:
    {
        bool food = panel == Panel::Delivery;
        title(food ? "Food delivery" : "Neighbours");
        int n = food ? int(catalog.size()) : 10;
        pages(n, 6);
        for (int j = 0; j < 6 && page * 6 + j < n; ++j)
        {
            int k = page * 6 + j;
            auto p = make(food ? Tea : Call, k);
            string text = food ? name(p) + "   /   Tk " + to_string(p.cost)
                               : contacts[k].name + "   /   " + to_string(r.friends[k]) + " friendship";
            if (food || r.friends[k])
                button({x, y + 66 + j * 52.f, 568, 43}, text, [schedule, p]() { schedule(p); });
            else
                label({x, y + 66 + j * 52.f, 568, 43}, text + "   /   Meet on an outing", 16);
        }
        button({x, y + 464, 568, 48}, "Back to activities", [this]() { open(Panel::Activities); });
        break;
    }
    case Panel::Plans:
    {
        title(string(names[selected]) + "   /   Plans");
        for (int j = 0; j < int(r.queue.size()); ++j)
        {
            auto p = r.queue[j];
            label({x, y + 70 + j * 72.f, 425, 52},
                  name(p) + "   /   " + to_string(p.duration - p.elapsed) + " min   /   Tk " + to_string(p.cost));
            button({x + 436, y + 70 + j * 72.f, 132, 52}, "Cancel", [this, j]() { cancel(selected, j); });
        }
        label({x, y + 385, 568, 44}, "Reserved   Tk " + to_string(funds - available()) +
                                         "     /     Available   Tk " + to_string(available()));
        button({x, y + 460, 568, 56}, "Add activity", [this]() { open(Panel::Activities); }, true);
        break;
    }
    case Panel::Decor:
    {
        title("Make it home");
        for (int i = 0; i < 3; ++i)
            button(
                {x + 192.f * i, y + 66, 184, 46},
                i == 0   ? "Jade"
                : i == 1 ? "Hibiscus"
                         : "Indigo",
                [this, i]() { palette = i; }, palette == i);
        constexpr int prices[] = {620, 890, 480, 1800}, bits[] = {1, 2, 8, 16};
        constexpr const char* items[] = {"Pressure cooker", "Woven bedside rug", "Indoor palms", "Second monitor"};
        for (int i = 0; i < 4; ++i)
        {
            int bit = bits[i], price = prices[i];
            bool owned = upgrades & bit;
            button(
                {x, y + 145 + 68.f * i, 568, 53},
                string(items[i]) + (owned ? "   /   Installed" : "   /   Tk " + to_string(price)),
                [this, bit, price]()
                {
                    if (!(upgrades & bit) && available() >= price)
                    {
                        upgrades |= bit;
                        funds -= price;
                        sound("chime");
                    }
                },
                owned);
        }
        label({x, y + 448, 568, 62}, "+12 Fun per use     /     Available   Tk " + to_string(available()));
        break;
    }
    case Panel::Encounter:
    {
        auto& place = places[family[pending()].current()->target];
        auto& person = contacts[place.contact];
        title(person.name + "   /   " + place.name);
        string lineText;
        float top = y + 105;
        for (char c : person.line)
        {
            if (c == ' ' && lineText.size() > 43)
            {
                label({x, top, 568, 40}, lineText, 21);
                top += 40;
                lineText.clear();
            }
            else
                lineText += c;
        }
        label({x, top, 568, 40}, lineText, 21);
        button({x, y + 392, 568, 52}, "Chat with " + person.name, [this]() { answer(true); }, true);
        button({x, y + 456, 568, 52}, person.activity, [this]() { answer(false); });
        break;
    }
    case Panel::Settings:
    {
        title("Settings");
        button({x, y + 64, 276, 52}, autonomy ? "Autonomy on" : "Autonomy off",
               [this]() { autonomy = !autonomy; });
        button({x + 292, y + 64, 276, 52}, music ? "Music on" : "Music off",
               [this]()
               {
                   music = !music;
                   sound(music ? "music" : "", 1, music);
               });
        const int percent = renderPercent(renderScale, screen.X, screen.Y);
        auto pixels = [percent](float n) { return to_string(int(std::round(n * percent / 100))); };
        label({x, y + 138, 568, 36}, "3D resolution    " + pixels(screen.X) + " x " + pixels(screen.Y) +
                                         "   (" + to_string(percent) + "%)", 20);
        float left = x;
        for (int choice : RenderScales)
        {
            button({left, y + 184, 88, 48}, choice ? to_string(choice) + "%" : "Auto",
                   [this, choice]() { renderScale = choice; }, choice == renderScale);
            left += 96;
        }
        label({x, y + 238, 568, 34}, "Lower scales improve frame rate. Menus stay at full resolution.", 16);
        button({x, y + 280, 276, 48}, "Full effects", [this]() { performanceMode = false; }, !performanceMode);
        button({x + 292, y + 280, 276, 48}, "Performance", [this]() { performanceMode = true; }, performanceMode);
        label({x, y + 332, 568, 32}, "Performance simplifies shadows, reflections and post-processing.", 16);
        button({x, y + 376, 276, 52}, "Save household",
               [this]()
               {
                   news = save() ? "Household saved" : "Save failed";
                   open(Panel::None);
               });
        button({x + 292, y + 376, 276, 52}, "Save and quit",
               [this]()
               {
                   quit = save();
                   if (!quit)
                       news = "Save failed";
               });
        button({x, y + 454, 568, 55}, "Resume", [this]() { open(Panel::None); }, true);
        break;
    }
    default:
        break;
    }
}
} // namespace Dhaka
