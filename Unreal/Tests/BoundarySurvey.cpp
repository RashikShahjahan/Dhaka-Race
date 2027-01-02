#include "BoundaryRoutes.h"
#include "Pavement.h"
#include "Life.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

// Each closest-spawn cell is convex. From the current spawn, find the
// first bisector where another spawn becomes closer. An endpoint-only
// comparison would miss the middle district on some long links.
static void survey(const City& city, int link)
{
    const auto& road = city.streets[link];
    V2 start = road.start, delta = road.end - start;
    int owner = city.nearestDistrict(start), last = city.nearestDistrict(road.end);
    double at = 0;
    for (size_t hop = 0; owner != last && hop < city.places.size(); ++hop)
    {
        double first = 1;
        int next = -1;
        auto p = city.places[owner].spawn;
        for (int i = 0; i < int(city.places.size()); ++i)
        {
            if (city.places[i].kind != "district") continue;
            auto q = city.places[i].spawn;
            double x = double(q.X) - p.X, y = double(q.Y) - p.Y;
            double denominator = 2 * (x * delta.X + y * delta.Y);
            if (denominator <= 0) continue;
            double cut = ((double(q.X) + p.X - 2 * start.X) * x +
                          (double(q.Y) + p.Y - 2 * start.Y) * y) / denominator;
            if (cut > at && cut < first)
            {
                first = cut;
                next = i;
            }
        }
        assert(next >= 0);
        std::cout << link << ',' << city.places[owner].name << ',' << city.places[next].name
                  << ',' << first * road.length / Units << '\n';
        owner = next;
        at = first;
    }
    assert(owner == last);
}

// Distances along the road, in separate half strips on either side
// of the kerb. A gap has meaning only between trees on the same side.
static void streetscape(const Game& g, const Boundary::Route& route)
{
    const auto& c = g.city;
    const auto& road = c.streets.at(route.link);
    auto middle = route.point(road, (route.walkStart + route.walkEnd) / 2, true);
    for (int side : {-1, 1})
    {
        vector<float> trees;
        vector<int> roofs;
        for (size_t j = 0; j < c.sites.size(); ++j)
        {
            const auto& site = c.sites[j];
            auto d = site.point - middle;
            float along = d.dot(road.along) / Units;
            float across = side * d.dot(road.along.side()) / Units;
            if (std::abs(along) > 40 || across <= 0 || across > 25) continue;
            if (site.model == 17 || site.model == 18) trees.push_back(along);
            if (site.model >= 1 && site.model <= 7) roofs.push_back(c.buildings.at(j).course);
        }
        std::sort(trees.begin(), trees.end());
        std::cout << route.link << ',' << side << ',' << int(road.style) << ',' << trees.size() << ',';
        for (size_t i = 0; i < trees.size(); ++i) std::cout << (i ? " " : "") << trees[i];
        std::cout << ',' << roofs.size() << ',';
        for (size_t i = 0; i < roofs.size(); ++i) std::cout << (i ? " " : "") << roofs[i];
        std::cout << '\n';
    }
}

static void obstacles(const City& city, int link)
{
    const auto& r = city.streets.at(link);
    for (const auto& site : city.sites)
    {
        if ((site.point - r.start).length() > r.length + 6) continue;
        streetFootprints(city, site, [&](V2 p, V2 axis, float width, float depth)
        {
            for (float offset : {WalkingOffset, .20f, .44f})
            {
                int first = -1, last = -1;
                for (int i = 0; i * .1f * Units < r.length; ++i)
                {
                    V2 d = r.start + r.along * (i * .1f * Units) - r.along.side() * (r.width + offset) - p;
                    float x = std::max(0.f, std::abs(d.dot(axis.side())) - width);
                    float z = std::max(0.f, std::abs(d.dot(axis)) - depth);
                    if (x*x + z*z >= .071f * .071f) continue;
                    if (first < 0) first = i;
                    last = i;
                }
                if (first >= 0)
                    std::cout << link << ',' << offset << ',' << (&site - city.sites.data()) << ',' << site.model
                              << ',' << first * .1f << ',' << last * .1f << '\n';
            }
        });
    }
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game game;
    game.start(argv[1]);
    std::cout << "link,from,to,cross_m\n";
    for (int i = 0; i < int(game.city.streets.size()); ++i) survey(game.city, i);
    std::cout << "link,side,street_style,trees,tree_positions_m,buildings,roof_courses\n";
    for (const auto& route : Boundary::routes) streetscape(game, route);
    std::cout << "link,kerb_offset,site,model,first_m,last_m\n";
    for (int link : {107057, 114431, 87117}) obstacles(game.city, link);
}
