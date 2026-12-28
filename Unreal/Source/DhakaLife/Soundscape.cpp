#include "Soundscape.h"
#include "Atmosphere.h"

namespace Dhaka
{
namespace
{
struct Wall
{
    V2 offset, axis;
    float w, d;
    // Separating axes for a segment from the listener to the source and
    // an oriented footprint. This also catches very thin walls at oblique angles.
    bool blocks(V2 ray) const
    {
        V2 mid = offset - ray * .5f, r = axis.side();
        return std::abs(mid.dot(axis)) < d + .5f * std::abs(ray.dot(axis)) &&
               std::abs(mid.dot(r)) < w + .5f * std::abs(ray.dot(r)) &&
               std::abs(offset.dot(ray.side())) < w * std::abs(ray.dot(axis)) + d * std::abs(ray.dot(r));
    }
};

struct Nearest
{
    V2 point{};
    float distance = 1e6f;
    int id = -1;
    void consider(V2 ear, V2 p, int index = 0)
    {
        float range = (p - ear).length();
        if (range < distance)
            *this = {p, range, index};
    }
};

struct Surroundings
{
    vector<Wall> walls;
    Nearest tree, roof, water, park, voices, counter, stall, lane, grate, perch;
    bool teaRush = false;
    float crowd = 0;
    explicit Surroundings(const Game& g, V2 ear)
    {
        const bool serving = g.sim.openNow();
        // Work from the same spatial index as collision, including behind the camera.
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
            {
                auto it = g.city.blocks.find({int(std::floor(ear.X / 16))+x, int(std::floor(ear.Y / 16))+y});
                if (it == g.city.blocks.end())
                    continue;
                for (int j : it->second.sites)
                {
                    const auto& s = g.city.sites[j];
                    V2 diff = s.point - ear;
                    if (diff.dot(diff) > 18*18)
                        continue;
                    if (s.model == 17 || s.model == 18)
                        tree.consider(ear, s.point, j);
                    if (s.model <= 16 || s.model == 19)
                    {
                        walls.push_back({diff, forward(s.yaw), .5f*s.w, .5f*s.d});
                        roof.consider(ear, s.point - forward(s.yaw)*(.5f*s.d), j);
                    }
                    if (s.model == DrainCovers)
                        grate.consider(ear, s.point, j);
                    if (s.model == CourtyardPots || s.model == AvenueHedge)
                        lane.consider(ear, s.point, j);
                    if (Atmosphere::perched(s, g.sim))
                        perch.consider(ear, s.point, j);
                    if (!serving)
                        continue;
                    if (s.model == ClothRack || s.model == FruitCart)
                        stall.consider(ear, s.point, j);
                    if (s.model <= 16)
                        for (const auto& shop : g.city.stores[s.model])
                            if (shop.kind == "market")
                                stall.consider(ear, s.shopSpot(), j);
                    auto stop = g.household.solo() && s.model <= 16 ? g.shops.busyStop(j, g.sim) : nullptr;
                    if (stop && stop->staffed)
                    {
                        V2 door = stop->handoff;
                        float distance = (door - ear).length();
                        if (distance < 6)
                        {
                            counter.consider(ear, door, j);
                            if (counter.id == j)
                                teaRush = stop->tea;
                            voices.consider(ear, door, j);
                            crowd += 2 / (1 + distance);
                        }
                        continue;
                    }
                    if ((s.model > 7 && s.model != 19) || g.city.stores[s.model].empty())
                        continue;
                    V2 spot = s.shopSpot();
                    float distance = (spot - ear).length();
                    if (distance > 6 || !(s.shopSeed() % 4))
                        continue;
                    if (s.shopSeed() % 3 == 1)
                    {
                        voices.consider(ear, spot, j);
                        crowd += 2 / (1 + distance);
                    }
                }
            }
        for (const auto& [id, mind] : g.population.nearby)
        {
            V2 p = g.population.people[id].pos;
            float d = (p - ear).length();
            if (d > 7)
                continue;
            crowd += 1 / (1 + d);
            if (mind.walkingWith >= 0 || mind.task == Behaviour::Converse || mind.task == Behaviour::Order ||
                mind.task == Behaviour::Greet)
                voices.consider(ear, p, id);
        }
        if (g.city.water.empty())
            return;
        int u = int((.46f + ear.X / 2560)*4096), v = int((.435f + ear.Y / 2560)*4096);
        for (int y = std::max(0, v-12); y <= std::min(4095, v+12); ++y)
            for (int x = std::max(0, u-12); x <= std::min(4095, u+12); ++x)
            {
                int colour = g.city.water[(4095-y)*4096+x];
                if (colour > 65)
                    (colour > 148 ? water : park).consider(ear, {((x+.5f)/4096-.46f)*2560, ((y+.5f)/4096-.435f)*2560});
            }
    }
};

const char* groundSound(const Game& g, V2 p, bool interior)
{
    if (interior)
        return "tile";
    float h = g.city.streetHeight(p);
    if (h == TerrainHeight)
        return "soil";
    return h == PavingHeight ? "paving" : "asphalt";
}
} // namespace

float Soundscape::random()
{
    seed = int(weatherSeed(seed) & 0x7fffffff);
    return float(seed >> 7) / 16777216.f;
}

void Soundscape::update(const Game& g, float dt, float duck)
{
    dt = std::clamp(dt, 0.f, .25f);
    scene.clear();
    bool following =
        g.avatar.tracked >= 0 && g.population.people[g.avatar.tracked].activity != Travel && !g.scene.camera.Ortho;
    bool outing = g.avatar.inside && g.scene.animations.count({Role::Outing, 0});
    bool home = g.avatar.inside && !outing;
    bool inside = home || g.avatar.room || following;
    V2 ear = home ? g.scene.movement[g.household.selected].pos.flat() : g.avatar.room ? g.avatar.room.pos : g.avatar.center;
    int space = g.avatar.room          ? 10 + g.avatar.room.site
                : home                 ? 1
                : following            ? 2
                : outing               ? 3
                : g.scene.camera.Ortho ? 4
                                       : 0;
    if (space != roomId || (ear - previous).length() > 8)
    {
        accents.clear();
        feet.clear();
        speeds.clear();
        bell = .6f + random();
        horn = 0;
        boat = 2.7f + 2*random();
        dishes = inside ? 2.f : 0.f;
        roomId = space;
    }
    previous = ear;
    const int minute = g.sim.clock % 1440;
    const bool day = minute >= g.sim.weather.sunrise && minute < g.sim.weather.sunset;
    const float rain = g.sim.weather.rain;
    const bool running = g.scene.animationDt > 0 && g.sim.speed && !g.scene.camera.Ortho && !outing;
    const float elapsed = running ? dt : 0;
    for (float* timer : {&bell, &horn, &brakes, &boat, &bird, &dishes, &drip, &household, &sweep, &market, &frog})
        *timer -= elapsed;
    for (auto& a : accents)
        a.remaining -= dt;
    std::erase_if(accents, [](const Accent& a) { return a.remaining <= 0; });

    vector<Wall> walls;
    auto place = [&](const Sample& sample, int id, V2 p, float gain, float reach, float pitch,
                     bool loop, float cutoff)
    {
        V2 ray = p - ear;
        float d = ray.length();
        float pan = ray.dot(g.scene.right) / std::max(d, inside ? .8f : .25f);
        if (reach > 0)
        {
            float range = d / reach;
            gain *= std::max(0.f, 1-range*range) / (1 + 5*range*range);
            cutoff /= 1 + 2*range;
            if (ray.dot(g.scene.right.side()) > 0)
                cutoff *= .69f;
            int count = 0;
            for (const auto& wall : walls)
                if (wall.blocks(ray) && ++count == 2)
                    break;
            if (count)
            {
                gain *= count == 1 ? .46f : .24f;
                cutoff = std::min(cutoff, count == 1 ? 950.f : 470.f);
            }
        }
        if (gain > .0001f || !loop)
            scene.push_back({&sample, id, gain, std::clamp(pan, -1.f, 1.f), pitch, cutoff, loop});
    };
    auto loop = [&](const string& name, int id, V2 p, float gain, float reach = 0, float pitch = 1, float hz = 10000)
    {
        if (gain > .0001f)
            place(bank.at(name), id, p, gain, reach, pitch, true, hz);
    };
    auto play = [&](const string& name, V2 p, float gain, float reach, float pitch = 1, int follow = -1)
    {
        if (!running || accents.size() >= 14)
            return false;
        const auto& sample = bank.at(name);
        float duration = float(sample.pcm.size()) / (Rate * pitch);
        accents.push_back({&sample, p, gain, reach, pitch, duration + .08f, --serial, follow});
        return true;
    };
    auto roof = [&](V2 p, float reach, float level)
    {
        loop("tin", 0, p, rain * level, reach, 1, 5600);
        if (rain > .12f && drip <= 0)
        {
            play("drop", p + V2{random() - .5f, 0}, rain * .14f, reach, .83f + .35f * random());
            drip = (.24f + random() * 1.25f) / rain;
        }
    };
    auto follow = [&](int id, V2 pos)
    {
        for (auto& a : accents)
            if (a.follow == id)
                a.point = pos;
    };

    if (outing)
    {
        // The encounter diorama has no active street simulation.
        loop("street", 0, ear, day ? .073f : .04f);
        loop("rain", 0, ear, rain * .17f);
        loop("crowd", 0, ear, .055f);
    }
    else if (inside)
    {
        // Interior positions are in metres. The street is heard through the
        // entrance or the apartment window, even when local drivers unload.
        bool hall = home && g.avatar.home.hall();
        V2 opening = g.avatar.room ? V2{0, 3.84f} : home ? V2{.18f, -HomeWalk::threshold} : ear + V2{1, 1};
        float door = std::max(0.f, 1 - (ear-opening).length()/4);
        if (home)
            door *= g.avatar.home.door ? .36f : .12f;
        else if (following)
            door = 0;
        bool cafe = g.avatar.room && (g.actions.venue().kind == "tea" || g.actions.venue().kind == "hotel");
        bool open = g.avatar.room && g.sim.openNow();
        bool cooking = home && std::any_of(std::begin(g.household.family), std::end(g.household.family), [](const Member& m)
        { return !m.queue.empty() && m.queue.front().kind == Cook; });
        bool tv = (home && minute >= 1020 && minute < 1380) || (open && (cafe || g.actions.venue().kind == "salon"));
        if (hall)
        {
            V2 gate{0, -HomeWalk::exit};
            float nearGate = std::max(0.f, 1 - (ear-gate).length()/5) * (g.avatar.home.gate ? 1.f : .36f);
            loop("street", -1, gate, (day ? .08f : .04f) + nearGate*.12f, 12, .92f, 850+nearGate*4500);
            loop("rain", -1, gate, rain*(.11f+.21f*nearGate), 12, .93f, 1200+nearGate*6000);
        }
        loop("street", 1, opening, (day ? .075f : .039f) + door*.12f, 12, 1, 650+door*4200);
        loop("rain", 1, opening, rain*(.11f+.21f*door), 12, 1, 1200+door*6000);
        roof(opening, 11, home ? .075f : .14f);
        if (home && !cooking && !hall && household <= 0)
        {
            play("cup", {-1.61f, -.42f}, .19f, 9, .91f + random()*.14f);
            household = 21 + random()*29;
        }
        bool power = !home || !g.household.blackout();
        if (power)
            loop("fan", 0, following ? ear : V2{.35f, -.45f}, home ? .077f : .125f, 12, cafe ? 1.14f : .94f);
        if (power && tv)
        {
            V2 screen = home ? V2{-4, 2.8f} : V2{3.4f, -3};
            loop("tv", 0, screen, home ? .09f : .12f, 14);
        }
        if (cooking || (open && cafe) || (following && g.population.people[g.avatar.tracked].activity == Eating))
        {
            V2 stove = home ? V2{-3.32f, -2.58f} : following ? ear : V2{-2.5f, -1.8f};
            loop("frying", 0, stove, home ? .14f : .21f, 9);
            if (dishes <= 0)
            {
                play("cup", stove, .48f, 12, .88f + random()*.24f);
                dishes = 3 + random()*6;
            }
        }
        if (open)
        {
            if (cafe || g.actions.venue().kind == "market")
                loop("crowd", 1, {-3.12f, -.06f}, .105f, 10);
            if (g.actions.venue().kind == "work")
                loop("mill", 1, {3, -3}, .18f, 10);
        }
    }
    else if (!g.scene.camera.Ortho)
    {
        Surroundings area(g, ear);
        walls = std::move(area.walls);
        Nearest district;
        for (int i = 0; i < int(g.city.places.size()); ++i)
            if (g.city.places[i].kind == "district")
                district.consider(ear, g.city.places[i].point * Units, i);
        string style = district.id < 0 ? "" : g.city.places[district.id].style;
        bool old = style == "old", green = area.park.distance < 2.5f;
        float bustle = (old ? 1.3f : style == "office" ? 1.15f : .88f) * (green ? .45f : 1);
        const bool waterfront = area.water.distance < 5;
        // Let different edges of the same district sound different. Blend
        // with distance so the street bed stays continuous across a junction.
        const float shore = std::clamp(1 - area.water.distance / 8, 0.f, 1.f);
        const float lane = std::clamp(1 - area.lane.distance / 5, 0.f, 1.f);
        const bool morning = day && minute < g.sim.weather.sunrise + 215;
        const bool evening = minute >= g.sim.weather.sunset - 75 && minute < 1320;
        float street = bustle * (day ? .095f : evening ? .067f : .039f) * (1-.57f*shore) * (1-.32f*lane);
        if (area.stall.distance < 6)
        {
            const auto& stall = area.stall;
            float rush = (morning || evening ? 1.f : .62f) * (1 - .62f*rain);
            // Keep a nearby market in the background from the garden or
            // water's edge. Only bring up the scales beside the stall.
            float foreground = std::min(area.lane.distance, area.water.distance) - stall.distance;
            rush *= .35f + .65f*std::clamp(.5f + foreground, 0.f, 1.f);
            loop("crowd", 2, stall.point, .18f*rush, 6, 1.03f);
            if (running && market <= 0 && foreground >= 0 && stall.distance < 2 && rain < .7f)
            {
                play(marketTake ? "market1" : "market0", stall.point, .24f*rush, 5, .9f+.2f*random());
                marketTake ^= 1;
                market = (6 + random()*10) / std::max(.6f, rush);
            }
        }
        if (running && morning && sweep <= 0 && rain < .12f && area.lane.distance < 3)
        {
            play("broom", area.lane.point, .16f, 4, .89f+.2f*random());
            sweep = 14 + random()*22;
        }
        if (area.grate.distance < 3)
            loop("runoff", 0, area.grate.point, .20f*Atmosphere::runoff(g.sim.weather), 3, .83f+.28f*rain);
        for (int side : {-1, 1})
        {
            V2 p = ear + V2{float(side), -.5f};
            loop("street", side, p, street, 0, 1 + .08f*side);
            loop("rain", side, p, rain*.21f, 0, 1 + .067f*side);
        }
        if (style == "mill" && g.sim.openNow())
            loop("mill", 0, area.roof.point, .15f, 10);
        if (area.roof.distance < 5)
            roof(area.roof.point, 5, .22f);
        auto foliage = area.tree.distance < area.park.distance ? area.tree : area.park;
        if (area.lane.distance < foliage.distance)
            foliage = area.lane;
        if (foliage.distance < 8)
        {
            loop("leaves", 0, foliage.point, .06f + rain*.16f, 8);
            if (!day)
                loop("crickets", 0, foliage.point, .073f*(1-rain)*(1-.42f*shore), 7);
        }
        const auto& singer = area.perch.distance < 4 ? area.perch : foliage;
        if (running && day && bird <= 0 && rain < .4f && singer.distance < 8)
        {
            play("bird", singer.point, morning ? .16f : .105f, 8, .77f + random()*.5f);
            bird = (morning ? 2 : green ? 5 : 9) + random()*7;
        }
        if (area.water.distance < 8)
        {
            loop("lapping", 0, area.water.point, (day ? .32f : .41f) + .12f*rain, 9,
                 .88f + .32f*g.sim.weather.wind.length());
            if (running && !day && frog <= 0 && rain < .75f && g.sim.weather.season != Season::Winter)
            {
                play("frog", area.water.point, evening ? .17f : .10f, 8, .81f+.32f*random());
                frog = (evening ? 5 : 14) + random()*11;
            }
        }

        // Project the kitchen through its own doorway. Tea crockery follows
        // the handover beat even when the camera turns away from the stall.
        if (area.counter.id >= 0)
        {
            const auto& counter = area.counter;
            float beat = handoffBeat(g.scene.seconds, counter.id);
            if (!area.teaRush)
                loop("frying", counter.id, counter.point, .19f, 5, 1, 6300);
            else if (running && dishes <= 0 && beat >= 1 && beat < 1.25f)
            {
                play("cup", counter.point, .32f, 5, .94f + .12f * random());
                dishes = 4;
            }
        }

        // Keep engines and horns tied to route identities across culling and turns.
        Nearest cycle, driver, ship;
        // Rank complete vehicles, so an idle/run crossfade costs one traffic slot.
        struct Motor { float gain; size_t first, end; };
        vector<Motor> motors;
        std::map<int, float> currentSpeeds;
        auto vehicle = [&](int id, V2 p, int model, const Driver& state)
        {
            follow(id, p);
            float d = (p-ear).length();
            if (d > 10)
                return;
            if (model == 21)
            {
                if (state.velocity > .1f || state.waiting > 0)
                    cycle.consider(ear, p, id);
                return;
            }
            bool heavy = model >= 30 && model <= 35;
            bool cng = model == 36;
            if (state.wantsHorn())
                driver.consider(ear, p, id);
            auto last = speeds.find(id);
            float magnitude = std::abs(state.velocity);
            currentSpeeds[id] = magnitude;
            float change = last == speeds.end() || elapsed <= 0 ? 0 : (magnitude - last->second) / elapsed;
            if (brakes <= 0 && d < 5 && change < -2.1f && state.brake != Brake::None)
            {
                play("brake", p, heavy ? .36f : .19f, 6, heavy ? .72f : .94f + random()*.2f, id);
                brakes = 1.1f + random();
            }
            float speed = std::min(1.f, magnitude / (heavy || cng ? 4.4f : 7.f));
            float load = std::clamp(change / 4.f, 0.f, 1.f);
            float pitch = .89f + speed*.37f + (id%9)*.015f + .12f*load;
            float gain = (heavy ? .20f : .15f) * (.7f + .54f*speed + .22f*load) * (waterfront ? .71f : 1.f);
            size_t first = scene.size();
            if (heavy || cng)
            {
                float moving = std::min(1.f, speed * 2.4f);
                loop(heavy ? "diesel" : "cng", id, p, gain*(1-moving), 10, .94f + .13f*speed);
                loop(heavy ? "busRun" : "cngRun", id, p, gain*moving, 10, pitch);
            }
            else
                loop("motor", id, p, gain, 10, pitch);
            loop("tyres", id, p, .14f * speed * g.sim.weather.wetness, 8, .87f + .3f*speed);
            float total = 0;
            for (size_t i = first; i < scene.size(); ++i)
                total += scene[i].gain;
            if (total > 0)
                motors.push_back({total, first, scene.size()});
        };
        if (g.avatar.driving)
            vehicle(300000, g.transport.sedan.pos, 38, g.transport.sedan.driver);
        for (const auto& car : g.transport.traffic)
            vehicle(car.route, car.pos, car.model, car.driver);
        for (int i = 0; i < int(g.transport.buses.size()); ++i)
        {
            V2 dir;
            vehicle(100000 + i, g.city.busPosition(g.transport.buses[i], dir), 30, g.transport.buses[i].driver);
        }
        speeds.swap(currentSpeeds);
        if (motors.size() > 6)
        {
            std::sort(motors.begin(), motors.end(), [](const Motor& a, const Motor& b) { return a.gain > b.gain; });
            for (size_t i = 6; i < motors.size(); ++i)
                for (size_t j = motors[i].first; j < motors[i].end; ++j)
                    scene[j].gain = 0;
            std::erase_if(scene, [](const Source& s) { return s.gain == 0; });
        }
        if (bell <= 0 && cycle.distance < 7)
        {
            play("bell", cycle.point, .37f, 9, .91f + random()*.21f, cycle.id);
            bell = (3 + random()*5) / bustle;
        }
        if (horn <= 0 && driver.distance < 8)
        {
            play(random() < .55f ? "toot" : "horn", driver.point, .32f, 10, .84f + random()*.34f, driver.id);
            horn = (4 + random()*5) / bustle;
        }
        for (int i = 0; i < 18; ++i)
        {
            V2 p = ferryPosition(i, minute + g.sim.fraction);
            follow(200000+i, p);
            ship.consider(ear, p, 200000+i);
        }
        if (ship.distance < 16)
            loop("launch", ship.id, ship.point, .34f, 16, .87f + (ship.id%5)*.062f);
        if (boat <= 0 && ship.distance < 25)
        {
            play("ferry", ship.point, .49f, 28, .92f + random()*.14f, ship.id);
            boat = 17 + random()*19;
        }
        if (old && g.sim.openNow() && ship.distance < 14)
            area.crowd += 2.5f; // passengers at the launch terminal
        auto gathering = g.city.nearbyEvent(g.sim, ear);
        if (gathering.place >= 0)
            area.crowd += gathering.event.venue ? 4.f : 2.f;
        if (area.crowd > 0)
        {
            float gain = std::min(.18f, .027f*area.crowd*bustle) * (1-.47f*rain);
            loop("crowd", 0, area.voices.id >= 0 ? area.voices.point : ear, gain, 9);
        }
    }

    // Foot contacts follow the two half-strides in the walk animation.
    // New, teleported or stationary actors do not produce a contact.
    std::map<ActorKey, Contact> next;
    int extras = 0;
    for (const auto& [key, motion] : g.scene.animations)
    {
        if (motion.clip != Clip::Walk || !running)
            continue;
        bool primary = key.first == Role::Player || key.first == Role::Family ||
                       (key.first == Role::Resident && key.second == g.avatar.tracked);
        V2 p = motion.origin.flat();
        if (!primary && ((p-ear).length() > 1.5f || extras >= 3 || accents.size() >= 8))
            continue;
        extras += !primary;
        int side = motion.phase < .5f ? -1 : 1;
        auto last = feet.find(key);
        auto& contact = next[key];
        contact.side = side;
        if (last == feet.end())
            continue;
        contact.take = last->second.take;
        if (last->second.side == side)
            continue;
        bool listener = primary && (key.first != Role::Family || key.second == g.household.selected);
        int previousTake = listener ? playerTake : contact.take;
        int take = int(random() * (previousTake < 0 ? 4 : 3));
        if (previousTake >= 0 && take >= previousTake)
            ++take;
        contact.take = take;
        if (listener)
            playerTake = take;
        float pitch = .96f + random()*.08f;
        p = p + forward(motion.yaw).side() * (side * (inside ? .1f : .023f));
        float gain = primary ? .46f * .56234f : .105f;
        gain *= 1 + .17f * motion.jog + .2f * motion.sprint;
        float wet = inside ? 0 : std::min(1.f, .35f*g.sim.weather.wetness + g.city.waterDepth(p, g.sim.weather)/9);
        play(groundSound(g, p, inside) + to_string(take), p, gain * (1-.45f*wet), inside ? 8 : 2, pitch);
        if (wet > .07f)
            play("splash" + to_string(take), p, gain * .78f * wet, 2, pitch);
    }
    feet.swap(next);
    for (const auto& a : accents)
    {
        place(*a.sample, a.id, a.point, a.gain, a.reach, a.pitch, false, 10000);
    }

    for (auto& source : scene)
    {
        const auto& name = source.sample->name;
        if (name == "crowd" || name == "tv")
            source.gain *= 1 - .8f * duck;
    }
    // Never truncate newly appended one-shots in dense traffic.
    while (scene.size() > Limit)
    {
        auto quietest = std::min_element(scene.begin(), scene.end(), [](const Source& a, const Source& b)
        { return a.loop != b.loop ? a.loop : a.gain < b.gain; });
        scene.erase(quietest);
    }
    Mix frame;
    frame.volume = g.ambience ? g.levels.city * .01f * (running || outing ? 1.f : .23f) : 0;
    frame.count = int(scene.size());
    std::copy_n(scene.begin(), frame.count, frame.items.begin());
    std::lock_guard lock(mutex);
    pending = frame;
}
} // namespace Dhaka
