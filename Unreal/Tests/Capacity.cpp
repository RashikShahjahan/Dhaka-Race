#include "OnlineStore.h"
#include "Walking.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <sys/resource.h>

using namespace Dhaka;
using Timer = std::chrono::steady_clock;
static double ms(Timer::time_point since)
{
    return std::chrono::duration<double, std::milli>(Timer::now() - since).count();
}
static double p95(vector<double>& values)
{
    std::sort(values.begin(), values.end());
    return values.at((values.size() * 95 - 1) / 100);
}

int main(int argc, char** argv)
{
    assert(argc == 5);
    const int count = std::stoi(argv[3]);
    const bool day = string(argv[4]) == "day";
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, argv[2], argv[1]);
    vector<WalkSession> clients;
    vector<double> updates, db, joins;
    const int start = city.sim.clock;
    string first;
    for (int i = 0; i < count; ++i)
    {
        string token;
        std::cin >> token;
        auto t = Timer::now();
        auto id = store.login(token);
        assert(!id.empty());
        joins.push_back(ms(t));
        if (!i)
            first = id;
        auto& actor = store.player(id);
        if (string(argv[4]) != "spread")
            actor.avatar.center = Banasree::street(-53 + (i % 16) * 3, -7 - (i / 16) * 2);
        clients.push_back({actor});
    }
    const int steps = (day ? 1440 : 4) * ServerClock::TicksPerMinute;
    double slowest = 0;
    int late = 0;
    int64_t bytes = 0;
    for (int seq = 1; seq <= steps; ++seq)
    {
        auto t = Timer::now();
        int before = city.sim.clock, cups = city.shops.cups();
        clock.update(ServerClock::Step, [&](float dt) {
            for (auto& client : clients)
            {
                const auto direction = Banasree::axis((seq / 64) % 2 ? -1 : 1);
                assert(client.submit(WalkInput::make(seq, direction, false, false, seq % 96 == 0)));
                client.step(clock.completed + 1);
            }
            city.advance(dt);
        });
        store.advanceRides();
        store.expireTrades();
        if (before != city.sim.clock)
        {
            store.advanceBusiness();
            store.advanceEvents();
        }
        if (seq % ServerClock::Rate == 0)
            store.refreshRelease();
        if (before != city.sim.clock || city.shops.cups() != cups)
        {
            auto stamp = Timer::now();
            store.checkpoint();
            db.push_back(ms(stamp));
        }
        for (auto& client : clients)
        {
            auto frame = StreetFrame::around(client.player);
            // StreetPacket.h field sizes only. Unreal RPC and actor overhead
            // are deliberately excluded from the native bandwidth estimate.
            bytes += 8;
            for (auto& car : frame.traffic)
                bytes += 35 + (car.bus() ? 8 : 0);
            for (auto& person : frame.people)
                bytes += 36 + (person.leg == JourneyStage::Bargain ? 16 : 0);
            for (auto& other : clients)
                if ((client.player.origin() - other.player.origin()).length() <= 16)
                    (void)other.snapshot();
        }
        updates.push_back(ms(t));
        slowest = std::max(slowest, updates.back());
        late += updates.back() > 1000 * ServerClock::Step;
    }
    assert(city.sim.clock == start + steps / ServerClock::TicksPerMinute);
    if (day)
        assert(city.completedDays == uint64_t(start / 1440 + 1));
    double reconnect = 0;
    if (count)
    {
        clients.clear();
        store.logout(first);
        string token;
        std::cin >> token;
        auto stamp = Timer::now();
        assert(store.login(token) == first);
        reconnect = ms(stamp);
    }
    struct rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    std::cout << "{\"layout\":\"" << argv[4] << "\",\"players\":" << count
              << ",\"ticks\":" << steps << ",\"p95_ms\":" << p95(updates) << ",\"max_ms\":" << slowest
              << ",\"over_budget\":" << late << ",\"checkpoint_p95_ms\":" << p95(db)
              << ",\"rss_mib\":" << usage.ru_maxrss / 1048576. << ",\"login_p95_ms\":" << (count ? p95(joins) : 0)
              << ",\"rejoin_ms\":" << reconnect << ",\"street_Bps_per_player\":"
              << (count ? bytes * ServerClock::Rate / steps / count : 0) << "}" << std::endl;
}
