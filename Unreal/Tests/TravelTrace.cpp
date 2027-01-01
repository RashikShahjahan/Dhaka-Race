#include "Banasree.h"
#include <cstdio>

using namespace Dhaka;

static void vehicle(const Vehicle& car)
{
    const auto& d = car.driver;
    std::printf("V %d %d %d %a %a %a %a %a %a %a %a %a %d %d %d %d %d %d\n",
                car.route, car.model, car.sign, car.distance, car.pos.X, car.pos.Y, car.dir.X, car.dir.Y,
                d.velocity, d.waiting, d.dwell, d.shift, d.junction, int(d.brake), d.indicator,
                d.braking, d.schoolRun, car.riders);
}

// Separate the player's motion and the service state from the eye position.
// Stream exact floats so the driver can compare two builds without tolerances.
int main(int argc, char** argv)
{
    if (argc != 5)
        return 2;
    auto* eyes = std::fopen(argv[4], "w");
    if (!eyes)
        return 1;
    Game game;
    game.start(argv[1]);
    game.performanceMode = false;
    StreetReplay replay;
    replay.shoulders = true;
    replay.begin(game, argv[2]);
    Request request{1440, 900};
    while (!game.quit)
    {
        replay.input(game, request);
#ifndef DHAKA_G42_BASELINE
        // Keep the route cache warm, but leave the extra bays empty.
        if (string(argv[3]) == "control")
        {
            game.scene.fitStops();
            game.scene.stopGroups.clear();
        }
#endif
        game.tick(request);
        replay.camera(game);
        if (game.quit)
            break;
        const auto& a = game.avatar;
        std::printf("%d %d %d %a %a %a %a %a %d %d %d\n", replay.frame, game.sim.clock, int(replay.leg),
                    a.center.X, a.center.Y, a.yaw, a.velocity.X, a.velocity.Y, a.driving, a.bus, int(a.transfer.phase));
        vehicle(game.player.sedan);
        for (const auto& car : game.transport.shuttles)
            vehicle(car);
        for (const auto& car : game.transport.traffic)
            vehicle(car);
        for (const auto& b : game.transport.buses)
        {
            std::printf("B %a %d %d %d %a %a %d", b.distance, b.sign, b.riders, b.trips, b.driver.velocity,
                        b.driver.dwell, b.earnings);
            for (int n : b.waiting)
                std::printf(" %d", n);
            std::printf(" /");
            for (int n : b.passengers)
                std::printf(" %d", n);
            std::puts("");
        }
        auto p = game.scene.camera.Position;
        std::fprintf(eyes, "%d %a %a %a\n", replay.frame, p.X, p.Y, p.Z);
    }
    bool failed = std::ferror(eyes) || std::ferror(stdout);
    return std::fclose(eyes) || std::fflush(stdout) || failed;
}
