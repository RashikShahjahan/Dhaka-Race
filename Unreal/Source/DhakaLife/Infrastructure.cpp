#include "Simulation.h"

namespace Dhaka
{
void City::mapSuppliers()
{
    suppliers.resize(places.size());
    // District boundaries do not always contain both kinds of shop. Draw
    // from the nearest unassigned frontages so no counter gets two vans.
    auto assign = [&](bool kitchen)
    {
        int item = -1;
        vector<Prompt> choices;
        for (int i = 0; i < int(sites.size()); ++i)
        {
            int model = sites[i].model;
            if (model < 1 || model > 16)
                continue;
            for (int j = 0; j < int(stores[model].size()); ++j)
            {
                const auto& shop = shopAt(i, j);
                if (kitchen ? (shop.kind != "hotel" && shop.kind != "tea") : shop.kind != "tea")
                    continue;
                if (!kitchen && std::any_of(shop.stock.begin(), shop.stock.end(),
                                           [&](int k) { return catalog[k].category == "meal"; }))
                    continue;
                for (int k : shop.stock)
                    if (catalog[k].id == (kitchen ? "egg-rice" : "milk-tea"))
                    {
                        item = k;
                        choices.push_back({Target::Store, i, j, shopDoor(i, j), 0, shop.name});
                    }
            }
        }
        // The delivery route pairs tea with lunch. A player looking for
        // morning tea wants a counter by the district pin instead. Reserve
        // unique signs without changing the order of any supplier choices.
        if (!kitchen)
        {
            guideTea.assign(places.size(), {});
            vector<bool> taken(choices.size());
            for (size_t i = 0; i < places.size(); ++i)
            {
                if (places[i].kind != "district")
                    continue;
                size_t nearest = choices.size();
                float best = 1e30f;
                for (size_t j = 0; j < choices.size(); ++j)
                {
                    V2 delta = choices[j].point - places[i].spawn;
                    if (!taken[j] && delta.dot(delta) < best)
                    {
                        nearest = j;
                        best = delta.dot(delta);
                    }
                }
                if (nearest < choices.size())
                {
                    guideTea[i] = choices[nearest];
                    taken[nearest] = true;
                }
            }
        }
        for (size_t i = 0; i < places.size() && !choices.empty(); ++i)
        {
            if (places[i].kind != "district")
                continue;
            auto& route = suppliers[i];
            V2 origin = kitchen ? places[i].spawn : route.kitchen.point;
            float best = 1e30f;
            size_t id = 0;
            for (size_t j = 0; j < choices.size(); ++j)
            {
                // Spectators buy at the ground even if the lunch pair
                // is on the other side of the district.
                if (!kitchen)
                {
                    float distance = (places[i].spawn - choices[j].point).length();
                    if (distance < route.clubTea.score && distance < 320 * Units)
                    {
                        route.clubTea = choices[j];
                        route.clubTea.score = distance;
                    }
                }
                V2 delta = choices[j].point - origin;
                if (delta.dot(delta) < best)
                {
                    best = delta.dot(delta);
                    id = j;
                }
            }
            (kitchen ? route.kitchen : route.tea) = std::move(choices[id]);
            (kitchen ? route.meal : route.drink) = item;
            if (id + 1 != choices.size())
                choices[id] = std::move(choices.back());
            choices.pop_back();
        }
    };
    assign(true);
    assign(false);
    localStops.clear();
    for (int d = 0; d < int(suppliers.size()); ++d)
        for (LocalStop stop : {LocalStop{d, true}, LocalStop{d, false}})
        {
            int site = guideDoor(stop).id;
            if (site >= 0)
                localStops[site].push_back({stop});
        }
    // A district's delivery van uses the nearest flood-prone approach to
    // its kitchen. Prefer low links over raised roads within a block.
    Weather full;
    full.wetness = full.puddles = 1;
    vector<float> best(places.size(), 1e30f);
    for (int i = 0; i < int(streets.size()); ++i)
    {
        int d = districtByStreet[i];
        if (d < 0 || suppliers[d].meal < 0)
            continue;
        const auto& road = streets[i];
        if (road.divided || road.length < 5 * Units)
            continue;
        V2 lane = road.deliveryLane();
        float score = (lane - suppliers[d].kitchen.point).length() + (road.flooded(full) ? 0 : 300 * Units);
        if (score < best[d])
        {
            suppliers[d].street = i;
            best[d] = score;
        }
    }
}

void Shops::planSupply(const SimulationClock& sim)
{
    supply.assign(sim.culture ? city.suppliers.size() : 0, {});
    if (supply.empty())
        return;
    // The weather history is reproducible. Rebuild the same retry times
    // after loading without replaying a single sale or replenishment.
    int midnight = sim.clock / 1440 * 1440;
    for (int t = SupplyRoute::Noon; t < SupplyRoute::Detour; t += 30)
    {
        auto weather = weatherAt(midnight + t);
        bool waiting = false;
        for (size_t i = 0; i < supply.size(); ++i)
        {
            int road = city.suppliers[i].street;
            if (supply[i].arrival == t && road >= 0 && city.streets[road].flooded(weather))
            {
                supply[i].arrival += 30;
                waiting = true;
            }
        }
        if (!waiting)
            break;
    }
}

int Household::outageStart() const
{
    if (!solo())
        return -1;
    // A flooded approach isolates the local feeder for two hours.
    // Otherwise rotate maintenance between three groups of districts.
    if (size_t(profile.district) < supply.size() && supply[profile.district].arrival > SupplyRoute::Noon)
        return SupplyRoute::Noon;
    return (sim.clock / 1440 + profile.district) % 3 == 0 ? 1080 : -1;
}

bool Household::blackout() const
{
    int start = outageStart(), t = sim.clock % 1440;
    return start >= 0 && t >= start && t < start + 120;
}

void Household::utilityMinute()
{
    int t = sim.clock % 1440, start = outageStart();
    if (start >= 0 && t == start)
        notices.news = "Power cut   /   Check Calendar · City services";
    if (start >= 0 && t == start + 120)
        notices.news = "Power restored   /   Lift and pump running";
    // Other flats draw from the tank even while the player is away.
    if (t % 15 == 0)
        water = std::max(0, water - 15);
    if (pumpOn())
        water = std::min(Tank, water + 10);
}

bool Population::buyAt(int id, const Prompt& shop, int item)
{
    auto& life = people[id].life;
    int price = city.catalog[item].price;
    if (life.orderDay == sim.clock / 1440 || life.wallet < price || life.inventory.size() >= ResidentLife::Capacity ||
        (sim.culture && !shops.remainingStock(shop, item)))
        return false;
    if (sim.culture)
        ++shops.sold[{shop.id, shop.sign, item}];
    life.wallet -= price;
    life.inventory.push_back(item);
    life.orderDay = sim.clock / 1440;
    life.feel(item == life.favourite ? 5 : 2, -2);
    return true;
}

void Population::supplyMinute()
{
    int now = sim.clock % 1440;
    bool lunch = now >= 670 && now <= 750 && now % 10 == 0;
    bool delivery = now >= SupplyRoute::Noon && now <= SupplyRoute::Detour && now % 30 == 0;
    auto event = sim.today().festival;
    bool spectators = event.cricket && event.live(now) && now % 30 == 0;
    if (!lunch && !delivery && !spectators)
        return;
    int club = spectators ? city.gathering(event, {}).place : -1;
    for (int i = 0; i < int(shops.supply.size()); ++i)
    {
        const auto& route = city.suppliers[i];
        auto& day = shops.supply[i];
        if (route.meal < 0)
            continue;
        if (now == day.arrival)
        {
            // The counter unloads the van instead of taking a lunch order.
            shops.sold.erase({route.kitchen.id, route.kitchen.sign, route.meal});
            if (club != i)
                continue;
        }
        if ((!lunch && club != i) || !sim.openNow())
            continue;
        bool shortage = !shops.remainingStock(route.kitchen, route.meal);
        bool tea = shortage || club == i;
        const auto& counter = club == i ? route.clubTea : tea ? route.tea : route.kitchen;
        if (counter.id < 0 || (tea && route.drink < 0))
            continue;
        const auto& ids = city.districts[i].profiles;
        auto seed = weatherSeed(sim.clock + i);
        for (size_t j = 0; j < ids.size(); ++j)
        {
            int id = ids[(seed + j) % ids.size()];
            const auto& p = people[id];
            // Workers can order takeaway on their lunch break. Skip
            // classes, sleep and journeys with a fare still to pay.
            bool travelling = p.journey.leg != JourneyStage::None && p.journey.leg != JourneyStage::AtVenue;
            if (reserved(id) || p.age < 16 || travelling || p.previous.contains(now) ||
                (p.first.contains(now) && (!lunch || p.first.purpose != Working ||
                 now < p.first.start + p.first.travel || now >= p.first.end() - p.first.travel)) ||
                now < p.wake || now >= p.bed)
                continue;
            if (!buyAt(id, counter, tea ? route.drink : route.meal))
                continue;
            if (lunch && shortage)
            {
                ++day.diverted;
                day.lastBuyer = id;
            }
            break;
        }
    }
}
} // namespace Dhaka
