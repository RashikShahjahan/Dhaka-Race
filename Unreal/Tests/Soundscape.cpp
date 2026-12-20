#include "Soundscape.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>

using namespace Dhaka;

static const Soundscape::Source* find(const Soundscape& mix, const string& name)
{
    for (const auto& s : mix.sources())
        if (s.sample->name.starts_with(name))
            return &s;
    return nullptr;
}

static void verifySpeech()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = .05f;
    g.city.places.emplace_back().kind = "district";
    g.population.people.resize(1);
    g.population.people[0].pos = {};
    g.population.nearby[0].task = Behaviour::Converse;
    int lastId = 0;
    string previous;
    for (int phase = 0; phase < 4; ++phase)
    {
        const bool inDhanmondi = phase >= 2, raining = phase % 2;
        g.city.places[0].name = inDhanmondi ? "Dhanmondi" : "Mirpur";
        g.sim.weather.rain = raining ? .5f : 0;
        std::set<string> heard;
        for (int step = 0; step < 2400; ++step)
        {
            mix.update(g, .25f);
            for (const auto& s : mix.sources())
            {
                if (s.loop || s.id == lastId)
                    continue;
                assert(s.pitch == 1 && s.sample->name != previous);
                previous = s.sample->name;
                lastId = s.id;
                heard.insert(previous);
            }
        }
        assert(heard.count("hello") && heard.count("cricket") && heard.count("goodbye"));
        assert(heard.contains("weather") == raining);
        assert(heard.contains("directions") == inDhanmondi);
    }
}

