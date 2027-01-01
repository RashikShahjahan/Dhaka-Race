#include "Banasree.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

static void verifyLayout(const City& city)
{
    std::map<int, int> counts;
    for (const auto& site : city.sites)
    {
        if (!skylineBase(site.model))
            continue;
        ++counts[site.model];
        assert(site.solid());
        V2 f = forward(site.yaw);
        for (float z = -.5f; z <= .5f; z += .0625f)
            for (float x : {-.5f, 0.f, .5f})
                assert(city.streetHeight(site.point + f * (z*site.d) + f.side() * (x*site.w)) == PavingHeight);
    }
    float tallest = 0;
    for (int id = 30; id <= 42; ++id)
        tallest = std::max(tallest, city.meshes.at(id).size.Y * Vehicle::scaleFor(id));
    for (const auto& [tile, block] : city.blocks)
        for (const auto& part : block.spans)
        {
            ++counts[part.model];
            const auto& mesh = city.meshes.at(part.model);
            assert(part.length > 0 && !mesh.tris.empty());
            if (part.model == RailCrossing)
            {
                assert(isAsphalt(part.origin.Y) && mesh.size.Y <= .012f);
                continue;
            }
            float bottom = part.origin.Y + mesh.pivot.Y;
            assert(bottom > PavingHeight + tallest && bottom > 1.8f);
        }
    assert(city.viaducts.size() == 3 && counts[MetroDeck] > 150 && counts[FlyoverDeck] > 100);
    assert(counts[ViaductPier] > 150 && counts[ViaductPier] == counts[PierCap]);
    assert(counts[Footbridge] >= 2 && counts[BridgeStairs] == 2 * counts[Footbridge]);
    assert(counts[RailCrossing] >= 2 && counts[RailGate] == 2 * counts[RailCrossing]);
    int towers = 0;
    for (const auto& plan : city.buildings)
        if (plan.minaret())
        {
            ++towers;
            assert(plan.floors <= 3 && !plan.roofDetail(0));
        }
    assert(counts[LakeArch] >= 20 && towers > 400);
    std::cout << counts[MetroDeck] << " metro spans, " << counts[FlyoverDeck] << " flyover spans, "
              << counts[ViaductPier] << " piers, " << counts[Footbridge] << " footbridges, "
              << counts[RailCrossing] << " rail crossings, " << counts[LakeArch] << " waterfront arches, "
              << towers << " minarets\n";
}

