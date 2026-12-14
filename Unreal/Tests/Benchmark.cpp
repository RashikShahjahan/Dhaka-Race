#include "Life.h"
#include <bit>
#include <chrono>
#include <cstdio>

using namespace Dhaka;

// Fixed inputs and an output checksum allow comparisons across optimizations.
// Keep the time spent reading back results out of the measured tick.
int main(int argc, char** argv)
{
    if (argc != 2)
        return 1;
    Game g;
    g.start(argv[1]);
    Request input{1440, 900};
    input.Dt = 1.f / 60;
    auto run = [&](const char* name, int count, bool tour = false)
    {
        vector<double> samples;
        uint64_t hash = 0;
        auto add = [&](float value) { hash = hash * 1000003 + std::bit_cast<uint32_t>(value); };
        for (int i = 0; i < count; ++i)
        {
            if (tour)
                g.explore(i);
            auto start = std::chrono::steady_clock::now();
            g.tick(input);
            samples.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
            for (const auto& d : g.scene.draws)
            {
                // Tile IDs are ephemeral and depend on eviction order.
                add(std::min(d.Id, 1000));
                add(d.Origin.X);
                add(d.Origin.Y);
                add(d.Origin.Z);
            }
            add(g.menus.labels.size());
            add(g.population.totals[Travel]);
            for (const auto& v : g.transport.traffic)
                add(v.distance);
            if (i % 60 == 0)
                for (const auto& p : g.population.people)
                {
                    add(p.pos.X);
                    add(p.pos.Y);
                    add(p.activity);
                }
        }
        std::sort(samples.begin(), samples.end());
        double sum = 0;
        for (auto ms : samples)
            sum += ms;
        printf("%-14s mean %7.3f  p95 %7.3f  p99 %7.3f ms  %016llx\n", name, sum / count,
               samples[count * 95 / 100], samples[count * 99 / 100], (unsigned long long)hash);
    };
    run("Street", 600);
    g.avatar.zoom = 1480;
    run("Map", 300);
    g.toggleHome();
    run("Apartment", 300);
    g.toggleHome();
    run("All spawns", int(g.city.places.size()), true);
    size_t most = 0;
    for (const auto& [cell, block] : g.city.blocks)
        if (block.corridors.size() > most)
        {
            most = block.corridors.size();
            g.avatar.center = {cell.first * 16.f + 8, cell.second * 16.f + 8};
        }
    input.Turn = .25f;
    run("Dense traffic", 600);
    g.sim.speed = 3;
    run("Fast forward", 300);
}