static void verify()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = .05f;
    g.scene.right = {1, 0};
    g.transport.traffic.push_back({7, 37, 1, 0, {2, 0}, {1, 0}});
    auto& car = g.transport.traffic[0];
    mix.update(g, .05f);
    auto idle = *find(mix, "motor");
    assert(idle.pan > .9f);
    car.driver.velocity = 5;
    mix.update(g, .05f);
    auto rev = *find(mix, "motor");
    assert(rev.pitch > idle.pitch && rev.gain > idle.gain);
    car.driver.velocity = -5;
    mix.update(g, .05f);
    assert(find(mix, "motor")->pitch > idle.pitch);
    car.driver.velocity = 5;
    g.city.sites.push_back({{1, 0}, 37, .12f, 1, .65f, 1});
    g.city.blocks[{0, 0}].sites.push_back(0);
    mix.update(g, .05f);
    auto through = *find(mix, "motor");
    assert(through.cutoff <= 1000 && through.gain < .5f*rev.gain);
    g.city.sites[0].point.Y = 1;
    g.scene.right = {-1, 0};
    mix.update(g, .05f);
    assert(find(mix, "motor")->pan < -.9f && find(mix, "motor")->cutoff > 5000);
    for (int i = 0; i < 200; ++i)
    {
        mix.update(g, .05f);
        assert(!find(mix, "horn") && !find(mix, "toot"));
    }
    car.driver.velocity = 0;
    car.driver.patience = 4;
    car.driver.conflict = 4;
    car.driver.brake = Brake::Queue;
    g.transport.traffic.push_back({8, 21, 1, 0, {1, 0}, {1, 0}});
    g.transport.traffic.back().driver.velocity = 2;
    mix.update(g, .05f);
    assert(find(mix, "brake"));
    bool bell = false, horn = find(mix, "horn") || find(mix, "toot");
    for (int i = 0; i < 80; ++i)
    {
        mix.update(g, .05f);
        bell |= find(mix, "bell") != nullptr;
        horn |= find(mix, "horn") || find(mix, "toot");
    }
    assert(bell && horn);
    g.sim.weather.rain = g.sim.weather.wetness = 1;
    auto& player = g.scene.animations[{Role::Player, 0}];
    player.clip = Clip::Walk;
    mix.update(g, .05f);
    assert(find(mix, "rain") && find(mix, "tin") && !find(mix, "soil"));
    player.phase = .6f;
    mix.update(g, .05f);
    assert(find(mix, "soil") && find(mix, "splash"));
    g.avatar.room = {0, 0};
    g.city.stores[1].push_back({"CHA GHOR", "tea", 0, {}});
    g.avatar.room.pos = {0, 3.6f};
    mix.update(g, .05f);
    auto openDoor = *find(mix, "street");
    assert(!find(mix, "motor") && find(mix, "fan") && find(mix, "tv") && find(mix, "frying"));
    g.avatar.room.pos = {};
    player.phase = .1f;
    mix.update(g, .05f);
    assert(find(mix, "tile") && !find(mix, "splash"));
    assert(find(mix, "street")->cutoff < openDoor.cutoff && find(mix, "street")->gain < openDoor.gain);
    bool order = false, settled = false;
    for (int i = 0; i < 220; ++i)
    {
        mix.update(g, .25f);
        order |= find(mix, "tea") || find(mix, "coffee");
        if (find(mix, "bill"))
        {
            assert(order);
            settled = true;
        }
    }
    assert(order && settled);
    int16_t buffer[1024];
    mix.render(buffer, 512);
    assert(mix.framesRendered() == 512);
    assert(std::any_of(std::begin(buffer), std::end(buffer), [](auto s) { return s != 0; }));
    g.ambience = false;
    mix.update(g, .05f);
    for (int i = 0; i < 40; ++i)
        mix.render(buffer, 512);
    assert(std::all_of(std::begin(buffer), std::end(buffer), [](auto s) { return s == 0; }));
    g.avatar.room = {};
    g.scene.camera.Ortho = 1;
    mix.update(g, .05f);
    assert(mix.sources().empty());
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    verifySpeech();
    verify();
    Game g;
    g.start(argv[1]);
    Soundscape mix("Content/Runtime/Ambience");
    Request input{1280, 720};
    input.Dt = 1.f/30;
    std::ofstream output(argv[2], std::ios::binary);
    auto record = [&](const char* title, int seconds, bool trafficPass = false)
    {
        std::set<string> heard;
        double energy = 0, width = 0;
        for (int i = 0; i < seconds*30; ++i)
        {
            if (trafficPass)
            {
                // Choreograph a repeatable crossing without depending on the
                // route sampler putting a moving rickshaw next to the spawn.
                float t = i / 30.f;
                g.transport.traffic[0].pos = g.avatar.center + V2{1.15f*t - 2, -.45f};
                g.transport.traffic[1].pos = g.avatar.center + V2{6 - std::min(3.5f, t)*1.8f, 1.4f};
                auto& driver = g.transport.traffic[1].driver;
                driver.velocity = std::clamp(std::min(t, 3.5f-t)*5, 0.f, 6.f);
                driver.brake = t >= 2.3f ? Brake::Queue : Brake::None;
                driver.patience = 2;
                driver.conflict = t >= 3.5f ? 2 : 0;
            }
            else
                g.tick(input);
            mix.update(g, input.Dt);
            assert(mix.sources().size() <= 32);
            for (auto& s : mix.sources())
            {
                assert(std::isfinite(s.gain) && s.pan >= -1 && s.pan <= 1);
                if (s.gain > .005f)
                    heard.insert(s.sample->name);
            }
            int16_t pcm[1600];
            mix.render(pcm, 800);
            for (int j = 0; j < 1600; j += 2)
            {
                energy += double(pcm[j])*pcm[j] + double(pcm[j+1])*pcm[j+1];
                width += std::abs(pcm[j] - pcm[j+1]);
            }
            output.write(reinterpret_cast<char*>(pcm), sizeof(pcm));
        }
        assert(energy > 0 && width > 0 && output);
        std::cout << title << " (" << 10*std::log10(energy/(seconds*48000.*32768*32768)) << " dBFS)";
        for (auto& name : heard)
            std::cout << " " << name;
        std::cout << std::endl;
        return heard;
    };
    input.Vertical = 1;
    auto river = record("Sadarghat", 10);
    assert(river.count("ferry"));
    g.avatar.center = {0, 0};
    g.scene.right = {1, 0};
    g.scene.animations.clear();
    g.transport.traffic = {{7, 21}, {8, 36}};
    g.transport.traffic[0].driver.velocity = 2;
    auto crossing = record("Rickshaw and braking bus", 5, true);
    assert(crossing.count("bell") && crossing.count("brake"));
    g.transport.traffic.clear();
    g.avatar.center = g.city.places[g.city.home].spawn;
    input.Vertical = 0;
    int shop = -1;
    float best = 1e6f;
    for (int i = 0; i < int(g.city.sites.size()); ++i)
    {
        const auto& s = g.city.sites[i];
        if (s.model != 5 || s.shopSeed()%4 == 0)
            continue;
        float distance = (s.point-g.avatar.center).length();
        if (distance > 20 && distance < best)
        {
            best = distance;
            shop = i;
        }
    }
    assert(shop >= 0);
    g.avatar.center = g.city.sites[shop].shopSpot() - forward(g.city.sites[shop].yaw)*.5f;
    g.avatar.yaw = g.city.sites[shop].yaw + 35;
    auto stalls = record("Tea stall", 8);
    assert(stalls.count("tea"));
    g.sim.clock = 56654;
    g.population.planDay();
    auto storm = record("Monsoon", 5);
    assert(storm.count("rain") && storm.count("tin"));
    g.avatar.room = {shop, 0};
    input.Vertical = 1;
    auto cafe = record("Tea house", 7);
    assert(cafe.count("fan") && cafe.count("frying"));
    input.Vertical = 0;
    g.avatar.room = {};
    g.avatar.inside = true;
    g.sim.clock = 1110;
    g.population.planDay();
    g.household.family[0].queue = {{Cook, 60}};
    auto house = record("Apartment", 6);
    assert(house.count("fan") && house.count("tv") && house.count("frying"));
    // Evening maintenance cuts mains power but leaves the gas stove audible.
    g.household.profile.district = 0;
    g.sim.clock = 1110;
    mix.update(g, .05f);
    assert(g.household.blackout() && !find(mix, "fan") && !find(mix, "tv") && find(mix, "frying"));
    g.sim.clock = 1200;
    mix.update(g, .05f);
    assert(!g.household.blackout() && find(mix, "fan") && find(mix, "tv"));

    g.avatar.inside = false;
    g.sim.culture = true;
    g.scene.animationDt = .05f;
    auto& line = g.city.suppliers[0];
    g.sim.clock = 810;
    g.avatar.center = line.kitchen.point;
    mix.update(g, .05f);
    auto kitchen = find(mix, "frying");
    assert(kitchen && kitchen->id == line.kitchen.id);
    g.sim.clock += 5 * 1440 - 50; // Friday break
    mix.update(g, .05f);
    assert(!find(mix, "frying"));
    g.sim.clock = 480;
    g.avatar.center = g.city.guideDoor({0, true}).point;
    bool clink = false;
    for (int frame = 0; frame < 280; ++frame)
    {
        g.scene.seconds += .05f;
        mix.update(g, .05f);
        clink |= find(mix, "cup") != nullptr;
        assert(!find(mix, "frying"));
    }
    assert(clink);
    std::cout << "Local counter service, Friday break and tea handover passed" << std::endl;
}
