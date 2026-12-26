#pragma once
#include "Food.h"
#include "Life.h"
#include "RoomLayout.h"
#include <stdexcept>

// Fixed rooms and close-ups for the packaged G7 review. A zero span leaves
// the normal gameplay camera and HUD intact. Only the last three views
// rearrange dishes to compare silhouettes on the same café table.
namespace Dhaka::InteriorPreview
{
struct View
{
    const char* name;
    int model, sign = 0;
    V3 centre{};
    float yaw = 0, pitch = 0, span = 0;
};
constexpr int Frames = 16;
constexpr View views[] = {
    {"Flat", 0, 0, {0, .82f, .22f}, 0, 39, 4.68f},
    {"Sofa", 0, 0, {-3, .73f, -2.52f}, -22, 23, 1.39f},
    {"Bed", 0, 0, {3.65f, 1.18f, 2.18f}, -12, 23, 1.48f},
    {"Kitchen", 0},
    {"Stove", 0, 0, {-3.37f, 1.23f, 3.3f}, -11, 15, 1.66f},
    {"Tea", 5, 0, {0, 1.03f, .14f}, 0, 26, 3.13f},
    {"Counter", 5},
    {"Crockery", 5, 0, {-2.01f, 1.15f, 1.58f}, -11, 26, .59f},
    {"Sweets", 3, 1, {-1.52f, 1.09f, 1.53f}, 0, 37, .55f},
    {"Restaurant", 10, 0, {0, 1.03f, .1f}, -7, 26, 3.14f},
    {"Dinner", 10},
    {"Bazaar", 7},
    {"Groceries", 7, 0, {2.08f, 1.21f, 1.58f}, -16, 23, .61f},
    {"Textiles", 4}, {"Flowers", 6}, {"Jewellery", 3}, {"Salon", 4, 1},
    {"Bank", 8}, {"Travel", 2}, {"Mill", 14}, {"Lobby", 11},
    {"Mains", 5}, {"Snacks", 5}, {"Breakfast", 5}
};

inline void enter(Game& game, const View& view)
{
    std::string_view name = view.name;
    if (name == "Flat")
    {
        game.household.profile.apartment = 2;
        game.menus.setup.finish(game);
        game.menus.open(Panel::None);
    }
    game.resetView();
    game.sim.speed = 0;
    game.sim.clock = name == "Bed" || name == "Dinner" ? 1140 : 555;
    auto& a = game.avatar;
    game.notices.news.clear();
    game.scene.animations.clear();
    a.shoulder = 0;
    if (!view.model)
    {
        a.inside = true;
        game.household.palette = name == "Bed" ? 2 : name == "Sofa" ? 1 : 0;
        if (name == "Kitchen")
        {
            a.home.pos = {-2.38f, 0, 2.26f};
            a.home.facing = 154;
            a.homeZoom = 1.73f;
            a.homeYaw = -20;
        }
        if (name == "Stove")
            game.household.family[game.household.selected].queue = {game.household.make(Cook)};
        return;
    }
    game.household.family[game.household.selected].queue.clear();
    auto it = std::find_if(game.city.sites.begin(), game.city.sites.end(),
                           [&](const Site& s) { return s.model == view.model; });
    if (it == game.city.sites.end())
        throw std::runtime_error("Missing interior preview site");
    a.room = {int(it - game.city.sites.begin()), view.sign};
    a.heading = 0;
    if (name == "Counter")
    {
        a.room.pos = {-.62f, -.64f};
        a.shoulder = 1;
        a.indoorSide = 1;
    }
    if (name == "Bazaar")
        a.room.pos = {1.89f, 1.58f};
    if (name == "Dinner")
    {
        a.room.pos = {-1.89f, 1.58f};
        a.room.table = -1;
        for (int k : game.actions.venue().stock)
            if (game.city.catalog[k].id == "kacchi")
                a.room.serving = k;
        int guest = game.population.customer(a.room.site, a.room.sign);
        game.population.dinner = {std::max(0, guest), a.room.site, a.room.sign, 1130, 1130, 1145, a.room.serving};
    }
    else
        game.population.dinner = {};
}

inline void compose(Game& game, const View& view)
{
    using namespace RoomLayout;
    auto& scene = game.scene;
    if (view.span)
    {
        game.menus.labels.clear();
        scene.view(view.centre, view.yaw, view.pitch, view.span, false);
    }
    std::string_view name = view.name;
    if (name != "Mains" && name != "Snacks" && name != "Breakfast")
        return;
    game.menus.labels.clear();
    // Bring the display into the light from the middle of the room.
    constexpr float x = islandX - .9f;
    std::erase_if(scene.draws, [](const Draw& d) { return d.Origin.X > 2 && d.Origin.Y == tableTop; });
    for (auto& d : scene.draws)
        if (d.Origin.X == islandX && (d.Id == TeaTable || d.Id == Chair))
            d.Origin.X = x;
    constexpr int breakfast[] = {Food::DalRice, Food::Payesh, Food::MilkToast, Food::Lassi, Food::Borhani, Cup};
    for (int i = 0; i < 6; ++i)
    {
        int id = name == "Breakfast" ? breakfast[i] : (name == "Mains" ? Food::EggRice : Food::Omelette) + i;
        scene.draw(id, {x + (i % 3 - 1) * .39f, tableTop, islandZ + (i < 3 ? .2f : -.2f)},
                   id == Cup ? 83 : 0, id == Cup ? Food::cupScale : V3{1, 1, 1});
    }
    scene.view({x, .88f, islandZ}, 0, 56, .463f, false);
}
} // namespace Dhaka::InteriorPreview
