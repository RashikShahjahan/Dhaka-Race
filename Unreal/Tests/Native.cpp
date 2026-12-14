#include "Life.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>

using namespace Dhaka;

// Check each link once, including short bends, transitions and distant districts.
static void validateRoads(Game& g)
{
    assert(g.edges.size() == 3 * 140255);
    const int first = g.nextRoad;
    for (int i = 0; i < int(g.edges.size());)
    {
        Block batch;
        for (; i < int(g.edges.size()) && batch.edges.size() < 1024; i += 3)
            batch.edges.push_back(i);
        g.roadMesh(batch);
        const auto& m = g.meshes.at(batch.road);
        size_t n = batch.edges.size() * 8;
        assert(m.verts.size() == n && m.uv.size() == n && m.roadSize.size() == n);
        assert(m.colors.size() == n && m.normals.size() == n && m.tris.size() == n * 3 / 2);
        for (size_t k = 0; k < n; k += 8)
        {
            int edge = batch.edges[k / 8];
            float w = roadWidth(g.edges[edge + 2]);
            assert(m.roadSize[k].X == -w && m.roadSize[k + 4].X == w);
            assert(m.verts[k].Y < m.verts[k + 4].Y);
            assert((m.colors[k].R > 0) == (g.graph[g.edges[edge]].size() > 2));
            assert((m.colors[k].G > 0) == (g.graph[g.edges[edge + 1]].size() > 2));
            for (size_t j : {k, k + 4})
            {
                assert(m.uv[j].Y < m.uv[j + 1].Y && m.uv[j + 3].Y < m.uv[j + 2].Y);
                assert(m.uv[j].X < 0 && m.uv[j + 2].X > 0);
            }
        }
        g.meshes.erase(batch.road);
    }
    g.nextRoad = first;
}

static void validateWaterView(Game& g)
{
    g.screen = {1440, 900};
    g.center = {-184.47f, 482.4f};
    g.view(at(g.center, .33f), 78, 15, .76f, false);
    assert(g.waterInView());
    g.inside = true;
    assert(!g.waterInView());
    g.inside = false;
    g.view(at(g.center), 0, 90, 10, true);
    assert(!g.waterInView());
    g.explore(g.home);
}

