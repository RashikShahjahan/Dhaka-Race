#include "HudCanvas.h"
#include <cctype>

namespace Dhaka
{
namespace
{
using namespace Ui;
constexpr int shell = 0x201c32, ivory = Palette::Cream, rust = 0xa43e29;
struct App
{
    Panel panel;
    const char* name;
    int color;
};
constexpr App apps[] = {
    {Panel::Search, "Maps", Palette::Lagoon},      {Panel::Messages, "Messages", Palette::Lime},
    {Panel::Budget, "Wallet", Palette::Mango},     {Panel::Lines, "Transport", Palette::Sky},
    {Panel::Careers, "Careers", Palette::Lilac},   {Panel::Marketplace, "Marketplace", Palette::Papaya},
    {Panel::Plans, "Calendar", Palette::Butter},   {Panel::Photo, "Camera", Palette::Mint},
    {Panel::Contacts, "Contacts", Palette::Blush}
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

void GameUI::listAcquaintances()
{
    directory.clear();
    for (const auto& [key, m] : game.population.met)
        if (key.first == game.household.selected && m.days)
            directory.push_back({Target::Resident, key.second, -1, {}, float(std::max(m.last, m.giftDay)),
                                 game.population.people[key.second].name + "   /   " + m.relationship() + (m.exchanged >= 0 ? "   /   Contact" : "")});
    for (const auto& [key, history] : game.shops.customers)
    {
        if (key[0] != game.household.selected)
            continue;
        int id = key[1], sign = key[2];
        const auto& shop = game.city.shopAt(id, sign);
        V2 door = game.city.shopDoor(id, sign);
        string status = history.invited(game.sim.clock) ? "Tea today" : history.regular(game.sim.clock / 1440) ? "10% off"
                        : history.regularFrom >= 0 ? "10% off tomorrow" : to_string(history.days) + "/3 days";
        directory.push_back({Target::Store, id, sign, door, float(std::max(history.last, history.teaDay)),
                             game.city.keeper(id, sign) + "   /   " + shop.name + "   /   " + status});
    }
    std::stable_sort(directory.begin(), directory.end(), [](const Prompt& a, const Prompt& b) { return a.score > b.score; });
}

void GameUI::listBusinesses()
{
    directory.clear();
    V2 origin = game.avatar.center;
    if (panel == Panel::Dinner)
    {
        origin = game.city.places[game.avatar.dest].spawn;
        if (game.population.dinner.guest >= 0)
            return;
    }
    // Careers can offer several nearby branches of the same tea shop.
    // The other directories keep a single representative of each model.
    std::array<std::array<int, 3>, 21> nearest;
    for (auto& sites : nearest)
        sites.fill(-1);
    int branches = panel == Panel::SideJobs ? 3 : 1;
    for (int i = 0; i < int(game.city.sites.size()); ++i)
    {
        const auto& s = game.city.sites[i];
        if (size_t(s.model) >= game.city.stores.size() || game.city.stores[s.model].empty())
            continue;
        auto& sites = nearest[s.model];
        float distance = (s.point - origin).length();
        for (int j = 0; j < branches; ++j)
            if (sites[j] < 0 || distance < (game.city.sites[sites[j]].point - origin).length())
            {
                std::move_backward(sites.begin() + j, sites.begin() + branches - 1, sites.begin() + branches);
                sites[j] = i;
                break;
            }
    }
    auto addFrontages = [&](int i)
    {
        const auto& s = game.city.sites[i];
        for (int j = 0; j < int(game.city.stores[s.model].size()); ++j)
        {
            const auto& shop = game.city.shopAt(i, j);
            if (panel == Panel::Dinner && (shop.kind != "hotel" || s.model == 19 ||
                std::none_of(shop.stock.begin(), shop.stock.end(),
                             [&](int k) { return game.city.catalog[k].category == "meal"; })))
                continue;
            if (shop.kind == "home" || (panel == Panel::Careers && shop.kind != "work"))
                continue;
            if (panel == Panel::SideJobs && (shop.kind != "tea" || s.model == 19))
                continue;
            V2 point = game.city.shopDoor(i, j);
            directory.push_back({Target::Store, i, j, point, (point - game.avatar.center).length(), shop.name});
        }
    };
    for (const auto& sites : nearest)
        for (int i : sites)
            if (i >= 0)
                addFrontages(i);
    std::sort(directory.begin(), directory.end(), [](const Prompt& a, const Prompt& b) { return a.score < b.score; });
}

void GameUI::drawStall(float x, float y)
{
    using namespace Ui;
    Canvas c{*this, x, y};
    auto& stall = game.household.stall;
    auto& budget = game.household.budget;
    auto& note = game.actions.menu.feedback;
    if (stall.site < 0)
        return;
    auto line = [&](float top, string text, int color = teal)
    {
        c.label({3, top, 332, 27}, std::move(text), 16, color);
    };
    c.label({2, 48, 334, 38}, game.city.shopAt(stall.site, stall.sign).name, 24);
    line(86, "Available   Tk " + to_string(budget.available()) + "   /   Rent   Tk " +
         to_string(Economy::StallRent) + " daily");
    c.rect({0, 119, 338, 66}, ink);
    c.label({10, 123, 318, 27}, "Today   " + to_string(stall.sold) + " cups   /   Tk " + to_string(stall.receipts) +
            "   /   Staff   Tk " + to_string(stall.wages), 16, paper);
    c.label({10, 151, 318, 27}, "Stock   " + to_string(stall.stock) + " / " + to_string(Economy::StockLimit) +
            "    /    " + (stall.paid ? "Renews at midnight" : "Rent paused"), 16, mint);
    if (page == 1)
    {
        line(220, "End this lease and release your employee?", ink);
        line(254, "Equipment and supplies cannot be refunded.");
        c.button({0, 305, 338, 41}, "Keep stall", [this]() { page = 0; }, true);
        c.button({0, 356, 338, 41}, "End lease and give up supplies", [this, &stall]()
        {
            stall = {};
            open(Panel::SideJobs);
        });
        return;
    }
    if (!stall.paid)
    {
        line(211, "Not enough available cash at midnight.", rust);
        line(243, "Your stock and equipment are safe.");
        c.button({0, 290, 338, 41}, "Renew today   /   Tk " + to_string(Economy::StallRent), [&]()
        {
            note = stall.renew(budget) ? "Stall reopened" : "Not enough available cash";
        }, true);
    }
    else if (!stall.kettle)
    {
        line(211, "Equip the counter to start selling milk tea.", ink);
        line(243, "Then buy supplies and serve or hire staff.");
        c.button({0, 290, 338, 41}, "Buy kettle   /   Tk " + to_string(Economy::Kettle), [&]()
        {
            if (budget.available() < Economy::Kettle)
                note = "Not enough available cash";
            else if (!stall.kettle)
            {
                stall.kettle = true;
                budget.post(Account::Stall, -Economy::Kettle);
                note = "Kettle ready   /   Choose a supplier";
            }
        }, true);
    }
    else
    {
        for (int i = 0; i < int(std::size(Economy::Suppliers)); ++i)
        {
            auto pack = Economy::Suppliers[i];
            c.button({0, 199 + i * 47.f, 338, 40}, string(pack.name) + "   /   " + to_string(pack.cups) +
                " cups   Tk " + to_string(pack.cost), [&, i, pack]()
            {
                if (stall.supply(budget, i))
                    note = "Supplies delivered";
                else
                    note = stall.stock + pack.cups > Economy::StockLimit ? "Not enough storage" : "Not enough available cash";
            });
        }
        line(295, "Price per cup   /   Higher prices slow sales", ink);
        for (int i = 0; i < 3; ++i)
        {
            int price = 15 + i * 5;
            c.button({i * 115.f, 328, 108, 39}, "Tk " + to_string(price), [&, price]()
            {
                stall.price = price;
                note = "Price updated";
            }, price == stall.price);
        }
        string clerk = game.city.keeper(stall.site, stall.sign);
        c.button({0, 382, 338, 41}, (stall.staffed ? "Release " : "Hire ") + clerk + "   /   Tk " +
                 to_string(Economy::CommissionPerCup) + " per cup", [&]()
        {
            stall.staffed = !stall.staffed;
            note = stall.staffed ? "Staff will sell while you’re away" : "Counter service is now up to you";
        }, !stall.staffed);
        int interval = game.population.teaInterval();
        line(433, !stall.stock ? "Sold out   /   Order more supplies" :
             stall.staffed && interval < stall.serviceInterval() ? "Cricket crowd   /   Orders every " + to_string(interval) + " min" :
             stall.staffed ? "Staff check for buyers every " + to_string(interval) + " min" :
                             "Press E at your counter to serve a buyer.");
        line(460, game.sim.service() + "   /   Net income in Wallet");
    }
    c.button({0, 508, 338, 40}, "End stall lease", [this, &note]() { page = 1; note.clear(); });
}

void GameUI::attend(Gathering gathering)
{
    auto& home = game.household;
    auto& member = home.family[home.selected];
    auto event = gathering.event;
    int now = game.sim.clock % 1440;
    if (panel != Panel::Events || !home.solo() || !game.avatar.onFoot() || gathering.place < 0 ||
        !event.available(now) || member.current() || home.budget.available() < event.price ||
        (game.avatar.center - gathering.centre).length() > Gathering::Reach)
        return;
    if (event.price)
        home.budget.post(Account::Food, -event.price);
    for (int i = 0; i < StreetEvent::Minutes; ++i)
    {
        game.updateExposure(1);
        game.minute(true, home.selected);
    }
    game.population.updatePeople();
    game.population.nearby.clear();
    game.transport.traffic.clear();
    game.transport.refreshIn = 0;
    member.joy += 10;
    member.social += event.price ? 5 : 12;
    if (event.price)
        member.food += 25;
    member.clamp();
    game.notices.news = string(event.name) + "   /   " + (event.price ? "Food +25" : "Social +12") + "   /   Fun +10";
    game.notices.sound("chime");
    open(Panel::None);
}

void GameUI::drawPhone()
{
    using namespace Ui;
    const float w = game.scene.screen.X / ui, h = game.scene.screen.Y / ui;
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
    c.rect({-25, 0, 388, 658}, Palette::Lagoon, 255, 38);
    c.rect({-23, 2, 384, 654}, shell, 255, 37);
    c.rect({-16, 9, 370, 640}, launcher ? ink : ivory, 255, 31);
    c.rect({123, 17, 92, 21}, shell, 255, 11);
    c.rect({197, 23, 9, 9}, 0x23414e);
    c.label({9, 14, 111, 27}, string(days[game.sim.clock / 1440 % 7]) + "   " + timeOf(game.sim.clock), 15,
            launcher ? mint : teal);
    c.label({226, 14, 108, 27}, game.household.playerName(), 15, launcher ? mint : teal, true);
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
    auto& home = game.household;
    auto& r = home.family[home.selected];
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
            if (game.household.add(game.household.selected, p))
            {
                open(Panel::None);
                game.notices.sound("cup");
            }
            else
                game.actions.menu.feedback = game.notices.news;
        };
    };
    auto name = [this](Plan p)
    {
        if (p.kind == Trip)
            return game.city.places[p.target].name;
        if (p.kind == Cook && p.target >= 0)
            return string(Household::recipes[p.target].name);
        if (p.kind == Tea)
            return game.city.catalog[p.target].name;
        if (p.kind == Call && p.target >= 0)
            return "Call " + game.city.contacts[p.target].name;
        return string(tasks[p.kind]);
    };
    auto pin = [this](V2 point, string caption)
    {
        return [this, point, caption]()
        {
            waypoint = point;
            waypointName = caption;
            game.notices.news = caption + " pinned on the minimap";
            open(Panel::None);
        };
    };
    switch (panel)
    {
    case Panel::Phone:
    {
        constexpr const char* seasons[] = {"Pre-monsoon", "Monsoon", "Post-monsoon", "Winter"};
        c.rect({0, 51, 338, 106}, 0x204b52, 255, 19);
        c.image({11, 58, 54, 54}, -3 - game.household.selected);
        c.label({77, 57, 251, 28},
                "Tk " + to_string(game.household.budget.funds) +
                    (game.household.budget.overdue ? "   /   Bills due" : ""),
                21, gold);
        c.label({77, 85, 250, 23},
                string(seasons[int(game.sim.weather.season)]) + "   /   " + game.sim.weather.conditions() + "   /   " +
                    to_string(int(std::round(game.sim.weather.humidity * 100))) + "% humidity",
                14, mint);
        if (!game.household.solo())
            c.hit({0, 51, 68, 61}, [this]() { game.household.selected = 1 - game.household.selected; });
        c.hit({69, 51, 269, 61}, go(Panel::Budget));
        int i = 0;
        for (float v : {r.food, r.energy, r.clean, r.social, r.joy})
        {
            float left = 13.f + 64 * i;
            c.label({left, 111, 55, 21}, needs[i++], 14, paper);
            c.rect({left, 136, 54, 5}, ink);
            c.rect({left, 136, .54f * v, 5}, v < 25 ? Palette::Coral : Palette::Lagoon);
        }
        for (int j = 0; j < int(std::size(apps)); ++j)
        {
            float x = 55.f + 114 * (j % 3), y = 179.f + 104 * (j / 3);
            auto app = apps[j];
            icon({*this, c.x + x - 30, c.y + y}, app);
            c.label({x - 55, y + 62, 110, 26}, app.name, 16, paper, true);
            c.hit({x - 54, y - 5, 108, 96}, [this, app]()
            {
                if (app.panel == Panel::Photo && !game.avatar.room && !game.avatar.inside && game.avatar.zoom >= 10)
                {
                    game.notices.news = "Return to street view to take a photo";
                    game.actions.menu.feedback = game.notices.news;
                    return;
                }
                open(app.panel);
            });
        }
        c.rect({0, 493, 338, 48}, 0x204b52, 255, 15);
        for (int j = 0; j < 3; ++j)
        {
            Box b{j * 113.f, 493, 112, 48};
            c.label(b,
                    j == 0   ? (game.avatar.inside ? "Explore 3D" : "Home")
                    : j == 1 ? "Bag   " + to_string(game.household.bag.size())
                             : "Settings",
                    16, paper, true);
            c.hit(b, [this, j]()
            {
                if (!j)
                    game.toggleHome();
                else if (j == 1)
                    game.actions.openBag();
                else
                    open(Panel::Settings);
            });
        }
        for (int j = 0; j < 4; ++j)
        {
            string rate = j == 0 ? (game.sim.speed ? "Pause" : "Play") : j == 1 ? "1x" :
                          j == 2 ? (game.avatar.inside ? "3x" : "8x") : (game.avatar.inside ? "8x" : "40x");
            c.button(
                {j * 86.f, 552, 80, 33}, rate, [this, j]() { game.sim.speed = j ? j : (game.sim.speed ? 0 : 1); },
                game.sim.speed == j);
        }
        c.label({4, 591, 251, 36},
                !game.actions.menu.feedback.empty() ? game.actions.menu.feedback
                : game.household.solo() ? game.household.profile.occupation + "   /   " + game.household.profile.country
                                        : "Tap portrait to switch player", 14,
                mint);
        return;
    }
    case Panel::Search:
    {
        title("Maps");
        c.rect({0, 94, 338, 39}, mint);
        c.label({10, 94, 318, 39}, query.empty() ? "Type a neighbourhood or landmark" : query + "_", 16, teal);
        vector<int> matches;
        for (int i = 0; i < int(game.city.places.size()); ++i)
        {
            string key = game.city.places[i].name;
            for (auto& ch : key)
                ch = char(std::tolower((unsigned char)ch));
            if (key.find(query) != string::npos)
                matches.push_back(i);
        }
        if (matches.empty())
        {
            info(157, "No matches. Try a shorter name.");
            row(215, "Clear search", [this]() { query.clear(); });
            break;
        }
        if (std::find(matches.begin(), matches.end(), game.avatar.dest) == matches.end())
            game.avatar.dest = matches.front();
        pages(int(matches.size()), 5, 368);
        for (int j = 0; j < 5 && page * 5 + j < int(matches.size()); ++j)
        {
            int k = matches[page * 5 + j];
            row(141 + j * 45.f, game.city.places[k].name, [this, k]() { game.avatar.dest = k; }, game.avatar.dest == k);
        }
        auto trip = game.household.make(Trip, game.avatar.dest);
        const auto& place = game.city.places[game.avatar.dest];
        info(405, place.name + "   /   " + to_string(int((place.spawn - game.avatar.center).length() / Units)) + " m",
             ink, 18);
        info(432, place.pastime + "   /   " + to_string(trip.duration) + " min   /   Tk " + to_string(trip.cost));
        half(0, 467, "Plan outing", schedule(trip));
        if (game.household.solo())
            half(1, 467, "Find my car", pin(game.transport.sedan.pos, "Parked car"));
        else
            half(1, 467, "Explore 3D", [this]() { game.explore(game.avatar.dest); }, true);
        if (waypointName == place.name)
            half(0, 515, "Clear pin", [this]() { waypointName.clear(); });
        else
            half(0, 515, "Pin destination", pin(place.spawn, place.name));
        half(1, 515, game.avatar.zoom >= 10 && !game.avatar.planning ? "Street" : "Citywide", [this]() { game.cityView(); });
        if (game.actions.menu.feedback.empty() && !waypointName.empty() && waypointName != place.name)
        {
            c.button({0, 561, 165, 30}, "Clear pin", [this]() { waypointName.clear(); });
        }
        if (home.solo() && place.kind == "district" && game.actions.menu.feedback.empty())
            c.button({173, 561, 165, 30}, "Local guide", go(Panel::LocalGuide), true);
        break;
    }
    case Panel::LocalGuide:
    {
        int district = game.avatar.dest;
        const auto& place = game.city.places[district];
        const auto& profile = streetProfile(place);
        title(place.name);
        info(89, game.sim.service(), game.sim.openNow() ? teal : rust);
        V2 origin = game.avatar.previewing ? game.avatar.streetPosition : game.avatar.center;
        for (bool tea : {true, false})
        {
            LocalStop stop{district, tea};
            const auto& door = game.city.guideDoor(stop);
            if (door.id < 0)
                continue;
            auto pick = game.shops.localPick(stop, game.sim);
            const auto& item = game.city.catalog[pick.item];
            auto history = game.shops.customers.find({home.selected, door.id, door.sign});
            int price = history == game.shops.customers.end() ? item.price :
                        history->second.price(game.sim.clock / 1440, item.price);
            float y = tea ? 129 : 340;
            c.rect({0, y, 338, 199}, pick.busy ? mint : 0xf9e6c4, 255, 14);
            c.rect({12, y + 12, 314, 10}, profile.cloth, 255, 3);
            for (int j = 0; j < 9; ++j)
                c.rect({25 + 35.f * j, y + 12, 8, 10}, profile.trim, 255, 0);
            c.label({13, y + 29, 226, 29}, door.title, 18);
            if (pick.busy)
                c.label({240, y + 29, 85, 29}, "Busy now", 15, teal, true);
            string rush = tea ? "Morning tea   /   Afternoon from " + timeOf(profile.afternoonTea) :
                            "Lunch from " + timeOf(profile.lunch) + "   /   Dinner from " + timeOf(profile.supper);
            c.label({13, y + 58, 312, 25}, rush, 15, teal);
            c.label({13, y + 87, 312, 26}, pick.count ? item.name + "   /   Tk " + to_string(price) +
                    "   /   " + to_string(pick.count) + " left" : "Sold out now", 16, pick.count ? ink : rust);
            c.label({13, y + 113, 312, 25}, game.city.keeper(door.id, door.sign) + "   /   Near " +
                    game.city.areaName(door.point), 15, teal);
            c.button({12, y + 146, 314, 41}, string(tea ? "Pin tea counter" : "Pin kitchen") + "   /   " +
                     to_string(int((door.point - origin).length() / Units)) + " m", pin(door.point, door.title), pick.busy);
        }
        info(550, "Look for the striped canopy at the pin.", ink, 15);
        break;
    }
    case Panel::Recreation:
    {
        title("Sports club");
        int club = nearestClub();
        if (club < 0)
            break;
        const auto& place = game.city.places[club];
        bool here = game.avatar.onFoot() && (place.spawn - game.avatar.center).length() <= Match::Radius;
        info(87, place.name + "   /   Free   /   20 min per match", ink, 18);
        for (int j = 0; j < 3; ++j)
        {
            float y = 126.f + j * 46;
            const auto& record = home.sports[j];
            half(0, y, Match::Names[j], [this, j]() { match.sport = Match::Sport(j); }, match.sport == j);
            c.label({177, y, 160, 41}, to_string(record.won) + " wins   /   " +
                to_string(record.played) + " played", 16, teal);
        }
        if (!here)
        {
            info(287, "Go to the club on foot to join a match.", ink);
            info(318, "Tap E or open this page when you arrive.");
            row(365, "Pin " + place.name + " sports club", pin(place.spawn, place.name + " sports club"), true);
            info(433, "Each district has a club at its map pin.");
            info(464, "Exchange numbers to invite someone.");
            break;
        }
        if (r.current())
        {
            info(293, "Finish or cancel your current plan first.", rust);
            row(349, "View plans", go(Panel::Plans));
            break;
        }
        row(275, string("Join ") + Match::Names[match.sport] + " with a local", [this]() { joinMatch(-1); }, true);
        info(323, "Invite a contact   /   Wait included below", ink, 17);
        vector<int> contacts;
        for (const auto& [key, memory] : game.population.met)
            if (key.first == home.selected && memory.exchanged >= 0)
                contacts.push_back(key.second);
        if (contacts.empty())
        {
            info(373, "Meet a resident and exchange numbers");
            info(402, "to play a match together.");
        }
        pages(int(contacts.size()), 3, 515);
        for (int j = 0; j < 3 && page * 3 + j < int(contacts.size()); ++j)
        {
            int id = contacts[page * 3 + j], wait = clubWait(id);
            float y = 362 + j * 47.f;
            string guestName = game.population.people[id].name;
            if (wait < 0)
                info(y + 6, guestName + "   /   Busy", rust);
            else
                row(y, "Invite " + guestName + "   /   Wait " + to_string(wait) + " min", [this, id]() { joinMatch(id); });
        }
        break;
    }
    case Panel::Messages:
    {
        title("Messages");
        if (game.household.solo())
        {
            const auto& profile = game.household.profile;
            info(91, profile.name + "   /   " + to_string(profile.age) + "   /   " + profile.occupation);
            half(0, 128, "Contacts", go(Panel::Contacts));
            half(1, 128, "Acquaintances", go(Panel::Acquaintances));
        }
        else
        {
            info(91, string(names[1 - game.household.selected]) + "   /   Household bond " +
                         to_string(game.household.bond) + "/100", ink, 19);
            const auto meal = game.household.make(Meal);
            half(0, 128, "Chat together", schedule(game.household.make(Chat)));
            half(1, 128, "Dinner   Tk " + to_string(meal.cost), schedule(meal));
        }
        if (home.solo())
        {
            c.label({3, 177, 163, 41}, "Outing invitations", 18);
            half(1, 177, "Sports club", go(Panel::Recreation), true);
        }
        else
            info(185, "Outing invitations", ink, 19);
        // Each invitation goes to a real place served by that neighbour's encounter.
        std::array<int, 10> invitations;
        invitations.fill(-1);
        for (int k = 0; k < int(game.city.places.size()); ++k)
        {
            int& best = invitations[game.city.places[k].contact];
            if (best < 0 || (game.city.places[k].spawn - game.avatar.center).length() <
                                (game.city.places[best].spawn - game.avatar.center).length())
                best = k;
        }
        vector<int> trips;
        for (int k : invitations)
            if (k >= 0)
                trips.push_back(k);
        pages(int(trips.size()), 4, 526);
        for (int j = 0; j < 4 && 4 * page + j < int(trips.size()); ++j)
        {
            int k = trips[4 * page + j], id = game.city.places[k].contact;
            Plan trip = game.household.make(Trip, k);
            float y = 225 + j * 74.f;
            c.rect({0, y, 338, 66}, mint);
            c.label({10, y + 3, 218, 28}, game.city.contacts[id].name + "   /   Friendship " + to_string(r.friends[id]), 16);
            c.label({10, y + 31, 218, 27}, game.city.places[k].name + "   /   " + to_string(trip.duration) + " min", 15,
                    teal);
            c.button({235, y + 10, 94, 46}, "Join   Tk " + to_string(trip.cost), schedule(trip));
        }
        break;
    }
    case Panel::Budget:
    {
        title("Wallet");
        c.rect({0, 91, 338, 74}, ink);
        int free = game.household.budget.available(), projected = free - game.household.budget.overdue - home.bills() -
            (home.stall.paid ? Economy::StallRent : 0);
        int j = 0;
        for (int v : {game.household.budget.funds, free, game.household.budget.savings})
        {
            constexpr const char* captions[] = {"Cash", "Available", "Savings"};
            float x = j * 112.f;
            c.label({x, 97, 112, 23}, captions[j++], 15, mint, true);
            c.label({x + 3, 120, 106, 36}, "Tk " + to_string(v), 19, paper, true);
        }
        info(168,
             "Reserved   Tk " + to_string(game.household.budget.funds - free) + "     /     Overdue   Tk " +
                 to_string(game.household.budget.overdue),
             game.household.budget.overdue ? rust : teal);
        info(193, "Midnight costs   Tk " + to_string(home.bills() + (home.stall.paid ? Economy::StallRent : 0)) + "     /     After bills   Tk " +
                  to_string(projected), projected < 0 ? rust : teal);
        for (int i = 0; i < int(game.actions.menu.actions.size()); ++i)
        {
            auto& a = game.actions.menu.actions[i];
            string text = a.price ? "Deposit Tk " + to_string(a.price) : a.label;
            c.button({173.f * (i % 2), 228 + 38.f * (i / 2), 165, 33}, text, [this, i]() { game.actions.choose(i); });
        }
        Statement week;
        for (const auto& day : game.household.budget.statements)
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
                                            "Travel and outings", "Home upgrades", "Bus launches", "Bills paid", "Tea stall (net)"};
        static_assert(std::size(captions) == size_t(Account::Count));
        for (size_t i = 0; i < week.amounts.size(); ++i)
            ledger(332 + 22 * i, captions[i], to_string(game.household.budget.statements.front().amounts[i]),
                   to_string(week.amounts[i]));
        c.rect({0, 535, 338, 25}, mint);
        ledger(535, "Net change", to_string(game.household.budget.statements.front().net()), to_string(week.net()));
        if (game.actions.menu.feedback.empty())
            info(561, game.household.budget.overdue ? "Overdue bills are paid from available cash first."
                              : (home.prepaid ? "Rent prepaid" : "Rent and utilities   Tk " + to_string(home.rent)) + "   /   Pantry   Tk " +
                                to_string(Economy::Pantry), teal, 14);
        break;
    }
    case Panel::Lines:
    {
        title("Transport");
        string heading = game.actions.menu.actions.empty() || game.actions.menu.detail.empty()
                             ? "Book a ride" : game.actions.menu.detail;
        info(89, heading + "   /   Tk " + to_string(game.household.budget.available()), ink, 16);
        if (!game.avatar.onFoot())
            info(129, "Return to street level on foot to book a ride.");
        else if (game.actions.menu.actions.empty())
            info(129, game.actions.menu.detail);
        for (int j = 0; j < int(game.actions.menu.actions.size()); ++j)
        {
            auto& a = game.actions.menu.actions[j];
            row(122 + j * 46.f, a.label + "   /   " + to_string(a.minutes) + " min   /   Tk " + to_string(a.price),
                [this, j]() { game.actions.choose(j); });
        }
        info(311, "Bus lines   " + to_string(game.transport.ownedLines()) + " / 6 owned", ink, 19);
        if (!game.transport.buses.empty())
        {
            const auto& b = game.transport.buses[game.transport.line];
            bool aboard = game.avatar.riding >= 0 && game.avatar.bus == game.transport.line;
            info(340, string(b.publicLine ? "Public " : "Line ") + to_string(game.transport.line + 1) + "   /   " + to_string(int(b.route.length())) +
                          " m   /   " + busStatus(b, aboard));
            info(363, to_string(b.riders + int(aboard)) + " aboard   /   " + to_string(b.waiting.size()) + " waiting   /   " +
                      to_string(b.stops.size()) + " stops", teal, 14);
            info(382, to_string(b.trips) + " arrivals   /   Tk " + to_string(b.earnings) + " after costs", ink, 14);
            half(0, 402, "Next service",
                 [this]() { game.transport.line = (game.transport.line + 1) % int(game.transport.buses.size()); });
            half(1, 402, "Fit route", [this]()
            {
                const auto& pathNodes = game.transport.buses[game.transport.line].route.nodes;
                game.resetView();
                if (game.household.solo())
                    game.avatar.beginPreview();
                game.avatar.center =
                    (game.city.nodes[pathNodes.front()] + game.city.nodes[pathNodes.back()]) * (Units * .5f);
                game.avatar.zoom = 10;
                for (int n : pathNodes)
                    game.avatar.zoom =
                        std::max(game.avatar.zoom, (game.city.nodes[n] * Units - game.avatar.center).length() * 1.28f);
            });
            if (b.publicLine)
                half(0, 450, "Pin terminal", pin(game.city.nodes[b.route.nodes.front()] * Units, "Public bus"));
            else
                half(0, 450, "Retire without refund", [this]()
            {
                if (game.avatar.riding >= 0)
                    game.actions.leaveBus();
                game.transport.retire();
                open(Panel::Lines);
            });
            half(1, 450, "Follow bus", [this]()
            {
                game.resetView();
                if (game.household.solo())
                    game.avatar.beginPreview();
                game.avatar.bus = game.transport.line;
                game.avatar.zoom = 1.58f;
            });
        }
        else
        {
            info(354, "Pick two stops at least 300 m apart.");
            info(387, "Earn 20% after diesel and crew costs.");
            info(420, "Connect homes with jobs and schools.");
        }
        if (!game.transport.buses.empty())
        {
            const auto& b = game.transport.buses[game.transport.line];
            if (!b.passengers.empty() || !b.waiting.empty())
            {
                int id = b.passengers.empty() ? b.waiting.front() : b.passengers.front();
                half(1, 515, b.passengers.empty() ? "See queue" : "See rider", [this, id]()
                {
                    focus = id;
                    open(Panel::Day);
                });
            }
        }
        if (game.transport.ownedLines() < 6)
            half(0, 515, "Run a bus line", [this]()
            {
                game.resetView();
                if (game.household.solo())
                    game.avatar.beginPreview();
                game.avatar.planning = true;
                game.avatar.zoom = std::max(game.avatar.zoom, 55.f);
                game.notices.news = "Pick the first stop";
            }, true);
        break;
    }
    case Panel::Careers:
    {
        title("Careers");
        info(93, "Freelance design   /   Level " + to_string(r.level()), ink, 19);
        Plan job = game.household.make(Work);
        row(137, "Commission   /   " + to_string(job.duration) + " min   /   Up to Tk " + to_string(r.pay()),
            schedule(job), true);
        Plan practice = game.household.make(Learn);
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
        if (home.solo())
            row(516, home.parcel.site >= 0 ? "Active delivery and tea stall" : "Courier jobs and tea stalls",
                go(Panel::SideJobs), true);
        break;
    }
    case Panel::SideJobs:
    {
        title("Courier and tea stall");
        info(91, "Courier level " + to_string(home.courierLevel()) + "   /   " +
             to_string(home.deliveries) + " deliveries", ink, 18);
        const auto& job = home.parcel;
        if (job.site >= 0)
        {
            const auto& nameplate = game.city.shopAt(job.site, job.sign).name;
            info(125, "Hand over by " + timeOf(game.sim.today().closes) + "   /   Tk " + to_string(job.pay));
            row(159, "Pin " + nameplate, pin(game.city.shopDoor(job.site, job.sign), nameplate), true);
            row(206, "Cancel delivery   /   No pay", [this]()
            {
                game.clearParcel();
                open(Panel::SideJobs);
            });
        }
        else
        {
            info(128, "Press E at a tea counter to collect a parcel");
            info(157, "or rent a stall. " + game.sim.service());
        }
        if (home.stall.site >= 0)
        {
            const auto& stall = home.stall;
            auto shop = game.city.shopAt(stall.site, stall.sign).name;
            info(255, shop + "   /   " + to_string(stall.stock) + " cups left", ink, 18);
            half(0, 292, "Pin my stall", pin(game.city.shopDoor(stall.site, stall.sign), shop));
            half(1, 292, "Manage stall", go(Panel::Stall), true);
        }
        else if (job.site < 0)
        {
            info(221, "Stall costs", ink, 18);
            info(254, "Daily rent   Tk " + to_string(Economy::StallRent) + "   /   Kettle   Tk " + to_string(Economy::Kettle));
            info(284, "Supplies from Tk " + to_string(Economy::Suppliers[0].cost) + " for ten cups");
        }
        info(344, "Nearby tea counters   /   Tap to pin", ink, 18);
        for (int j = 0; j < std::min(3, int(directory.size())); ++j)
        {
            const auto& p = directory[j];
            row(382 + j * 48.f, p.title + "   /   " + to_string(int(p.score / Units)) + " m", pin(p.point, p.title));
        }
        break;
    }
    case Panel::Stall:
        drawStall(c.x, c.y);
        break;
    case Panel::Lease:
    {
        title("Apartment rental");
        info(95, game.city.places[home.profile.district].name + " #" +
             to_string(home.profile.building + 1) + "   /   " + PlayerProfile::styles[home.profile.apartment], ink, 20);
        info(142, "Rent with utilities   /   Tk " + to_string(home.rent) + " daily");
        info(174, "Pantry   /   Tk " + to_string(Economy::Pantry) + " daily");
        info(206, "Home bills at midnight   /   Tk " + to_string(home.bills()), ink, 18);
        info(260, "Available   Tk " + to_string(home.budget.available()) + "   /   Overdue   Tk " + to_string(home.budget.overdue));
        if (home.prepaid)
            info(311, "Rent prepaid for " + to_string(home.prepaid) + " more nights", ink, 18);
        else
        {
            info(311, "Save 10% by paying three nights in advance.");
            row(353, "Prepay rent   /   Tk " + to_string(home.rentOffer()), [this, &home]()
            {
                game.actions.menu.feedback = home.prepayRent() ? "Rent paid for three nights" : "Not enough available cash";
            }, true);
        }
        info(415, "Daily rent resumes after prepaid nights.");
        row(471, "Open wallet", go(Panel::Budget));
        break;
    }
    case Panel::Marketplace:
        title("Marketplace");
        info(99, "Tk " + to_string(game.household.budget.available()) + " available", ink, 19);
        row(143, "Food delivery", go(Panel::Delivery), true);
        row(195, "Find local shops", go(Panel::Businesses));
        row(247, "Household bag   " + to_string(game.household.bag.size()) + " / " + to_string(Household::Capacity),
            [this]() { game.actions.openBag(); });
        info(333, game.household.solo() ? game.city.places[game.city.home].name + " #" +
            to_string(game.household.profile.building + 1) + " / " + PlayerProfile::styles[game.household.profile.apartment]
            : "Sadarghat apartment", ink, 19);
        row(379, "Decor and upgrades", go(Panel::Decor));
        row(431, game.avatar.inside ? "Explore 3D" : "Go home", [this]() { game.toggleHome(); });
        if (home.solo())
            row(483, "Apartment rental   /   Tk " + to_string(home.rent) + " daily", go(Panel::Lease));
        break;
    case Panel::Dinner:
    {
        auto& plan = game.population.dinner;
        const auto& last = game.population.receipt;
        const auto& guest = game.population.people[focus];
        title("Dinner with " + (plan.guest >= 0 ? game.population.people[plan.guest].name : guest.name));
        if (plan.guest >= 0)
        {
            const auto& shop = game.city.shopAt(plan.site, plan.sign);
            info(93, shop.name + "   /   Left table", ink, 19);
            info(126, game.population.people[plan.guest].name + "   /   " + timeOf(plan.arrival) +
                      " – " + timeOf(plan.until));
            info(159, plan.player < 0 ? "You haven’t arrived yet" : "You arrived at " + timeOf(plan.player));
            V2 point = game.city.shopDoor(plan.site, plan.sign);
            row(204, "Pin restaurant", pin(point, shop.name), true);
            if (plan.meal < 0)
                row(254, "Cancel dinner", [this]()
                {
                    game.population.dinner = {};
                    game.population.scheduleMinute = -1;
                    open(Panel::None);
                    game.notices.news = "Dinner cancelled. You can arrange another time.";
                });
        }
        else
        {
            info(90, "Near " + game.city.places[game.avatar.dest].name + "   /   Change in Maps");
            auto calendar = game.sim.today();
            if (calendar.ramadan)
                info(121, "Iftar break   /   Tables reopen at " + timeOf(calendar.pause.end));
            else if (calendar.holiday && guest.family % 3 == 0)
                info(121, "Family visits until 20:00");
            else
                info(121, "Shared meals   /   " + to_string(game.population.met.at({game.household.selected, focus}).dinners) +
                          "   ·   Choose a time below");
            pages(int(directory.size()), 4, 353);
            for (int j = 0; j < 4 && page * 4 + j < int(directory.size()); ++j)
            {
                auto p = directory[page * 4 + j];
                int start = game.population.dinnerTime(focus, p.point);
                float y = 155 + 48.f * j;
                if (start < 0)
                    info(y, p.title + "   /   Busy tonight");
                else
                    row(y, p.title + "   /   " + timeOf(start) + "   /   " + to_string(int(p.score / Units)) + " m",
                        [this, p, start]()
                        {
                            auto& d = game.population.dinner;
                            d = {focus, p.id, p.sign, start, -1, start + 60};
                            if (d.at(game.avatar.room.site, game.avatar.room.sign))
                                d.player = game.sim.clock;
                            waypoint = p.point;
                            waypointName = p.title;
                            game.notices.news = game.population.people[focus].name + "   “See you at " + p.title +
                                                " at " + timeOf(start) + "!”";
                            game.notices.sound("chime");
                            open(Panel::None);
                        });
            }
            row(394, "Not tonight", [this]()
            {
                game.notices.news = "Maybe another evening. Number saved.";
                open(Panel::None);
            });
        }
        if (last.guest == focus)
        {
            info(446, "Day " + to_string(last.arrival / 1440 + 1) + "   /   " + game.city.catalog[last.meal].name + " × 2", ink, 18);
            info(477, "You " + timeOf(last.player) + "   /   " + guest.name + " " + timeOf(last.arrival));
            info(508, "Bill Tk " + to_string(last.bill) + "   /   You paid Tk " + to_string(last.paid));
        }
        break;
    }
    case Panel::Businesses:
        title("Businesses");
        info(90, game.sim.service() + "   /   Tap to pin");
        pages(int(directory.size()), 8, 516);
        for (int j = 0; j < 8 && page * 8 + j < int(directory.size()); ++j)
        {
            const auto& p = directory[page * 8 + j];
            const auto& shop = game.city.shopAt(p.id, p.sign);
            string kind = shop.kind;
            for (int k : shop.stock)
            {
                const auto& item = game.city.catalog[k];
                if (item.ingredient())
                    kind = "Groceries";
                if (item.category == "meal")
                    kind = "Restaurant";
            }
            row(125 + 48.f * j, p.title + "   /   " + kind + "   /   " +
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
            info(92, "Tk " + to_string(Economy::DeliveryFee) + " fee included   /   Tk " +
                         to_string(game.household.budget.available()) + " free");
            for (int i = 0; i < int(game.city.catalog.size()); ++i)
                if (game.city.catalog[i].edible())
                    items.push_back(i);
        }
        else
        {
            row(94, game.household.solo() ? "Outing invitations" : string(names[1 - game.household.selected]) + "   /   Family   /   Send message", go(Panel::Messages));
            half(0, 143, "Residents", go(Panel::Residents));
            half(1, 143, "Businesses", go(Panel::Businesses));
            info(192, "Neighbours   /   Tap a friend to call");
        }
        int n = food ? int(items.size()) : 10, limit = food ? 8 : 6;
        pages(n, limit, 521);
        for (int j = 0; j < limit && page * limit + j < n; ++j)
        {
            int k = page * limit + j;
            auto p = game.household.make(food ? Tea : Call, food ? items[k] : k);
            float y = (food ? 127 : 227) + j * 48.f;
            if (food)
                row(y, name(p) + "   /   Tk " + to_string(p.cost), schedule(p));
            else if (r.friends[k])
                row(y, game.city.contacts[k].name + "   /   Friendship " + to_string(r.friends[k]) + "   /   30 min",
                    schedule(p));
            else
                info(y + 6, game.city.contacts[k].name + "   /   Meet on an outing");
        }
        break;
    }
    case Panel::Services:
    {
        title("City services");
        int now = game.sim.clock % 1440, start = home.outageStart();
        bool off = home.blackout();
        string address = game.city.places[home.profile.district].name + " #" + to_string(home.profile.building + 1);
        c.rect({0, 91, 338, 176}, off ? Palette::Peach : mint, 255, 16);
        c.label({12, 100, 314, 28}, address + (off ? "   /   Power cut" : "   /   Grid online"), 19, ink);
        c.label({12, 133, 314, 24}, start < 0 ? "No outages today" :
                string(start == SupplyRoute::Noon ? "Flood outage" : "Maintenance") +
                "   " + timeOf(start) + " – " + timeOf(start + 120), 16, off ? rust : teal);
        c.label({12, 160, 314, 24}, string("Lift ") + (home.liftOn() ? "on" : "off · take stairs") +
                "    /    Pump " + (home.pumpOn() ? "on" : "off"), 16, ink);
        c.label({12, 188, 314, 24}, "Tank   " + to_string(home.water) + " / " + to_string(Household::Tank) +
                " L     ·     Shower   " + to_string(Household::ShowerLitres) + " L", 16, ink);
        c.rect({12, 218, 312, 7}, paper);
        if (home.water)
            c.rect({12, 218, 312.f * home.water / Household::Tank, 7}, teal);
        c.label({12, 232, 314, 24}, home.pumpOn() ? "The pump tops up the shared tank." :
                "Neighbours draw 15 L every 15 min.", 15, teal);
        int d = home.profile.district;
        if (!game.avatar.room && !game.avatar.inside && nearestClub() != d)
            c.button({0, 547, 338, 38}, page ? "Show home district" : "Show nearby deliveries",
                     [this]() { page = !page; });
        if (game.avatar.room)
        {
            const auto& room = game.avatar.room;
            for (int i = 0; i < int(home.supply.size()); ++i)
            {
                const auto& route = game.city.suppliers[i];
                if ((room.site == route.kitchen.id && room.sign == route.kitchen.sign) ||
                    (room.site == route.tea.id && room.sign == route.tea.sign))
                {
                    d = i;
                    break;
                }
            }
        }
        else if (!game.avatar.inside && page)
            d = nearestClub();
        if (size_t(d) >= home.supply.size())
            break;
        const auto& route = game.city.suppliers[d];
        const auto& day = home.supply[d];
        info(278, game.city.places[d].name + "   /   Lunch deliveries", ink, 19);
        if (route.meal < 0)
        {
            info(310, "No local supplier listed.");
            break;
        }
        bool late = day.late(now);
        int left = game.shops.remainingStock(route.kitchen, route.meal);
        info(310, route.kitchen.title + "   /   Egg fried rice   " + to_string(left) + " left", teal, 15);
        info(338, now < SupplyRoute::Noon ? "Van due at noon   /   Checks every 30 min" :
                  late ? "Flood delay   /   Delivery at " + timeOf(day.arrival) :
                  "Restocked at " + timeOf(day.arrival) + (day.arrival > SupplyRoute::Noon ? " after flooding" : ""),
             late ? rust : ink);
        if (route.street >= 0)
        {
            const auto& road = game.city.streets[route.street];
            V2 point = road.deliveryLane();
            int depth = int(road.waterDepth(point, game.sim.weather));
            row(377, "Pin supply road   /   " + to_string(depth) + " cm of water", pin(point, "Supply road"), late);
        }
        half(0, 428, "Pin restaurant", pin(route.kitchen.point, route.kitchen.title));
        if (route.drink >= 0)
        {
            half(1, 428, "Pin tea stall", pin(route.tea.point, route.tea.title));
            info(477, route.tea.title + "   /   Milk tea   " +
                      to_string(game.shops.remainingStock(route.tea, route.drink)) + " left", ink);
            if (day.lastBuyer >= 0)
            {
                info(501, to_string(day.diverted) + " switched to tea when rice ran out.", rust, 15);
                info(524, "Latest customer   /   " + game.population.people[day.lastBuyer].name, teal, 14);
            }
            else
                info(507, "If rice sells out, locals try the tea stall.");
        }
        break;
    }
    case Panel::Events:
    {
        const auto calendar = game.sim.today();
        int t = game.sim.clock % 1440;
        title("City events   /   " + calendar.dateLabel());
        info(87, "Shops   " + calendar.hours() + (game.sim.openNow() ? "   /   Open" : "   /   Closed"), ink);
        if (calendar.pause.end)
            info(114, string(calendar.pause.name) + "   " + timeOf(calendar.pause.start) + " – " +
                      timeOf(calendar.pause.end), rust);
        else
            info(114, "Crowds slow traffic near event pins.");
        string azaan = "Azaan";
        for (int prayer : calendar.prayers())
            azaan += "   " + timeOf(prayer);
        info(141, azaan, teal, 15);
        const auto& a = game.avatar;
        V2 origin = a.inside ? home.profile.entrance : a.previewing ? a.streetPosition : a.center;
        auto card = [&](float y, StreetEvent event, string when)
        {
            auto spot = game.city.gathering(event, origin);
            if (spot.place < 0)
                return;
            bool live = when.empty() && event.live(t);
            string name = game.city.places[spot.place].name;
            c.rect({0, y, 338, 152}, live ? mint : 0xf9e6c4, 255, 15);
            c.label({12, y + 7, 315, 27}, string(event.name) + "   /   " + (live ? "Now" : when), 19, ink);
            c.label({12, y + 36, 315, 24}, name + "   ·   " + timeOf(event.start) + " – " + timeOf(event.end),
                    16, teal);
            bool here = a.onFoot() && (spot.centre - a.center).length() <= Gathering::Reach;
            bool canJoin = here && live && event.available(t);
            string detail = live ? "Busy streets   /   Allow extra time" : "Tap below for walking directions";
            if (event.action)
            {
                string cost = event.price ? "Tk " + to_string(event.price) : "Free";
                detail = "15 min   /   " + cost + "   /   " +
                         (canJoin ? (event.price ? "Food and fun" : "Social and fun") : event.action);
                if (canJoin && (r.current() || home.budget.available() < event.price))
                {
                    detail = r.current() ? "Finish your current plan first." : "Not enough unreserved cash.";
                    canJoin = false;
                }
                else if (live && t < event.serveFrom)
                    detail = "Gather now   /   Food at " + timeOf(event.serveFrom);
                else if (live && t + StreetEvent::Minutes > event.end)
                    detail = "Wrapping up   /   Last entry has passed";
            }
            c.label({12, y + 63, 315, 26}, detail, 15, ink);
            if (canJoin && event.cricket && t + Match::Minutes <= event.end)
            {
                c.button({12, y + 98, 152, 41}, event.action, [this, spot]() { attend(spot); });
                c.button({173, y + 98, 153, 41}, "Play   /   20 min", [this]()
                {
                    open(Panel::Recreation);
                    joinMatch(-1);
                }, true);
            }
            else if (canJoin)
                c.button({12, y + 98, 314, 41}, event.action, [this, spot]() { attend(spot); }, true);
            else
                c.button({12, y + 98, 314, 41}, "Pin " + name, pin(spot.centre, event.name));
        };
        // Surface the next local window during quiet hours.
        int next = t;
        while (next < 1440 && !calendar.local(next).end)
            ++next;
        if (next < 1440)
            card(181, calendar.local(next), next == t ? "" : "Later");
        else
            info(225, "Quiet streets   /   Local events have ended.");
        for (int offset = 0; offset <= 365; ++offset)
        {
            auto date = CityDay::forDay(game.sim.clock / 1440 + offset);
            if (date.festival.end && (offset || t < date.festival.end))
            {
                if (!offset && !date.festival.venue && date.festival.live(next))
                {
                    info(378, "Gatherings at every district pin", ink, 18);
                    info(414, "Tap the street banner to take part.");
                    info(444, "Crowds can slow nearby rides.");
                }
                else
                    card(346, date.festival, offset ? date.dateLabel() : t < date.festival.start ? "Later" : "");
                break;
            }
        }
        info(509, "Join on foot within 12 m of an event pin.", ink, 15);
        info(536, "Game calendar   /   Times are approximate", teal, 14);
        break;
    }
    case Panel::Plans:
    {
        title("Calendar");
        info(91, string(game.household.playerName()) + "   /   " + to_string(r.queue.size()) + " of 4 plans", ink, 19);
        if (game.population.dinner.guest >= 0)
            c.button({204, 89, 134, 34}, "Dinner " + timeOf(game.population.dinner.arrival), [this]()
            {
                focus = game.population.dinner.guest;
                open(Panel::Dinner);
            });
        if (!game.household.solo())
            c.button({204, 89, 134, 34}, "View " + string(names[1 - game.household.selected]),
                 [this]() { game.household.selected = 1 - game.household.selected; });
        if (r.queue.empty() && game.population.dinner.guest < 0)
        {
            c.rect({0, 146, 338, 105}, mint, 255, 14);
            c.label({12, 157, 314, 31}, "No activities planned", 18, ink, true);
            c.button({18, 197, 145, 39}, "Plan outing", go(Panel::Search));
            c.button({175, 197, 145, 39}, "Find work", go(Panel::Careers));
        }
        int start = game.sim.clock;
        for (int j = 0; j < int(r.queue.size()); ++j)
        {
            auto p = r.queue[j];
            float y = 134 + 69.f * j;
            c.rect({0, y, 338, 62}, mint);
            c.label({10, y + 3, 215, 27}, name(p), 17);
            int end = start + p.duration - p.elapsed;
            c.label({10, y + 30, 215, 26}, timeOf(start) + " – " + timeOf(end) + "   /   Tk " + to_string(p.cost), 15, teal);
            c.button({237, y + 11, 93, 40}, "Cancel", [this, j]() { game.household.cancel(game.household.selected, j); });
            start = end;
        }
        info(413,
             game.household.waiting(game.household.selected) ? "Waiting for furniture. Times may change."
                                                             : "Daily events",
             ink, 18);
        if (home.solo())
        {
            info(440, "Shops   " + game.sim.today().hours());
            info(466, "00:00   Bills   Tk " + to_string(home.bills()));
            c.button({170, 407, 168, 40}, "City services", go(Panel::Services), home.blackout());
            c.button({170, 454, 168, 40}, "City events", go(Panel::Events), true);
        }
        else
        {
            info(440, "06:15 – 21:50    Shops open");
            info(466, "00:00    Home bills   Tk " + to_string(home.bills()));
        }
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
            if (game.household.solo() && (kind == Chat || kind == Meal))
                continue;
            auto p = game.household.make(kind);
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
                     [this, i]() { game.household.palette = i; }, game.household.palette == i);
        info(207, "Upgrades   /   Tk " + to_string(game.household.budget.available()) + " available", ink, 18);
        for (int i = 0; i < int(std::size(Household::upgradesForSale)); ++i)
        {
            const auto& item = Household::upgradesForSale[i];
            bool owned = game.household.upgrades & item.bit;
            row(249 + 57.f * i, string(item.name) + (owned ? "   /   Installed" : "   /   Tk " + to_string(item.price)),
                [this, i, owned]()
                {
                    if (!owned)
                        game.actions.menu.feedback = game.household.buyUpgrade(i) ? "" : "Not enough unreserved money";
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
                row(y, entry.title, pin(entry.point, game.city.shopAt(entry.id, entry.sign).name));
            else
                row(y, entry.title, [this, id = entry.id]() { focus = id; open(Panel::Profile); });
        }
        break;
    }
    case Panel::Profile:
    {
        const auto& person = game.population.people[focus];
        const auto& life = person.life;
        auto it = game.population.met.find({game.household.selected, focus});
        Memory m = it == game.population.met.end() ? Memory{} : it->second;
        constexpr const char* traits[] = {"Outgoing", "Reserved", "Generous"};
        constexpr const char* goals[] = {"Save Tk", "School days", "Days out visiting", "Shopping days"};
        title(person.name);
        info(87, game.population.occupation(focus) + "   /   " + traits[int(life.personality)], ink, 18);
        info(115, "Wallet Tk " + to_string(life.wallet) + (life.income ? "   /   Tk " +
                  to_string(life.income) + " per shift" : "   /   Household allowance"));
        if (life.favourite >= 0)
            info(143, "Loves " + game.city.catalog[life.favourite].name);
        string items;
        for (int k : life.inventory)
            items += (items.empty() ? "" : ", ") + game.city.catalog[k].name;
        info(171, items.empty() ? "Empty bag" : "Carrying " + items);
        c.rect({0, 210, 338, 75}, mint);
        c.label({10, 214, 318, 29}, "Happiness " + to_string(life.happiness) + "   Stress " +
                to_string(life.stress) + "   Reputation " + to_string(life.reputation), 15);
        c.label({10, 246, 318, 29}, string(goals[int(life.goal)]) + "   " + to_string(life.progress) +
                " / " + to_string(life.target()) + (life.progress == life.target() ? "   Achieved" : ""), 16, teal);
        info(294, string(game.household.playerName()) + "   /   " + m.relationship() + "   /   " +
                  to_string(m.affinity) + " affinity", ink, 18);
        if (m.days)
            info(323, "Met day " + to_string(m.first + 1) + "   /   Last spoke day " + to_string(m.last + 1) +
                      "   /   " + to_string(m.days) + " chats" +
                      (m.games ? "   /   " + to_string(m.games) + " games" : ""));
        else
            info(323, m.wave >= 0 ? "Waved to you on day " + to_string(m.wave + 1) : "You haven’t met yet");
        if (m.gift >= 0)
            info(351, "Remembers your " + game.city.catalog[m.gift].name);
        else if (life.chatPartner >= 0)
            info(351, "Last chat with " + game.population.people[life.chatPartner].name);
        bool contact = !game.household.solo() || m.exchanged >= 0;
        if (m.days && !contact)
            info(384, "Exchange numbers in person to message");
        else if (m.days && m.last < game.sim.clock / 1440 && person.activity != Sleeping)
            row(379, "Send a message", [this]()
            {
                game.notices.news = game.population.greetResident(focus, true);
                open(Panel::None);
                game.notices.sound("chime");
            }, true);
        else if (m.days)
            info(384, m.last == game.sim.clock / 1440 ? "Caught up today" : "Asleep   /   Message later");
        if (life.relative >= 0)
            row(427, "Family   /   " + game.population.people[life.relative].name,
                [this, id = life.relative]() { focus = id; });
        if (m.exchanged >= 0)
        {
            half(0, 475, "Dinner plans", go(Panel::Dinner), true);
            if (life.friendId >= 0)
                half(1, 475, "Friend profile", [this, id = life.friendId]() { focus = id; });
        }
        else if (life.friendId >= 0)
            row(475, "Friend   /   " + game.population.people[life.friendId].name,
                [this, id = life.friendId]() { focus = id; });
        half(0, 523, "See day", go(Panel::Day));
        half(1, 523, "People & shops", go(Panel::Acquaintances));
        break;
    }
    case Panel::Residents:
    case Panel::Day:
    {
        title(panel == Panel::Day ? "Day schedule" : "Residents");
        auto& person = game.population.people[focus];
        info(93, person.name + "   /   " + to_string(person.age) + " years", ink, 20);
        info(129, game.city.places[person.district].name + "   /   " + game.population.residentAction(focus).label);
        info(158, person.current.route ? person.current.route->name : "At home");
        if (panel == Panel::Day)
        {
            info(181, game.population.tripStatus(focus), teal, 14);
            int j = 0;
            for (auto& v : {person.previous, person.first, person.second})
                if (v.route)
                {
                    float y = 210 + 53.f * j++;
                    info(y, timeOf(v.start) + " – " + timeOf(v.end()) + "   /   " + activities[v.purpose], ink);
                    auto festival = game.sim.today().festival;
                    bool attending = v.purpose == Visiting && festival.venue && festival.live(v.start) &&
                                     game.city.gathering(festival, {}).contains(person.seat[v.route == &person.primary ? 1 : 2]);
                    info(y + 23, attending ? festival.name : v.weatherDelay ? "Weather delay" : v.route->name, teal, 14);
                }
            if (person.cancelledByWeather)
                info(336, "Outing cancelled due to rain", rust);
            info(361, "Wake " + timeOf(person.wake) + "   Dinner " + timeOf(person.dinner) + "   Sleep " +
                          timeOf(person.bed));
        }
        else
        {
            auto count = [](int value)
            {
                string s = to_string(value);
                for (int j = int(s.size()) - 3; j > 0; j -= 3)
                    s.insert(j, ",");
                return s;
            };
            info(190, "Across the map    " + count(game.city.censusPopulation + game.city.fringePopulation), ink, 18);
            info(216, "City " + count(game.city.censusPopulation) + "   /   Outskirts est. " +
                          count(game.city.fringePopulation), teal, 14);
            for (int i = 0; i < 8; ++i)
                c.label({3 + 170.f * (i % 2), 245 + 27.f * (i / 2), 165, 26},
                        string(activities[i]) + "   " + count(game.population.fullTotals[i]), 15);
            int col = std::clamp(int((person.seat[0].X / Units - game.city.dx) / game.city.sx), 0, game.city.cols - 1);
            int index = std::clamp(int((person.seat[0].Y / Units - game.city.dy) / game.city.sy), 0, game.city.rows - 1);
            info(353, "Home density   " + count(game.city.density[index * game.city.cols + col]) + " people / km²");
        }
        half(0, 395, "View profile", go(Panel::Profile));
        half(1, 395, "People & shops", go(Panel::Acquaintances));
        c.button({0, 447, 108, 41}, "Previous", [this]() {
            focus = (focus + int(game.population.people.size()) - 1) % int(game.population.people.size());
        });
        c.button({115, 447, 96, 41}, "Next", [this]() { focus = (focus + 1) % int(game.population.people.size()); });
        c.button({218, 447, 120, 41}, panel == Panel::Day ? "Overview" : "See day",
                 go(panel == Panel::Day ? Panel::Residents : Panel::Day));
        auto follow = [this]()
        {
            game.resetView();
            if (game.household.solo())
                game.avatar.beginPreview();
            game.avatar.tracked = focus;
            game.avatar.zoom = .69f;
            game.avatar.yaw = game.population.people[focus].activity == Travel ? game.population.people[focus].dir.yaw() : 0;
        };
        half(0, 501, "Find a walker", [this, follow]()
        {
            int nearest = -1;
            float distance = 1e9f;
            for (int id : game.population.travellers)
            {
                const auto& person = game.population.people[id];
                float range = (person.pos - game.avatar.center).length();
                if (!person.journey.riding() && range < distance)
                {
                    nearest = id;
                    distance = range;
                }
            }
            if (nearest < 0)
            {
                game.actions.menu.feedback = "No residents are walking right now";
                return;
            }
            focus = nearest;
            follow();
        });
        half(1, 501, "Follow in 3D", follow, true);
        break;
    }
    case Panel::Encounter:
    {
        auto& place = game.city.places[game.household.family[game.household.pending()].current()->target];
        auto& person = game.city.contacts[place.contact];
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
        row(359, "Listen again", [this, k = place.contact]() { game.notices.sound(game.city.contacts[k].recording(), 2); });
        row(424, person.reply, [this]() { game.answer(true); }, true);
        row(480, person.activity, [this]() { game.answer(false); });
        break;
    }
    default: break;
    }
    if (!game.actions.menu.feedback.empty())
        c.label({0, 561, 338, 29}, game.actions.menu.feedback, 15, ink, true);
}
} // namespace Dhaka
