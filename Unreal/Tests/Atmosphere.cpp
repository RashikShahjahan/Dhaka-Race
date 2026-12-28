#include "Atmosphere.h"
#include "Soundscape.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>

using namespace Dhaka;

static void vegetationAndWildlife(Game& g)
{
    auto& sim = g.sim;
    auto time = [&](int minute)
    {
        sim.clock = minute;
        sim.weather = weatherAt(minute);
    };
    time(353200);
    assert(sim.weather.fog > .9f && Atmosphere::flowers(sim) == 0);
    time(460);
    assert(Atmosphere::flowers(sim) == 1 && Atmosphere::shopLight(sim, 0) == 0);
    time(56620);
    assert(Atmosphere::flowers(sim) > 0 && Atmosphere::flowers(sim) < 1);
    assert(Atmosphere::shopLight(sim, 0) > .3f && Atmosphere::runoff(sim.weather) > .9f);
    time(1180);
    assert(Atmosphere::shopLight(sim, 1) == 1);
    time(1350);
    assert(Atmosphere::shopLight(sim, 1) < .2f);
    for (int id = Myna; id <= Canna; ++id)
        assert(g.city.meshes.count(id) && streetAddition(id));
    std::map<int, int> total;
    for (const Site& s : g.city.sites)
    {
        if (s.model != BenchPot && s.model != LakeRail && s.model != CourtyardPots)
            continue;
        auto& scene = g.scene;
        V2 axis = forward(s.yaw);
        auto& mesh = g.city.meshes.at(s.model);
        Draw support = scene.draw(s.model, at(s.point, PavingHeight), s.yaw,
                                  {s.w/mesh.size.X, s.h/mesh.size.Y, s.d/mesh.size.Z});
        support.Origin = support.Origin - support.X*mesh.pivot.X - support.Y*mesh.pivot.Y - support.Z*mesh.pivot.Z;
        auto draw = [&](int minute)
        {
            time(minute);
            scene.draws.clear();
            scene.drawNature(s, support);
            std::set<int> seen;
            for (const auto& d : scene.draws)
            {
                auto delta = d.Origin.flat() - s.point;
                assert(std::abs(delta.dot(axis)) < .5f*s.d && std::abs(delta.dot(axis.side())) < .5f*s.w);
                assert(d.Texture == Frontage && d.Origin.Y >= PavingHeight - .001f);
                seen.insert(d.Id);
            }
            return seen;
        };
        auto dry = draw(460);
        for (int id : dry)
            ++total[id];
        assert(dry.count(Myna) == Atmosphere::perched(s, sim));
        assert(dry.count(Tabby) == dry.count(TabbyHead) && !dry.count(Canna));
        assert(!draw(1350).count(Myna));
        auto rain = draw(56620);
        assert(!rain.count(Myna) && !rain.count(Tabby) && !rain.count(TabbyHead));
        assert(rain.count(SleepingDog) == dry.count(SleepingDog));
        assert(rain.count(Canna) == (s.model == CourtyardPots));
        total[Canna] += rain.count(Canna);
    }
    for (int id : {Myna, Tabby, SleepingDog, Canna})
        assert(total[id] > 0);
    std::cout << total[Myna] << " perches, " << total[Tabby] << " cats, " << total[SleepingDog]
              << " dogs, " << total[Canna] << " flowering gardens\n";
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    Game g;
    g.start(argv[1]);
    vegetationAndWildlife(g);
    g.avatar.inside = false;
    g.sim.culture = true;
    g.scene.animationDt = .05f;
    g.scene.right = {1, 0};
    std::ofstream out(argv[2], std::ios::binary);
    // Hold the listener still. Use real street sites and shoreline pixels
    // with the same initial voice state for every six-second comparison.
    auto listen = [&](const char* title, V2 pos, int minute)
    {
        Soundscape mix("Content/Runtime/Ambience");
        g.avatar.center = pos * Units;
        g.sim.clock = minute;
        g.sim.weather = weatherAt(minute);
        std::set<string> heard;
        int peak = 0;
        for (int i = 0; i < 120; ++i)
        {
            g.scene.seconds = i*.05f;
            mix.update(g, .05f);
            assert(mix.sources().size() <= 32);
            for (const auto& source : mix.sources())
                if (source.gain > .001f)
                    heard.insert(source.sample->name);
            int16_t buffer[2400];
            mix.render(buffer, 1200);
            for (auto& sample : buffer)
            {
                sample = int16_t(sample * std::min({1.f, i*.5f, (119-i)*.5f}));
                peak = std::max(peak, std::abs(int(sample)));
            }
            out.write(reinterpret_cast<const char*>(buffer), sizeof(buffer));
        }
        assert(peak > 100 && peak < 28000 && out);
        std::cout << title << " peak " << peak;
        for (auto& name : heard)
            std::cout << " " << name;
        std::cout << std::endl;
        return heard;
    };
    V2 lane{3195.788f,4244.257f}, market{674.784f,9562.270f}, lake{1129.471f,3881.966f};
    auto morning = listen("Banasree morning", lane, 460);
    assert(morning.count("broom") && morning.count("bird") && !morning.count("crickets") && !morning.count("market0"));
    auto night = listen("Banasree night", lane, 1350);
    assert(night.count("crickets") && !night.count("bird") && !night.count("broom"));
    auto open = listen("Old Dhaka evening", market, 1180);
    assert(open.count("crowd") && open.count("market0"));
    for (int minute : {1350, 5*1440+760})
    {
        auto closed = listen("Market closed", market, minute);
        assert(!closed.count("market0") && !closed.count("market1"));
    }
    auto day = listen("Hatirjheel morning", lake, 460);
    assert(day.count("lapping") && !day.count("frog"));
    auto dusk = listen("Hatirjheel evening", lake, 1180);
    assert(dusk.count("lapping") && dusk.count("frog") && !dusk.count("market0"));
    auto wet = listen("Banasree drain", {3172.782f,4243.08f}, 67210);
    assert(wet.count("rain") && wet.count("runoff") && !wet.count("bird"));
}
