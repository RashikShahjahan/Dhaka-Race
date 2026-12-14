#include "HudCanvas.h"

namespace Dhaka
{
using namespace Ui;
void Game::hud()
{
    hits.clear();
    labels.clear();
    const float w = screen.X / ui, h = screen.Y / ui;
    Canvas canvas{*this};
    auto rect = [&](Box b, int color, int alpha = 255, float radius = 9) { canvas.rect(b, color, alpha, radius); };
    auto label = [&](Box b, string text, float size = 18, int color = ink, bool mid = false)
    {
        canvas.label(b, std::move(text), size, color, mid);
    };
    auto button = [&](Box b, string text, std::function<void()> fn, bool hot = false)
    {
        canvas.button(b, std::move(text), std::move(fn), hot);
    };
    if (panel == Panel::Wardrobe)
    {
        const float x = w - 403, y = (h - 450) * .5f;
        rect({x - 24, y - 22, 397, 494}, paper, 250, 18);
        label({x, y, 345, 36}, "Wardrobe", 27);
        for (int i : {0, 1})
            button({x + 180 * float(i), y + 52, 168, 44}, names[i], [this, i]() { selected = i; }, selected == i);
        auto& look = looks[selected];
        label({x, y + 116, 348, 32}, "Look " + to_string(look.design + 1) + " of 28", 19, teal, true);
        button({x, y + 110, 82, 43}, "Prev", [this]() { auto& n = looks[selected].design; n = (n + 27) % 28; });
        button({x + 266, y + 110, 82, 43}, "Next", [this]() { auto& n = looks[selected].design; n = (n + 1) % 28; });
        label({x, y + 172, 340, 32}, "Clothing colours", 18);
        constexpr const char* dyes[] = {"Original", "Lagoon", "Rose", "Saffron", "Indigo", "Jade"};
        for (int i = 0; i < 6; ++i)
            button({x + 119.f * (i % 3), y + 208 + 46.f * (i / 3), 110, 39},
                   !i && outfit[selected] >= 0 ? "Textile" : dyes[i],
                   [this, i]() { looks[selected].dye = i; }, look.dye == i);
        label({x, y + 306, 340, 32}, "Hair colour", 18);
        constexpr const char* hair[] = {"Natural", "Black", "Copper", "Silver"};
        for (int i = 0; i < 4; ++i)
            button({x + 89.f * i, y + 343, 81, 39}, hair[i], [this, i]() { looks[selected].hair = i; }, look.hair == i);
        button({x, y + 407, 348, 43}, "Done", [this]() { open(Panel::None); }, true);
        return;
    }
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
        if (!waypointName.empty())
        {
            point(waypoint, 18, ink);
            point(waypoint, 12, gold);
        }
    }
    auto& r = family[selected];
    if (panel == Panel::None)
    {
        exploration();
        return;
    }
    if (panel != Panel::Interact && panel != Panel::Bag && panel != Panel::Settings)
    {
        drawPhone();
        return;
    }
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
    button({x + 496, y, 72, 37}, "Close", [this]() { open(Panel::None); });
    label({x, y, 475, 40}, "Settings", 27);
    button({x, y + 64, 184, 52}, autonomy ? "Autonomy on" : "Autonomy off",
           [this]() { autonomy = !autonomy; });
    button({x + 192, y + 64, 184, 52}, music ? "Music on" : "Music off",
           [this]()
           {
               music = !music;
               sound(music ? "music" : "", 1, music);
           });
    button({x + 384, y + 64, 184, 52}, ambience ? "Ambience on" : "Ambience off",
           [this]() { ambience = !ambience; });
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
    button({x, y + 454, 276, 55}, "Wardrobe   V", [this]() { open(Panel::Wardrobe); });
    button({x + 292, y + 454, 276, 55}, "Resume", [this]() { open(Panel::None); }, true);
}
} // namespace Dhaka

