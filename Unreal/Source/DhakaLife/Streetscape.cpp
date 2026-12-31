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

} // namespace

// Check the actual bases, including poles whose span is indexed in a
// neighbouring tile. Keep the fitted counters and their viewing lanes free.
bool clearPad(const City& city, const Site& pad, int support)
{
    V2 f = forward(pad.yaw);
    float radius = .5f * (pad.w + pad.d);
    auto overlaps = [&](V2 p, V2 axis, float w, float d)
    {
        V2 delta = p - pad.point;
        for (auto n : {f, f.side(), axis, axis.side()})
        {
            float a = .5f * (pad.w * std::abs(n.dot(f.side())) + pad.d * std::abs(n.dot(f)));
            float b = w * std::abs(n.dot(axis.side())) + d * std::abs(n.dot(axis));
            if (std::abs(delta.dot(n)) > a + b + .025f)
                return false;
        }
        return true;
    };
    int bx = int(std::floor(pad.point.X / 16)), by = int(std::floor(pad.point.Y / 16));
    for (int x = bx - 1; x <= bx + 1; ++x)
        for (int y = by - 1; y <= by + 1; ++y)
        {
            auto block = city.blocks.find({x, y});
            if (block == city.blocks.end())
                continue;
            for (const auto& post : block->second.signals)
                if (overlaps(post.point, post.approach, .04f, .04f))
                    return false;
            for (int j : block->second.sites)
            {
                if (j == support)
                    continue;
                const auto& s = city.sites[j];
                V2 delta = s.point - pad.point;
                float reach = radius + .5f * (s.w + s.d) + 1.4f;
                if (delta.dot(delta) > reach * reach)
                    continue;
                bool hit = false;
                streetFootprints(city, s, [&](V2 p, V2 a, float w, float d)
                {
                    hit |= overlaps(p, a, w, d);
                });
                if (hit || (pavementSurface(s.model) && overlaps(s.point, forward(s.yaw), s.w * .5f, s.d * .5f)))
                    return false;
                if (pad.model == Transformer && (s.model == 17 || s.model == 18) &&
                    delta.length() < .5f * std::max(s.w, s.d) + radius)
                    return false;
                if (!pad.solid())
                    continue;
                V2 axis = forward(s.yaw);
                if ((s.model <= 16 || s.model == 19) &&
                    overlaps(s.point - axis * (.5f * s.d + .2f), axis, .5f * s.w + .09f, .2f))
                    return false;
                // At a crossing the new support can approach an existing
                // frontage at right angles. Preserve its full walking lane.
                if (skylineBase(pad.model) && (neighbourhoodProp(s.model) || tradeWindow(s.model)) &&
                    overlaps(s.point - axis * (.59f - WalkingOffset), axis, .5f * s.w + .16f, .08f))
                    return false;
                if (auto it = city.localStops.find(j); it != city.localStops.end())
                    for (const auto& stop : it->second)
                        if (overlaps(stop.handoff - axis * .45f, axis, .48f, .65f))
                            return false;
            }
        }
    if (pad.solid())
        for (const auto& place : city.places)
            if ((place.spawn - pad.point).length() < radius + .15f)
                return false;
    return true;
}

void addPad(City& city, Site pad)
{
    int j = int(city.sites.size());
    city.sites.push_back(pad);
    auto tile = [](float x) { return int(std::floor(x / 16)); };
    city.blocks.at({tile(pad.point.X), tile(pad.point.Y)}).sites.push_back(j);
    if (pad.model == GarageRamp)
    {
        // Height queries use just the containing tile, even at a seam.
        float r = .5f * (pad.w + pad.d);
        for (int x = tile(pad.point.X - r); x <= tile(pad.point.X + r); ++x)
            for (int y = tile(pad.point.Y - r); y <= tile(pad.point.Y + r); ++y)
                city.blocks.at({x, y}).ramps.push_back(j);
    }
}

