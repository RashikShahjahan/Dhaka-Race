// Write a fresh, isolated starting save. No movement, hints or answers.
#include "Banasree.h"
#include "BoundaryRoutes.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

int main(int argc, char** argv)
{
    if (argc != 5) throw std::invalid_argument("archive userDir route day|rain");
    const string route = argv[3], weather = argv[4];
    const auto folder = std::filesystem::path(argv[2]) / "Saved" / "SaveGames";
    if (!std::filesystem::create_directories(folder))
        throw std::runtime_error("Use a fresh review directory");
    const auto file = (folder / "Solo.sav").string();
    Game g;
    g.start(argv[1]);
    StreetReplay setup;
    setup.begin(g, weather); // Character, clock and parked car only.
    if (route != "home")
    {
        V2 point{};
        float yaw = 0;
        if (route == "turn")
        {
            point = V2{1163, 9660} * Units;
            yaw = 180;
        }
        else
        {
            struct Start { const char* code; int link; int metres; float offset; };
            const Start starts[] = {
                {"s11",107057,11,-.32f}, {"s14",107057,14,-.32f},
                {"s16",107057,16,-.32f}, {"s18",107057,18,-.32f},
                {"u36",114431,36,-.32f}, {"u43",114431,43,-.32f},
                {"p12",87117,12,-.32f}, {"r12",87117,12,.32f}, {"r37",86881,37,.32f}
            };
            bool found = false;
            for (auto start : starts)
                if (route == start.code)
                {
                    const auto& road = g.city.streets.at(start.link);
                    point = road.start + road.along * (start.metres * Units) +
                        road.along.side() * (start.offset + (start.offset < 0 ? -road.width : road.width));
                    yaw = road.along.yaw();
                    found = true;
                }
            for (int index : {5,16,19})
                if (route == "b" + std::to_string(index))
                {
                    const auto& leg = Boundary::routes[index-1];
                    const auto& road = g.city.streets.at(leg.link);
                    point = leg.point(road, leg.walkStart);
                    yaw = road.along.yaw();
                    found = true;
                }
            if (!found) throw std::invalid_argument("Unknown route");
        }
        g.explore(g.city.nearestDistrict(point));
        g.avatar.center = point;
        g.avatar.yaw = yaw;
        g.sim.clock = weather == "rain" ? 67210 : 480;
        g.sim.weather = weatherAt(g.sim.clock);
        g.population.planDay();
        g.population.updatePeople();
    }
    g.saves.saveFile = file;
    if (!g.save()) throw std::runtime_error("Cannot write review start");
    Game check;
    check.start(argv[1], file);
    if (!check.household.solo() || check.avatar.inside != (route == "home") ||
        check.sim.clock != g.sim.clock || (check.avatar.center - g.avatar.center).length() > .001f ||
        check.avatar.yaw != g.avatar.yaw || check.avatar.driving)
        throw std::runtime_error("Start did not survive reload");
    std::cout << route << " minute " << check.sim.clock << " rain " << check.sim.weather.rain
              << " at " << check.avatar.center.X << " " << check.avatar.center.Y
              << " yaw " << check.avatar.yaw << std::endl;
}
