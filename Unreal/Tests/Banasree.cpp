#include "Banasree.h"
#include "Pavement.h"
#include "RoomLayout.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

static void checkLot(const City& city, const Site& lot)
{
    // A gap along any separating axis keeps the rotated collision boxes apart.
    auto f = forward(lot.yaw);
    for (const Site& other : city.sites)
    {
        if (&other == &lot || (other.point - lot.point).length() > 6)
            continue;
        streetFootprints(city, other, [&](V2 p, V2 a, float w, float d)
        {
            for (auto axis : {f, f.side(), a, a.side()})
            {
                float building = .5f * (std::abs(axis.dot(f)) * lot.d + std::abs(axis.dot(f.side())) * lot.w);
                float obstacle = std::abs(axis.dot(a)) * d + std::abs(axis.dot(a.side())) * w;
                if (std::abs(axis.dot(p - lot.point)) > building + obstacle)
                    return;
            }
            assert(false && "Road 5 restaurant overlaps a street obstacle");
        });
    }
}

static void replay(const string& data, const string& save, const string& condition)
{
    Game game;
    game.start(data);
    StreetReplay run;
    run.begin(game, condition);
    const auto& c = game.city;
    // Both legs must still follow Road 5 if the offline map is updated.
    for (int m = -65; m <= 135; ++m)
        assert(isAsphalt(c.streetHeight(Banasree::street(m, -2))));
    for (auto p : {Banasree::West, Banasree::East})
    {
        bool found = false;
        for (size_t i = 0; i < c.edges.size(); i += 3)
        {
            V2 start = c.nodes[c.edges[i]], end = c.nodes[c.edges[i + 1]];
            if ((end - p).length() < .01f) std::swap(start, end);
            if ((start - p).length() < .01f && (end - Banasree::Junction).length() < .01f)
                found = c.roads.at(unsigned(c.edges[i + 2]) >> 8) == "Road 5";
        }
        assert(found);
    }
    assert(c.streetHeight(c.shopDoor(run.restaurant, 0)) == PavingHeight);
    checkLot(c, c.sites[run.restaurant]);
    assert(c.shopAt(run.restaurant, 0).kind == "hotel");
    assert(run.restaurant != c.guideDoor({c.home, false}).id);
    auto& tea = c.guideDoor({c.home, true});
    const int item = c.suppliers[c.home].drink;
    const int cash = game.household.budget.funds;
    const int stock = game.shops.remainingStock(tea, item);
    int shots = 0;
    Request input{1440, 900};
    while (!game.quit)
    {
        run.input(game, input);
        game.tick(input);
        run.camera(game);
        if (run.shot)
        {
            ++shots;
            assert(std::isfinite(game.scene.camera.Position.Y));
            if (string(run.shot) == "handoff" && condition == "day")
            {
                assert(std::any_of(game.scene.draws.begin(), game.scene.draws.end(), [&](const Draw& d)
                { return d.Id == RoomLayout::Cup && d.actorKey == ActorKey{Role::Shop, tea.id * 2}; }));
                float hands[2]{};
                for (int side : {0, 1})
                {
                    ActorKey key{Role::Shop, tea.id * 2 + side};
                    const auto& motion = game.scene.animations.at(key);
                    assert(motion.reach > .99f);
                    for (const auto& draw : game.scene.draws)
                        if (draw.character && draw.actorKey == key)
                            hands[side] = draw.Origin.Y + draw.Y.Y * motion.hand.Y;
                    assert(hands[side] > PavingHeight);
                }
                assert(std::abs(hands[0] - hands[1]) < .001f);
            }
            if (string(run.shot) == "driver")
            {
                assert(game.avatar.driving && !game.transport.traffic.empty());
                assert((game.sim.weather.rain > .7f) == (condition == "rain"));
            }
        }
    }
    assert(shots == 9 && game.avatar.inside && run.paid == c.catalog[item].price);
    auto parked = game.transport.sedan.pos;
    assert((parked - Banasree::street(135, -2)).length() < Units);
    game.saves.saveFile = save;
    assert(game.save());
    game.transport.sedan.pos = {};
    game.household.budget.funds = 0;
    game.shops.sold.clear();
    assert(game.restore());
    assert((game.transport.sedan.pos - parked).length() < .001f);
    assert(game.household.budget.funds == cash - run.paid && game.shops.remainingStock(tea, item) == stock - 1);
    std::cout << "Road 5 " << condition << " passed, " << run.frame << " frames, tea Tk " << run.paid
              << ", parked sedan and purchase restored" << std::endl;
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    for (const char* condition : {"day", "sunset", "night", "rain"})
        replay(argv[1], argv[2], condition);
}