namespace Dhaka
{
void Game::minimap()
{
    constexpr float span = 22, side = 134, scale = side / span;
    Canvas map{*this, 22, screen.Y / ui - side - 48};
    map.rect({-5, -5, side + 10, side + 36}, ink, 235, 10);
    map.image({0, 0, side, side}, -2, {.46f + (center.X - span / 2) / 2560,
              .565f - (center.Y + span / 2) / 2560, span / 2560, span / 2560});
    map.rect({0, 0, side, side}, 0x234643, 76, 0);
    // The city atlas is too coarse at walking scale. Clip nearby street segments
    // from the same spatial index used for pavement and crossing queries.
    auto tile = [](float v) { return int(std::floor(v / 16)); };
    vector<int> local;
    for (int i = tile(center.X - span / 2); i <= tile(center.X + span / 2); ++i)
        for (int j = tile(center.Y - span / 2); j <= tile(center.Y + span / 2); ++j)
            if (auto it = blocks.find({i, j}); it != blocks.end())
                local.insert(local.end(), it->second.edges.begin(), it->second.edges.end());
    std::sort(local.begin(), local.end());
    local.erase(std::unique(local.begin(), local.end()), local.end());
    constexpr V2 origin{side / 2, side / 2};
    for (int index : local)
    {
        const Street& s = streets[index / 3];
        V2 a = origin + (s.start - center) * scale, d = (s.end - s.start) * scale;
        float first = 0, last = 1;
        auto clip = [&](float start, float delta)
        {
            if (std::abs(delta) < .0001f)
                return start >= 0 && start <= side;
            float lo = -start / delta, hi = (side - start) / delta;
            first = std::max(first, std::min(lo, hi));
            last = std::min(last, std::max(lo, hi));
            return first < last;
        };
        if (clip(a.X, d.X) && clip(a.Y, d.Y))
            map.line(a + d * first, a + d * last, s.width * scale, 0xfff6e0);
    }
    map.rect({4, 4, 20, 20}, ink, 225, 10);
    map.label({4, 4, 20, 20}, "N", 13, paper, true);
    V2 f = forward(yaw);
    map.rect({56, 56, 22, 22}, ink, 255, 11);
    // A chevron keeps the camera heading legible at walking scale.
    for (float sideSign : {-1.f, 1.f})
        map.line(origin + f * 7, origin - f * 5 + f.side() * (sideSign * 5), 3, 0x83ffdf);
    string caption;
    if (!waypointName.empty())
    {
        V2 delta = waypoint - center;
        V2 p = origin + delta * std::min(scale, 60.f / std::max({.001f, std::abs(delta.X), std::abs(delta.Y)}));
        if (delta.length() < 3 * Units)
            caption = "Here   /   " + waypointName;
        else
        {
            map.rect({p.X - 6, p.Y - 6, 12, 12}, ink);
            map.rect({p.X - 4, p.Y - 4, 8, 8}, gold);
            caption = to_string(int(delta.length() / Units)) + " m   " + waypointName;
        }
    }
    else
    {
        float nearest = 1e30f;
        for (const auto& place : places)
        {
            V2 delta = place.point * Units - center;
            if (delta.dot(delta) < nearest)
            {
                nearest = delta.dot(delta);
                caption = place.name;
            }
        }
    }
    map.label({0, side, side, 29}, caption, 15, paper, true);
    map.hit({-5, -5, side + 10, side + 36}, [this]() { open(Panel::Search); });
}

void Game::exploration()
{
    Canvas c{*this};
    const float w = screen.X / ui, h = screen.Y / ui;
    const auto& r = family[selected];
    const string day = string(days[clock / 1440 % 7]) + "  " + timeOf(clock);
    c.rect({16, 16, 220, 50}, ink, 225, 15);
    c.image({21, 21, 40, 40}, -3 - selected);
    c.label({68, 19, 76, 22}, names[selected], 16, paper);
    c.label({68, 40, 81, 21}, "Tk " + to_string(funds), 15, gold);
    c.label({144, 19, 84, 22}, day, 15, paper, true);
    c.hit({16, 16, 124, 50}, [this]() { open(Panel::Budget); });
    c.hit({140, 16, 96, 50}, [this]() { speed = speed ? 0 : 1; });
    int i = 0;
    float lowest = 25;
    string alert;
    for (float value : {r.food, r.energy, r.clean, r.social, r.joy})
    {
        float x = 146.f + 16 * i;
        c.rect({x, 48, 13, 5}, 0x466467);
        c.rect({x, 48, .13f * value, 5}, value < 25 ? 0xff785e : 0x83dfbe);
        if (value < lowest)
        {
            lowest = value;
            alert = string(needs[i]) + " low";
        }
        ++i;
    }
    if (overdue)
        alert = "Bills due";
    if (alert.empty() && !inside && !room && (weather.rain >= .17f || weather.fog >= .29f))
        alert = weather.conditions();
    if (speed != 1 || !alert.empty())
    {
        string pace = speed == 0 ? "Paused" : speed == 1 ? "" : speed == 2 ? "Fast" : "Very fast";
        c.rect({16, 71, 172, 26}, ink, 222);
        c.label({20, 71, 164, 26}, pace + (pace.empty() || alert.empty() ? "" : "   /   ") + alert, 14, gold, true);
    }
    // The one permanent launcher doubles as the keyboard hint.
    c.rect({w - 143, h - 63, 125, 45}, ink, 238, 16);
    c.rect({w - 127, h - 53, 16, 25}, mint, 255, 4);
    c.rect({w - 125, h - 51, 12, 19}, ink, 255, 2);
    c.label({w - 104, h - 63, 59, 45}, "Phone", 17, paper, true);
    c.label({w - 49, h - 63, 26, 45}, "P", 17, gold, true);
    c.hit({w - 143, h - 63, 125, 45}, [this]() { open(Panel::Phone); });
    if (room)
    {
        c.button({w - 160, 18, 142, 38}, "Exit to street", [this]() { exitBuilding(); });
        c.rect({16, h - 54, 245, 36}, ink, 220);
        c.label({24, h - 54, 229, 36}, venue().name, 16, paper, true);
    }
    else if (inside)
    {
        c.button({16, h - 61, 118, 43}, "Activities", [this]() { open(Panel::Activities); });
        c.button({140, h - 61, 106, 43}, "Plans   " + to_string(r.queue.size()), [this]() { open(Panel::Plans); });
        c.button({252, h - 61, 60, 43}, "Fit", [this]() { homeZoom = 5.8f; homeYaw = 0; });
    }
    else
    {
        if (zoom < 10)
            minimap();
        else
            c.button({w - 139, 18, 121, 40}, planning ? "Citywide" : "Street", [this]() { cityView(); });
        if (planning)
        {
            c.button({w - 265, h - 63, 112, 45}, "Cancel", [this]()
            {
                planning = false;
                preview = {};
                firstStop = -1;
                news.clear();
            });
            if (!preview.nodes.empty())
                c.button({w - 461, h - 63, 186, 45}, "Launch   Tk " + to_string(launchFee()),
                         [this]() { launch(); }, true);
        }
        else if (tracked >= 0 || bus >= 0)
        {
            c.rect({w * .5f - 171, 18, 342, 60}, ink, 230);
            c.label({w * .5f - 158, 20, 204, 28}, tracked >= 0 ? people[tracked].name : "Line " + to_string(bus + 1),
                    17, paper);
            c.label({w * .5f - 158, 48, 204, 26}, tracked >= 0 ? residentAction(tracked).label : busStatus(buses[bus]), 15, mint);
            if (tracked >= 0)
                c.button({w * .5f + 52, 29, 108, 38}, "See day", [this]() { focus = tracked; open(Panel::Day); });
            else if (riding >= 0)
                c.button({w * .5f + 52, 29, 108, 38}, "Get off", [this]() { leaveBus(); });
            else
                c.button({w * .5f + 52, 29, 108, 38}, "Stop", [this]() { bus = -1; });
        }
    }
    string status = noticeTime > 0 || planning ? news : "";
    if (room && !openNow())
        status = "Closed for today. Exit at the mat.";
    else if (room && room.table && status.empty())
        status = "Use WASD to stand up";
    else if (prompt.kind != Target::None && status == "Walk up to the counter")
        status.clear();
    if (prompt.kind != Target::None)
    {
        float x = w * .5f - 144;
        c.rect({x, h - 69, 288, 48}, ink, 242, 14);
        c.rect({x + 8, h - 61, 34, 32}, gold);
        c.label({x + 8, h - 61, 34, 32}, "E", 18, ink, true);
        bool door = !room && prompt.kind == Target::Store && sites[prompt.id].model != 19;
        string prefix = door ? (openNow() ? "Enter   " : "Closed   ") : "";
        c.label({x + 53, h - 69, 224, 48}, prefix + prompt.title, 17, paper);
        c.hit({x, h - 69, 288, 48}, [this]() { interact(); });
    }
    if (!status.empty())
    {
        float y = h - (planning || prompt.kind != Target::None ? 113 : 58);
        c.rect({w * .5f - 173, y, 346, 36}, ink, 220);
        c.label({w * .5f - 164, y, 328, 36}, status, 15, paper, true);
    }
}
} // namespace Dhaka
