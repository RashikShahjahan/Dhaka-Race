#include "HudCanvas.h"
#include "Cast.h"

namespace Dhaka
{
using namespace Ui;
void GameUI::open(Panel next)
{
    mapTap = {};
    // Keep Back tied to the entry point. Several apps share the same pages.
    auto app = [](Panel p)
    {
        return p != Panel::Match && p != Panel::None && p != Panel::Phone && p != Panel::Interact && p != Panel::Bag &&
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
        game.avatar.velocity = {};
    panel = next;
    game.actions.menu.feedback.clear();
    hits.clear();
    page = 0;
    if (panel == Panel::Search)
        query.clear();
    if (panel == Panel::Budget || panel == Panel::Lines)
    {
        game.actions.menu = {};
        if (panel == Panel::Budget)
            game.actions.listBanking();
        else
        {
            game.transport.line = std::clamp(game.transport.line, 0, std::max(0, int(game.transport.buses.size()) - 1));
            if (game.avatar.onFoot())
                game.actions.listFares();
        }
    }
    if (panel == Panel::Recreation)
        match = {};
    if (panel == Panel::Acquaintances)
        listAcquaintances();
    if (panel == Panel::Dinner || panel == Panel::Businesses || panel == Panel::Careers || panel == Panel::SideJobs)
        listBusinesses();
    if (panel == Panel::Encounter && game.household.pending() >= 0)
    {
        int i = game.household.pending(), k = game.city.places[game.household.family[i].current()->target].contact;
        game.household.selected = i;
        game.notices.sound(game.city.contacts[k].recording(), Audio::Neighbour);
    }
}

// North-up preview uses the same street nodes as the trip the player is buying.
static void drawItinerary(Canvas map, const City& city, const Route& route)
{
    V2 low = city.nodes[route.nodes.front()], high = low;
    for (int id : route.nodes)
    {
        V2 p = city.nodes[id];
        low = {std::min(low.X, p.X), std::min(low.Y, p.Y)};
        high = {std::max(high.X, p.X), std::max(high.Y, p.Y)};
    }
    V2 mid = (low + high) * .5f;
    float span = std::max({high.X - low.X, high.Y - low.Y, 100.f}) * 1.2f;
    auto project = [&](int id) { return V2{160, 160} + (city.nodes[id] - mid) * (320 / span); };
    map.sheet({-12, -12, 344, 390});
    map.image({0, 0, 320, 320}, -2, {.46f + (mid.X - span / 2) / 32000,
              .565f - (mid.Y + span / 2) / 32000, span / 32000, span / 32000});
    V2 start = project(route.nodes.front()), last = start;
    for (int id : route.nodes)
    {
        V2 next = project(id);
        map.line(last, next, 5, teal);
        last = next;
    }
    map.rect({start.X - 8, start.Y - 8, 16, 16}, ink, 255, 8);
    map.pin(last, 32);
    map.label({0, 327, 320, 36}, "Gold pin   /   " + to_string(int(route.length())) + " m by road", 17, ink, true);
}

static Icon itemIcon(const Item& item)
{
    if (item.category == "drink") return Icon::Tea;
    if (item.category == "meal" || item.category == "snack") return Icon::Meal;
    if (item.category == "apparel") return Icon::Shirt;
    if (item.category == "books") return Icon::Book;
    if (item.category == "flowers") return Icon::Flower;
    if (item.category == "food" || item.ingredient()) return Icon::Groceries;
    return Icon::Gift;
}

void GameUI::hud()
{
    hits.clear();
    labels.clear();
    game.actions.talk = {};
    const float w = game.scene.screen.X / ui, h = game.scene.screen.Y / ui;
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
    if (setup.step != CharacterSetup::Off && setup.step != CharacterSetup::Appearance)
    {
        setup.draw(game);
        return;
    }
    if (panel == Panel::Match)
    {
        drawMatch();
        return;
    }
    if (panel == Panel::Wardrobe)
    {
        const float x = w - 403, y = (h - 450) * .5f;
        canvas.sheet({x - 24, y - 22, 397, 494});
        canvas.heading({x, y - 3, 235, 42}, "Wardrobe", Icon::Shirt, 27);
        if (setup.step == CharacterSetup::Appearance)
        {
            label({x + 284, y, 60, 36}, "2 / 3", 17, teal, true);
            rect({x, y + 393, 348, 5}, 0xe9d9b9);
            rect({x, y + 393, 232, 5}, Palette::Jade);
        }
        else
            canvas.bangla(x + 348, y + 4, Icon::Shirt);
        if (game.household.solo())
            label({x, y + 52, 348, 44}, game.household.playerName(), 22, teal);
        else
            for (int i : {0, 1})
                button({x + 180 * float(i), y + 52, 168, 44}, names[i],
                       [this, i]() { game.household.selected = i; }, game.household.selected == i);
        auto& look = game.household.looks[game.household.selected];
        label({x, y + 116, 348, 32}, "Look " + to_string(look.design + 1) + " of 28", 19, teal, true);
        button({x, y + 110, 82, 43}, "Prev", [this]() {
            auto& n = game.household.looks[game.household.selected].design;
            n = (n + 27) % 28;
        });
        button({x + 266, y + 110, 82, 43}, "Next", [this]() {
            auto& n = game.household.looks[game.household.selected].design;
            n = (n + 1) % 28;
        });
        label({x, y + 172, 340, 32}, "Clothing colours", 18);
        constexpr const char* dyes[] = {"Original", "Lagoon", "Rose", "Saffron", "Indigo", "Jade"};
        auto swatch = [&](Box b, const char* name, int colour, int& choice, int i)
        {
            canvas.button(b, name, [&choice, i]() { choice = i; }, choice == i, colour ? 18 : 0);
            if (colour)
            {
                rect({b.X + 7, b.Y + 10, 17, 17}, ink);
                rect({b.X + 8, b.Y + 11, 15, 15}, colour);
            }
        };
        for (int i = 0; i < 6; ++i)
            swatch({x + 119.f * (i % 3), y + 208 + 46.f * (i / 3), 110, 39},
                   !i && game.household.outfit[game.household.selected] >= 0 ? "Textile" : dyes[i],
                   Scene::fabricColour(i), look.dye, i);
        label({x, y + 306, 340, 32}, "Hair colour", 18);
        constexpr const char* hair[] = {"Natural", "Black", "Copper", "Silver"};
        for (int i = 0; i < 4; ++i)
            swatch({x + 89.f * i, y + 343, 81, 39}, hair[i], Cast::HairDyes[i], look.hair, i);
        if (setup.step == CharacterSetup::Appearance)
        {
            button({x, y + 407, 110, 43}, "Back", [this]() { setup.step = CharacterSetup::Identity; });
            button({x + 120, y + 407, 228, 43}, "Choose home", [this]() { setup.step = CharacterSetup::Address; }, true);
        }
        else button({x, y + 407, 348, 43}, "Done", [this]() { open(Panel::None); }, true);
        return;
    }
    if (!game.avatar.inside && game.avatar.zoom >= 10)
    {
        if (game.avatar.zoom > 28)
        {
            rect({0, 0, w, h}, 0xa3b99c, 255, 0);
            V2 corner = game.scene.project(at({-1177.6f, -1113.6f}));
            float span = 2560 * game.scene.screen.X / game.scene.camera.Width;
            labels.push_back({{corner.X, corner.Y, span, span}, rgb(0xffffff), 0, 0, 0, 0, -1});
        }
        auto point = [&](V2 p, float size, int color)
        {
            auto q = game.scene.project(at(p)) * (1 / ui);
            if (q.X > 0 && q.Y > 0 && q.X < w && q.Y < h)
                rect({q.X - size / 2, q.Y - size / 2, size, size}, color, 225, size / 2);
        };
        for (int id : game.population.travellers)
            point(game.population.people[id].pos, 3, ink);
        if (game.avatar.zoom > 28)
        {
            vector<Box> occupied;
            if (!waypointName.empty())
            {
                V2 tip = game.scene.project(at(waypoint)) * (1 / ui);
                occupied.push_back({tip.X - 18, tip.Y - 36, 36, 36});
            }
            for (auto& place : game.city.places)
            {
                if (place.kind != "district" ||
                    (game.avatar.zoom > 500 && place.name != "Gulshan" && place.name != "Uttara" &&
                     place.name != "Mirpur" && place.name != "Sadarghat"))
                    continue;
                if (game.avatar.zoom > 125 && game.avatar.zoom <= 500 && int(&place - game.city.places.data()) % 6)
                    continue;
                auto pos = game.scene.project(at(place.point * Units)) * (1 / ui);
                if (pos.X < 68 || pos.X > w - 68 || pos.Y < 100 || pos.Y > h - 140)
                    continue;
                float half = std::clamp(5.f * place.name.size() + 10, 41.f, 91.f);
                Box b{pos.X - half, pos.Y - 15, 2 * half, 30};
                if (b.X < 8 || b.X + b.W > w - 8 ||
                    std::any_of(occupied.begin(), occupied.end(), [b](Box other)
                    {
                        return b.X < other.X + other.W + 4 && b.X + b.W + 4 > other.X &&
                               b.Y < other.Y + other.H + 4 && b.Y + b.H + 4 > other.Y;
                    }))
                    continue;
                occupied.push_back(b);
                rect(b, ink, 240, 15);
                label({b.X + 6, b.Y, b.W - 12, b.H}, place.name, 16, paper, true);
            }
        }
        if (game.transport.firstStop >= 0)
            point(game.city.nodes[game.transport.firstStop] * Units, 15, teal);
        auto route = [&](const Route& r, int color)
        {
            if (r.nodes.empty())
                return;
            auto a = game.scene.project(at(game.city.nodes[r.nodes[0]] * Units));
            for (int j : r.nodes)
            {
                auto b = game.scene.project(at(game.city.nodes[j] * Units));
                V2 d = b - a;
                if (d.length() < 1)
                    continue;
                float length = d.length();
                labels.push_back({{(a.X + b.X - length) / 2, (a.Y + b.Y) / 2 - 2 * ui, length, 4 * ui},
                                  rgb(color),
                                  std::atan2(d.Y, d.X) / Rad});
                a = b;
            }
            point(game.city.nodes[r.nodes.front()] * Units, 12, color);
            point(game.city.nodes[r.nodes.back()] * Units, 12, color);
        };
        for (auto& b : game.transport.buses)
        {
            route(b.route, teal);
            for (int stop : b.stops)
                point(game.city.nodes[b.route.nodes[stop]] * Units, 8, gold);
            V2 direction{};
            point(game.city.busPosition(b, direction), 14, gold);
        }
        route(game.transport.preview, 0xc24e35);
        if (!waypointName.empty())
        {
            canvas.pin(game.scene.project(at(waypoint)) * (1 / ui), 36);
        }
    }
    auto& r = game.household.family[game.household.selected];
    if (panel == Panel::None)
    {
        exploration();
        return;
    }
    if ((panel == Panel::Interact || panel == Panel::Lines) && game.actions.menu.itinerary.nodes.size() > 1)
        drawItinerary({*this, w - 875, h * .5f - 182}, game.city, game.actions.menu.itinerary);
    if (panel != Panel::Interact && panel != Panel::Bag && panel != Panel::Settings)
    {
        drawPhone();
        return;
    }
    if (panel == Panel::Interact || panel == Panel::Bag)
    {
        // Keep the counter and player visible. Pair eat/pack choices in one row.
        const auto& actions = game.actions.menu.actions;
        int actionRows = 0;
        for (auto& c : actions)
            actionRows += c.verb != Verb::Eat;
        bool essentials = panel == Panel::Bag && game.household.solo();
        const bool conversation = game.actions.menu.target.kind == Target::Resident ||
                                  game.actions.menu.target.kind == Target::Walker;
        const float spacing = conversation ? std::min(54.f, (h - 244.f) / std::max(1, actionRows)) : 54.f;
        const float height = 220 + spacing * (actionRows + int(essentials));
        const float left = w - 490, top = (h - height) * .5f;
        rect({0, 0, w, h}, ink, 70, 0);
        canvas.sheet({left - 20, top, 470, height});
        auto target = game.actions.menu.target.kind;
        Icon art = panel == Panel::Bag ? Icon::Bag : target == Target::Home ? Icon::Home :
                   target == Target::Table || (game.avatar.inside && game.household.solo()) ? Icon::Meal :
                   target == Target::Resident || target == Target::Walker ? Icon::Contacts :
                   target == Target::Bus || target == Target::Rickshaw ? Icon::Bus : Icon::Market;
        canvas.heading({left, top + 13, 336, 40}, game.actions.menu.target.title, art, 23);
        if (panel == Panel::Bag)
            canvas.bangla(left + 343, top + 19, Icon::Bag);
        button({left + 350, top + 16, 80, 34}, "Close", [this]() { open(Panel::None); });
        label({left, top + 55, 430, 28}, game.actions.menu.detail, 16, teal);
        rect({left, top + 92, 430, 38}, mint);
        if (conversation)
            label({left + 12, top + 92, 405, 38}, game.actions.menu.feedback.empty() ?
                  "Choose what to say" : "“" + game.actions.menu.feedback + "”", 18, teal);
        else
            label({left + 12, top + 92, 405, 38},
              string(game.household.playerName()) + "    /    Tk " + to_string(game.household.budget.available()) +
                  " free    /    Bag " + to_string(game.household.bag.size()) + "/" + to_string(Household::Capacity),
              16);
        float row = top + 144;
        if (essentials)
        {
            canvas.iconButton({left, row, 112, 43}, Icon::Phone, "Phone", [this]() { open(Panel::Phone); });
            canvas.iconButton({left + 120, row, 112, 43}, Icon::Wallet, "Wallet", [this]() { open(Panel::Budget); });
            string address = game.city.places[game.city.home].name + " #" +
                             to_string(game.household.profile.building + 1);
            canvas.iconButton({left + 240, row, 190, 43}, Icon::Keys, "Keys / " + address, [this]() { game.toggleHome(); });
            row += 54;
        }
        for (int j = 0; j < int(actions.size()); ++j)
        {
            const auto& c = actions[j];
            string text = c.label;
            if (c.minutes)
                text += "   " + to_string(c.minutes) + " min";
            bool bill = !actions.empty() && actions.front().verb == Verb::Serve;
            if (c.price && !bill)
                text += "   Tk " + to_string(c.price);
            auto run = [this, j]() { game.actions.choose(j); };
            if (bill)
            {
                button({left, row, 430, 43}, text, run, j == 0);
                row += 54;
                continue;
            }
            if (c.verb == Verb::Eat || c.verb == Verb::Pack)
            {
                int count = game.shops.remainingStock(game.actions.menu.target, c.index);
                // A purchase without a paired Eat action leaves more space for long product names.
                float nameWidth = c.verb == Verb::Pack ? (c.minutes ? 205.f : 258.f) : 186.f;
                canvas.icon(left, row + 4, 33, itemIcon(game.city.catalog[c.index]));
                label({left + 37, row, nameWidth, 24}, c.label, 17);
                label({left + 37, row + 23, nameWidth, 20}, "Tk " + to_string(c.price) + "    /    " +
                      to_string(count) + " left", 14, teal);
                if (!count)
                {
                    label({left + 230, row, 200, 43}, "Sold out", 16, 0x9b4034, true);
                    if (c.verb == Verb::Eat)
                        ++j;
                    row += 54;
                    continue;
                }
            }
            if (c.verb == Verb::Eat)
            {
                bool drink = game.city.catalog[c.index].category == "drink";
                bool meal = game.household.solo() && game.city.catalog[c.index].category == "meal";
                if (meal)
                    button({left + 230, row, 200, 43}, "Order or take away", run, true);
                else
                {
                    button({left + 230, row, 124, 43}, string(drink ? "Drink" : "Eat") + "   " +
                           to_string(c.minutes) + " min", run, true);
                    button({left + 362, row, 68, 43}, "Pack", [this, j]() { game.actions.choose(j + 1); });
                }
                ++j;
            }
            else
            {
                if (c.verb == Verb::Pack)
                {
                    if (c.minutes)
                        button({left + 250, row, 180, 43}, "Take away   " + to_string(c.minutes) + " min", run, true);
                    else
                        button({left + 304, row, 126, 43}, "Buy", run, true);
                    row += 54;
                    continue;
                }
                if (c.verb == Verb::Use)
                    text =
                        (game.city.catalog[game.household.bag[c.index]].category == "drink" ? "Drink   " : "Eat   ") +
                        text;
                if (c.verb == Verb::Wear)
                    text = "Apply colours   /   " + text;
                if (c.verb == Verb::Gift)
                    text = "Give " + text + " to " + names[1 - game.household.selected];
                if (c.verb == Verb::Use || c.verb == Verb::Wear || c.verb == Verb::Gift || c.verb == Verb::InspectItem)
                    canvas.iconButton({left, row, 430, 43}, itemIcon(game.city.catalog[game.household.bag[c.index]]),
                                      text, run);
                else
                    button({left, row, 430, 43}, text, run, j == 0);
            }
            row += spacing;
        }
        if (conversation)
        {
            label({left, row + 5, 430, 30}, "Esc to leave", 15, teal);
            return;
        }
        string stats = "Food " + to_string(int(r.food)) + "    Energy " + to_string(int(r.energy)) +
                       "    Social " + to_string(int(r.social));
        label({left, row + 5, 430, 30}, game.actions.menu.feedback.empty() ? stats : game.actions.menu.feedback, 16, teal);
        return;
    }
    rect({0, 0, w, h}, ink, 117, 0);
    float x = (w - 568) * .5f, y = (h - 612) * .5f;
    canvas.sheet({x - 24, y - 23, 616, 658});
    button({x + 496, y, 72, 37}, "Close", [this]() { open(Panel::None); });
    canvas.heading({x, y, 210, 40}, "Settings", Icon::Settings, 27);
    canvas.bangla(x + 314, y + 6, Icon::Settings);
    button({x, y + 64, 184, 52}, game.household.autonomy ? "Autonomy on" : "Autonomy off",
           [this]() { game.household.autonomy = !game.household.autonomy; });
    button({x + 192, y + 64, 184, 52}, game.music ? "Music on" : "Music off",
           [this]()
           {
               game.music = !game.music;
               game.notices.sound(game.music ? "music" : "", Audio::Score, game.music);
           });
    button({x + 384, y + 64, 184, 52}, game.ambience ? "Ambience on" : "Ambience off",
           [this]() { game.ambience = !game.ambience; });
    auto level = [&](float col, float row, const string& title, int& value)
    {
        label({x + col, y + row, 164, 36}, title + "   " + to_string(value) + "%", 17);
        button({x + col + 178, y + row, 44, 36}, "-", [&value]() { value = std::max(0, value - 10); });
        button({x + col + 232, y + row, 44, 36}, "+", [&value]() { value = std::min(100, value + 10); });
    };
    level(0, 126, "Music", game.levels.music);
    level(292, 126, "Dialogue", game.levels.dialogue);
    level(0, 170, "City", game.levels.city);
    level(292, 170, "Effects", game.levels.effects);
    y += 80;
    const int percent = renderPercent(game.renderScale, game.scene.screen.X, game.scene.screen.Y);
    auto pixels = [percent](float n) { return to_string(int(std::round(n * percent / 100))); };
    label({x, y + 138, 568, 36}, "3D resolution    " + pixels(game.scene.screen.X) + " x " + pixels(game.scene.screen.Y) +
                                     "   (" + to_string(percent) + "%)", 20);
    float left = x;
    for (int choice : RenderScales)
    {
        button({left, y + 184, 88, 48}, choice ? to_string(choice) + "%" : "Auto",
               [this, choice]() { game.renderScale = choice; }, choice == game.renderScale);
        left += 96;
    }
    label({x, y + 238, 568, 34}, "Lower scales improve frame rate. Menus stay at full resolution.", 16);
    button({x, y + 280, 276, 48}, "Full effects", [this]() { game.performanceMode = false; }, !game.performanceMode);
    button({x + 292, y + 280, 276, 48}, "Performance", [this]() { game.performanceMode = true; }, game.performanceMode);
    label({x, y + 332, 568, 32}, "Performance simplifies shadows, reflections and post-processing.", 16);
    canvas.iconButton({x, y + 376, 276, 52}, Icon::Save, "Save household",
           [this]()
           {
               game.notices.news = game.save() ? "Household saved" : "Save failed";
               open(Panel::None);
           });
    canvas.iconButton({x + 292, y + 376, 276, 52}, Icon::Save, "Save and quit",
           [this]()
           {
               game.quit = game.save();
               if (!game.quit)
                   game.notices.news = "Save failed";
           });
    canvas.iconButton({x, y + 454, 276, 55}, Icon::Shirt, "Wardrobe   V", [this]() { open(Panel::Wardrobe); });
    button({x + 292, y + 454, 276, 55}, "Resume", [this]() { open(Panel::None); }, true);
}
} // namespace Dhaka

namespace Dhaka
{
void GameUI::minimap()
{
    constexpr float span = 22, side = 134, scale = side / span;
    const float extra = waypointName.empty() ? 0 : 22;
    Canvas map{*this, 22, game.scene.screen.Y / ui - side - 48 - extra};
    Box frame{-9, -9, side + 18, side + 44 + extra};
    map.rect(frame, paper, 255, 17);
    map.rect({-6, -6, side + 12, side + 38 + extra}, ink, 255, 14);
    map.image({0, 0, side, side}, -2, {.46f + (game.avatar.center.X - span / 2) / 2560,
              .565f - (game.avatar.center.Y + span / 2) / 2560, span / 2560, span / 2560});
    map.rect({0, 0, side, side}, 0x234643, 76, 0);
    // The city atlas is too coarse at walking scale. Clip nearby street segments
    // from the same spatial index used for pavement and crossing queries.
    auto tile = [](float v) { return int(std::floor(v / 16)); };
    vector<int> local;
    for (int i = tile(game.avatar.center.X - span / 2); i <= tile(game.avatar.center.X + span / 2); ++i)
        for (int j = tile(game.avatar.center.Y - span / 2); j <= tile(game.avatar.center.Y + span / 2); ++j)
            if (auto it = game.city.blocks.find({i, j}); it != game.city.blocks.end())
                local.insert(local.end(), it->second.edges.begin(), it->second.edges.end());
    std::sort(local.begin(), local.end());
    local.erase(std::unique(local.begin(), local.end()), local.end());
    constexpr V2 origin{side / 2, side / 2};
    for (int index : local)
    {
        const Street& s = game.city.streets[index / 3];
        V2 a = origin + (s.start - game.avatar.center) * scale, d = (s.end - s.start) * scale;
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
            map.line(a + d * first, a + d * last, s.width * scale, paper);
    }
    map.rect({4, 4, 20, 20}, ink, 225, 10);
    map.label({4, 4, 20, 20}, "N", 13, paper, true);
    if (game.household.solo())
    {
        V2 gate = origin + (game.household.profile.entrance - game.avatar.center) * scale;
        if (gate.X > 9 && gate.Y > 9 && gate.X < side - 9 && gate.Y < side - 9)
        {
            map.rect({gate.X - 9, gate.Y - 9, 18, 18}, ink, 255, 5);
            map.label({gate.X - 9, gate.Y - 9, 18, 18}, "H", 14, gold, true);
        }
    }
    V2 f = forward(game.avatar.yaw);
    map.rect({56, 56, 22, 22}, ink, 255, 11);
    // A chevron keeps the camera heading legible at walking scale.
    for (float sideSign : {-1.f, 1.f})
        map.line(origin + f * 7, origin - f * 5 + f.side() * (sideSign * 5), 3, mint);
    if (!waypointName.empty())
    {
        V2 delta = waypoint - game.avatar.center;
        V2 p = origin + delta * std::min(scale, 54.f / std::max({.001f, std::abs(delta.X), std::abs(delta.Y)}));
        // At a doorway the pin can cover the entire heading arrow. Keep the
        // actual point and shrink to a dot as the two markers converge.
        const float metres = delta.length() / Units;
        if (metres >= 3)
        {
            if ((p - origin).length() > 31)
                map.pin(p, 21);
            else
            {
                map.rect({p.X - 4, p.Y - 4, 8, 8}, ink);
                map.rect({p.X - 3, p.Y - 3, 6, 6}, gold);
            }
        }
        map.label({0, side + 2, side, 23}, waypointName, 15, paper, true);
        map.label({0, side + 24, side, 23}, metres < 3 ? "Here" : to_string(int(metres)) + " m", 16, gold, true);
    }
    else
        map.label({0, side, side, 29}, game.city.areaName(game.avatar.center), 15, paper, true);
    map.hit(frame, [this]() { open(Panel::Search); });
}

// Pick from the people actually drawn this frame. A door, table or bus can
// keep its E action while T and clicks still reach the person beside it.
void GameUI::findSpeakers()
{
    const auto& avatar = game.avatar;
    const auto& room = avatar.room;
    if (!avatar.onFoot() && !room)
        return;
    const auto& scene = game.scene;
    const auto& dinner = game.population.dinner;
    auto& nearest = game.actions.talk;
    for (const auto& d : scene.draws)
    {
        if (!d.character)
            continue;
        auto [role, id] = d.actorKey;
        if (role != Role::Resident && role != Role::Walker && role != Role::Shop &&
            role != Role::Clerk && role != Role::Customer)
            continue;
        if (role == Role::Resident && game.population.people[id].journey.riding())
            continue;
        float distance = (d.Origin.flat() - (room ? room.pos : avatar.center)).length();
        if (distance > (room ? 3.4f : .8f))
            continue;
        V3 head = d.Origin + d.Y * (role == Role::Customer && id == room.patron ? 1.25f : 1.65f);
        V2 p = scene.project(head);
        V2 feet = scene.project(d.Origin);
        if (p.X < 0 || p.X > scene.screen.X || feet.Y < 0 || p.Y > scene.screen.Y)
            continue;
        bool named = role == Role::Resident || (role == Role::Customer &&
            (id == room.patron || (dinner.at(room.site, room.sign) && dinner.guest == id && dinner.seated(game.sim.clock))));
        string title = named ? game.population.people[id].name :
                       role == Role::Clerk ? game.city.keeper(room.site, room.sign) :
                       role == Role::Shop && id % 2 == 0 ? "Shopkeeper" :
                       role == Role::Walker ? "Passerby" : "Customer";
        float score = distance / (room ? 3.4f : .8f) + 2 * std::abs(p.X / scene.screen.X - .5f);
        Prompt person{named ? Target::Resident : Target::Walker, id, -1, d.Origin.flat(), score, title, head, d.actorKey, d.Id - 50};
        if (score < nearest.score)
            nearest = person;
        float height = std::max(40 * ui, feet.Y - p.Y);
        hits.push_back({{p.X - height * .17f, p.Y - .05f * height, height * .34f, height},
                        [this, person]() { game.actions.converse(person); }});
    }
}

void GameUI::exploration()
{
    findSpeakers();
    Canvas c{*this};
    const float w = game.scene.screen.X / ui, h = game.scene.screen.Y / ui;
    const auto& r = game.household.family[game.household.selected];
    const string day = string(days[game.sim.clock / 1440 % 7]) + "  " + timeOf(game.sim.clock);
    c.rect({14, 12, 282, 56}, ink, 245, 25);
    c.rect({18, 16, 48, 48}, Palette::Butter, 255, 24);
    c.image({19, 17, 46, 46}, -3 - game.household.selected);
    c.label({74, 16, 104, 22}, game.household.playerName(), 17, paper);
    c.label({74, 39, 104, 22}, "Tk " + to_string(game.household.budget.funds), 16, gold);
    c.icon(180, 17, 24, Icon::Clock);
    c.label({206, 18, 78, 22}, day, 15, paper, true);
    c.hit({14, 12, 164, 56}, [this]() { open(Panel::Budget); });
    c.hit({178, 12, 118, 56}, [this]() { game.sim.speed = game.sim.speed ? 0 : 1; });
    int i = 0;
    float lowest = 25;
    string alert;
    for (float value : {r.food, r.energy, r.clean, r.social, r.joy})
    {
        float x = 183.f + 20 * i;
        c.rect({x, 47, 16, 6}, 0x466467);
        c.rect({x, 47, .16f * value, 6}, value < 25 ? Palette::Coral : Palette::Lagoon);
        if (value < lowest)
        {
            lowest = value;
            alert = string(needs[i]) + " low";
        }
        ++i;
    }
    if (game.household.budget.overdue)
        alert = "Bills due";
    if (alert.empty() && !game.avatar.inside && !game.avatar.room &&
        (game.sim.weather.rain >= .17f || game.sim.weather.fog >= .29f))
        alert = game.sim.weather.conditions();
    if (game.sim.speed != 1 || !alert.empty())
    {
        string pace = game.sim.speed == 0 ? "Paused" : game.sim.speed == 1 ? "" : game.sim.speed == 2 ? "Fast" : "Very fast";
        c.rect({16, 71, 172, 26}, ink, 222);
        c.label({20, 71, 164, 26}, pace + (pace.empty() || alert.empty() ? "" : "   /   ") + alert, 14, gold, true);
    }
    if (game.avatar.onFoot() || game.avatar.inside || game.avatar.room)
    {
        string condition;
        if (game.avatar.onFoot() && game.city.waterDepth(game.avatar.center, game.sim.weather) >= 5)
            condition = "Wading";
        if (r.clothes.wet > .2f)
            condition += r.clothes.wet > .65f ? "   Soaked" : "   Damp";
        if (r.clothes.mud > .12f)
            condition += "   Muddy shoes";
        if (!condition.empty())
        {
            float y = game.sim.speed != 1 || !alert.empty() ? 102.f : 71.f;
            c.rect({16, y, 220, 26}, ink, 222);
            c.label({20, y, 212, 26}, condition, 14, mint, true);
        }
    }
    if (game.avatar.inside && game.household.blackout())
    {
        c.rect({16, 135, 235, 52}, ink, 235, 12);
        c.label({26, 138, 215, 24}, "Power cut until " + timeOf(game.household.outageStart() + 120), 16, gold);
        c.label({26, 161, 215, 21}, "Tank " + to_string(game.household.water) + " L   /   City services", 14, mint);
        c.hit({16, 135, 235, 52}, [this]() { open(Panel::Services); });
    }
    if (game.household.solo() && game.avatar.onFoot())
    {
        auto here = game.city.nearbyEvent(game.sim, game.avatar.center);
        if (here.place >= 0)
        {
            c.rect({16, 135, 220, 52}, ink, 235, 12);
            c.label({26, 138, 200, 24}, here.event.name, 16, gold);
            c.label({26, 161, 200, 21}, "Until " + timeOf(here.event.end) + "   /   View events", 14, mint);
            c.hit({16, 135, 220, 52}, [this]() { open(Panel::Events); });
        }
    }
    if (!game.avatar.inVehicle())
    {
        c.rect({w - 158, h - 67, 140, 49}, ink, 248, 20);
        c.icon(w - 155, h - 63, 41, Icon::Phone);
        c.label({w - 114, h - 67, 58, 49}, "Phone", 17, paper, true);
        c.rect({w - 52, h - 56, 26, 27}, gold, 255, 9);
        c.label({w - 52, h - 56, 26, 27}, "P", 17, ink, true);
        c.hit({w - 158, h - 67, 140, 49}, [this]() { open(Panel::Phone); });
    }
    if (game.avatar.room)
    {
        c.button({w - 160, 18, 142, 38}, "Exit to street", [this]() { game.actions.exitBuilding(); });
        c.rect({16, h - 54, 245, 36}, ink, 220);
        c.label({24, h - 54, 229, 36}, game.actions.venue().name, 16, paper, true);
    }
    else if (game.avatar.inside)
    {
        const auto& home = game.avatar.home;
        if (game.household.solo() && home.hall())
        {
            string hint = home.riding() ? (home.moving() ? "Lift in motion" : "Lift")
                        : home.pos.Z < 8 ? "Upper floor   /   Stairs and lift"
                        : home.pos.Y == home.ground ? "Ground floor   /   Street gate" : "Stairs";
            c.rect({16, h - 61, 265, 43}, ink, 230, 12);
            c.label({22, h - 61, 253, 43}, hint, 16, paper, true);
        }
        else
        {
            c.button({16, h - 61, 118, 43}, "Activities", [this]() { open(Panel::Activities); });
            c.button({140, h - 61, 106, 43}, "Plans   " + to_string(r.queue.size()), [this]() { open(Panel::Plans); });
            c.button({252, h - 61, 60, 43}, "Fit", [this]() { game.avatar.shoulder = 0; game.avatar.homeZoom = 5.8f; game.avatar.homeYaw = 0; });
        }
    }
    else
    {
        if (game.avatar.zoom < 10)
            minimap();
        else
            c.button({w - 139, 18, 121, 40}, game.avatar.planning ? "Citywide" : "Street", [this]() { game.cityView(); });
        if (game.avatar.inVehicle() || game.transport.besideCar())
        {
            string hint = "F   /   Drive your car";
            if (game.avatar.driving)
                hint = to_string(int(std::abs(game.transport.sedan.driver.velocity) * 3.6f)) + " km/h    /    F to park";
            else if (!game.avatar.hire.nodes.empty())
                hint = to_string(int(game.avatar.hire.length() - game.avatar.travelled)) + " m    /    Esc to get off";
            c.rect({w * .5f - 135, 18, 270, 42}, ink, 230, 10);
            c.label({w * .5f - 135, 18, 270, 42}, hint, 17, mint, true);
        }
        if (game.avatar.planning)
        {
            c.button({w - 280, h - 63, 112, 45}, "Cancel", [this]()
            {
                game.avatar.planning = false;
                game.transport.preview = {};
                game.transport.firstStop = -1;
                game.notices.news.clear();
            });
            if (!game.transport.preview.nodes.empty())
                c.button({w - 476, h - 63, 186, 45}, "Launch   Tk " + to_string(game.transport.launchFee()),
                         [this]() { game.transport.launch(); }, true);
        }
        else if (game.avatar.tracked >= 0 || game.avatar.bus >= 0)
        {
            c.rect({w * .5f - 171, 18, 342, 60}, ink, 230);
            c.label({w * .5f - 158, 20, 204, 28},
                    game.avatar.tracked >= 0 ? game.population.people[game.avatar.tracked].name
                                             : "Line " + to_string(game.avatar.bus + 1),
                    17, paper);
            c.label({w * .5f - 158, 48, 204, 26},
                    game.avatar.tracked >= 0 ? game.population.residentAction(game.avatar.tracked).label
                                             : busStatus(game.transport.buses[game.avatar.bus], game.avatar.riding >= 0),
                    15, mint);
            if (game.avatar.tracked >= 0)
                c.button({w * .5f + 52, 29, 108, 38}, "See day", [this]() {
                    focus = game.avatar.tracked;
                    open(Panel::Day);
                });
            else if (game.avatar.riding >= 0)
                c.button({w * .5f + 52, 29, 108, 38}, "Get off", [this]() { game.actions.leaveBus(); });
            else
                c.button({w * .5f + 52, 29, 108, 38}, "Stop", [this]() { game.avatar.bus = -1; });
        }
    }
    string status = noticeTime > 0 || game.avatar.planning ? game.notices.news : "";
    if (game.avatar.previewing && game.avatar.zoom >= 10 && !game.avatar.planning)
        status = "Double-click to pin and return   /   Scroll to zoom";
    if (game.avatar.room && !game.sim.openNow())
        status = game.sim.service() + "   /   Exit at mat";
    else if (game.avatar.room && game.avatar.room.table && status.empty())
        status = "Use WASD to stand up";
    else if (game.actions.prompt.kind != Target::None && status == "Walk up to the counter")
        status.clear();
    const auto& talk = game.actions.talk;
    const auto kind = game.actions.prompt.kind;
    bool separate = kind != Target::None && kind != Target::Resident && kind != Target::Walker;
    const bool paired = separate && talk.kind != Target::None;
    if (talk.kind != Target::None)
    {
        float x = w * .5f + (paired ? 4 : -144);
        c.rect({x, h - 69, 288, 48}, ink, 242, 14);
        c.rect({x + 8, h - 61, 34, 32}, gold);
        c.label({x + 8, h - 61, 34, 32}, "T", 18, ink, true);
        c.label({x + 53, h - 69, 224, 48}, "Talk to " + talk.title, 17, paper);
        c.hit({x, h - 69, 288, 48}, [this]() { game.actions.converse(game.actions.talk); });
        V2 head = game.scene.project(talk.marker) * (1 / ui);
        if (head.Y > 112 && head.Y < h - 118)
        {
            c.rect({head.X - 16, head.Y - 38, 32, 28}, ink, 235, 12);
            c.label({head.X - 16, head.Y - 38, 32, 28}, "T", 16, gold, true);
            c.hit({head.X - 18, head.Y - 40, 36, 32}, [this]() { game.actions.converse(game.actions.talk); });
        }
    }
    if (separate || (talk.kind == Target::None && kind != Target::None))
    {
        // Pin the same action to the furniture or counter. Keep it clear of
        // the status bars and leave the fixed E prompt available off camera.
        V3 marker = game.actions.prompt.marker;
        if (marker.dot(marker) > 0)
        {
            V2 p = game.scene.project(marker) * (1 / ui);
            if (p.X > 22 && p.X < w - 22 && p.Y > 108 && p.Y < h - 118)
            {
                float y = p.Y - 22 - 2 * std::sin(game.scene.seconds * 3);
                c.line({p.X, y}, {p.X, y + 18}, 5, ink);
                c.rect({p.X - 15, y - 15, 30, 30}, ink, 255, 15);
                c.rect({p.X - 12, y - 12, 24, 24}, gold, 255, 12);
                c.line({p.X - 6, y - 2}, {p.X, y + 4}, 3, ink);
                c.line({p.X + 6, y - 2}, {p.X, y + 4}, 3, ink);
                c.hit({p.X - 20, y - 20, 40, 40}, [this]() { game.actions.interact(); });
            }
        }
        float x = w * .5f - (paired ? 292 : 144);
        c.rect({x, h - 69, 288, 48}, ink, 242, 14);
        c.rect({x + 8, h - 61, 34, 32}, gold);
        c.label({x + 8, h - 61, 34, 32}, "E", 18, ink, true);
        bool door = !game.avatar.room && game.actions.prompt.kind == Target::Store &&
                    game.city.sites[game.actions.prompt.id].model != 19;
        string prefix = door ? (game.sim.openNow() ? "Enter   " : "Closed   ") : "";
        c.label({x + 53, h - 69, 224, 48}, prefix + game.actions.prompt.title, 17, paper);
        c.hit({x, h - 69, 288, 48}, [this]() { game.actions.interact(); });
    }
    if (!status.empty())
    {
        float y = h - (game.avatar.planning || kind != Target::None || talk.kind != Target::None ? 113 : 58);
        c.rect({w * .5f - 260, y, 520, 36}, ink, 235, 18);
        c.label({w * .5f - 249, y, 498, 36}, status, 16, paper, true);
    }
}
} // namespace Dhaka
