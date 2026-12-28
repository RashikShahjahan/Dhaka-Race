#include "Soundscape.h"
#include "Dialogue.h"
#include "AudioPreview.h"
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

static void noDialogue(const Soundscape& mix)
{
    for (auto& source : mix.sources())
        for (auto name : {"hello", "goodbye", "tea", "coffee", "bill", "weather", "directions", "cricket"})
            assert(source.sample->name != name);
}

static void verifySpeech()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = .05f;
    g.city.places.emplace_back().kind = "district";
    g.city.places[0].name = "Dhanmondi";
    g.population.people.resize(1);
    g.population.nearby[0].task = Behaviour::Converse;
    for (int i = 0; i < 960; ++i)
    {
        g.sim.weather.rain = i >= 480 ? .5f : 0;
        mix.update(g, .25f);
        noDialogue(mix);
    }
    // Aim the camera at a background walker beside another interaction.
    g.scene.screen = {1280, 720};
    g.scene.view({0, .16f, .45f}, 0, 10, .55f, false);
    g.scene.actor({Role::Walker, 20000}, 5, {0, 0, .45f}, 0, .195f, Clip::Walk);
    g.actions.prompt = {Target::Bus, 0, -1, {}, 0, "Bus"};
    g.menus.hud();
    assert(g.actions.talk.kind == Target::Walker && g.actions.prompt.kind == Target::Bus);
    g.event({1280, 720, 1, 20});
    assert(g.menus.panel == Panel::Interact && g.actions.menu.target.id == 20000);
    auto testConversation = [&]()
    {
        const auto& voice = Dialogue::cast[Dialogue::speaker(g, g.actions.menu.target)];
        auto say = [&](Verb verb, Dialogue::Line line)
        {
            auto& menu = g.actions.menu;
            auto it = std::find_if(menu.actions.begin(), menu.actions.end(),
                                   [verb](const Choice& c) { return c.verb == verb; });
            assert(it != menu.actions.end());
            g.notices.cues.clear();
            g.actions.choose(int(it - menu.actions.begin()));
            assert(g.notices.cues.size() == 1 && g.notices.cues[0].Channel == Audio::Neighbour);
            const string expected = string("Dialogue/") + voice.name + "/" + Dialogue::files[line];
            assert(g.notices.cues[0].name == expected);
            const string caption = voice.caption[line];
            assert(verb == Verb::Goodbye ? g.notices.news.find(caption) != string::npos : menu.feedback == caption);
        };
        say(Verb::Hello, Dialogue::Hello);
        say(Verb::Well, Dialogue::Well);
        say(Verb::Interest, Dialogue::Interest);
        say(Verb::More, Dialogue::More);
        say(Verb::Cricket, Dialogue::Cricket);
        say(Verb::MatchResult, Dialogue::Result);
        say(Verb::Rain, Dialogue::Rain);
        say(Verb::Goodbye, Dialogue::Goodbye);
    };
    testConversation();
    std::set<int> voices;
    std::set<string> greetings;
    for (int id = 0; id < 128; ++id)
    {
        Prompt person{Target::Walker, id, -1, {}, 0, "Walker", {}, {Role::Walker, id}, id % 2};
        int voice = Dialogue::speaker(g, person);
        if (voices.insert(voice).second)
        {
            greetings.insert(Dialogue::cast[voice].caption[Dialogue::Hello]);
            g.actions.converse(person);
            testConversation();
        }
    }
    assert(voices.size() == std::size(Dialogue::cast) && greetings.size() == voices.size());
    for (auto& voice : Dialogue::cast)
        for (int i = 0; i < Dialogue::Count; ++i)
        {
            string path = string("Data/Media/Dialogue/") + voice.name + "/" + Dialogue::files[i] + ".wav";
            assert(std::ifstream(path, std::ios::binary | std::ios::ate).tellg() > 44100);
        }
    assert(g.menus.panel == Panel::None && g.population.met.empty());
    // A click on the walker opens the same conversation without the rain topic.
    g.sim.weather.rain = 0;
    g.menus.hud();
    V2 point = g.scene.project({0, .2f, .45f});
    Request click{1280, 720, 2};
    click.X = point.X;
    click.Y = point.Y;
    g.event(click);
    click.Kind = 4;
    g.event(click);
    assert(g.menus.panel == Panel::Interact && g.actions.menu.target.id == 20000);
    for (const auto& choice : g.actions.menu.actions)
        assert(choice.verb != Verb::Rain);
}