// Both the seat-height forward sightline and the standard chase camera
// must stay clear while the car passes the closest columns and landings.
static void drive(Game& g, int street, float fraction, int model)
{
    const auto& road = g.city.streets.at(street);
    auto& car = g.player.sedan;
    StreetReplay driver;
    driver.leg = StreetReplay::Drive;
    V2 centre = road.start + road.along * (fraction * road.length);
    for (int sign : {-1, 1})
    {
        V2 f = road.along * sign;
        car = {};
        car.model = 38;
        car.dir = f;
        car.pos = centre - f * 1.75f;
        Request input{1440, 900};
        input.Dt = .1f;
        input.Vertical = 1;
        bool seen = false;
        for (int i = 0; i < 80 && (car.pos - centre).dot(f) < 1.75f; ++i)
        {
            g.player.drive(input);
            assert(car.driver.velocity > 0);
            if (i % 5) continue;
            g.scene.drawWorld();
            V3 camera = g.scene.camera.Position;
            // Use the right-hand seat and windshield pitch from Road 5.
            driver.camera(g);
            V3 eye = g.scene.camera.Position;
            V3 ahead = eye + at(f*4);
            V2 pixel = g.scene.project(ahead);
            assert(pixel.X > 0 && pixel.X < g.scene.screen.X && pixel.Y > 0 && pixel.Y < g.scene.screen.Y);
            for (auto& d : g.scene.draws)
            {
                if (!skylineModel(d.Id) && d.Id != Northwest::Soffit && d.Id != Northwest::StairRoof) continue;
                assert(d.Texture == Frontage);
                seen |= d.Id == model;
                const auto& m = g.city.meshes.at(d.Id);
                for (int j = 0; j <= 100; ++j)
                {
                    float t = j * .01f;
                    for (V3 p : {eye + (ahead-eye)*t, eye + (camera-eye)*t})
                    {
                        V3 delta = p - d.Origin;
                        float y = delta.Y/d.Y.Y - m.pivot.Y;
                        if (y < -.02f || y > m.size.Y + .02f) continue;
                        auto outside = [&](V3 axis, float pivot, float size)
                        {
                            return std::abs(delta.dot(axis)/axis.dot(axis) - pivot) > .5f * size + .015f;
                        };
                        assert(outside(d.X, m.pivot.X, m.size.X) || outside(d.Z, m.pivot.Z, m.size.Z));
                    }
                }
            }
        }
        assert(seen && (car.pos - centre).dot(f) >= 1.75f);
    }
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    Game g;
    g.start(argv[1], "", false, false);
    verifyLayout(g.city);
    g.explore(g.city.home);
    g.avatar.driving = true;
    g.scene.screen = {1440,900};
    g.transport.buses.clear();
    g.transport.traffic.clear();
    for (int minute : {431, 67149})
    {
        g.avatar.zoom = 1.55f;
        g.sim.clock = minute;
        g.sim.weather = weatherAt(minute);
        drive(g, 956, .5f, MetroDeck);
        drive(g, 12003, .5f, FlyoverDeck);
        drive(g, 101333, .75f, Footbridge);
        drive(g, 20400, .8f, RailCrossing);
        drive(g, 15276, .5f, LakeArch);
    }
    g.avatar.zoom = 1.95f;
    drive(g, 956, .5f, MetroDeck);
    drive(g, 12003, .5f, FlyoverDeck);
    drive(g, 101333, .75f, Footbridge);
    g.avatar.zoom = 1.55f;
    g.avatar.center = V2{-1816, 3112} * Units;
    g.avatar.yaw = 165.27f;
    auto train = [&](int minute, float fraction)
    {
        g.sim.clock = minute;
        g.sim.fraction = fraction;
        g.scene.drawWorld();
        vector<V2> points;
        for (auto& d : g.scene.draws)
            if (d.Id == MetroCab || d.Id == MetroCoach)
            {
                assert(std::abs(d.Origin.Y - DeckHeight - .282f) < .001f);
                points.push_back(d.Origin.flat());
            }
        return points;
    };
    auto a = train(431, 0), b = train(431, .1f);
    assert(a.size() == 4 && b.size() == 4 && train(80, 0).empty());
    for (int i = 0; i < 4; ++i)
    {
        assert(std::abs((a[i]-b[i]).length() - 21.6f*Units) < .02f);
        if (i)
            assert(std::abs((a[i]-a[i-1]).length() - 2.08f) < .01f);
    }
    // Reuse the seat and chase rays for the dressed Mirpur spans,
    // the proposed stair covers in Kafrul and the unseen metro link.
    for (bool study : {false,true})
    {
        g.scene.northwest.study = study;
        g.scene.northwest.fit(g.city);
        for (int minute : {431,67149})
        {
            g.sim.clock = minute;
            g.sim.weather = weatherAt(minute);
            for (float zoom : {1.55f,1.95f})
            {
                g.avatar.zoom = zoom;
                if (study)
                {
                    drive(g, 101333, .75f, Northwest::StairRoof);
                    drive(g, 950, .5f, Northwest::Soffit);
                }
                else
                    drive(g, 999, .25f, Northwest::Soffit);
            }
        }
    }
    std::cout << "G50 passed, 24 additional drives under Mirpur, Kafrul and Shewrapara structures\n";
    std::cout << "G16 passed, 26 drives, seat and chase sightlines, train spacing, motion and night service\n";
}