namespace
{
void fitRamp(City& city, V2 kerb, V2 out)
{
    constexpr float run = .11f, width = .48f;
    float floor = city.streetHeight(kerb - out * run);
    if (!isAsphalt(floor))
        return;
    for (float x : {-.5f, -.25f, 0.f, .25f, .5f})
    {
        V2 p = kerb + out.side() * (width * x);
        if (city.streetHeight(p - out * run) != floor || city.streetHeight(p - out * .002f) != floor ||
            city.streetHeight(p + out * .002f) != PavingHeight || city.streetHeight(p + out * WalkingOffset) != PavingHeight)
            return;
    }
    Site ramp{kerb - out * (run * .5f), out.yaw(), width, PavingHeight - floor, run, GarageRamp};
    Site access{kerb + out * .22f, out.yaw(), width, .36f, .44f, GarageRamp};
    if (clearPad(city, ramp) && clearPad(city, access))
        addPad(city, ramp);
}

bool fitPavement(City& city, V2 kerb, V2 out, int model, float approach = .11f)
{
    bool drain = model == DrainCovers;
    V3 size = drain ? V3{.56f, .006f, .144f} : city.meshes.at(model).size * .18f;
    if (tradeWindow(model))
        size.Z = std::min(.23f, size.Z);
    V2 centre = kerb + out * (drain ? .128f : .59f);
    Site pad{centre, out.yaw(), size.X, size.Y, size.Z, model};
    for (float x : {-.5f, 0.f, .5f})
    {
        V2 p = centre + out.side() * (size.X * x);
        for (float z : {-.5f, 0.f, .5f})
            if (city.streetHeight(p + out * (size.Z * z)) != PavingHeight)
                return false;
    }
    if (!drain)
    {
        // Reserve a continuous walking strip beside the entire load, with
        // room to enter and leave on either end.
        V2 lane = kerb + out * WalkingOffset;
        for (float x : {-.5f, 0.f, .5f})
            if (city.streetHeight(lane + out.side() * ((size.X + .22f) * x)) != PavingHeight)
                return false;
        // G15 leaves .11 for the approach plus the player's .071
        // collision radius. clearPad already adds .025 on each end.
        if (!clearPad(city, {lane, out.yaw(), size.X + 2 * approach, .36f, .16f, model}))
            return false;
    }
    if (!clearPad(city, pad))
        return false;
    addPad(city, pad);
    return true;
}

// Scenery only. Resolve printed signs by their baked trade names so a
// reordered atlas never turns a sari shop into a pharmacy.
Neighbourhood neighbourhood(const Place& place, const std::map<string, int>& signs)
{
    using Trades = std::array<const char*, 6>;
    const auto& profile = streetProfile(place);
    uint32_t seed = 0;
    for (unsigned char c : place.name)
        seed = weatherSeed(seed ^ c);
    Neighbourhood area{};
    area.planting = profile.planting;
    auto mix = [&](int edge, float spacing, int kiosks, DistrictKit kit, int coverage, Trades names)
    {
        area.edge = edge;
        area.spacing = spacing;
        area.kiosks = kiosks;
        area.kit = kit;
        area.coverage = coverage;
        area.finish = (seed >> 24) & 1;
        for (size_t i = 0; i < names.size(); ++i)
            area.trades[i] = signs.at(names[i]);
    };
    if (place.name == "Hatirjheel")
    {
        area.planting = {10, 21, 37, 16, 29};
        mix(LakeRail, .97f, 12, DistrictKit::Lake, 38,
            {"juice", "pitha", "fruit", "photo", "flowers", "tong"});
    }
    else if (place.name == "Banasree")
    {
        area.planting = {18, 80, 91, 23, 77};
        mix(CourtyardPots, 2.75f, 25, DistrictKit::Garden, 91,
            {"grocery", "dairy", "coaching", "stationery", "nursery", "pharmacy"});
    }
    else if (place.style == "old")
        mix(ClothRack, 1.24f, 52, DistrictKit::Bazaar, 88,
            {"sari", "tailor", "spices", "pots", "lanterns", "clock"});
    else if (place.style == "gulshan")
    {
        area.planting = {13, 28, 89, 12, 87};
        mix(AvenueHedge, 1.16f, 5, DistrictKit::Avenue, 84,
            {"optician", "bakery", "cosmetics", "flowers", "pharmacy", "salon"});
    }
    else if (place.style == "office")
        mix(AvenueHedge, 3.4f, 42, DistrictKit::Avenue, 44,
            {"print", "mobile", "photo", "stationery", "optician", "books"});
    else if (place.style == "mill")
        mix(Bicycle, 3.6f, 62, DistrictKit::Workshop, 74,
            {"hardware", "electric", "cycle", "paint", "radio", "tong"});
    else if (place.style == "mirpur")
        mix(Bicycle, 2.8f, 60, DistrictKit::Workshop, 51,
            {"cycle", "shoes", "mobile", "bags", "coaching", "hardware"});
    else if (place.style == "luxury")
        mix(AvenueHedge, 2.6f, 18, DistrictKit::Avenue, 35,
            {"bakery", "flowers", "salon", "sari", "cosmetics", "shoes"});
    else if (place.style == "dhanmondi")
        mix(CourtyardPots, 2.4f, 32, DistrictKit::Garden, 72,
            {"books", "flowers", "bakery", "photo", "coaching", "nursery"});
    else
        mix(CourtyardPots, 3.6f, 34, DistrictKit::Garden, 46,
            {"grocery", "tong", "pharmacy", "dairy", "fruit", "tailor"});

    // Give each neighbourhood a recurring specialty, a preferred tree
    // and a cadence even when it shares a profile with the next one.
    area.specialty = area.trades[seed % area.trades.size()];
    area.spacing *= .90f + .01f * ((seed >> 8) % 21);
    area.preferredTree = (seed >> 16) % 4;
    return area;
}

bool facesWater(const City& city, V2 kerb, V2 out)
{
    for (float gap : {1.f, 2.f, 3.f})
    {
        V2 p = kerb + out * gap;
        if (!walkableGround(city, p))
            return true;
    }
    return false;
}

void fitNeighbourhoods(City& city)
{
    for (size_t i = 0; i < city.streets.size(); ++i)
    {
        const auto& s = city.streets[i];
        int district = city.districtByStreet[i];
        if (district < 0 || s.length < 2.3f || (city.edges[3*i+2] & 8))
            continue;
        const auto& area = city.neighbourhoods[district];
        unsigned seed = weatherSeed(i + 0x5713);
        bool lake = area.edge == LakeRail;
        bool avenue = area.edge == AvenueHedge && s.width >= .73f;
        bool market = area.edge == ClothRack;
        // Pair hedges on avenues, alternate sides on residential streets.
        // Market displays collect in small groups on the same side.
        if (!lake && !avenue && !market && seed % 3 != 0)
            continue;
        if (s.divided && !lake && !avenue)
            continue;
        for (int side : {-1, 1})
        {
            // Divided roads have a narrow shared median. Only use the
            // full-width outer pavement, including on bends by the lake.
            if (s.divided && (side < 0 ? std::min(s.widths[0].X, s.widths[1].X)
                                       : std::min(s.widths[0].Y, s.widths[1].Y)) < s.width)
                continue;
            if (!lake && !avenue && side != (seed & 8 ? 1 : -1))
                continue;
            V2 out = s.along.side() * side;
            float margin = std::max(1.08f, s.width + .63f);
            float start = std::max(margin, s.setback[0] + .76f);
            float end = s.length - std::max(margin, s.setback[1] + .76f);
            int count = 1 + int(std::floor((end - start) / area.spacing));
            for (int k = 0; k < count; ++k)
            {
                float t = (start + end + (2*k+1-count)*area.spacing) * .5f;
                V2 kerb = s.start + s.along * t + out * s.width;
                unsigned pick = weatherSeed(seed + k);
                int model = area.edge;
                if (lake && !facesWater(city, kerb, out))
                {
                    // Keep inland kiosks and seats well apart.
                    if (k % 4 || (pick & 1)) continue;
                    model = BenchPot;
                }
                if (!avenue && model != LakeRail && int(pick % 100) < area.kiosks)
                    model = area.trade(pick >> 8);
                // A busy bazaar can spill onto the opposite side when a
                // shop door or pole interrupts the row.
                if (!fitPavement(city, kerb, out, model, .17f) && market)
                    fitPavement(city, kerb - out * (2 * s.width), out * -1, model, .17f);
            }
        }
    }
}

// Leave the outer tyres on paving and reserve the inner part of the bay
// in the traffic lane. Both vehicles must fit before either becomes a site.
void fitParking(City& city)
{
    for (int i = 0; i < int(city.streets.size()); ++i)
    {
        auto& s = city.streets[i];
        if (s.width < .94f || s.divided || s.length < 5.6f || (city.edges[3*i+2] & 8))
            continue;
        unsigned seed = weatherSeed(i + 14000);
        if (seed % 4 == 0)
            continue;
        bool stand = seed & 4;
        constexpr int cars[] = {38, 40, 42};
        int first = (seed >> 4) % 3;
        int side = seed & 8 ? 1 : -1;
        for (int attempt = 0; attempt < 4; ++attempt, side = -side)
        {
            float along = 2.8f + (s.length - 5.6f) * ((seed >> 16) / 65535.f);
            seed = weatherSeed(seed);
            V2 out = s.along.side() * side, facing = s.along * -side;
            V2 kerb = s.start + s.along * along + out * s.width;
            Site pair[2];
            bool clear = true;
            for (int k : {0, 1})
            {
                int model = stand ? 21 : cars[(first + k) % 3];
                const auto& mesh = city.meshes.at(model);
                float scale = Vehicle::scaleFor(model);
                V3 size = mesh.size * scale;
                // The cycle's front wheel extends further than its rear.
                size.Z += 2 * std::abs(mesh.pivot.Z) * scale;
                float offset = .12f - .5f * size.X;
                V2 point = kerb + facing * ((2*k - 1) * (stand ? .41f : .51f));
                pair[k] = {point + out * offset, facing.yaw(), size.X, size.Y, size.Z, model};
                clear &= size.X - .12f < Street::BayWidth && clearPad(city, pair[k]);
            }
            float span = stand ? 1.7f : 2.1f;
            if (!clear || !clearPad(city, {kerb + out * WalkingOffset, facing.yaw(), .2f, .4f, span, 21}))
                continue;
            for (int j = -4; j <= 4; ++j)
            {
                V2 p = kerb + facing * (span * j / 8);
                const Street* surface = nullptr;
                clear &= isAsphalt(city.streetHeight(p - out * .09f, &surface)) && surface == &s &&
                         city.streetHeight(p + out * .04f) == PavingHeight &&
                         city.streetHeight(p + out * WalkingOffset) == PavingHeight;
            }
            if (!clear)
                continue;
            s.firstParked = int(city.sites.size());
            s.parkingSide = side;
            for (auto& site : pair)
                addPad(city, site);
            break;
        }
    }
}

void fitFrontages(City& city)
{
    // Use existing spans. Keep racks off crossings and away from crowns,
    // shop fronts and other fixtures. No extra post enters the walking line.
    const int count = int(city.sites.size());
    for (int j = 0; j < count; ++j)
    {
        const Site lot = city.sites[j];
        if (lot.model > 16 && lot.model != 22)
            continue;
        uint32_t seed = lot.treeSeed();
        if (lot.model == 22)
        {
            if (seed % 5 != 0)
                continue;
            V2 f = forward(lot.yaw), pole = lot.point + f * (.5f * lot.d);
            Site rack{pole + f * .12f, lot.yaw, .24f, .65f, .26f, Transformer};
            if (city.streetHeight(pole) == PavingHeight && city.streetHeight(pole + f * .25f) == PavingHeight &&
                clearPad(city, rack, j))
                city.transformers.insert(j);
            continue;
        }
        auto plan = city.buildings[j];
        bool work = plan.course == BuildingPlan::Construction;
        bool home = (lot.model <= 7 || (lot.model >= 11 && lot.model <= 13)) && plan.floors >= 2;
        if (!work && seed % 100 >= (home ? 17 : 9))
            continue;

        // Project onto a parallel kerb, accounting for either direction of
        // the street and for construction visible from a second frontage.
        auto& block = city.blocks.at({int(std::floor(lot.point.X / 16)), int(std::floor(lot.point.Y / 16))});
        float best = 1.65f;
        V2 normal{}, edge{};
        int district = -1;
        for (int i : block.edges)
        {
            const auto& s = city.streets[i / 3];
            if (s.divided || (city.edges[i + 2] & 8) || city.districtByStreet[i / 3] < 0)
                continue;
            float t = (lot.point - s.start).dot(s.along);
            if (t < s.setback[0] + .95f || t > s.length - s.setback[1] - .95f)
                continue;
            V2 n = s.along.side();
            float side = (lot.point - s.start).dot(n);
            if (side < 0)
                n = n * -1;
            float gap = std::abs(side) - s.width - .5f * lot.d;
            float facing = n.dot(forward(lot.yaw));
            if (gap < .55f || gap >= best || (work ? std::abs(facing) : facing) < .98f)
                continue;
            district = city.districtByStreet[i / 3];
            edge = s.start + s.along * t + n * s.width;
            normal = n;
            best = gap;
        }
        if (district < 0)
            continue;
        const auto& mix = streetProfile(city.places[district]).pavement;
        if (home && !work)
            fitRamp(city, edge, normal);
        else if (work || mix[(seed >> 8) % mix.size()] == FruitCart)
        {
            // Try the two outer bays, then the ends of the frontage.
            V2 across = normal.side() * (seed & 1 ? 1 : -1);
            for (float offset : {.32f, -.32f, .65f, -.65f})
                if (fitPavement(city, edge + across * (lot.w * offset), normal, work ? Bricks : FruitCart))
                    break;
        }
    }
}

void fitDrains(City& city)
{
    // Centre a run of lids over a grate already painted by Road.ush.
    // Short links, junctions and divided carriageways keep the flat grilles.
    for (int i = 0; i < int(city.streets.size()); ++i)
    {
        const auto& s = city.streets[i];
        if (city.districtByStreet[i] < 0 || s.divided || (city.edges[3 * i + 2] & 8) || s.length < 2.6f)
            continue;
        for (int side : {-1, 1})
        {
            uint32_t seed = weatherSeed(0x6b315cabu + 2 * i + (side > 0));
            float phase = .5f - s.basinSeed / 255.f - .39f * side;
            for (float t = (phase - std::floor(phase)) * 3.37f; t < s.length - s.setback[1] - .65f; t += 3.37f)
            {
                seed = weatherSeed(seed);
                if (t < s.setback[0] + .65f || seed % 100 >= 18)
                    continue;
                V2 n = s.along.side() * side;
                fitPavement(city, s.start + s.along * t + n * s.width, n, DrainCovers);
            }
        }
    }
}

void fitStreetEdges(City& city)
{
    V2 out = Banasree::axis(1).side() * -1;
    auto kerb = [](float metres) { return Banasree::street(metres, -4.5f); };
    fitRamp(city, kerb(52.86f), out);
    for (float x : {46.f, 59.7f})
        fitPavement(city, kerb(x), out, DrainCovers);
    fitPavement(city, kerb(114), out, Bricks);
    fitPavement(city, kerb(95), out, FruitCart);

    // Append after the original props and guide counter fits so their
    // site IDs, interactive positions and save records remain stable.
    fitFrontages(city);
    fitDrains(city);
}

// Fit before adding the final verge details. Slide the entire exchange
// along the bay so both hands continue to meet at the same point.
void fitCounter(const City& city, int site, Storefront& stop)
{
    const Site& s = city.sites[site];
    const auto& plan = city.buildings[site];
    const float base = city.meshes.at(s.model).size.Y;
    const float unit = s.h / (base + 3.2f * plan.floors + city.meshes.at(plan.roof()).size.Y);
    const bool split = city.stores[s.model].size() > 1;
    // Let the nine stripes span the full shop sign at the Road 5 gate.
    stop.width = s.w * (split ? .31f : Banasree::teaHouse(s) ? .94f : .75f);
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

void City::dressStreets(const std::map<string, int>& signs)
{
    neighbourhoods.resize(places.size());
    for (size_t i = 0; i < places.size(); ++i)
        if (places[i].kind == "district")
            neighbourhoods[i] = neighbourhood(places[i], signs);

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
    // The western pole clears the tree canopy at the work site.
    place({Banasree::street(72, -7.55f), Banasree::axis(1).yaw() + 180, .34f, 1.67f, 100 * Units, 22});
    transformers.insert(int(sites.size()) - 1);
    for (auto& [site, stops] : localStops)
        for (auto& stop : stops)
            fitCounter(*this, site, stop);

    fitStreetEdges(*this);
    fitParking(*this);
    // Potted brick walls flank the planted apartments on Road 5.
    for (float x : {32.f, 66.f, 82.f, 125.f})
        fitPavement(*this, Banasree::street(x, -4.5f), Banasree::axis(1).side() * -1, CourtyardPots, .17f);
    fitNeighbourhoods(*this);
    fitSkyline();
    siteDetail.resize(sites.size());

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
        const auto& area = neighbourhoods[district];
        const auto& mix = area.planting;
        const auto& name = places[district].name;
        const bool lake = name == "Hatirjheel" || name == "Gulshan" || name == "Dhanmondi";
        for (int j : block.sites)
        {
            const auto& s = sites[j];
            if (s.model != 17 && s.model != 18)
                continue;
            auto seed = s.treeSeed();
            if (s.model == 17 && (seed >> 8) % 5 == 0)
            {
                treeKind[j] = area.preferredTree - 1;
                continue;
            }
            int pick = seed % 100;
            if (s.model == 18)
            {
                treeKind[j] = pick < mix[3] ? -1 : pick < mix[4] ? TalPalm : Coconut;
                continue;
            }
            // Keep the low Debdaru skirt paired with its camera clearance.
            // The new mix only subdivides the taller broadleaf sites.
            if (pick >= mix[1] && pick < mix[2])
            {
                treeKind[j] = Debdaru;
                continue;
            }
            const int local = (seed >> 16) % 100;
            const int timber = lake ? 29 : 16;
            const int fig = timber + (lake || name == "Ramna" ? 9 : 4);
            const int compact = fig + (area.edge == AvenueHedge ? 20 : 9);
            treeKind[j] = local < timber ? Mahogany : local < fig ? Banyan : local < compact ? Bakul :
                          pick < mix[0] ? -1 : pick < mix[1] ? MangoTree : Krishnachura;
        }
    }
    // Frame Shital with a narrow mast behind the west wall and flowering
    // krishnachura at the east kerb. The flatter crown over Avenue 03
    // leaves a longer view down the walking lane. Keep all trunk footprints.
    // Retain the Gulshan krishnachura used for the seasonal comparison.
    struct Planting { V2 point; TreeSpecies species; };
    const Planting planting[] = {
        {Banasree::street(61.24f, 27.28f), Debdaru},
        {Banasree::street(90.13f, 4.89f), Krishnachura},
        {Banasree::street(22.34f, 11.52f), Krishnachura},
        {V2{1589.487f, 848.907f} * Units, Krishnachura}
    };
    for (auto [p, species] : planting)
    {
        auto tile = blocks.find({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
        if (tile == blocks.end()) continue;
        for (int j : tile->second.sites)
            if (sites[j].model == 17 && (sites[j].point - p).length() < .01f)
                treeKind[j] = species;
    }
}
} // namespace Dhaka