static void verifyIdentity()
{
    Game g;
    g.population.people.resize(128);
    g.city.sites.resize(128);
    std::set<int> staff;
    for (int id = 0; id < 128; ++id)
    {
        g.population.people[id].design = 4 + id % 2;
        Prompt person{Target::Resident, id, -1, {}, 0, "Resident", {}, {Role::Resident, id}};
        int voice = Dialogue::speaker(g, person);
        person.speaker = {Role::Customer, id};
        g.sim.clock += 1440;
        g.avatar.room = {id, 0};
        assert(Dialogue::speaker(g, person) == voice);
        g.city.sites[id].point = {float(id), 0};
        Prompt seller{Target::Walker, 2 * id, -1, {}, 0, "Keeper", {}, {Role::Shop, 2 * id}};
        int keeper = Dialogue::speaker(g, seller);
        staff.insert(keeper);
        seller.speaker = {Role::Clerk, 0};
        seller.id = 0;
        assert(Dialogue::speaker(g, seller) == keeper);
        g.actions.converse(seller);
        g.actions.choose(0);
        const auto& v = Dialogue::cast[keeper];
        assert(g.notices.cues.back().name == string("Dialogue/") + v.name + "/shop");
    }
    assert(staff.size() == std::size(Dialogue::cast));
}

static void verifyCues()
{
    Feedback feedback;
    feedback.sound("chime");
    feedback.sound("sip");
    feedback.sound("chime");
    assert(feedback.cues.size() == 2);
    assert(feedback.cues[0].Channel != feedback.cues[1].Channel);
    assert(std::abs(feedback.cues[0].Volume / feedback.cues[1].Volume - .56234f) < .001f);
    feedback.cues.clear();
    feedback.sound("chime");
    feedback.sound("bite");
    assert(feedback.cues[0].Channel != feedback.cues[1].Channel);
}

static void verifyContacts()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = .05f;
    auto& player = g.scene.animations[{Role::Player, 0}];
    player.clip = Clip::Walk;
    string last;
    float walk = 0;
    for (int i = 0; i < 32; ++i)
    {
        player.phase = i % 2 ? .49f : .99f;
        mix.update(g, .25f);
        mix.update(g, .25f);
        assert(!find(mix, "soil"));
        player.jog = i % 2;
        player.phase = i % 2 ? .5f : 0;
        mix.update(g, .05f);
        auto foot = find(mix, "soil");
        assert(foot && foot->sample->name != last);
        if (!i)
            walk = foot->gain;
        if (i % 2)
            assert(foot->gain > walk);
        last = foot->sample->name;
        int id = foot->id;
        mix.update(g, .05f);
        assert(find(mix, "soil")->id == id);
    }
    g.avatar.center = {12, 0};
    player.phase = 0;
    mix.update(g, .05f);
    assert(!find(mix, "soil"));
}

static float braking(int fps)
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = 1.f/fps;
    g.scene.right = {1, 0};
    g.transport.traffic = {{7, 30, 1, 0, {2, 0}}, {8, 36, 1, 0, {-2, 0}}};
    g.sim.weather.wetness = 1;
    mix.update(g, g.scene.animationDt);
    assert(find(mix, "diesel") && find(mix, "cng") && !find(mix, "tyres"));
    for (auto& car : g.transport.traffic)
        car.driver.velocity = 4;
    mix.update(g, g.scene.animationDt);
    assert(find(mix, "busRun") && find(mix, "cngRun") && find(mix, "tyres"));
    auto& car = g.transport.traffic[0];
    car.driver.brake = Brake::Queue;
    for (int i = 1; i <= fps; ++i)
    {
        float t = float(i)/fps;
        car.driver.velocity = 4 - t - 3*std::max(0.f, t-.5f);
        mix.update(g, g.scene.animationDt);
        if (auto brake = find(mix, "brake"))
        {
            assert(t > .5f && brake->pan > 0);
            return t;
        }
    }
    assert(false);
    return 0;
}

static void verifyLimit()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.scene.animationDt = .05f;
    g.sim.weather.wetness = g.sim.weather.rain = 1;
    for (int i = 0; i < 20; ++i)
    {
        g.transport.traffic.push_back({i, 36, 1, 0, {.1f*i, 0}});
        g.transport.traffic.back().driver.velocity = 1;
        g.scene.animations[{Role::Family, i}].clip = Clip::Walk;
    }
    mix.update(g, .05f);
    for (auto& [key, player] : g.scene.animations)
        player.phase = .6f;
    mix.update(g, .05f);
    assert(mix.sources().size() == 32);
    assert(std::count_if(mix.sources().begin(), mix.sources().end(), [](const auto& s) { return !s.loop; }) == 14);
}

