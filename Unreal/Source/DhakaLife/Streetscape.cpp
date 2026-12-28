#include "Banasree.h"
#include "Palette.h"
#include "Pavement.h"
#include "Serving.h"

namespace Dhaka
{
namespace
{
Streetscape character(const string& profile)
{
    if (profile == "old")
        return Streetscape::Old;
    if (profile == "gulshan")
        return Streetscape::Gulshan;
    if (profile == "mirpur")
        return Streetscape::Mirpur;
    if (profile == "dhanmondi")
        return Streetscape::Dhanmondi;
    return Streetscape::Mixed;
}

// Stay on the outside of the walking line and leave room for customers
// in front of a shop. Also test adjoining blocks at tile boundaries.
bool clearVerge(const City& city, const Site& prop, int bx, int by)
{
    V2 f = forward(prop.yaw);
    for (float x : {-.5f, 0.f, .5f})
        for (float z : {-.5f, .5f})
            if (city.streetHeight(prop.point + f.side() * (x * prop.w) + f * (z * prop.d)) != PavingHeight)
                return false;
    float radius = .5f * std::hypot(prop.w, prop.d);
    for (int a = bx - 1; a <= bx + 1; ++a)
        for (int b = by - 1; b <= by + 1; ++b)
        {
            auto block = city.blocks.find({a, b});
            if (block == city.blocks.end())
                continue;
            for (const auto& post : block->second.signals)
                if ((post.point - prop.point).length() < radius + .1f)
                    return false;
            for (int j : block->second.sites)
            {
                const Site& s = city.sites[j];
                auto delta = prop.point - s.point;
                if (delta.dot(delta) > 36)
                    continue;
                V2 axis = forward(s.yaw);
                float x = std::abs(delta.dot(axis.side())), z = delta.dot(axis);
                if (s.model == 17 || s.model == 18 || s.model == 20)
                {
                    if (delta.length() < radius + .14f)
                        return false;
                }
                else if (s.model == 22)
                {
                    if (x < radius + .08f && std::abs(std::abs(z) - .5f * s.d) < radius + .08f)
                        return false;
                }
                else if (x < .5f * s.w + radius && z < .5f * s.d + radius &&
                         z > -.5f * s.d - radius - (s.model <= 16 || s.model == 19 ? .31f : .05f))
                    return false;
            }
        }
    for (auto& p : city.places)
        if ((p.spawn - prop.point).length() < radius + .15f)
            return false;
    return true;
}
// Fit once, after all the street props have been placed. Slide the entire
// exchange along the bay so both hands continue to meet at the same point.
void fitCounter(const City& city, int site, Storefront& stop)
{
    const Site& s = city.sites[site];
    const auto& plan = city.buildings[site];
    const float base = city.meshes.at(s.model).size.Y;
    const float unit = s.h / (base + 3.2f * plan.floors + city.meshes.at(plan.roof()).size.Y);
    const bool split = city.stores[s.model].size() > 1;
    stop.width = s.w * (split ? .31f : .75f);
    stop.rail = s.model <= 7 ? (split ? 3.55f : base - .14f) * unit + .095f
                             : (base - 1.23f) * unit - .095f;

    V2 door = city.guideDoor(stop).point, f = forward(s.yaw);
    const float reach = Serving::Reach + Serving::Palm;
    const float left = reach * streetActorScale(s.shopSeed());
    const float right = reach * streetActorScale(s.shopSeed() + 7);
    vector<PavementObstacle> nearby;
    auto collect = [&](V2 p, V2 axis, float w, float d)
    {
        if ((p - door).length() < w + d + 2.f)
            nearby.push_back({p, axis, w, d});
    };
    int bx = int(std::floor(door.X / 16)), by = int(std::floor(door.Y / 16));
    for (int x = bx - 1; x <= bx + 1; ++x)
        for (int y = by - 1; y <= by + 1; ++y)
            if (auto it = city.blocks.find({x, y}); it != city.blocks.end())
            {
                for (const auto& post : it->second.signals)
                    collect(post.point, post.approach, .04f, .04f);
                for (int j : it->second.sites)
                    streetFootprints(city, city.sites[j], collect);
            }
    auto clear = [&](V2 p, float radius = .075f)
    {
        for (const auto& o : nearby)
        {
            V2 v = p - o.point;
            float x = std::max(0.f, std::abs(v.dot(o.axis.side())) - o.width);
            float z = std::max(0.f, std::abs(v.dot(o.axis)) - o.depth);
            if (x*x + z*z < radius * radius)
                return false;
        }
        return true;
    };
    // Prefer the paved strip, then a level forecourt. Keep the pair close
    // to the sign and on the same side of any kerb.
    float best = 6;
    for (int i = 0; i <= 16 && .04f * i < best; ++i)
        for (int sign : {-1, 1})
            for (float out : {0.f, .045f, .09f, -.04f, -.08f, .135f, .18f})
            {
                float shift = sign * i * .04f;
                float cost = std::abs(shift) + std::abs(out);
                if ((!i && sign > 0) || cost >= best || std::abs(shift) > stop.width * .5f)
                    continue;
                V2 mid = door + f.side() * shift - f * out;
                V2 seller = mid - f.side() * left, buyer = mid + f.side() * right;
                if (!clear(seller) || !clear(buyer) || !walkableGround(city, mid))
                    continue;
                float floor = city.streetHeight(mid);
                if (floor != PavingHeight)
                    cost += isAsphalt(floor) ? 2 : 1;
                auto level = [&](V2 foot)
                {
                    for (float z : {-.04f, 0.f, .04f})
                        if (city.streetHeight(foot + f * z) != floor || !walkableGround(city, foot + f * z))
                            return false;
                    return true;
                };
                // In narrow passages a clear doorstep can still face a
                // blank wall. Prefer a bay with room to approach the cup.
                for (float distance : {.12f, .24f, .36f, .48f})
                    if (!clear(mid - f * distance))
                    {
                        cost += 2;
                        break;
                    }
                // Leave a viewing lane behind the customer. A trunk beside
                // the player or a projecting corner can cut across one
                // shoulder even when the walk straight to the shop is clear.
                for (float distance : {.54f, .68f, .82f, .96f})
                {
                    V2 p = mid - f * distance;
                    V2 side = f.side() * (distance * .32f);
                    if (!clear(p, .12f) || !clear(p + side, .12f) || !clear(p - side, .12f) ||
                        !clear(p + side * .5f, .12f) || !clear(p - side * .5f, .12f))
                    {
                        cost += .65f;
                        break;
                    }
                }
                if (cost < best && level(seller) && level(buyer))
                {
                    best = cost;
                    stop.staffed = true;
                    stop.handoff = mid;
                    stop.seller = seller;
                    stop.buyer = buyer;
                }
            }
}
} // namespace

// Fictional local rush hours. Each row also colours the shop and its map key.
static constexpr StreetProfile profiles[] = {
    {"suburb",    Palette::Bottle,   Palette::Butter, 720,  945, 1155, FirstCanopy + 0, 9, {32, 73, 85, 29, 56},
     {Bicycle, BenchPot, FruitCart, NoticeBin, Bicycle, FruitCart}},
    {"old",       Palette::Hibiscus, Palette::Cream,  750,  990, 1200, FirstCanopy + 1, 7, {26, 57, 86, 31, 76},
     {FruitCart, Bicycle, FruitCart, NoticeBin, FruitCart, Bicycle}},
    {"office",    Palette::Indigo,   Palette::Sky,    735,  975, 1110, FirstCanopy + 2, 11, {28, 43, 84, 50, 82},
     {NoticeBin, BenchPot, Bicycle, NoticeBin, Bicycle, NoticeBin}},
    {"luxury",    Palette::Plum,     Palette::Peach,  780, 1020, 1170, FirstCanopy + 3, 7, {27, 48, 69, 38, 58},
     {BenchPot, NoticeBin, BenchPot, Bicycle, BenchPot, BenchPot}},
    {"gulshan",   Palette::River,    Palette::Papaya, 780, 1005, 1185, FirstCanopy + 4, 11, {34, 45, 78, 52, 84},
     {BenchPot, NoticeBin, Bicycle, BenchPot, NoticeBin, BenchPot}},
    {"dhanmondi", Palette::Leaf,     Palette::Cream,  765,  960, 1170, FirstCanopy + 5, 9, {42, 60, 70, 33, 60},
     {BenchPot, Bicycle, BenchPot, NoticeBin, FruitCart, BenchPot}},
    {"mirpur",    Palette::Rose,     Palette::Butter, 720,  960, 1140, FirstCanopy + 6, 9, {35, 56, 76, 30, 75},
     {NoticeBin, FruitCart, Bicycle, Bicycle, Bricks, Bricks}},
    {"mill",      Palette::Chai,     Palette::Mint,   690,  930, 1110, FirstCanopy + 7, 5, {40, 64, 90, 31, 72},
     {Bicycle, Bricks, NoticeBin, Bricks, Bicycle, Bricks}}
};
static_assert(FirstCanopy + std::size(profiles) == ServingLantern);

const StreetProfile& streetProfile(const Place& place)
{
    for (const auto& profile : profiles)
        if (place.style == profile.style)
            return profile;
    return profiles[0];
}

LocalPick Shops::localPick(LocalStop stop, const SimulationClock& sim) const
{
    const auto& route = city.suppliers[stop.district];
    const auto& door = city.guideDoor(stop);
    const auto& profile = streetProfile(city.places[stop.district]);
    int t = sim.clock % 1440;
    bool mealTime = (t >= profile.lunch && t < profile.afternoonTea) || t >= profile.supper;
    // Rotate through real menu items at breakfast and supper. At lunch
    // prefer the supplier's rice, falling back to another dish if delayed.
    const auto& stock = city.shopAt(door.id, door.sign).stock;
    int first = stop.tea ? route.drink : route.meal;
    if ((stop.tea && t < profile.lunch) || (!stop.tea && t >= profile.supper))
        first = stock[(weatherSeed(door.id) + sim.clock / 1440) % stock.size()];
    int item = stop.tea ? route.drink : route.meal;
    int count = 0;
    for (int k : stock)
    {
        if (!city.catalog[k].edible() || (!stop.tea && city.catalog[k].category != "meal"))
            continue;
        int left = remainingStock(door, k);
        if (left && (!count || k == first))
        {
            item = k;
            count = left;
        }
    }
    return {item, count, sim.openNow() && count > 0 && mealTime != stop.tea};
}

const Storefront* Shops::busyStop(int site, const SimulationClock& sim) const
{
    auto found = city.localStops.find(site);
    if (found != city.localStops.end())
        for (const auto& stop : found->second)
            if (localPick(stop, sim).busy)
                return &stop;
    return nullptr;
}

string City::areaName(V2 point) const
{
    string name;
    float best = 1e30f;
    for (const auto& place : places)
    {
        V2 delta = place.point * Units - point;
        if (delta.dot(delta) < best)
        {
            best = delta.dot(delta);
            name = place.name;
        }
    }
    return name;
}

void City::dressStreets()
{
    // Append after all addressable lots. Keep the original indexes intact.
    for (int i = 0; i < int(streets.size()); ++i)
    {
        int district = districtByStreet[i];
        if (district < 0)
            continue;
        Street& s = streets[i];
        s.style = character(places[district].style);
        if (s.length < 2.45f || s.divided || (edges[3*i+2] & 8))
            continue;
        constexpr int rates[] = {24, 72, 12, 61, 29};
        for (int side : {-1, 1})
        {
            uint32_t seed = weatherSeed(2*i + (side > 0));
            if (int(seed % 100) >= rates[int(s.style)])
                continue;
            int pick = (seed >> 8) % 10;
            bool building = s.style == Streetscape::Mirpur;
            int model = pick < (building ? 4 : 1) ? Bricks : pick < 6 ? ParkedBike : pick < 8 ? 19 : TeaCart;
            if (s.style == Streetscape::Gulshan)
                model = ParkedBike;
            V2 out = s.along.side() * side;
            float along = 1.12f + (s.length - 2.24f) * ((seed >> 16) / 65535.f);
            V2 p = s.start + s.along * along + out * (s.width + .59f);
            V3 size = meshes.at(model).size;
            float scale = model == 19 ? .101f : .18f;
            Site prop{p, out.yaw(), size.X * scale, size.Y * (model == 19 ? .157f : scale),
                      std::min(.241f, size.Z * scale), model};
            int bx = int(std::floor(p.X / 16)), by = int(std::floor(p.Y / 16));
            if (clearVerge(*this, prop, bx, by))
            {
                blocks[{bx, by}].sites.push_back(int(sites.size()));
                sites.push_back(prop);
            }
        }
    }
    // Dress remaining pavement after the interactive lots and original carts
    // have their indices. Walkers follow the line .32 from the kerb. These
    // footprints begin at least .46 out, even beneath the fruit umbrellas.
    for (int i = 0; i < int(streets.size()); ++i)
    {
        const Street& s = streets[i];
        if (districtByStreet[i] < 0 || s.length < 2.9f || s.divided || (edges[3*i+2] & 8))
            continue;
        for (int side : {-1, 1})
        {
            uint32_t seed = weatherSeed(0x7214ac13u + 2*i + (side > 0));
            if (seed % 100 >= (s.style == Streetscape::Mixed ? 38 : 62))
                continue;
            const auto& mix = streetProfile(places[districtByStreet[i]]).pavement;
            int model = mix[(seed >> 8) % mix.size()];
            V3 size = meshes.at(model).size * .18f;
            V2 out = s.along.side() * side;
            float margin = std::max(1.16f, s.width + .48f + size.X * .5f);
            if (s.length <= 2 * margin)
                continue;
            for (int attempt = 0; attempt < 3; ++attempt)
            {
                float along = margin + (s.length - 2 * margin) * ((seed >> 16) / 65535.f);
                V2 p = s.start + s.along * along + out * (s.width + .59f);
                Site prop{p, out.yaw(), size.X, size.Y, size.Z, model};
                int bx = int(std::floor(p.X / 16)), by = int(std::floor(p.Y / 16));
                if (clearVerge(*this, prop, bx, by))
                {
                    blocks[{bx, by}].sites.push_back(int(sites.size()));
                    sites.push_back(prop);
                    break;
                }
                seed = weatherSeed(seed);
            }
        }
    }
    // The extra corner restaurant is independent of the district lunch
    // van. Append after supplier selection and the existing shop indices.
    auto place = [&](Site site)
    {
        blocks[{int(std::floor(site.point.X / 16)), int(std::floor(site.point.Y / 16))}].sites.push_back(int(sites.size()));
        sites.push_back(site);
    };
    // Keep the mapped centre and leave space for the tree behind the lot.
    place({Banasree::Restaurant * Units, Banasree::axis(-1).yaw() + 90, 13 * Units, 35 * Units, 8 * Units, 10});
    buildings.resize(sites.size());
    buildings.back() = {Streetscape::Mixed, 5, 1, 3};
    place({Banasree::street(72, -7.55f), Banasree::axis(1).yaw(), .34f, 1.67f, 100 * Units, 22});
    siteDetail.resize(sites.size());
    for (auto& [site, stops] : localStops)
        for (auto& stop : stops)
            fitCounter(*this, site, stop);

    // A block shares a planting mix. Use the tree position, never the
    // draw order or detail level, to pick a species within that mix.
    treeKind.assign(sites.size(), -1);
    for (const auto& [tile, block] : blocks)
    {
        if (block.sites.empty())
            continue;
        int district = nearestDistrict({tile.first * 16.f + 8, tile.second * 16.f + 8});
        if (district < 0)
            continue;
        const auto& mix = streetProfile(places[district]).planting;
        for (int j : block.sites)
        {
            const auto& s = sites[j];
            if (s.model != 17 && s.model != 18)
                continue;
            int pick = s.treeSeed() % 100;
            treeKind[j] = s.model == 17 ? (pick < mix[0] ? -1 : pick < mix[1] ? 0 : pick < mix[2] ? 1 : 2)
                                         : (pick < mix[3] ? -1 : pick < mix[4] ? 3 : 4);
        }
    }
}
} // namespace Dhaka
