#pragma once
#include "Life.h"

namespace Dhaka::TrafficPreview
{
// A controlled queue opposite the Uttara stand. Use one real corridor
// for all three vehicles so the pickup and following gaps are repeatable.
inline void queue(Game& game, int seconds)
{
    auto& transport = game.transport;
    transport.traffic.clear();
    game.player.trafficOrigin = game.avatar.center;
    transport.refreshIn = 2;
    constexpr float stop = 2674.46f;
    auto approach = [&](int model, float behind)
    {
        Vehicle v{1466, model, 1, stop - behind};
        v.pos = game.city.followStreet(game.population.corridorRoute(v.route), v.distance, 1, TravelWay::Lane, v.dir);
        v.driver.velocity = 2;
        if (v.bus())
        {
            v.driver.pickup = stop;
            v.riders = 8;
        }
        transport.traffic.push_back(v);
    };
    approach(30, 1);
    approach(38, 19);
    approach(TrafficMotorcycle, 36);
    for (int i = 0; i < seconds * 8; ++i)
        transport.trafficStep(.125f, (game.sim.clock % 1440) * 60 + i * .125f, true);
}
}
