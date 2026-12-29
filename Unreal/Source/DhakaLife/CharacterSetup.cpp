#include "HudCanvas.h"

namespace Dhaka
{
void CharacterSetup::begin(Game& game)
{
    const auto& city = game.city;
    auto& profile = game.household.profile;
    homes.resize(city.places.size());
    for (int i = 0; i < int(city.places.size()); ++i)
        if (city.places[i].kind == "district")
            districts.push_back(i);

    // The baked sites have no district IDs. Assign residential upper floors to
    // the closest district centre, keeping three nearby buildings per district.
    for (int i = 0; i < int(city.sites.size()); ++i)
    {
        const auto& site = city.sites[i];
        if ((site.model > 7 && (site.model < 11 || site.model > 13)) || city.buildings[i].floors < 2 ||
            city.buildings[i].course == BuildingPlan::Construction)
            continue;
        int nearest = -1;
        float best = 1e30f;
        for (int district : districts)
        {
            V2 delta = site.point - city.places[district].point * Units;
            if (delta.dot(delta) < best)
            {
                best = delta.dot(delta);
                nearest = district;
            }
        }
        if (nearest < 0)
            continue;
        auto& choices = homes[nearest];
        auto before = std::find_if(choices.begin(), choices.end(), [&](int other)
        {
            V2 delta = city.sites[other].point - city.places[nearest].point * Units;
            return best < delta.dot(delta);
        });
        choices.insert(before, i);
        if (choices.size() > 3)
            choices.pop_back();
    }
    std::erase_if(districts, [&](int i) { return homes[i].empty(); });
    if (districts.empty())
        return;
    std::sort(districts.begin(), districts.end(), [&](int a, int b) { return city.places[a].name < city.places[b].name; });
    profile.district = districts.front();
    for (int i : districts)
        if (city.places[i].name == "Banasree")
            profile.district = i;
    game.household.selected = 1;
    game.menus.open(Panel::Wardrobe);
    step = Identity;
}

void CharacterSetup::type(Game& game, int key)
{
    if (step != Identity || field < 0)
        return;
    auto& p = game.household.profile;
    string* fields[] = {&p.name, &age, &p.country, &p.occupation, &money};
    auto& value = *fields[field];
    bool numeric = field == 1 || field == 4;
    if (key != 8 && (numeric ? key < '0' || key > '9' : key < 32 || key > 126))
        return;
    if (replace)
        value.clear();
    replace = false;
    if (key == 8)
    {
        if (!value.empty())
            value.pop_back();
    }
    else if (value.size() < (field == 1 ? 2u : numeric ? 9u : 30u))
        value += char(key);
}

void CharacterSetup::finish(Game& game)
{
    auto& h = game.household;
    auto& p = h.profile;
    if (game.standalone())
    {
        game.sim.culture = true;
        game.population.planDay();
        game.city.home = p.district;
    }
    const auto& site = game.city.sites[homes[p.district][p.building]];
    p.entrance = game.transport.nearestSidewalk(site.point);
    p.age = std::stoi(age);
    h.budget.funds = std::stoi(money);
    h.autonomy = false;
    h.rent = Economy::rent(p.apartment);
    constexpr int furniture[] = {0, 3, 27};
    h.upgrades = furniture[p.apartment];
    game.explore(p.district);
    game.player.initTransport(p.entrance);
    game.avatar.center = p.entrance;
    game.avatar.inside = true;
    game.notices.news = "Welcome to " + game.city.places[p.district].name + "   /   WASD to walk   /   E at the front door";
    *this = {};
}

void CharacterSetup::draw(Game& game)
{
    using namespace Ui;
    auto& ui = game.menus;
    auto& h = game.household;
    auto& p = h.profile;
    float width = game.scene.screen.X / ui.ui, top = (game.scene.screen.Y / ui.ui - 610) / 2;
    Canvas c{ui, width - 490, top};
    c.sheet({0, 0, 450, 610});
    c.rect({30, 503, 390, 5}, 0xe9d9b9);
    c.rect({30, 503, step == Identity ? 130.f : 390.f, 5}, Palette::Jade);
    if (step == Identity)
    {
        c.heading({26, 20, 330, 44}, "Create your character", Icon::Flower, 27);
        c.label({360, 23, 60, 38}, "1 / 3", 17, teal, true);
        c.label({30, 68, 390, 26}, "Select a field and type to replace its value.", 16, teal);
        const char* labels[] = {"Name", "Age (18–99)", "Residence", "Occupation", "Starting Tk"};
        const string* values[] = {&p.name, &age, &p.country, &p.occupation, &money};
        for (int i = 0; i < 5; ++i)
        {
            float y = 110.f + 61 * i;
            c.label({30, y, 128, 46}, labels[i], 17);
            Box input{165, y, 255, 46};
            c.rect(input, field == i ? teal : 0xe6d6b7);
            c.rect({167, y + 2, 251, 42}, field == i ? mint : 0xfffdf6, 255, 10);
            c.label({179, y, 227, 46}, *values[i] + (field == i && !replace ? "|" : ""), 18);
            c.hit(input, [this, i]() { field = i; replace = true; });
        }
        c.label({30, 415, 126, 45}, "Gender", 17);
        for (int i : {0, 1})
            c.button({165 + i * 132.f, 415, 123, 45}, i ? "Man" : "Woman",
                     [&h, i]() { h.selected = i; }, h.selected == i);
        bool valid = !age.empty() && std::stoi(age) >= 18 && !money.empty();
        for (auto value : values)
            valid &= value->find_first_not_of(' ') != string::npos;
        if (valid)
            c.iconButton({30, 530, 390, 50}, Icon::Shirt, "Choose appearance", [this]() { step = Appearance; field = -1; }, true);
        else
            c.label({30, 530, 390, 50}, "Complete all fields and check your age.", 17, teal, true);
        return;
    }

    Canvas map{ui, (width - 490 - 580) / 2, top + 15};
    map.sheet({-12, -12, 604, 604});
    map.image({0, 0, 580, 580}, -1);
    auto select = [&p](int id) { p.district = id; p.building = 0; };
    const auto& places = game.city.places;
    auto position = [&places](int id) { return (places[id].point + V2{14720, 13920}) * (580.f / 32000); };
    for (int id : districts)
    {
        V2 v = position(id);
        map.rect({v.X - 4, v.Y - 4, 8, 8}, teal, 245, 4);
    }
    V2 pin = position(p.district);
    map.rect({12, 12, 183, 38}, paper);
    map.label({24, 12, 68, 38}, "Dhaka", 20);
    map.bangla(196, 17, Icon::Pin);
    map.pin(pin, 42);
    map.hit({0, 0, 580, 580}, [this, &game, map, position, select]()
    {
        V2 point = game.press * (1 / game.menus.ui) - V2{map.x, map.y};
        select(*std::min_element(districts.begin(), districts.end(), [&](int a, int b)
        { return (position(a) - point).length() < (position(b) - point).length(); }));
    });
    c.heading({26, 20, 330, 44}, "Choose your home", Icon::Home, 27);
    c.label({360, 23, 60, 38}, "3 / 3", 17, teal, true);
    c.label({30, 76, 390, 30}, "Pick a point on the map or browse by name.", 16, teal);
    int index = int(std::find(districts.begin(), districts.end(), p.district) - districts.begin());
    int count = int(districts.size());
    c.button({30, 125, 65, 46}, "Prev", [this, index, count, select]() { select(districts[(index + count - 1) % count]); });
    c.label({100, 125, 250, 46}, places[p.district].name, 22, ink, true);
    c.button({355, 125, 65, 46}, "Next", [this, index, count, select]() { select(districts[(index + 1) % count]); });
    c.label({30, 195, 390, 32}, "Residential building", 18);
    auto& choices = homes[p.district];
    for (int i = 0; i < int(choices.size()); ++i)
        c.button({30 + 133.f * i, 235, 124, 46}, "#" + to_string(i + 1) + " / " +
                 to_string(game.city.buildings[choices[i]].floors) + " floors",
                 [&p, i]() { p.building = i; }, p.building == i);
    constexpr const char* backup[] = {"No generator   /   Use stairs during outages",
                                      "Generator   /   Water pump only", "Generator   /   Water pump and lift"};
    c.label({30, 282, 390, 26}, backup[p.building], 15, teal);
    c.label({30, 310, 390, 32}, "Apartment", 18);
    for (int i = 0; i < 3; ++i)
        c.button({30 + 133.f * i, 350, 124, 46}, PlayerProfile::styles[i],
                 [&p, i]() { p.apartment = i; }, p.apartment == i);
    const char* details[] = {"Basic furnishings", "Adds a pressure cooker and bedside rug",
                             "Also includes indoor palms and a second monitor"};
    c.label({30, 405, 390, 32}, details[p.apartment], 16, teal);
    c.label({30, 441, 390, 32}, "Rent incl. utilities   Tk " + to_string(Economy::rent(p.apartment)) +
            " per day   /   Due at midnight", 16);
    c.label({30, 472, 390, 28}, "Starting cash   Tk " + money + "   /   Pantry   Tk " +
            to_string(Economy::Pantry) + " daily", 16, teal);
    c.button({30, 530, 110, 50}, "Back", [this]() { step = Appearance; });
    c.iconButton({150, 530, 270, 50}, Icon::Keys, "Rent and move in", [this, &game]() { finish(game); }, true);
}
} // namespace Dhaka
