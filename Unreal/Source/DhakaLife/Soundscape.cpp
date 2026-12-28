#include "Soundscape.h"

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
    Nearest tree, roof, water, park, vendor, voices, counter;
    bool teaRush = false;
    float crowd = 0;
    bool teaStall = false;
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
                    if (!serving)
                        continue;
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
                    auto& signs = g.city.stores[s.model];
                    const auto& kind = signs[s.shopSeed() % signs.size()].kind;
                    if (distance < vendor.distance && (kind == "tea" || kind == "hotel"))
                    {
                        vendor.consider(ear, spot, j);
                        teaStall = kind == "tea";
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

void Soundscape::update(const Game& g, float dt)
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
        call = 1.8f + 2*random();
        boat = 2.7f + 2*random();
        chat = 4 + random();
        greeted = false;
        // A new street should start with an order even if we heard one across town.
        if (!inside)
            lastOrder.clear();
        roomId = space;
    }
    previous = ear;
    const int minute = g.sim.clock % 1440;
    const bool day = minute >= g.sim.weather.sunrise && minute < g.sim.weather.sunset;
    const float rain = g.sim.weather.rain;
    const bool running = g.scene.animationDt > 0 && g.sim.speed && !g.scene.camera.Ortho && !outing;
    const float elapsed = running ? dt : 0;
    for (float* timer : {&bell, &horn, &brakes, &boat, &call, &chat, &bird, &dishes})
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
            return;
        const auto& sample = bank.at(name);
        float duration = float(sample.pcm.size()) / (Rate * pitch);
        accents.push_back({&sample, p, gain, reach, pitch, duration + .08f, --serial, follow});
    };
    auto follow = [&](int id, V2 pos)
    {
        for (auto& a : accents)
            if (a.follow == id)
                a.point = pos;
    };

    if (inside)
    {
        // Interior positions are in metres. The street is heard through the
        // entrance or the apartment window, even when local drivers unload.
        V2 opening = g.avatar.room ? V2{0, 3.84f} : home ? V2{1, 3.75f} : ear + V2{1, 1};
        float door = g.avatar.room ? std::max(0.f, 1 - (ear-opening).length()/3) : 0;
        bool cafe = g.avatar.room && (g.actions.venue().kind == "tea" || g.actions.venue().kind == "hotel");
        bool open = g.avatar.room && g.sim.openNow();
        bool cooking = home && std::any_of(std::begin(g.household.family), std::end(g.household.family), [](const Member& m)
        { return !m.queue.empty() && m.queue.front().kind == Cook; });
        bool tv = (home && minute >= 1020 && minute < 1380) || (open && (cafe || g.actions.venue().kind == "salon"));
        loop("street", 0, opening, (day ? .10f : .05f) + door*.12f, 12, 1, 650+door*3400);
        loop("rain", 0, opening, rain*(.15f+.23f*door), 12, 1, 1200+door*6000);
        loop("tin", 0, ear, rain*.145f, 0, .89f, 3900);
        bool power = !home || !g.household.blackout();
        if (power)
            loop("fan", 0, following ? ear : V2{.35f, -.45f}, .145f, 12, cafe ? 1.14f : .94f);
        if (power && tv)
            loop("tv", 0, home ? V2{-4, 2.8f} : V2{3.4f, -3}, .29f, 14);
        if (cooking || (open && cafe) || (following && g.population.people[g.avatar.tracked].activity == Eating))
        {
            V2 stove = home ? V2{-3.32f, -2.58f} : following ? ear : V2{-2.5f, -1.8f};
            loop("frying", 0, stove, .23f, 12);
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
            if (running && call <= 0 && g.avatar.room.pos.Y < .5f && (cafe || !greeted))
            {
                // Overhear an order at the counter, then another table settling up.
                // A non-food shop only greets the visitor once per visit.
                if (cafe)
                {
                    const bool bill = greeted && lastOrder != "bill";
                    if (bill)
                        lastOrder = "bill";
                    else if (lastOrder == "tea" || lastOrder == "coffee")
                        lastOrder = lastOrder == "tea" ? "coffee" : "tea";
                    else
                        lastOrder = random() < .5f ? "coffee" : "tea";
                    play(lastOrder, bill ? V2{-2, -.5f} : V2{0, -2.64f}, .56f, 9);
                    call = 30 + random()*18;
                }
                else
                    play("hello", {0, -2.64f}, .5f, 9);
                greeted = true;
            }
            if (g.actions.venue().kind == "work")
                loop("mill", 1, {3, -3}, .18f, 10);
        }
    }
    else if (!g.scene.camera.Ortho && !outing)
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
        float street = bustle * (day ? .095f : .046f);
        for (int side : {-1, 1})
        {
            V2 p = ear + V2{float(side), -.5f};
            loop("street", side, p, street, 0, 1 + .08f*side);
            loop("rain", side, p, rain*.21f, 0, 1 + .067f*side);
        }
        if (style == "mill" && g.sim.openNow())
            loop("mill", 0, area.roof.point, .15f, 10);
        if (area.roof.distance < 5)
            loop("tin", 0, area.roof.point, rain*.23f, 5);
        auto foliage = area.tree.distance < area.park.distance ? area.tree : area.park;
        if (foliage.distance < 8)
        {
            loop("leaves", 0, foliage.point, .06f + rain*.16f, 8);
            if (!day)
                loop("crickets", 0, foliage.point, .135f*(1-rain), 7);
            else if (bird <= 0 && rain < .4f)
            {
                play("bird", foliage.point, .115f, 8, .77f + random()*.5f);
                bird = (green ? 2 : 6) + random()*7;
            }
        }
        if (area.water.distance < 8)
            loop("lapping", 0, area.water.point, .23f + .15f*rain, 8);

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
            if (counter.distance < area.vendor.distance)
            {
                area.vendor = counter;
                area.teaStall = area.teaRush;
            }
        }

        // Keep engines and horns tied to route identities across culling and turns.
        Nearest cycle, driver, ship;
        vector<std::pair<float, int>> motors;
        std::map<int, float> currentSpeeds;
        auto vehicle = [&](int id, V2 p, bool rickshaw, bool heavy, const Driver& state)
        {
            follow(id, p);
            float d = (p-ear).length();
            if (d > 10)
                return;
            if (rickshaw)
            {
                if (state.velocity > .1f || state.waiting > 0)
                    cycle.consider(ear, p, id);
                return;
            }
            if (state.wantsHorn())
                driver.consider(ear, p, id);
            auto last = speeds.find(id);
            float magnitude = std::abs(state.velocity);
            currentSpeeds[id] = magnitude;
            float change = last == speeds.end() ? 0 : magnitude - last->second;
            if (brakes <= 0 && d < 5 && change < -.07f && state.brake != Brake::None)
            {
                play("brake", p, heavy ? .36f : .19f, 6, heavy ? .72f : .94f + random()*.2f, id);
                brakes = 1.1f + random();
            }
            float speed = std::min(1.f, magnitude / (heavy ? 4.4f : 7.f));
            float pitch = .81f + speed*.93f + (id%9)*.023f + std::clamp(change, 0.f, .2f);
            float gain = (heavy ? .22f : .16f) * (.7f + .54f*speed + std::clamp(change, 0.f, .3f));
            size_t index = scene.size();
            loop(heavy ? "diesel" : "motor", id, p, gain, 10, pitch);
            if (index < scene.size())
                motors.emplace_back(scene.back().gain, int(index));
        };
        if (g.avatar.driving)
            vehicle(300000, g.transport.sedan.pos, false, false, g.transport.sedan.driver);
        for (const auto& car : g.transport.traffic)
            vehicle(car.route, car.pos, car.model == 21, car.bus() || car.model == 36, car.driver);
        for (int i = 0; i < int(g.transport.buses.size()); ++i)
        {
            V2 dir;
            vehicle(100000 + i, g.city.busPosition(g.transport.buses[i], dir), false, true, g.transport.buses[i].driver);
        }
        speeds.swap(currentSpeeds);
        if (motors.size() > 6)
        {
            std::sort(motors.rbegin(), motors.rend());
            for (size_t i = 6; i < motors.size(); ++i)
                scene[motors[i].second].gain = 0;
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
        if (running && call <= 0 && area.vendor.distance < 4.4f && rain < .85f)
        {
            const char* order = area.teaStall ? "tea" : "coffee";
            lastOrder = lastOrder == order ? "bill" : order;
            play(lastOrder, area.vendor.point, .55f, 6);
            call = 24 + random()*16;
            chat = std::max(chat, 6.f);
        }
        if (running && chat <= 0 && area.voices.distance < 4)
        {
            vector<string> lines{"hello", "goodbye", "cricket"};
            if (rain > .12f)
                lines.push_back("weather");
            if (district.id >= 0 && g.city.places[district.id].name == "Dhanmondi")
                lines.push_back("directions");
            std::erase(lines, lastChat);
            lastChat = lines[int(random()*lines.size())];
            play(lastChat, area.voices.point, .34f, 5);
            chat = 14 + random()*14;
            call = std::max(call, 7.f);
        }
    }

    // Foot contacts follow the two half-strides in the walk animation.
    // New, teleported or stationary actors do not produce a contact.
    std::map<ActorKey, int> next;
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
        next[key] = side;
        if (!feet.count(key) || feet.at(key) == side)
            continue;
        float pitch = .92f + random()*.17f;
        p = p + forward(motion.yaw).side() * (side * (inside ? .1f : .023f));
        float gain = primary ? .46f : .12f;
        play(groundSound(g, p, inside) + to_string(int(random()*3)), p, gain, inside ? 8 : 2, pitch);
        if (!inside)
        {
            float depth = g.city.waterDepth(p, g.sim.weather);
            float splashGain = .35f * g.sim.weather.wetness + std::min(1.f, depth / 9);
            if (splashGain > .07f)
                play("splash" + to_string(int(random() * 3)), p, gain * splashGain, 2, pitch);
        }
    }
    feet.swap(next);
    for (const auto& a : accents)
    {
        place(*a.sample, a.id, a.point, a.gain, a.reach, a.pitch, false, 10000);
    }

    Mix frame;
    frame.volume = !g.ambience ? 0 : g.menus.panel == Panel::Encounter ? .2f : running ? 1.f : .23f;
    frame.count = std::min(int(scene.size()), Limit);
    std::copy_n(scene.begin(), frame.count, frame.items.begin());
    std::lock_guard lock(mutex);
    pending = frame;
}
} // namespace Dhaka
