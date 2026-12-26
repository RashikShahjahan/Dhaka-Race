#include "Food.h"
#include "Life.h"
#include "RoomLayout.h"

namespace Dhaka::Food
{
using namespace RoomLayout;

int model(std::string_view product)
{
    // Match saved item keys, independent of the order of the editable catalogue.
    static constexpr std::string_view keys[] = {
        "egg-rice", "morog-polao", "chuijhal", "kacchi", "tehari", "rezala-polao",
        "egg", "paratha", "singara", "firni", "naru", "bakarkhani", "payesh", "milk-toast",
        "lassi", "borhani", "rice", "milk", "biscuits", "dal-rice"};
    static_assert(std::size(keys) == Last - First + 1);
    if (product == "milk-tea")
        return Cup;
    for (int i = 0; i < int(std::size(keys)); ++i)
        if (product == keys[i])
            return First + i;
    return 0;
}

void atHome(Scene& scene)
{
    const auto& home = scene.household;
    int dish = 0;
    bool dinner = false;
    for (int i : {0, 1})
    {
        const auto* plan = home.family[i].current();
        if (!plan || home.waiting(i) || (home.solo() && home.selected != i))
            continue;
        dinner |= plan->kind == Meal;
        if (plan->kind == Cook)
        {
            constexpr int recipes[] = {MorogPolao, Payesh, MilkToast};
            static_assert(std::size(recipes) == std::size(Household::recipes));
            dish = size_t(plan->target) < std::size(recipes) ? recipes[plan->target] : DalRice;
        }
        if (plan->kind == Tea)
            dish = model(scene.city.catalog.at(plan->target).id);
    }
    // The prep surface is beside the stove, outside the cook's reach animation.
    if (dish)
        scene.draw(dish, {-2.23f, .94f, 3.31f}, -12, dish == Cup ? cupScale : V3{1, 1, 1});
    else
    {
        bool rice = false, milk = false;
        for (int k : home.pantry)
        {
            const auto& id = scene.city.catalog[k].id;
            rice |= id == "rice";
            milk |= id == "milk";
        }
        if (rice)
            scene.draw(RiceSack, {-2.37f, .94f, 3.32f}, 11);
        if (milk)
            scene.draw(MilkCarton, {-2.10f, .94f, 3.38f}, -15);
    }
    for (int side : {-1, 1})
    {
        const float x = -.56f + .48f * side;
        if (dinner)
            scene.draw(EggRice, {x, .81f, .42f}, -90 * side);
        if (!home.solo() || side < 0)
            scene.draw(Cup, {x, .81f, .42f + .32f * side}, 80 * side, cupScale);
    }
    scene.draw(Teapot, {-.56f, .81f, .42f}, 33, {1.65f, 1.65f, 1.65f});
}

static bool stocked(const Scene& scene, int k)
{
    const auto& room = scene.avatar.room;
    return scene.sim.openNow() &&
           scene.actions.game.shops.remainingStock({Target::Store, room.site, room.sign, {}, 0, {}}, k);
}

int groceries(Scene& scene, const Store& shop)
{
    int column = 0, first = 0;
    for (int k : shop.stock)
    {
        int id = model(scene.city.catalog[k].id);
        if (id < RiceSack || id > BiscuitTin || !stocked(scene, k))
            continue;
        scene.draw(id, {1.79f + .27f * column, counterTop, 1.52f}, 12 * (1 - column), {1.2f, 1.2f, 1.2f});
        if (!column)
            first = id;
        ++column;
    }
    return first;
}

void atCafe(Scene& scene, const Store& shop)
{
    const auto& room = scene.avatar.room;
    const auto& plan = scene.population.dinner;
    // Offer the shop's actual dishes. Keep the centre clear for the clerk.
    int samples[3]{}, count = 0;
    for (int k : shop.stock)
    {
        int id = model(scene.city.catalog[k].id);
        if (id >= EggRice && id <= Bakarkhani && stocked(scene, k))
            samples[count++] = id;
        if (count == 3)
            break;
    }
    for (int i = 0; i < count; ++i)
        scene.draw(samples[i], {-1.81f + i * .46f, counterTop, 1.53f}, 9 * (i - 1));
    scene.draw(Jug, {-2.96f, counterTop, 1.57f}, 18, {1.25f, 1.25f, 1.25f});
    scene.draw(Teapot, {-2.39f, counterTop, 1.62f}, 105, {2, 2, 2});

    bool meeting = plan.at(room.site, room.sign);
    int guest = meeting && plan.seated(scene.sim.clock) ? plan.meal : -1;
    for (int table : {-1, 1})
        for (int side : {-1, 1})
        {
            float x = table * islandX;
            scene.draw(Chair, {x, 0, islandZ + side * seatOffset}, side > 0 ? 0 : 180, {1, 1.12f, 1});
            int item = side < 0 && table == room.table ? room.serving : side > 0 && table < 0 ? guest : -1;
            int dish = item >= 0 ? model(scene.city.catalog.at(item).id) : 0;
            if (!meeting && side > 0 && table < 0 && count)
                dish = samples[scene.city.sites[room.site].shopSeed() % count];
            float z = islandZ + side * .34f;
            if (dish >= EggRice && dish <= Bakarkhani)
                scene.draw(dish, {x, tableTop, z}, side < 0 ? 0 : 180);
            int drink = dish == Lassi ? Lassi : dish == Tehari || dish == RezalaPolao ? Borhani : Cup;
            scene.draw(drink, {x - side * .37f, tableTop, z}, -side * 72, drink == Cup ? cupScale : V3{1, 1, 1});
        }
}
} // namespace Dhaka::Food
