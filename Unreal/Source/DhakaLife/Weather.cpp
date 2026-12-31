#include "Simulation.h"
#include "Palette.h"

namespace Dhaka
{
uint32_t weatherSeed(int id)
{
    uint32_t value = uint32_t(id) + 0x9e3779b9u;
    value = (value ^ (value >> 16)) * 0x7feb352du;
    value = (value ^ (value >> 15)) * 0x846ca68bu;
    return value ^ (value >> 16);
}

namespace
{
float random(int id)
{
    return float(weatherSeed(id) >> 8) / 16777216.f;
}
float smooth(float low, float high, float value)
{
    float t = std::clamp((value - low) / (high - low), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
float noise(double phase, int salt)
{
    int cell = int(std::floor(phase));
    return std::lerp(random(cell + salt), random(cell + salt + 1), smooth(0, 1, float(phase - cell)));
}
struct Climate
{
    float rain, humidity, winter;
};

Climate climateAt(double minutes)
{
    // Day zero is May 1. The climate repeats on a 365-day game calendar.
    float day = float(std::fmod(minutes / 1440 + 120, 365.0));
    if (day < 0)
        day += 365;
    float monsoon = smooth(138, 169, day) * (1 - smooth(259, 289, day));
    float winter = 1 - smooth(45, 69, day) + smooth(319, 349, day);
    return {.39f + .19f * winter - .24f * monsoon, .59f + .22f * monsoon - .13f * winter, winter};
}

float rainAt(double minutes)
{
    const Climate c = climateAt(minutes);
    float minute = float(minutes - std::floor(minutes / 1440) * 1440);
    float afternoon = smooth(710, 990, minute) * (1 - smooth(1120, 1330, minute));
    double frontClock = minutes + 11520;
    float moisture = .75f * noise(frontClock / 355 + .36, 18) + .25f * noise(frontClock / 71, 830);
    float threshold = .36f + c.rain - .09f * afternoon;
    return smooth(threshold, threshold + .20f, moisture);
}
} // namespace

Weather weatherAt(double minutes)
{
    int dayIndex = int(std::floor(minutes / 1440));
    int day = ((dayIndex % 365) + 485) % 365;
    float minute = float(minutes - dayIndex * 1440.);
    const Climate climate = climateAt(minutes);
    Weather result;
    result.season = day >= 151 && day < 273 ? Season::Monsoon
                  : day >= 273 && day < 334 ? Season::PostMonsoon
                  : day >= 59 && day < 151 ? Season::PreMonsoon : Season::Winter;
    float summer = std::cos((day + minute / 1440 - 172) * 360 * Rad / 365);
    result.sunrise = 355 - 38 * summer;
    result.sunset = 1080 + 44 * summer;
    result.sunHeight = .86f + .13f * summer;
    result.rain = rainAt(minutes);
    // Recent rain contributes to a surface film. Deeper pools fill more slowly
    // and take longer to drain, including across a save or a time jump.
    float film = result.rain;
    float pools = result.rain;
    for (int i = 1; i <= 8; ++i)
    {
        film += rainAt(minutes - i * 6) * (9 - i) / 8;
        pools += rainAt(minutes - i * 19) * (10 - i) / 8;
    }
    result.wetness = smooth(.04f, .68f, film / 5.5f);
    result.puddles = smooth(.10f, .59f, pools / 6.5f);
    result.humidity = std::clamp(climate.humidity + .11f * noise(minutes / 450, 581) +
                                 .12f * result.rain, 0.f, .99f);
    result.cloud = std::clamp(.12f + .36f * noise(minutes / 201, 111) + .74f * result.rain, 0.f, 1.f);
    float dawn = smooth(235, result.sunrise - 20, minute) * (1 - smooth(result.sunrise + 12, 538, minute));
    result.fog = climate.winter * dawn * (.38f + .62f * random(dayIndex + 5674));
    result.humidity = std::lerp(result.humidity, .96f, smooth(0, .82f, result.fog));
    result.haze = smooth(.58f, .98f, result.humidity) * .63f * (1 - .68f * result.fog) + result.rain * .30f;
    result.storm = smooth(.61f, .96f, result.rain) * smooth(.2f, .72f, noise(minutes / 237, 293));
    float gust = .12f + .22f * noise(minutes / 93, 712) + .42f * result.rain + .40f * result.storm;
    float angle = std::lerp(48.f, 222.f, climate.winter) + 44 * (noise(minutes / 207, 921) - .5f);
    result.wind = forward(angle) * std::min(1.f, gust);

    int strike = int(std::floor(minutes / 4));
    double start = strike * 4. + .25 + random(strike + 1550) * 2.7;
    double age = minutes - start;
    if (age >= 0 && age <= .22 && result.storm > .32f && random(strike + 83) < result.storm)
    {
        result.strike = strike;
        result.thunderAt = start + .073 + .048 * random(strike + 2431);
        // A short peak followed by a soft decay keeps the bolt legible.
        result.flash = result.storm * (1 - smooth(.009f, .081f, float(age)));
    }
    return result;
}

// Match Road.ush. In the absence of surveyed drains, narrow links and a
// stable subset of low spots hold more water. The crown and raised sidewalk
// emerge first. Recent rain drains quickly, older runoff lingers in hollows.
float Street::waterDepth(V2 point, const Weather& weather) const
{
    if (weather.puddles <= 0)
        return 0;
    V2 delta = point - start;
    float y = delta.dot(along);
    float x = delta.dot(along.side());
    if (divided)
    {
        V2 spans = widths[0] + (widths[1] - widths[0]) * std::clamp(y / length, 0.f, 1.f);
        x = width * (2 * x + spans.X - spans.Y) / (spans.X + spans.Y);
    }
    float seed = basinSeed / 255.f;
    float retention = std::clamp(1.18f - .94f * seed - .78f * width, 0.f, 1.f);
    float fill = weather.puddles * (retention + (1 - retention) * weather.wetness);
    float level = fill * (4 + 23 * retention);
    float hollow = 4 + 4 * std::cos(2.4f * y + 17 * seed + (x < 0 ? 0 : .7f));
    float edge = width - std::abs(x);
    float rise = edge >= 0 ? 7 * edge / width : 4 - 34 * edge;
    return std::max(0.f, level - hollow - rise);
}

float City::waterDepth(V2 p, const Weather& weather) const
{
    if (weather.puddles <= 0)
        return 0;
    const Street* surface;
    streetHeight(p, &surface);
    return surface ? surface->waterDepth(p, weather) : 0;
}

bool City::underAwning(V2 p) const
{
    int x = int(std::floor(p.X / 16)), y = int(std::floor(p.Y / 16));
    for (int i = x - 1; i <= x + 1; ++i)
        for (int j = y - 1; j <= y + 1; ++j)
        {
            auto block = blocks.find({i, j});
            if (block == blocks.end())
                continue;
            for (int id : block->second.sites)
            {
                const auto& site = sites[id];
                if (site.awning() && site.shelters(p, forward(site.yaw)))
                    return true;
            }
        }
    return false;
}

void Exposure::advance(float minutes, float rain, float depth, float walked, bool indoors)
{
    // Distance drives contact even when walking with the clock paused.
    float splash = walked * std::min(1.f, depth / 16);
    mud = std::min(1.f, mud + .17f * splash);
    float drying = indoors ? .055f : .026f;
    wet = std::clamp(wet + minutes * (rain > 0 ? .65f * rain : -drying) + .055f * splash, 0.f, 1.f);
}

int Weather::rickshawFare(float metres) const
{
    int base = 20 + 5 * int(std::ceil(metres / 150));
    return base + (base * rainPremium() + 50) / 100;
}

// Sample the contact patches of moving vehicles near the viewer. Return
// the strongest plume reaching the player, independent of camera direction.
float PlayerState::updateSpray()
{
    const auto& traffic = world.transport.traffic;
    const auto& hired = world.transport.hired;
    const auto& buses = world.transport.buses;
    spray.clear();
    const Weather& w = sim.weather;
    if (avatar.inside || avatar.room || avatar.zoom >= 10 || (w.wetness < .03f && w.puddles <= 0))
        return 0;
    float hit = 0;
    auto vehicle = [&](V2 centre, V2 dir, float speed, int model, float scale, int id, bool own = false)
    {
        if ((own ? std::abs(speed) : speed) <= .25f || (centre - avatar.center).length() > 10)
            return;
        // The split axle meshes retain their original local coordinates.
        // A single central wheel pushes a small fan to either side.
        for (int axle : {0, 1})
        {
            const auto& wheels = city.meshes.at(axleMesh(model, axle));
            float track = halfTrack(wheels);
            for (int side : {-1, 1})
            {
                V2 outward = dir.side() * side;
                V2 point = centre + (dir * wheels.pivot.Z + outward * track) * scale;
                const Street* surface;
                float floor = city.streetHeight(point, &surface);
                if (!surface)
                    continue;
                float depth = surface->waterDepth(point, w);
                float motion = std::min(1.f, std::abs(speed) / 3.5f);
                float strength = motion * std::min(1.f, .22f * w.wetness + depth / 9);
                if (strength < .025f)
                    continue;
                float reach = .075f + .57f * strength;
                spray.push_back({point, outward, dir * (speed < 0 ? 1.f : -1.f), floor, strength, reach,
                                 id * 4 + 2 * axle + (side + 1) / 2});
                if (own) continue;
                V2 gap = avatar.center - point;
                float lateral = gap.dot(outward);
                if (lateral > 0 && lateral < reach && std::abs(gap.dot(dir) + lateral * .6f) < .18f)
                    hit = std::max(hit, strength * (1 - lateral / reach));
            }
        }
    };
    // Reserve the first four jets for the player's car. Its own wheels
    // cannot wet the driver or change the existing pedestrian hit test.
    if (avatar.driving && sedan.model)
        vehicle(sedan.pos, sedan.dir, sedan.driver.velocity, sedan.model, sedan.scale(), 300000, true);
    for (const auto& v : traffic)
        vehicle(v.pos, v.dir, v.driver.velocity, v.model, v.scale(), v.route);
    for (const auto& [id, v] : hired)
        vehicle(v.pos, v.dir, v.driver.velocity, v.model, v.scale(), 200000 + id);
    for (int i = 0; i < int(buses.size()); ++i)
    {
        V2 dir;
        V2 pos = city.busPosition(buses[i], dir);
        vehicle(pos, dir, buses[i].driver.velocity, 30, 1, 100000 + i);
    }
    return hit;
}

float Weather::trafficFactor() const
{
    return std::clamp(1 - .30f * rain - .12f * puddles - .36f * fog, .46f, 1.f);
}

const char* Weather::conditions() const
{
    if (storm > .32f)
        return "Thunderstorm";
    if (rain > .63f)
        return season == Season::Monsoon ? "Monsoon rain" : "Heavy rain";
    if (rain > .12f)
        return "Rain";
    if (fog > .29f)
        return "Morning fog";
    if (cloud > .46f)
        return "Overcast";
    if (haze > .28f)
        return "Humid haze";
    return "Fair";
}

void City::buildUmbrellas()
{
    constexpr int cloth[] = {Palette::River, Palette::Hibiscus, Palette::Lilac, Palette::Jade};
    for (int style = 0; style < 4; ++style)
    {
        auto& mesh = meshes[903 + style];
        mesh.size = {.34f, .34f, .34f};
        auto triangle = [&](V3 a, V3 b, V3 c, Tint tint)
        {
            V3 u = b - a, v = c - a;
            V3 normal{u.Y * v.Z - u.Z * v.Y, u.Z * v.X - u.X * v.Z, u.X * v.Y - u.Y * v.X};
            normal = normal * (1 / std::sqrt(normal.dot(normal)));
            for (V3 p : {a, b, c})
            {
                mesh.tris.push_back(int(mesh.verts.size()));
                mesh.verts.push_back(p);
                mesh.normals.push_back(normal);
                mesh.colors.push_back(tint);
                mesh.uv.push_back({-2, 0});
            }
        };
        for (int segment = 0; segment < 8; ++segment)
        {
            V2 a = forward(segment * 45.f), b = forward((segment + 1) * 45.f);
            Tint color = rgb(cloth[style]);
            if (segment % 2)
                color = {uint8_t(color.R * .79f), uint8_t(color.G * .79f), uint8_t(color.B * .79f), 255};
            V3 shoulderA = at(a * .102f, .302f), shoulderB = at(b * .102f, .302f);
            V3 rimA = at(a * .166f, .253f), rimB = at(b * .166f, .253f);
            triangle({0, .328f, 0}, shoulderB, shoulderA, color);
            triangle(shoulderA, shoulderB, rimB, color);
            triangle(shoulderA, rimB, rimA, color);
            V3 shaftA = at(a * .0045f), shaftB = at(b * .0045f);
            V3 pole{0, .333f, 0};
            triangle(shaftA, shaftB, shaftB + pole, rgb(0x6f7476));
            triangle(shaftA, shaftB + pole, shaftA + pole, rgb(0x6f7476));
        }
    }
}
} // namespace Dhaka
