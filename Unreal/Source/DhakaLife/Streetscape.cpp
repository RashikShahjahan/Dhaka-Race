#include "Simulation.h"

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
    constexpr int mix[][6] = {
        {Bicycle, BenchPot, FruitCart, NoticeBin, Bicycle, FruitCart},
        {FruitCart, Bicycle, FruitCart, NoticeBin, FruitCart, Bicycle},
        {BenchPot, NoticeBin, Bicycle, BenchPot, NoticeBin, BenchPot},
        {NoticeBin, FruitCart, Bicycle, Bicycle, Bricks, Bricks},
        {BenchPot, Bicycle, BenchPot, NoticeBin, FruitCart, BenchPot}};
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
            int model = mix[int(s.style)][(seed >> 8) % 6];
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
    siteDetail.resize(sites.size());
}
} // namespace Dhaka