static void verifyGate()
{
    Game g;
    Soundscape mix("Content/Runtime/Ambience");
    g.avatar.inside = true;
    g.scene.animationDt = .05f;
    g.sim.weather.rain = 1;
    g.scene.movement[0].pos = g.avatar.home.pos = {0, -3, 14};
    mix.update(g, .05f);
    assert(find(mix, "street") && find(mix, "rain"));
    auto closed = *find(mix, "street");
    auto rain = *find(mix, "rain");
    g.avatar.home.gate = true;
    mix.update(g, .05f);
    assert(find(mix, "street")->gain > closed.gain && find(mix, "rain")->cutoff > rain.cutoff);
    g.scene.animations[{Role::Outing, 0}] = {};
    g.menus.panel = Panel::Encounter;
    mix.update(g, .05f);
    auto conversation = *find(mix, "crowd");
    mix.update(g, .05f, 1);
    assert(find(mix, "crowd")->gain < .25f * conversation.gain && find(mix, "rain"));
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
    auto chatter = find(mix, "crowd")->gain;
    auto cafeFan = find(mix, "fan")->gain;
    mix.update(g, .05f, 1);
    assert(find(mix, "crowd")->gain < .25f * chatter && find(mix, "fan")->gain == cafeFan);
    mix.update(g, .05f);
    assert(find(mix, "crowd")->gain == chatter);
    // No order, bill or commentary should trigger while standing at a counter.
    for (int i = 0; i < 540; ++i)
    {
        mix.update(g, .25f);
        noDialogue(mix);
    }
    int16_t buffer[1024];
    mix.render(buffer, 512);
    assert(mix.framesRendered() == 512);
    assert(std::any_of(std::begin(buffer), std::end(buffer), [](auto s) { return s != 0; }));
    g.levels.city = 0;
    mix.update(g, .05f);
    for (int i = 0; i < 40; ++i)
        mix.render(buffer, 512);
    assert(std::all_of(std::begin(buffer), std::end(buffer), [](auto s) { return s == 0; }));
    g.levels.city = 100;
    mix.update(g, .05f);
    mix.render(buffer, 512);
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
    verifyCues();
    verifyContacts();
    assert(std::abs(braking(30) - braking(60)) < .018f);
    verifyLimit();
    verifyGate();
    verifySpeech();
    verifyIdentity();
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
                g.transport.traffic[2].pos = g.avatar.center + V2{2.2f*t - 6, -.94f};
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
            noDialogue(mix);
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
    g.transport.traffic = {{7, 21}, {8, 30}, {9, 36}};
    g.transport.traffic[2].driver.velocity = 3;
    g.transport.traffic[0].driver.velocity = 2;
    auto crossing = record("Rickshaw and braking bus", 5, true);
    assert(crossing.count("bell") && crossing.count("brake") && crossing.count("cngRun") && crossing.count("busRun"));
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
    record("Tea stall", 8);
    g.sim.clock = 56654;
    g.population.planDay();
    auto storm = record("Monsoon", 5);
    assert(storm.count("rain") && storm.count("tin"));
    g.avatar.room = {shop, 0};
    input.Vertical = 1;
    auto cafe = record("Tea house", 7);
    assert(cafe.count("fan") && cafe.count("frying"));
    assert(!cafe.count("tea") && !cafe.count("bill"));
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
    Game preview;
    preview.start(argv[1]);
    AudioPreview review;
    StreetReplay route;
    Soundscape walk("Content/Runtime/Ambience");
    int lines = 0, chimes = 0, sips = 0;
    bool thunder = false;
    for (int step = 0; !preview.quit; ++step)
    {
        assert(step < 3200);
        Request frame{1280, 720};
        frame.Dt = .05f;
        review.input(preview, frame, route);
        preview.tick(frame);
        const auto& weather = preview.sim.weather;
        thunder |= weather.strike >= 0 && preview.sim.clock + preview.sim.fraction >= weather.thunderAt;
        for (const auto& cue : preview.notices.cues)
        {
            lines += cue.Channel == Audio::Neighbour && !cue.name.empty();
            chimes += cue.Channel == Audio::Notification;
            sips += cue.name == "sip";
        }
        preview.notices.cues.clear();
        walk.update(preview, .05f);
        noDialogue(walk);
    }
    assert(route.paid && lines == 2 && chimes == 1 && sips == 1 && thunder);
    std::cout << "Local counter service, Friday break and tea handover passed" << std::endl;
}
