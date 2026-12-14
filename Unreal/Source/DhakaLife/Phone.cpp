#include "HudCanvas.h"
#include <cctype>

namespace Dhaka
{
namespace
{
using namespace Ui;
constexpr int shell = 0x08181f, ivory = 0xfffbf1, rust = 0xa43e29;
struct App
{
    Panel panel;
    const char* name;
    int color;
};
constexpr App apps[] = {
    {Panel::Search, "Maps", 0x70d6bb},       {Panel::Messages, "Messages", 0xa1df88},
    {Panel::Budget, "Wallet", 0xffbe60},     {Panel::Lines, "Transport", 0x82c7fc},
    {Panel::Careers, "Careers", 0xc3b4ff},   {Panel::Marketplace, "Marketplace", 0xff9275},
    {Panel::Plans, "Calendar", 0xffda89},    {Panel::Photo, "Camera", 0xd6e7ee},
    {Panel::Contacts, "Contacts", 0xf4b3d2}
};

void icon(Canvas c, const App& app)
{
    c.rect({0, 2, 60, 60}, shell, 120, 17);
    c.rect({0, 0, 60, 60}, app.color, 255, 17);
    auto solid = [&](Box b, float radius = 3) { c.rect(b, ink, 255, radius); };
    auto cut = [&](Box b, float radius = 3) { c.rect(b, app.color, 255, radius); };
    switch (app.panel)
    {
    case Panel::Search:
        solid({17, 11, 26, 26}, 13);
        c.line({20, 28}, {31, 46}, 6, ink);
        c.line({40, 28}, {29, 46}, 6, ink);
        solid({26, 33, 8, 10});
        cut({24, 18, 12, 12}, 6);
        break;
    case Panel::Messages:
        solid({12, 14, 36, 28}, 11);
        c.line({27, 37}, {18, 46}, 6, ink);
        for (float x : {20, 28, 36})
            cut({x, 26, 4, 4});
        break;
    case Panel::Budget:
        solid({12, 15, 36, 30}, 6);
        cut({16, 19, 34, 4});
        cut({33, 28, 16, 11}, 5);
        solid({37, 31, 5, 5});
        break;
    case Panel::Lines:
        solid({15, 11, 30, 33}, 6);
        cut({19, 17, 22, 13});
        for (float x : {19, 36})
        {
            cut({x, 34, 5, 5});
            solid({x, 41, 5, 7});
        }
        break;
    case Panel::Careers:
        solid({21, 12, 18, 15}, 5);
        cut({25, 16, 10, 7});
        solid({12, 20, 36, 25}, 5);
        cut({12, 30, 36, 3}, 0);
        solid({25, 28, 10, 8});
        break;
    case Panel::Marketplace:
        solid({20, 11, 20, 22}, 10);
        cut({24, 15, 12, 13}, 6);
        solid({14, 22, 32, 25}, 5);
        for (float x : {20, 35})
            cut({x, 26, 5, 5});
        break;
    case Panel::Plans:
        solid({13, 16, 34, 31}, 5);
        for (float x : {20, 35})
            solid({x, 11, 5, 9});
        cut({17, 24, 26, 19});
        for (float y : {27, 35})
            for (float x : {20, 28, 36})
                solid({x, y, 4, 4}, 1);
        break;
    case Panel::Photo:
        solid({12, 18, 36, 26}, 6);
        solid({22, 13, 16, 9});
        cut({21, 22, 18, 18}, 9);
        solid({25, 26, 10, 10}, 5);
        break;
    case Panel::Contacts:
        solid({21, 12, 18, 18}, 9);
        solid({14, 33, 32, 13}, 7);
        break;
    default: break;
    }
}
} // namespace

void Game::listAcquaintances()
{
    directory.clear();
    for (const auto& [key, m] : met)
        if (key.first == selected && m.days)
            directory.push_back({Target::Resident, key.second, -1, {}, float(std::max(m.last, m.giftDay)),
                                 people[key.second].name + "   /   " + m.relationship()});
    for (const auto& [key, history] : customers)
    {
        if (key[0] != selected)
            continue;
        int id = key[1], sign = key[2];
        const auto& site = sites[id];
        const auto& mesh = meshes.at(site.model);
        const auto& shop = shopAt(id, sign);
        V2 f = forward(site.yaw);
        float offset = (shop.offset - mesh.pivot.X) * site.w / mesh.size.X;
        V2 door = site.point - f * (.5f * site.d + .18f) + f.side() * offset;
        string status = history.invited(clock) ? "Tea today" : history.regular(clock / 1440) ? "10% off"
                        : history.regularFrom >= 0 ? "10% off tomorrow" : to_string(history.days) + "/3 days";
        directory.push_back({Target::Store, id, sign, door, float(std::max(history.last, history.teaDay)),
                             keeper(id, sign) + "   /   " + shop.name + "   /   " + status});
    }
    std::stable_sort(directory.begin(), directory.end(), [](const Prompt& a, const Prompt& b) { return a.score > b.score; });
}

void Game::listBusinesses()
{
    directory.clear();
    std::array<int, 21> nearest;
    nearest.fill(-1);
    for (int i = 0; i < int(sites.size()); ++i)
    {
        const auto& s = sites[i];
        if (size_t(s.model) >= stores.size() || stores[s.model].empty())
            continue;
        int& best = nearest[s.model];
        if (best < 0 || (s.point - center).length() < (sites[best].point - center).length())
            best = i;
    }
    for (int i : nearest)
    {
        if (i < 0)
            continue;
        const auto& s = sites[i];
        const auto& mesh = meshes.at(s.model);
        V2 f = forward(s.yaw);
        for (int j = 0; j < int(stores[s.model].size()); ++j)
        {
            const auto& shop = shopAt(i, j);
            if (shop.kind == "home" || (panel == Panel::Careers && shop.kind != "work"))
                continue;
            float offset = (shop.offset - mesh.pivot.X) * s.w / mesh.size.X;
            V2 point = s.point - f * (.5f * s.d + .18f) + f.side() * offset;
            directory.push_back({Target::Store, i, j, point, (point - center).length(), shop.name});
        }
    }
    std::sort(directory.begin(), directory.end(), [](const Prompt& a, const Prompt& b) { return a.score < b.score; });
}

void Game::drawPhone()
{
    using namespace Ui;
    const float w = screen.X / ui, h = screen.Y / ui;
    auto go = [this](Panel next) { return [this, next]() { open(next); }; };
    Canvas screenUI{*this};
    if (panel == Panel::Photo)
    {
        if (!photoRequested)
        {
            screenUI.rect({w / 2 - 247, h - 67, 494, 49}, ink, 238, 16);
            screenUI.label({w / 2 - 237, h - 67, 191, 49}, "Drag to turn   /   Scroll to zoom", 14, paper, true);
            screenUI.button({w / 2 - 38, h - 61, 186, 37}, "Take photo   Space", [this]() { photoRequested = true; }, true);
            screenUI.button({w / 2 + 155, h - 61, 82, 37}, "Back", go(Panel::Phone));
        }
        return;
    }
    const bool launcher = panel == Panel::Phone;
    const bool encounter = panel == Panel::Encounter;
    Canvas c{*this, w - 391, (h - 658) / 2};
    screenUI.rect({0, 0, w, h}, shell, 65, 0);
    if (!encounter)
        screenUI.hit({0, 0, c.x - 25, h}, go(Panel::None));
    c.rect({-29, 5, 396, 659}, shell, 105, 41);
    c.rect({-25, 0, 388, 658}, 0x638180, 255, 38);
    c.rect({-23, 2, 384, 654}, shell, 255, 37);
    c.rect({-16, 9, 370, 640}, launcher ? ink : ivory, 255, 31);
    c.rect({123, 17, 92, 21}, shell, 255, 11);
    c.rect({197, 23, 9, 9}, 0x23414e);
    c.label({9, 14, 111, 27}, string(days[clock / 1440 % 7]) + "   " + timeOf(clock), 15, launcher ? mint : teal);
    c.label({226, 14, 108, 27}, names[selected], 15, launcher ? mint : teal, true);
    c.rect({111, 635, 116, 5}, launcher ? mint : ink);
    if (!encounter)
    {
        c.hit({83, 624, 172, 24}, go(Panel::Phone));
        c.label({263, 591, 75, 36}, "Close", 16, launcher ? paper : teal, true);
        c.hit({263, 591, 75, 36}, go(Panel::None));
        if (!launcher)
        {
            Panel back = phoneTrail.empty() ? Panel::Phone : phoneTrail.back();
            if (!phoneTrail.empty())
            {
                c.label({0, 591, 75, 36}, "<  Back", 16, teal, true);
                c.hit({0, 591, 75, 36}, go(back));
            }
            c.label({91, 591, 156, 36}, "All apps", 16, teal, true);
            c.hit({91, 591, 156, 36}, go(Panel::Phone));
        }
    }
    auto& r = family[selected];
    auto title = [&](string text) { c.label({2, 47, 334, 40}, std::move(text), 27, ink); };
    auto info = [&](float y, string text, int color = teal, float size = 16)
    {
        c.label({3, y, 332, 29}, std::move(text), size, color);
    };
    auto row = [&](float y, string text, std::function<void()> action, bool hot = false)
    {
        c.button({0, y, 338, 41}, std::move(text), std::move(action), hot);
    };
    auto half = [&](int col, float y, string text, std::function<void()> action, bool hot = false)
    {
        c.button({173.f * col, y, 165, 41}, std::move(text), std::move(action), hot);
    };
    auto pages = [&](int count, int limit, float y)
    {
        int last = std::max(0, (count - 1) / limit);
        page = std::clamp(page, 0, last);
        if (last)
        {
            c.button({0, y, 100, 34}, "Previous", [this]() { page = std::max(0, page - 1); });
            c.label({100, y, 138, 34}, to_string(page + 1) + " / " + to_string(last + 1), 15, ink, true);
            c.button({238, y, 100, 34}, "Next", [this, last]() { page = std::min(last, page + 1); });
        }
    };
    auto schedule = [this](Plan p)
    {
        return [this, p]()
        {
            if (add(selected, p))
            {
                open(Panel::None);
                sound("cup");
            }
            else
                menu.feedback = news;
        };
    };
    auto name = [this](Plan p)
    {
        if (p.kind == Trip)
            return places[p.target].name;
        if (p.kind == Tea)
            return catalog[p.target].name;
        if (p.kind == Call && p.target >= 0)
            return "Call " + contacts[p.target].name;
        return string(tasks[p.kind]);
    };
    auto pin = [this](V2 point, string caption)
    {
        return [this, point, caption]()
        {
            waypoint = point;
            waypointName = caption;
            news = caption + " pinned on the minimap";
            open(Panel::None);
        };
    };
    switch (panel)
    {
    case Panel::Phone:
    {
        constexpr const char* seasons[] = {"Pre-monsoon", "Monsoon", "Post-monsoon", "Winter"};
        c.rect({0, 51, 338, 106}, 0x245055, 255, 19);
        c.image({11, 58, 54, 54}, -3 - selected);
        c.label({77, 57, 251, 28}, "Tk " + to_string(funds) + (overdue ? "   /   Bills due" : ""), 21, gold);
        c.label({77, 85, 250, 23}, string(seasons[int(weather.season)]) + "   /   " + weather.conditions() +
                "   /   " + to_string(int(std::round(weather.humidity * 100))) + "% humidity", 14, mint);
        c.hit({0, 51, 68, 61}, [this]() { selected = 1 - selected; });
        c.hit({69, 51, 269, 61}, go(Panel::Budget));
        int i = 0;
        for (float v : {r.food, r.energy, r.clean, r.social, r.joy})
        {
            float left = 13.f + 64 * i;
            c.label({left, 111, 55, 21}, needs[i++], 14, paper);
            c.rect({left, 136, 54, 5}, ink);
            c.rect({left, 136, .54f * v, 5}, v < 25 ? 0xff7656 : 0x82deb5);
        }
        for (int j = 0; j < int(std::size(apps)); ++j)
        {
            float x = 55.f + 114 * (j % 3), y = 179.f + 104 * (j / 3);
            auto app = apps[j];
            icon({*this, c.x + x - 30, c.y + y}, app);
            c.label({x - 55, y + 62, 110, 26}, app.name, 16, paper, true);
            c.hit({x - 54, y - 5, 108, 96}, [this, app]()
            {
                if (app.panel == Panel::Photo && !room && !inside && zoom >= 10)
                {
                    news = "Return to street view to take a photo";
                    menu.feedback = news;
                    return;
                }
                open(app.panel);
            });
        }
        c.rect({0, 493, 338, 48}, 0x245055, 255, 15);
        for (int j = 0; j < 3; ++j)
        {
            Box b{j * 113.f, 493, 112, 48};
            c.label(b, j == 0 ? (inside ? "Explore 3D" : "Home") : j == 1 ? "Bag   " + to_string(bag.size()) : "Settings",
                    16, paper, true);
            c.hit(b, [this, j]()
            {
                if (!j)
                    toggleHome();
                else if (j == 1)
                    openBag();
                else
                    open(Panel::Settings);
            });
        }
        for (int j = 0; j < 4; ++j)
        {
            string rate = j == 0 ? (speed ? "Pause" : "Play") : j == 1 ? "1x" :
                          j == 2 ? (inside ? "3x" : "8x") : (inside ? "8x" : "40x");
            c.button({j * 86.f, 552, 80, 33}, rate, [this, j]() { speed = j ? j : (speed ? 0 : 1); }, speed == j);
        }
        c.label({4, 591, 251, 36}, menu.feedback.empty() ? "Tap portrait to switch player" : menu.feedback, 14, mint);
        return;
    }
    case Panel::Search:
    {
        title("Maps");
        c.rect({0, 94, 338, 39}, mint);
        c.label({10, 94, 318, 39}, query.empty() ? "Type a neighbourhood or landmark" : query + "_", 16, teal);
        vector<int> match;
        for (int i = 0; i < int(places.size()); ++i)
        {
            string key = places[i].name;
            for (auto& ch : key)
                ch = char(std::tolower((unsigned char)ch));
            if (key.find(query) != string::npos)
                match.push_back(i);
        }
        if (match.empty())
        {
            info(157, "No matches. Try a shorter name.");
            row(215, "Clear search", [this]() { query.clear(); });
            break;
        }
        if (std::find(match.begin(), match.end(), dest) == match.end())
            dest = match.front();
        pages(int(match.size()), 5, 368);
        for (int j = 0; j < 5 && page * 5 + j < int(match.size()); ++j)
        {
            int k = match[page * 5 + j];
            row(141 + j * 45.f, places[k].name, [this, k]() { dest = k; }, dest == k);
        }
        auto trip = make(Trip, dest);
        const auto& place = places[dest];
        info(405, place.name + "   /   " + to_string(int((place.spawn - center).length() / Units)) + " m", ink, 18);
        info(432, place.pastime + "   /   " + to_string(trip.duration) + " min   /   Tk " + to_string(trip.cost));
        half(0, 467, "Plan outing", schedule(trip));
        half(1, 467, "Explore 3D", [this]() { explore(dest); }, true);
        if (waypointName == place.name)
            half(0, 515, "Clear pin", [this]() { waypointName.clear(); });
        else
            half(0, 515, "Pin destination", pin(place.spawn, place.name));
        half(1, 515, zoom >= 10 && !planning ? "Street" : "Citywide", [this]() { cityView(); });
        if (menu.feedback.empty() && !waypointName.empty() && waypointName != place.name)
        {
            info(561, "Clear pin   /   " + waypointName);
            c.hit({0, 559, 338, 31}, [this]() { waypointName.clear(); });
        }
        break;
    }
    case Panel::Messages:
    {
        title("Messages");
        info(91, string(names[1 - selected]) + "   /   Household bond " + to_string(bond) + "/100", ink, 19);
        const auto meal = make(Meal);
        half(0, 128, "Chat together", schedule(make(Chat)));
        half(1, 128, "Dinner   Tk " + to_string(meal.cost), schedule(meal));
        info(185, "Outing invitations", ink, 19);
        // Each invitation goes to a real place served by that neighbour's encounter.
        std::array<int, 10> invitations;
        invitations.fill(-1);
        for (int k = 0; k < int(places.size()); ++k)
        {
            int& best = invitations[places[k].contact];
            if (best < 0 || (places[k].spawn - center).length() < (places[best].spawn - center).length())
                best = k;
        }
        vector<int> trips;
        for (int k : invitations)
            if (k >= 0)
                trips.push_back(k);
        pages(int(trips.size()), 4, 526);
        for (int j = 0; j < 4 && 4 * page + j < int(trips.size()); ++j)
        {
            int k = trips[4 * page + j], id = places[k].contact;
            Plan trip = make(Trip, k);
            float y = 225 + j * 74.f;
            c.rect({0, y, 338, 66}, mint);
            c.label({10, y + 3, 218, 28}, contacts[id].name + "   /   Friendship " + to_string(r.friends[id]), 16);
            c.label({10, y + 31, 218, 27}, places[k].name + "   /   " + to_string(trip.duration) + " min", 15, teal);
            c.button({235, y + 10, 94, 46}, "Join   Tk " + to_string(trip.cost), schedule(trip));
        }
        break;
    }
    case Panel::Budget:
    {
        title("Wallet");
        c.rect({0, 91, 338, 74}, ink);
        int free = available(), projected = free - overdue - Economy::DailyBills;
        int j = 0;
        for (int v : {funds, free, savings})
        {
            constexpr const char* captions[] = {"Cash", "Available", "Savings"};
            float x = j * 112.f;
            c.label({x, 97, 112, 23}, captions[j++], 15, mint, true);
            c.label({x + 3, 120, 106, 36}, "Tk " + to_string(v), 19, paper, true);
        }
        info(168, "Reserved   Tk " + to_string(funds - free) + "     /     Overdue   Tk " + to_string(overdue),
             overdue ? rust : teal);
        info(193, "Midnight bills   Tk " + to_string(Economy::DailyBills) + "     /     After bills   Tk " +
                  to_string(projected), projected < 0 ? rust : teal);
        for (int i = 0; i < int(menu.actions.size()); ++i)
        {
            auto& a = menu.actions[i];
            string text = a.price ? "Deposit Tk " + to_string(a.price) : a.label;
            c.button({173.f * (i % 2), 228 + 38.f * (i / 2), 165, 33}, text, [this, i]() { choose(i); });
        }
        Statement week;
        for (const auto& day : statements)
            for (size_t i = 0; i < day.amounts.size(); ++i)
                week.amounts[i] += day.amounts[i];
        auto ledger = [&](float y, string caption, string today, string total)
        {
            c.label({7, y, 165, 25}, caption, 15);
            c.label({175, y, 79, 25}, today, 15, today.starts_with("-") ? rust : teal, true);
            c.label({254, y, 79, 25}, total, 15, total.starts_with("-") ? rust : teal, true);
        };
        c.rect({0, 306, 338, 25}, mint);
        ledger(306, "Transactions in Tk", "Today", "7 days");
        constexpr const char* captions[] = {"Work", "Bus payouts", "Food and delivery", "Shopping and services",
                                            "Travel and outings", "Home upgrades", "Bus launches", "Bills paid"};
        static_assert(std::size(captions) == size_t(Account::Count));
        for (size_t i = 0; i < week.amounts.size(); ++i)
            ledger(332 + 25 * i, captions[i], to_string(statements.front().amounts[i]), to_string(week.amounts[i]));
        c.rect({0, 535, 338, 25}, mint);
        ledger(535, "Net change", to_string(statements.front().net()), to_string(week.net()));
        if (menu.feedback.empty())
            info(561, overdue ? "Overdue bills are paid from available cash first."
                              : "Housing and utilities   Tk " + to_string(Economy::Housing) + "   /   Pantry   Tk " +
                                to_string(Economy::Pantry), teal, 14);
        break;
    }
    case Panel::Lines:
    {
        title("Transport");
        info(89, "Book a ride   /   Tk " + to_string(available()) + " available", ink, 18);
        if (!onFoot())
            info(129, "Return to street level on foot to book a ride.");
        else if (menu.actions.empty())
            info(129, menu.detail);
        for (int j = 0; j < int(menu.actions.size()); ++j)
        {
            auto& a = menu.actions[j];
            row(122 + j * 46.f, a.label + "   /   " + to_string(a.minutes) + " min   /   Tk " + to_string(a.price),
                [this, j]() { choose(j); });
        }
        info(311, "Bus lines   " + to_string(buses.size()) + " / 6", ink, 19);
        if (!buses.empty())
        {
            const auto& b = buses[line];
            info(340, "Line " + to_string(line + 1) + "   /   " + to_string(int(b.route.length())) + " m   /   " + busStatus(b));
            info(366, to_string(b.trips) + " arrivals   /   Tk " + to_string(b.earnings) + " after costs");
            half(0, 402, "Next service", [this]() { line = (line + 1) % int(buses.size()); });
            half(1, 402, "Fit route", [this]()
            {
                const auto& pathNodes = buses[line].route.nodes;
                resetView();
                center = (nodes[pathNodes.front()] + nodes[pathNodes.back()]) * (Units * .5f);
                zoom = 10;
                for (int n : pathNodes)
                    zoom = std::max(zoom, (nodes[n] * Units - center).length() * 1.28f);
            });
            half(0, 450, "Retire without refund", [this]()
            {
                if (riding >= 0)
                    leaveBus();
                buses.erase(buses.begin() + line);
                bus = -1;
                line = 0;
                open(Panel::Lines);
            });
            half(1, 450, "Follow bus", [this]()
            {
                resetView();
                bus = line;
                zoom = 1.58f;
            });
        }
        else
        {
            info(354, "Pick two stops at least 300 m apart.");
            info(387, "Earn 20% after diesel and crew costs.");
            info(420, "Peak hours   07:00 – 10:00 and 16:00 – 20:00");
        }
        if (buses.size() < 6)
            row(515, "Run a bus line", [this]()
            {
                resetView();
                planning = true;
                zoom = std::max(zoom, 55.f);
                news = "Pick the first stop";
            }, true);
        break;
    }
    case Panel::Careers:
    {
        title("Careers");
        info(93, "Freelance design   /   Level " + to_string(r.level()), ink, 19);
        Plan job = make(Work);
        row(137, "Commission   /   " + to_string(job.duration) + " min   /   Up to Tk " + to_string(r.pay()),
            schedule(job), true);
        Plan practice = make(Learn);
        row(186, "Practice design   /   " + to_string(practice.duration) + " min", schedule(practice));
        info(257, "Packing shifts   /   Tk " + to_string(Economy::ShiftPay) + " per hour", ink, 19);
        info(290, "Pin a mill and ask at the counter.");
        info(319, "Finish your plans and have at least 25 energy.");
        if (directory.empty())
            info(363, "No mills in this city.");
        for (int j = 0; j < std::min(3, int(directory.size())); ++j)
        {
            const auto& p = directory[j];
            row(365 + j * 50.f, p.title + "   /   " + to_string(int(p.score / Units)) + " m", pin(p.point, p.title));
        }
        break;
    }
    case Panel::Marketplace:
        title("Marketplace");
        info(99, "Tk " + to_string(available()) + " available", ink, 19);
        row(143, "Food delivery", go(Panel::Delivery), true);
        row(195, "Find local shops", go(Panel::Businesses));
        row(247, "Household bag   " + to_string(bag.size()) + " / " + to_string(Capacity), [this]() { openBag(); });
        info(333, "Sadarghat apartment", ink, 19);
        row(379, "Decor and upgrades", go(Panel::Decor));
        row(431, inside ? "Explore 3D" : "Go home", [this]() { toggleHome(); });
        break;
    case Panel::Businesses:
        title("Businesses");
        info(90, openNow() ? "Open until 21:50   /   Tap to pin" : "Opens at 06:15   /   Tap to pin");
        pages(int(directory.size()), 8, 516);
        for (int j = 0; j < 8 && page * 8 + j < int(directory.size()); ++j)
        {
            const auto& p = directory[page * 8 + j];
            row(125 + 48.f * j, p.title + "   /   " + shopAt(p.id, p.sign).kind + "   /   " +
                to_string(int(p.score / Units)) + " m", pin(p.point, p.title));
        }
        break;
    case Panel::Delivery:
    case Panel::Contacts:
    {
        bool food = panel == Panel::Delivery;
        title(food ? "Food delivery" : "Contacts");
        vector<int> items;
        if (food)
        {
            info(92, "Tk " + to_string(Economy::DeliveryFee) + " fee included   /   Tk " + to_string(available()) + " free");
            for (int i = 0; i < int(catalog.size()); ++i)
                if (catalog[i].edible())
                    items.push_back(i);
        }
        else
        {
            row(94, string(names[1 - selected]) + "   /   Family   /   Send message", go(Panel::Messages));
            half(0, 143, "Residents", go(Panel::Residents));
            half(1, 143, "Businesses", go(Panel::Businesses));
            info(192, "Neighbours   /   Tap a friend to call");
        }
        int n = food ? int(items.size()) : 10, limit = food ? 8 : 6;
        pages(n, limit, 521);
        for (int j = 0; j < limit && page * limit + j < n; ++j)
        {
            int k = page * limit + j;
            auto p = make(food ? Tea : Call, food ? items[k] : k);
            float y = (food ? 127 : 227) + j * 48.f;
            if (food)
                row(y, name(p) + "   /   Tk " + to_string(p.cost), schedule(p));
            else if (r.friends[k])
                row(y, contacts[k].name + "   /   Friendship " + to_string(r.friends[k]) + "   /   30 min", schedule(p));
            else
                info(y + 6, contacts[k].name + "   /   Meet on an outing");
        }
        break;
    }
    case Panel::Plans:
    {
        title("Calendar");
        info(91, string(names[selected]) + "   /   " + to_string(r.queue.size()) + " of 4 plans", ink, 19);
        c.button({204, 89, 134, 34}, "View " + string(names[1 - selected]), [this]() { selected = 1 - selected; });
        if (r.queue.empty())
        {
            c.rect({0, 146, 338, 105}, mint, 255, 14);
            c.label({12, 157, 314, 31}, "No activities planned", 18, ink, true);
            c.button({18, 197, 145, 39}, "Plan outing", go(Panel::Search));
            c.button({175, 197, 145, 39}, "Find work", go(Panel::Careers));
        }
        int start = clock;
        for (int j = 0; j < int(r.queue.size()); ++j)
        {
            auto p = r.queue[j];
            float y = 134 + 69.f * j;
            c.rect({0, y, 338, 62}, mint);
            c.label({10, y + 3, 215, 27}, name(p), 17);
            int end = start + p.duration - p.elapsed;
            c.label({10, y + 30, 215, 26}, timeOf(start) + " – " + timeOf(end) + "   /   Tk " + to_string(p.cost), 15, teal);
            c.button({237, y + 11, 93, 40}, "Cancel", [this, j]() { cancel(selected, j); });
            start = end;
        }
        info(413, waiting(selected) ? "Waiting for furniture. Times may change." : "Daily events", ink, 18);
        info(440, "06:15 – 21:50    Shops open");
        info(466, "00:00    Restock and bills of Tk " + to_string(Economy::DailyBills));
        half(0, 505, "Add activity", go(Panel::Activities), true);
        half(1, 505, "Invitations", go(Panel::Messages));
        break;
    }
    case Panel::Activities:
    {
        title("Activities");
        int j = 0;
        for (Task kind : {Cook, Nap, Sleep, Shower, Read, Music, Work, Learn, Chat, Meal, Garden, Call})
        {
            auto p = make(kind);
            float x = 173.f * (j % 2), y = 92 + 63.f * (j / 2);
            c.rect({x, y, 165, 56}, teal);
            c.hit({x, y, 165, 56}, schedule(p));
            c.label({x + 4, y + 2, 157, 28}, name(p), 16, paper, true);
            string price = kind == Work ? "   +Tk " + to_string(r.pay()) : p.cost ? "   Tk " + to_string(p.cost) : "";
            c.label({x + 4, y + 29, 157, 22}, to_string(p.duration) + " min" + price, 14, mint, true);
            ++j;
        }
        half(0, 491, "Food delivery", go(Panel::Delivery), true);
        half(1, 491, "Neighbours", go(Panel::Contacts), true);
        break;
    }
    case Panel::Decor:
    {
        title("Apartment");
        info(96, "Colour palette");
        for (int i = 0; i < 3; ++i)
            c.button({115.f * i, 132, 108, 41}, i == 0 ? "Jade" : i == 1 ? "Hibiscus" : "Indigo",
                     [this, i]() { palette = i; }, palette == i);
        constexpr int prices[] = {620, 890, 480, 1800}, bits[] = {1, 2, 8, 16};
        constexpr const char* items[] = {"Pressure cooker", "Woven bedside rug", "Indoor palms", "Second monitor"};
        info(207, "Upgrades   /   Tk " + to_string(available()) + " available", ink, 18);
        for (int i = 0; i < 4; ++i)
        {
            int bit = bits[i], price = prices[i];
            bool owned = upgrades & bit;
            row(249 + 57.f * i, string(items[i]) + (owned ? "   /   Installed" : "   /   Tk " + to_string(price)),
                [this, bit, price]()
                {
                    if (upgrades & bit)
                        return;
                    if (available() < price)
                    {
                        menu.feedback = "Not enough unreserved money";
                        return;
                    }
                    upgrades |= bit;
                    post(Account::Home, -price);
                    menu.feedback.clear();
                    sound("chime");
                }, owned);
        }
        info(492, "Installed upgrades give +12 Fun per use.");
        break;
    }
    case Panel::Acquaintances:
    {
        title("People & shops");
        info(93, "Tap a name for their profile or a shop to pin it.");
        if (directory.empty())
        {
            info(166, "Say hello to a walker or buy something", ink);
            info(193, "to remember them here.", ink);
        }
        pages(int(directory.size()), 7, 517);
        for (int j = 0; j < 7 && page * 7 + j < int(directory.size()); ++j)
        {
            const auto& entry = directory[page * 7 + j];
            float y = 134 + 53.f * j;
            if (entry.kind == Target::Store)
                row(y, entry.title, pin(entry.point, shopAt(entry.id, entry.sign).name));
            else
                row(y, entry.title, [this, id = entry.id]() { focus = id; open(Panel::Profile); });
        }
        break;
    }
    case Panel::Profile:
    {
        const auto& person = people[focus];
        const auto& life = person.life;
        auto it = met.find({selected, focus});
        Memory m = it == met.end() ? Memory{} : it->second;
        constexpr const char* traits[] = {"Outgoing", "Reserved", "Generous"};
        constexpr const char* goals[] = {"Save Tk", "School days", "Days out visiting", "Shopping days"};
        title(person.name);
        info(87, occupation(focus) + "   /   " + traits[int(life.personality)], ink, 18);
        info(115, "Wallet Tk " + to_string(life.wallet) + (life.income ? "   /   Tk " +
                  to_string(life.income) + " per shift" : "   /   Household allowance"));
        if (life.favourite >= 0)
            info(143, "Loves " + catalog[life.favourite].name);
        string items;
        for (int k : life.inventory)
            items += (items.empty() ? "" : ", ") + catalog[k].name;
        info(171, items.empty() ? "Empty bag" : "Carrying " + items);
        c.rect({0, 210, 338, 75}, mint);
        c.label({10, 214, 318, 29}, "Happiness " + to_string(life.happiness) + "   Stress " +
                to_string(life.stress) + "   Reputation " + to_string(life.reputation), 15);
        c.label({10, 246, 318, 29}, string(goals[int(life.goal)]) + "   " + to_string(life.progress) +
                " / " + to_string(life.target()) + (life.progress == life.target() ? "   Achieved" : ""), 16, teal);
        info(294, string(names[selected]) + "   /   " + m.relationship() + "   /   " +
                  to_string(m.affinity) + " affinity", ink, 18);
        if (m.days)
            info(323, "Met day " + to_string(m.first + 1) + "   /   Last spoke day " + to_string(m.last + 1) +
                      "   /   " + to_string(m.days) + " chats");
        else
            info(323, m.wave >= 0 ? "Waved to you on day " + to_string(m.wave + 1) : "You haven’t met yet");
        if (m.gift >= 0)
            info(351, "Remembers your " + catalog[m.gift].name);
        else if (life.chatPartner >= 0)
            info(351, "Last chat with " + people[life.chatPartner].name);
        if (m.days && m.last < clock / 1440 && person.activity != Sleeping)
            row(379, "Send a message", [this]()
            {
                news = greetResident(focus, true);
                family[selected].social += 6;
                family[selected].clamp();
                open(Panel::None);
                sound("chime");
            }, true);
        else if (m.days)
            info(384, m.last == clock / 1440 ? "Caught up today" : "Asleep   /   Message later");
        if (life.relative >= 0)
            row(427, "Family   /   " + people[life.relative].name, [this, id = life.relative]() { focus = id; });
        if (life.friendId >= 0)
            row(475, "Friend   /   " + people[life.friendId].name, [this, id = life.friendId]() { focus = id; });
        half(0, 523, "See day", go(Panel::Day));
        half(1, 523, "People & shops", go(Panel::Acquaintances));
        break;
    }
    case Panel::Residents:
    case Panel::Day:
    {
        title(panel == Panel::Day ? "Day schedule" : "Residents");
        auto& person = people[focus];
        info(93, person.name + "   /   " + to_string(person.age) + " years", ink, 20);
        info(129, places[person.district].name + "   /   " + residentAction(focus).label);
        info(158, person.current.route ? person.current.route->name : "At home");
        if (panel == Panel::Day)
        {
            int j = 0;
            for (auto& v : {person.previous, person.first, person.second})
                if (v.route)
                {
                    float y = 198 + 53.f * j++;
                    info(y, timeOf(v.start) + " – " + timeOf(v.end()) + "   /   " + activities[v.purpose], ink);
                    info(y + 23, v.weatherDelay ? "Weather delay" : v.route->name, teal, 14);
                }
            if (person.cancelledByWeather)
                info(336, "Outing cancelled due to rain", rust);
            info(361, "Wake " + timeOf(person.wake) + "   Dinner " + timeOf(person.dinner) + "   Sleep " + timeOf(person.bed));
        }
        else
        {
            for (int i = 0; i < 8; ++i)
                c.label({3 + 170.f * (i % 2), 211 + 36.f * (i / 2), 162, 31},
                        string(activities[i]) + "    " + to_string(totals[i]), 16);
            int col = std::clamp(int((person.seat[0].X / Units - dx) / sx), 0, cols - 1);
            int index = std::clamp(int((person.seat[0].Y / Units - dy) / sy), 0, rows - 1);
            info(353, "Home density   " + to_string(density[index * cols + col]) + " people / km²");
        }
        half(0, 395, "View profile", go(Panel::Profile));
        half(1, 395, "People & shops", go(Panel::Acquaintances));
        c.button({0, 447, 108, 41}, "Previous", [this]() { focus = (focus + int(people.size()) - 1) % int(people.size()); });
        c.button({115, 447, 96, 41}, "Next", [this]() { focus = (focus + 1) % int(people.size()); });
        c.button({218, 447, 120, 41}, panel == Panel::Day ? "Overview" : "See day",
                 go(panel == Panel::Day ? Panel::Residents : Panel::Day));
        auto follow = [this]()
        {
            resetView();
            tracked = focus;
            zoom = .69f;
            yaw = people[focus].activity == Travel ? people[focus].dir.yaw() : 0;
        };
        half(0, 501, "Find a walker", [this, follow]()
        {
            if (travellers.empty())
            {
                menu.feedback = "No residents are walking right now";
                return;
            }
            focus = *std::min_element(travellers.begin(), travellers.end(), [this](int a, int b)
            {
                return (people[a].pos - center).length() < (people[b].pos - center).length();
            });
            follow();
        });
        half(1, 501, "Follow in 3D", follow, true);
        break;
    }
    case Panel::Encounter:
    {
        auto& place = places[family[pending()].current()->target];
        auto& person = contacts[place.contact];
        title("Messages");
        info(108, person.name + "   /   " + place.name, ink, 19);
        c.rect({0, 156, 338, 220}, mint, 255, 18);
        string text;
        float y = 171;
        for (char ch : person.line)
        {
            if (ch == ' ' && text.size() > 25)
            {
                c.label({16, y, 306, 31}, text, 18);
                y += 31;
                text.clear();
            }
            else
                text += ch;
        }
        c.label({16, y, 306, 31}, text, 18);
        row(424, "Chat with " + person.name, [this]() { answer(true); }, true);
        row(480, person.activity, [this]() { answer(false); });
        break;
    }
    default: break;
    }
    if (!menu.feedback.empty())
        c.label({0, 561, 338, 29}, menu.feedback, 15, ink, true);
}
} // namespace Dhaka
