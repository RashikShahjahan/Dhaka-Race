#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

// Report existing misses without turning a detour into a pass for the
// original line. Keep the 800-tick reading even when the return takes longer.
static vector<V2> walk(Game& g, int link, int start, float offset, bool enabled, int omitted = -1)
{
    StreetReplay replay;
    replay.begin(g, "day");
    auto& pass = g.scene.outer;
    pass.lane = pass.horizon = enabled;
    pass.fit(g.city);
    const auto& road = g.city.streets.at(link);
    auto f = road.along;
    auto origin = road.start + f * (start * Units) - f.side() * (offset < 0 ? -road.width + offset : road.width + offset);
    g.explore(g.city.nearestDistrict(origin));
    g.avatar.center = origin;
    g.avatar.shoulder = -1;
    Request input{1440, 900};
    input.Dt = .05f;
    input.Vertical = 1;
    vector<V2> path;
    int turn = 0, off = 0, stationary = 0;
    float lateral = 0;
    for (int step = 1; step <= 1600; ++step)
    {
        auto previous = g.avatar.center;
        g.avatar.yaw = f.yaw() + (turn ? 180 : 0);
        g.tick(input);
        V2 p = g.avatar.center;
        path.push_back(p);
        if (step <= 800)
        {
            if (!off && g.city.streetHeight(p) != PavingHeight) off = step;
            stationary += (p - previous).length() < .0001f;
            lateral = std::max(lateral, std::abs((p - origin).dot(f.side())) / Units);
        }
        if (!turn && (p - origin).length() >= 24 * Units) turn = step;
        if (turn && step == turn * 2) break;
        if (!turn && step == 800) break;
    }
    int cap = std::min(800, int(path.size()));
    float error = (path[cap-1] - origin).length() / Units;
    std::cout << link << ',' << start << ',' << offset << ',' << enabled << ',' << cap << ',' << error
              << ',' << turn << ',' << off << ',' << stationary << ',' << lateral << ',' << path.size()
              << ',' << (path.back() - origin).length() / Units << ',' << (turn && turn*2 == cap && error < 1 && !off) << ',' << omitted
              << std::endl;
    return path;
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game g;
    g.start(argv[1]);
    std::cout << "link,start_m,kerb_offset,outer_enabled,steps,end_m,turn,first_off_paving,stationary,max_side_m,"
                 "extended_steps,extended_end_m,pass_at_cap,omitted_site\n";
    for (auto [link, start] : {std::pair{107057,11}, {107057,14}, {107057,16}, {107057,18},
                              {114431,36}, {114431,43}, {114431,68}, {87117,12}, {87117,29}})
        for (float offset : {WalkingOffset, .20f, .44f})
        {
            auto a = walk(g, link, start, offset, false);
            auto b = walk(g, link, start, offset, true);
            assert(a.size() == b.size());
            for (size_t i = 0; i < a.size(); ++i) assert((a[i] - b[i]).length() == 0);
        }

    // Retain both G57 right-side paving misses too. Negative = right.
    for (auto [link, start] : {std::pair{87117,12}, {86881,37}})
        for (bool enabled : {false, true}) walk(g, link, start, -WalkingOffset, enabled);

    // Counterfactuals run last, on a separate in-memory city. Omit one
    // site from its block index, leaving all other collision in place.
    // This changes rendering as well. Never persist this world.
    for (auto [link, site] : {std::pair{107057,125105}, {114431,263940}, {87117,307782}})
    {
        Game isolated;
        isolated.start(argv[1]);
        size_t removed = 0;
        for (auto& entry : isolated.city.blocks) removed += std::erase(entry.second.sites, site);
        assert(removed);
        for (int start : link == 107057 ? vector<int>{11,14,16,18} :
                         link == 114431 ? vector<int>{36,43} : vector<int>{12})
            walk(isolated, link, start, WalkingOffset, true, site);
    }
}