static void validateDividedRoad()
{
    // Opposite directions in neighbouring blocks, eight map metres apart.
    Game g;
    g.nodes = {{196, 0}, {196, 80}, {204, 80}, {204, 0}};
    g.graph = {{1}, {0}, {3}, {2}};
    g.edges = {0, 1, 3, 2, 3, 3};
    g.junctionWidth.assign(4, roadWidth(3));
    auto& west = g.blocks[{0, 0}];
    auto& east = g.blocks[{1, 0}];
    west.edges = {0};
    east.edges = {3};
    g.roadMesh(west);
    g.roadMesh(east);
    const auto& a = g.meshes.at(west.road);
    const auto& b = g.meshes.at(east.road);
    assert(a.roadSize[4].Y < 0 && b.roadSize[4].Y < 0);
    assert(a.verts[4].X < 16 && b.verts[4].X > 16);
    assert(std::abs(a.verts[7].X - (196 * Units - roadWidth(3))) < .001f);
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    validateDividedRoad();
    Game g;
    g.start(argv[1], argv[2]);
    assert(g.clock == 480 && g.people.size() == 12614 && g.totals[Travel] == 1281);
    assert(g.places.size() == 201 && g.sites.size() == 506515 && g.nodes.size() == 121923);
    validateRoads(g);
    validateWaterView(g);
    assert(detailLevel(400, 2) == 0 && detailLevel(200, 0) == 1 && detailLevel(100, 0) == 2);
    for (uint8_t previous : {0, 1})
    {
        assert(detailLevel(300, previous) == previous);
        assert(detailLevel(145, previous + 1) == previous + 1);
    }
    for (const auto& [id, mesh] : g.meshes)
    {
        int base = streetModel(id);
        if (base == id)
            continue;
        assert(!mesh.tris.empty() && mesh.tris.size() < g.meshes.at(base).tris.size());
        assert(mesh.uv.empty() == g.meshes.at(base).uv.empty() && !g.images.count(id));
    }
    assert(g.images.at(-3).side == 192 && g.images.at(-4).side == 192);
    for (int i = 50; i < 106; ++i)
        assert(g.meshes.at(i).weights.size() == g.meshes.at(i).verts.size());
    for (auto v : g.bones)
        assert(std::isfinite(v.dot(v)));
    for (auto& [id, m] : g.meshes)
        for (auto& w : m.weights)
            for (auto weight : w)
                assert(weight < 32768);
    Request input{1280, 720};
    input.Dt = 1.f / 60;
    auto validate = [&]()
    {
        g.tick(input);
        assert(!g.draws.empty() && !g.labels.empty() && !g.hits.empty());
        for (auto& d : g.draws)
        {
            assert(g.meshes.count(d.Id) && std::isfinite(d.Origin.dot(d.Origin)));
            assert(!d.Texture || g.images.count(d.Texture));
            assert(d.pose < 256);
        }
    };
    auto key = [&](int k)
    {
        Request e{};
        e.Kind = 1;
        e.Key = k;
        g.event(e);
        validate();
    };
    auto click = [&](string text)
    {
        for (auto it = g.labels.rbegin(); it != g.labels.rend(); ++it)
            if (it->caption == text)
            {
                auto b = it->Area;
                Request e{};
                e.X = b.X + b.W * .5f;
                e.Y = b.Y + b.H * .5f;
                e.Kind = 2;
                g.event(e);
                e.Kind = 4;
                g.event(e);
                validate();
                return;
            }
        std::cerr << "Missing button " << text << "\n";
        std::abort();
    };
    validate();
    assert(renderPercent(0, 1280, 720) == 100 && renderPercent(0, 2880, 1800) == 80);
    assert(renderPercent(0, 7680, 4320) == 50);
    input.Width = 2880;
    input.Height = 1800;
    key(7);
    assert(g.panel == Panel::Settings);
    for (int choice : RenderScales)
    {
        click(choice ? to_string(choice) + "%" : "Auto");
        assert(g.renderScale == choice && g.screen.X == 2880 && g.screen.Y == 1800);
        assert(renderPercent(g.renderScale, g.screen.X, g.screen.Y) == (choice ? choice : 80));
    }
    click("Auto");
    click("Resume");
    assert(!g.renderScale && g.panel == Panel::None);
    input.Width = 1280;
    input.Height = 720;
    validate();
    auto t = std::chrono::steady_clock::now();
    size_t actors = 0;
    for (int i = 0; i < 600; ++i)
    {
        g.tick(input);
        actors += std::count_if(g.draws.begin(), g.draws.end(), [](auto& d) { return d.pose >= 0; });
    }
    auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    std::cout << "Native simulation + scene submission data, 600 frames: " << ms / 600 << " ms/frame, "
              << actors / 600 << " people, " << g.draws.size() << " visible objects (excludes Unreal and GPU)\n";
    V2 start = g.center;
    input.Vertical = 1;
    for (int i = 0; i < 30; ++i)
        validate();
    input.Vertical = 0;
    assert((start - g.center).length() > .025f);
    key(13);
    int stop = g.clock;
    for (int i = 0; i < 30; ++i)
        validate();
    assert(g.clock == stop);
    key(13);
    click("Citywide");
    assert(g.zoom >= 1000);
    auto place = g.places[g.home].spawn;
    auto uv = g.project(at(place));
    assert((g.ground(uv) - place).length() < .001f);
    g.mapClick(uv, true);
    validate();
    assert(g.zoom < 1);
    click("Home");
    assert(g.inside);
    click("Activities");
    click("Read a novel   50 min");
    assert(g.family[0].current()->kind == Read);
    assert(!g.movement[0].path.empty());
    for (int i = 0; i < 300; ++i)
        validate();
    assert(g.movement[0].path.empty() && g.draws[g.draws.size() - 2].pose >= 6 * 32);
    click("Plans   1");
    click("Cancel");
    key(7);
    g.autonomy = false;
    assert(g.add(0, g.make(Sleep)) && g.add(1, g.make(Nap)) && g.waiting(1));
    g.minute();
    assert(g.family[1].current()->elapsed == 0);
    g.cancel(0, 0);
    g.cancel(1, 0);
    assert(g.add(0, g.make(Meal)) && !g.add(1, g.make(Read)));
    assert(g.available() < g.funds);
    g.cancel(0, 0);
    auto trip = g.make(Trip, g.home);
    assert(trip.cost > 0 && g.add(0, trip));
    for (int i = 0; i < 6; ++i)
        g.minute();
    assert(g.pending() == 0);
    validate();
    auto paused = g.clock;
    g.minute();
    assert(g.clock == paused);
    assert(g.save());
    g.answer(true);
    assert(g.pending() < 0);
    assert(g.restore() && g.pending() == 0);
    int funds = g.funds;
    g.answer(false);
    g.cancel(0, 0);
    assert(g.funds == funds - trip.cost);
    validate();
    click("Explore 3D");
    click("Find a walker");
    assert(g.tracked >= 0);
    click("See day");
    click("Next");
    click("Follow in 3D");
    key(7);
    key(10);
    assert(g.panel == Panel::Search);
    key(7);
    size_t fullTriangles = 0, drawnTriangles = 0;
    int levels[3]{};
    for (int i = 0; i < int(g.places.size()); ++i)
    {
        g.explore(i);
        validate();
        for (const auto& d : g.draws)
        {
            const int base = streetModel(d.Id);
            if (base < 1 || base > 20)
                continue;
            assert(d.Texture == (g.images.count(base) ? base : 0));
            fullTriangles += g.meshes.at(base).tris.size() / 3;
            drawnTriangles += g.meshes.at(d.Id).tris.size() / 3;
            ++levels[d.Id == base ? 0 : d.Id / 100 - 6];
        }
    }
    assert(levels[0] && levels[1] && levels[2] && drawnTriangles < fullTriangles);
    std::cout << "Street scenery at 201 spawns: " << drawnTriangles << " of " << fullTriangles
              << " full-detail triangles, instances by level " << levels[0] << ", " << levels[1] << ", "
              << levels[2] << "\n";
    g.explore(g.home);
    validate();
    click("Run a bus line");
    click("Run a bus line");
    assert(g.planning);
    g.mapClick(g.project(at(g.places[g.home].point * Units)), false);
    assert(g.firstStop == g.closest(g.places[g.home].point));
    for (int i = 0; i < int(g.places.size()); ++i)
    {
        g.preview = g.path(g.closest(g.places[g.home].point), g.closest(g.places[i].point));
        if (!g.preview.nodes.empty() && g.preview.length() >= 300 && g.preview.length() < 5000)
            break;
    }
    assert(!g.preview.nodes.empty());
    V2 end = g.nodes[g.preview.nodes.back()] * Units;
    g.mapClick(g.project(at(end)), false);
    validate();
    assert(!g.preview.nodes.empty() && g.preview.length() >= 300);
    click("Launch   Tk " + to_string(240 + int(std::ceil(g.preview.length() * .08f))));
    assert(g.buses.size() == 1 && !g.planning);
    g.speed = 0;
    for (int i = 0; i < 100 && g.buses[0].trips < 2; ++i)
        g.minute();
    assert(g.buses[0].trips == 2 && g.buses[0].earnings > 0);
    int earnings = g.buses[0].earnings;
    assert(g.save());
    g.buses.clear();
    assert(g.restore() && g.buses.size() == 1 && g.buses[0].earnings == earnings);
    for (int day = 0; day < 7; ++day)
    {
        g.clock = day * 1440;
        g.planDay();
        for (int m = 0; m < 1440; m += 30)
        {
            g.clock = day * 1440 + m;
            g.updatePeople();
            assert(std::accumulate(g.totals, g.totals + 8, 0) == int(g.people.size()));
        }
    }
    for (int i = 0; i < int(g.people.size()); i += 127)
    {
        g.tracked = i;
        validate();
    }
    g.tracked = -1;
    g.inside = true;
    for (int palette = 0; palette < 3; ++palette)
        for (int flags = 0; flags < 32; ++flags)
        {
            g.palette = palette;
            g.upgrades = flags & 27;
            validate();
        }
    for (int k = Cook; k <= Tea; ++k)
    {
        g.family[0].queue = {g.make(Task(k), 0)};
        validate();
        if (k == Trip)
        {
            for (int i = 0; i < 6; ++i)
                g.minute();
            validate();
            g.answer(true);
        }
    }
    std::ofstream(argv[2]) << "DhakaNative1 999999";
    assert(!g.restore());
    std::cout << "Passed city, input, animation, route, household, weekly schedules and save checks\n";
}
