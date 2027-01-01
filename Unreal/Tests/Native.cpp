#include "Road5.h"
#include "Life.h"
#include "Palette.h"
#include "InterfaceArt.h"
#include "Pavement.h"
#include "StreetContact.h"
#include "RoomLayout.h"
#include "Food.h"
#include "CheckApartment.h"
#include "InteriorPreview.h"
#include "GuidePreview.h"
#include "Rickshaw.h"
#include "../Source/DhakaRig/Studio.h"
#include "../Source/DhakaRig/Leads.h"
#include "CastPortrait.h"
#include "CastPose.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>

using namespace Dhaka;

static void validateCast(int design, const Mesh& model, bool street = false)
{
    const auto count = model.verts.size();
    assert(count && model.weights.size() == count && model.normals.size() == count);
    assert(model.colors.size() == count && model.dye.size() == count && model.uv.size() == count);
    assert(!model.tris.empty() && model.tris.size() % 3 == 0);
    for (int index : model.tris)
        assert(size_t(index) < count);
    int joints[16]{}, finishes[Cast::Abaya + 1]{};
    int digits[2][5]{};
    int palmPoles[2]{};
    float thumbDepth = 100;
    const float angle = Cast::fingers(1, Carry::Phone, 1, false, false, 0).thumb;
    bool sharedHem = false, sharedKnee = false;
    const bool saree = design < FirstVendor && design % 8 == 0;
    const bool covered = street && design == 22;
    const bool lungi = street && (design == 5 || design == 29);
    const bool scarf = saree || (!covered && design < FirstVendor && design % 4 == 2);
    int ends = 0;
    bool sandal = false, satchel = false, belt = false;
    bool edges[2]{};
    float tail = 200;
    float hem = 200, trouserTop = 0;
    float crown = 0, chin = 200, floor = 200;
    for (size_t i = 0; i < count; ++i)
    {
        const auto n = model.normals[i], p = model.verts[i];
        const auto sweep = model.uv[i];
        assert(std::abs(sweep.X) <= 1 && sweep.Y >= 0 && sweep.Y <= 1);
        assert(std::abs(n.dot(n) - 1) < .002f && std::isfinite(p.dot(p)));
        int sum = 0;
        for (auto w : model.weights[i])
        {
            assert((w >> 11) < 16);
            if (w & 2047)
                ++joints[w >> 11];
            sum += w & 2047;
        }
        assert(sum == 2047);
        int part = int(model.dye[i].X);
        if (part == Cast::Skin && !model.dye[i].Y && (model.weights[i][0] >> 11) == 8 + (p.X > 0))
        {
            const V3 centre{.187f, .708f, -.014f};
            const V3 delta = V3{std::abs(p.X), p.Y, p.Z} - centre;
            if (delta.dot(delta) < 1.e-12f)
                ++palmPoles[p.X > 0];
        }
        if (part == Cast::Scarf && model.dye[i].Y != 2)
        {
            if (sweep.X == 0 && sweep.Y == 0)
                ++ends;
            tail = std::min(tail, 100 * p.Y);
            if (sweep.X == 0 || sweep.X == 1)
                edges[int(sweep.X)] = true;
            for (auto w : model.weights[i])
                assert(!(w & 2047) || (w >> 11) <= 1);
        }
        // A belt bound to the thigh bows with each stride. Unlike the
        // loose shirt hem, it and its buckle must follow only the pelvis.
        if (street && design == 21 && p.Y >= .86f && p.Y <= .91f &&
            (part == Cast::Metal || (part == Cast::Plain && p.Z < 0)))
        {
            assert(model.weights[i][0] == 2047);
            belt |= part == Cast::Plain;
        }
        if (part == Cast::Skin && (model.weights[i][0] >> 11) >= 14)
            sandal = true;
        if (part == Cast::Plain && p.Z > .16f && p.Y < 1.02f && (model.weights[i][0] >> 11) == 1)
            satchel = true;
        if (part == Cast::Saree || part == Cast::Abaya || part == Cast::Lungi)
        {
            const auto& w = model.weights[i];
            if (100 * p.Y < (lungi ? 28 : 17) && (w[0] & 2047) && (w[3] & 2047))
            {
                assert((w[0] >> 11) == 12 && (w[3] >> 11) == 13);
                sharedHem = true;
            }
            if ((w[0] & 2047) && (w[1] & 2047) && (w[2] & 2047) && (w[3] & 2047))
            {
                assert((w[0] >> 11) == 12 && (w[1] >> 11) == 10 && (w[2] >> 11) == 11 && (w[3] >> 11) == 13);
                assert(p.Y > .42f && p.Y < .61f);
                sharedKnee = true;
            }
        }
        if ((street && design == 21 && part == Cast::Main) || part == Cast::Trim ||
            part == Cast::Saree || part == Cast::Abaya || part == Cast::Lungi)
            hem = std::min(hem, 100 * p.Y);
        if ((part == Cast::Cotton || (lungi && part == Cast::Skin)) && (model.weights[i][0] >> 11) >= 10)
            trouserTop = std::max(trouserTop, 100 * p.Y);
        if (part == Cast::Skin && model.dye[i].Y)
        {
            int finger = int(model.dye[i].Y) - 1;
            int side = p.X > 0;
            assert(finger >= 0 && finger < 5);
            assert(model.weights[i][0] == (8 + side) * 2048 + 2047);
            ++digits[side][finger];
            if (finger == 4 && side)
            {
                // Mirror the web pivot in CastShape.ush. Express the pad in
                // phone coordinates with the wrist at 1.9 and case at -.4 rad.
                float x = p.Z * 100 + 3, z = p.Y * 100 - 79;
                float back = x * std::cos(angle) - z * std::sin(angle) - 3;
                float up = x * std::sin(angle) + z * std::cos(angle) - 3.4f;
                float depth = back * std::cos(2.3f) + up * std::sin(2.3f) +
                              4 * std::cos(.4f) - 3 * std::sin(.4f);
                thumbDepth = std::min(thumbDepth, depth);
            }
        }
        // The tucked shirt ends inside a trouser yoke instead of a braid.
        if ((part == Cast::Trim || (street && design == 21 && part == Cast::Main)) &&
            (model.weights[i][1] & 2047) && (model.weights[i][2] & 2047))
        {
            assert((model.weights[i][1] >> 11) == 10 && (model.weights[i][2] >> 11) == 11);
            sharedHem = true;
        }
        assert(part >= 0 && part <= Cast::Abaya);
        ++finishes[part];
        if (part == Cast::Face || part == Cast::Hair)
        {
            assert(model.weights[i][0] == 2 * 2048 + 2047);
            float height = 100 * p.Y - Proportions::NeckDrop;
            crown = std::max(crown, height);
            if (part == Cast::Face)
                chin = std::min(chin, height);
        }
        floor = std::min(floor, 100 * p.Y);
    }
    // The irises are painted inside animated lids. All other joints
    // carry geometry, including both hands and both shoes.
    for (int i = 0; i < 16; ++i)
        assert((joints[i] > 0) == (i != 3));
    for (auto part : {Cast::Skin, Cast::Face, Cast::Hair, Cast::Main, Cast::Trim})
        assert(finishes[part] > 0);
    assert(finishes[Cast::Sleeve] > 0);
    assert((finishes[Cast::Saree] > 0) == saree);
    assert((finishes[Cast::Lungi] > 0) == lungi && (finishes[Cast::Abaya] > 0) == covered);
    assert(sharedKnee == (saree || covered || lungi));
    assert(sandal == (street && design != 9 && design != 21));
    assert(satchel == (street && design == 21) && belt == satchel);
    assert(ends == (street && design == 10 ? 2 : int(scarf)));
    assert((finishes[Cast::Border] > 0) == saree);
    assert((finishes[Cast::Placket] > 0) == (!saree && design < FirstVendor));
    assert((finishes[Cast::Scarf] > 0) == scarf && edges[0] == scarf && edges[1] == scarf);
    assert(!scarf || (tail >= 95 && tail <= 97));
    assert((finishes[Cast::Apron] > 0) == (design >= FirstVendor));
    assert(palmPoles[0] >= 6 && palmPoles[1] >= 6);
    assert(std::abs(thumbDepth - .8f) < .05f); // outer glass surface
    // A small overlap covers the join without pushing trousers through
    // the tunic as the thigh swings past the pelvis.
    assert(sharedHem && trouserTop > hem + 3 && trouserTop < hem + 8);
    for (const auto& hand : digits)
        for (int n : hand)
            assert(n > 0);
    assert(floor >= -.2f && floor < .5f && crown > 171 && crown < 183);
    float heads = crown / (crown - chin);
    assert(heads > 3.7f && heads < 4.4f);
}

static void validateCast(int design)
{
    const auto full = Cast::build(design);
    const auto distant = Cast::build(design, true);
    validateCast(design, full);
    validateCast(design, distant);
    const bool layered = design == 5 || design == 9 || design == 10 || design == 15 || design == 18 ||
                         design == 21 || design == 22 || design == 24 || design == 29;
    assert((Cast::everyday(design) != Cast::Cut::Original) == layered);
    if (layered)
    {
        const auto close = Cast::build(design, false, true);
        const auto far = Cast::build(design, true, true);
        validateCast(design, close, true);
        validateCast(design, far, true);
        assert(far.tris.size() * 4 < close.tris.size());
        auto sameFace = [](const Mesh& before, const Mesh& after)
        {
            for (size_t i = 0; i < before.verts.size() && before.dye[i].X == float(Cast::Face); ++i)
            {
                const auto delta = before.verts[i] - after.verts[i];
                assert(delta.dot(delta) == 0 && before.weights[i] == after.weights[i]);
                assert(after.dye[i].X == float(Cast::Face) && before.dye[i].Y == after.dye[i].Y);
            }
        };
        sameFace(full, close);
        sameFace(distant, far);
    }
    assert(distant.tris.size() * 4 < full.tris.size());
    assert(distant.verts.size() * 4 < full.verts.size());
    // Both tessellations include the same eight meridians at every
    // authored skull ring. No shape, paint or bone change on approach.
    for (int j = 0; j <= 10; ++j)
        for (int i = 0; i < 8; ++i)
        {
            int a = j * 5 * 80 + i * 10, b = j * 24 + i * 3;
            assert(full.dye[a].X == float(Cast::Face) && distant.dye[b].X == float(Cast::Face));
            assert(full.dye[a].Y == distant.dye[b].Y && full.weights[a] == distant.weights[b]);
            const V3 delta = full.verts[a] - distant.verts[b];
            assert(delta.dot(delta) < 1.e-10f);
        }
    if (design < FirstVendor)
    {
        Look look{design / 2, 0, 0};
        const Image icon = Cast::portrait(design % 2, look, {}, {});
        assert(icon.side == 192 && icon.bytes.size() == 192*192*4);
        assert(!icon.bytes[3] && icon.bytes[4*(96*192+96)+3] == 255);
        look.hair = 3;
        const Image silver = Cast::portrait(design % 2, look, {}, {});
        const Image dyed = Cast::portrait(design % 2, look, rgb(Palette::Peacock), rgb(Palette::Butter));
        assert(icon.bytes != silver.bytes && silver.bytes != dyed.bytes);
        // Garment colour changes must leave the face and hair intact.
        assert(std::equal(silver.bytes.begin()+40*192*4, silver.bytes.end(), dyed.bytes.begin()+40*192*4));
    }
}

static void validateCastPose()
{
    for (Role role : {Role::Player, Role::Family, Role::Remote, Role::Preview, Role::Outing, Role::Clerk})
        assert(!Cast::streetLayers(role, 35));
    for (Role role : {Role::Walker, Role::Resident, Role::Customer, Role::Shop, Role::StreetLife})
        assert(Cast::streetLayers(role, 18) && !Cast::streetLayers(role, 17) && !Cast::streetLayers(role, 0));
    assert(Cast::streetLayers(Role::Rider, 0));
    assert(Cast::detail(80, true) == 1 && Cast::detail(112, false) == 0);
    assert(Cast::detail(168, false) == .5f && Cast::detail(224, false) == 1);
    Animation pose;
    for (auto clip : {Clip::Sit, Clip::Pedal, Clip::Desk, Clip::Read, Clip::Talk, Clip::Sleep})
    {
        pose.clip = clip;
        assert(Cast::fabricFreedom(pose) == 0);
    }
    pose.clip = Clip::Walk;
    assert(Cast::fabricFreedom(pose) == 1);
    pose.stairs = 1;
    assert(Cast::fabricFreedom(pose) < .4f);
    pose.clothes.wet = 1;
    assert(Cast::fabricFreedom(pose) > 0 && Cast::fabricFreedom(pose) < .2f);
    float lag = Cast::turnLag(0, 180, .05f);
    assert(lag > 0 && lag < 1 && Cast::turnLag(0, -180, .05f) == -lag);
    assert(Cast::turnLag(lag, 0, .5f) < .02f && Cast::turnLag(lag, 0, 0) == lag);
    auto smile = Cast::expression(1, 0, -.27f, 0);
    auto speak = Cast::expression(0, 1, 0, 0);
    assert(smile.squint == 1 && smile.leftBrow > smile.rightBrow);
    assert(speak.jaw > smile.jaw && speak.leftBrow < speak.rightBrow);
    assert(Cast::expression(1, 0, 0, 1).squint == 0);
    auto phone = Cast::fingers(1, Carry::Phone, 1, false, false, 0);
    auto handle = Cast::fingers(1, Carry::Umbrella, 1, false, false, 0);
    auto bag = Cast::fingers(0, Carry::Phone, 1, false, false, 0);
    assert(phone.index < phone.middle && phone.middle < phone.ring && phone.ring < phone.little);
    assert(phone.thumb < 0 && bag.thumb > 0 && bag.thumb < handle.thumb && phone.index < handle.index);
    auto wave = Cast::fingers(1, Carry::None, 0, false, true, 0);
    assert(wave.spread > phone.spread && wave.little > wave.index);
    auto palm = Cast::fingers(1, Carry::None, 1, true, false, 0);
    assert(!palm.index && !palm.middle && !palm.ring && !palm.little && !palm.thumb && !palm.spread);
}

static void validateMarket(Game& g)
{
    const auto& city = g.city;
    std::array<int, MarketCorner - LaneShutter + 1> counts{};
    for (auto [site, id] : city.shopHouses)
    {
        const auto& lot = city.sites.at(site);
        const auto& plan = city.buildings.at(site);
        assert(!city.localStops.count(site) && !city.apartmentGates.count(site));
        assert(lot.model >= 1 && lot.model <= 4 && plan.floors);
        ++counts.at(id - LaneShutter);
        for (int level = 0; level < 3; ++level)
        {
            g.scene.draws.clear();
            g.scene.drawBuilding(lot, plan, level, level == 0 ? 500 : 80, level == 0, site);
            const auto& draws = g.scene.draws;
            assert(draws.front().Id == id && draws.front().Texture == Frontage);
            int gallery = id == LaneFold ? GalleryWood : GalleryIron;
            assert(draws.at(1).Id == FirstMarketSign + lot.model - 1);
            assert(streetModel(draws.at(1).Id) == lot.model && draws.at(1).Texture == lot.model);
            assert(draws.at(2).Id == (id == MarketApproach ? plan.row(level, 0) : gallery));
            for (const auto& part : draws)
            {
                assert(!districtFitting(part.Id) && !tradeWindow(part.Id));
                if (part.Id < LaneShutter || part.Id > GalleryWood)
                    continue;
                const auto& mesh = city.meshes.at(part.Id);
                assert(!mesh.tris.empty() && buildingModule(part.Id));
                for (V3 p : mesh.verts)
                {
                    assert(std::abs(p.X) <= 7.501f && std::abs(p.Z) <= 7.501f);
                    assert(p.Y >= 0 && p.Y <= (part.Id == id ? 3.601f : 3.201f));
                }
            }
        }
    }
    for (int count : counts) assert(count > 0);
    // Trace both directions of the actual bend with the normal walk
    // resolver. Keep moving traffic separate from fixed clearance.
    Players nobody;
    Transport street{g.city, g.sim, g.population, nobody};
    for (float z : {9691.f, 9695.f})
    {
        V2 approach = V2{1166, 9660} * Units;
        V2 turn = V2{1166, z} * Units;
        V2 lane = V2{1115, z} * Units;
        V2 p = approach;
        for (V2 goal : {turn, lane, turn, approach})
        {
            p = street.walk(p, goal - p);
            assert((p - goal).length() < .01f);
        }
    }
    std::cout << "G37 market fronts " << city.shopHouses.size() << " at three detail levels" << std::endl;
}

static void validateShopfronts(Game& g)
{
    auto& scene = g.scene;
    std::array<int, LastCounter - FirstShopWindow + 1> counts{};
    int windows = 0, counters = 0;
    std::unordered_set<int> localTrades;
    for (size_t j = 0; j < g.city.sites.size(); ++j)
    {
        const auto& lot = g.city.sites[j];
        if (tradeWindow(lot.model))
            localTrades.insert(g.city.nearestDistrict(lot.point));
        if (lot.model > 16)
            continue;
        // Inspect the actual draws, including rotated, edited and setback lots.
        scene.draws.clear();
        scene.drawBuilding(lot, g.city.buildings[j], 0, 500, false);
        bool found = false;
        for (const auto& d : scene.draws)
        {
            if (d.Id < FirstShopWindow || d.Id > LastCounter)
                continue;
            assert(!found && streetAddition(d.Id) && d.Texture == Frontage);
            found = true;
            ++counts[d.Id - FirstShopWindow];
            const auto& mesh = g.city.meshes.at(d.Id);
            assert(!mesh.tris.empty() && mesh.uv.size() == mesh.verts.size());
            if (d.Id < FirstCounter)
            {
                ++windows;
                auto seed = weatherSeed(lot.shopSeed());
                if (!(seed & 0x80))
                {
                    int district = g.city.nearestDistrict(lot.point);
                    assert(d.Id == g.city.neighbourhoods.at(district).trade(seed >> 8));
                    localTrades.insert(district);
                }
                assert(lot.model >= 8 && lot.model <= 13);
                // Including the projected tin lip, stay behind the pavement
                // edge and outside the central lobby and its sign.
                V2 f = forward(lot.yaw);
                V2 offset = d.Origin.flat() - lot.point;
                assert(std::abs(offset.dot(f.side())) - .5f * mesh.size.X * d.X.flat().length() > .21f * lot.w);
                float z = mesh.pivot.Z - .5f * mesh.size.Z;
                assert(offset.dot(f) + z * d.Z.flat().length() >= -.5f * lot.d - .0002f);
            }
            else
            {
                ++counters;
                assert(lot.model <= 7 && d.Id == FirstCounter + lot.model - 1);
                assert((d.Origin.flat() - lot.point).length() < .001f);
            }
        }
        if (lot.model <= 7 && g.city.buildings[j].course != BuildingPlan::Construction && lot.w > 1 && lot.d > 1)
            assert(found);
    }
    scene.draws.clear();
    assert(std::all_of(counts.begin(), counts.end(), [](int n) { return n > 0; }));
    // A dense street may have no spare kiosk site. Include its lobby windows.
    assert(localTrades.size() == 150 && !localTrades.count(-1));
    std::cout << "G13 " << windows << " shop windows and " << counters << " paired counter displays" << std::endl;
}

static void validateWallFittings()
{
    Game g;
    auto& scene = g.scene;
    Site lot{};
    lot.model = 1;
    scene.camera.Position = {10, 1, -10};
    Draw shell{};
    shell.X.X = shell.Z.Z = 1;
    shell.Y.Y = 2; // A double-height lot should not stretch the condenser fan.
    scene.drawWallFittings(lot, shell, Streetscape::Mirpur, 0xffff);
    assert(scene.draws.size() == 5);
    for (const auto& part : scene.draws)
    {
        assert(part.Origin.Y > 2 * 6.54f); // clear the concrete frame
        assert(part.Origin.X > 7.44f && part.Z.X < 0);
        assert(part.Y.Y < 1.3f);
    }
    scene.draws.clear();
    scene.camera.Position.X = -10;
    scene.drawWallFittings(lot, shell, Streetscape::Old, 0xffff);
    assert(scene.draws.front().Origin.Z < -7.5f);
    assert(scene.draws[1].Id == ServiceDoor && scene.draws[1].Z.X > 0);

    scene.camera.Position = {0, 1, -10};
    scene.draws.clear();
    scene.drawWallFittings(lot, shell, Streetscape::Mixed, 0);
    assert(scene.draws.size() == 5);
    const auto& pot = scene.draws[1];
    assert(pot.Id == RoomLayout::Teapot && !pot.Texture);
    assert(std::abs(pot.Origin.Y - 2.002f) < .001f && pot.Origin.Z < -8);
    assert(pot.Y.Y == 2.25f); // height limited by counter depth

    // Check the loading bay in a stretched lot, viewed from both directions.
    lot.model = 14;
    scene.camera.Position.X = 0;
    scene.draws.clear();
    scene.drawWallFittings(lot, shell, Streetscape::Mixed, 0);
    assert(scene.draws.size() == 2 && scene.draws.back().Id == ServiceDoor);
    const auto& door = scene.draws.back();
    assert(door.Origin.Z < -6.98f && door.Origin.Y > .5f);
    assert(door.Origin.Y + door.Y.Y * 2.4f < 2 * 3.45f);
    scene.camera.Position.Z = 10;
    scene.draws.clear();
    scene.drawWallFittings(lot, shell, Streetscape::Mixed, 0);
    assert(scene.draws.size() == 1 && scene.draws.front().Id == Condenser);
}

// Check each link once, including short bends, transitions and distant districts.
static void validateRoads(Game& g)
{
    assert(g.city.edges.size() == 3 * 140255);
    assert(g.city.streets.size() == g.city.edges.size() / 3);
    vector<int> owners(g.city.streets.size());
    for (auto& [cell, block] : g.city.blocks)
        for (int edge : block.ownedEdges)
            ++owners[edge / 3];
    int posts = 0;
    for (const auto& [cell, block] : g.city.blocks)
        for (const auto& post : block.signals)
        {
            assert(g.city.streetHeight(post.point) == PavingHeight);
            ++posts;
        }
    assert(posts > 0);
    for (size_t i = 0; i < g.city.signalAxis.size(); ++i)
        if (g.city.signalAxis[i].dot(g.city.signalAxis[i]) > 0)
            posts -= int(g.city.arms[i].size());
    assert(posts == 0);
    for (int count : owners)
        assert(count == 1);
    // Compare every indexed cell against the original ordered block scan,
    // including exact boundaries in blocks with negative coordinates.
    int indexed = 0;
    for (auto& [key, block] : g.city.blocks)
    {
        if (block.surfaceEdges.empty())
            continue;
        ++indexed;
        vector<int> saved;
        constexpr float step = 16.f / Block::SurfaceSide;
        for (float x = 0; x < 16; x += step / 2)
            for (float y = 0; y < 16; y += step / 2)
            {
                V2 point{16.f * key.first + x, 16.f * key.second + y};
                const Street *actual, *expected;
                float height = g.city.streetHeight(point, &actual);
                saved.swap(block.surfaceEdges);
                float reference = g.city.streetHeight(point, &expected);
                saved.swap(block.surfaceEdges);
                assert(height == reference && actual == expected);
            }
    }
    assert(indexed > 0);
    const int first = g.city.nextRoad;
    for (int i = 0; i < int(g.city.edges.size());)
    {
        Block batch;
        for (; i < int(g.city.edges.size()) && batch.ownedEdges.size() < 1024; i += 3)
            batch.ownedEdges.push_back(i);
        g.city.roadMesh(batch);
        const auto& m = g.city.meshes.at(batch.road);
        size_t n = m.verts.size();
        assert(m.uv.size() == n && m.roadSize.size() == n);
        assert(m.colors.size() == n && m.normals.size() == n && m.tris.size() % 3 == 0);
        for (size_t j = 0; j < m.tris.size(); ++j)
        {
            int index = m.tris[j], nextIndex = m.tris[j % 3 == 2 ? j - 2 : j + 1];
            assert(size_t(index) < n && size_t(nextIndex) < n);
            V3 a = m.verts[index] * 100, b = m.verts[nextIndex] * 100;
            assert(a.X != b.X || a.Y != b.Y || a.Z != b.Z);
        }
        size_t k = 0;
        for (int edge : batch.ownedEdges)
        {
            assert(k + 4 <= n);
            float w = roadWidth(g.city.edges[edge + 2]);
            Route route;
            route.nodes = {g.city.edges[edge], g.city.edges[edge + 1]};
            route.measure(g.city.nodes);
            V2 forwardDir{}, returnDir{};
            auto outbound = g.city.followStreet(route, route.length() * .5f, 1, TravelWay::Lane, forwardDir);
            auto inbound = g.city.followStreet(route, route.length() * .5f, -1, TravelWay::Lane, returnDir);
            assert(forwardDir.dot(returnDir) < -.999f);
            assert((inbound - outbound).dot(forwardDir.side()) > .17f);
            assert(isAsphalt(g.city.streetHeight(outbound)) && isAsphalt(g.city.streetHeight(inbound)));
            assert(m.colors[k].A == uint8_t(g.city.streets[edge / 3].style));
            assert(m.roadSize[k].X == w && isAsphalt(m.verts[k].Y));
            assert((m.colors[k].R > 0) == (g.city.graph[g.city.edges[edge]].size() > 2));
            assert((m.colors[k].G > 0) == (g.city.graph[g.city.edges[edge + 1]].size() > 2));
            assert(m.uv[k].Y < m.uv[k + 1].Y && m.uv[k + 3].Y < m.uv[k + 2].Y);
            assert(m.uv[k].X < 0 && m.uv[k + 2].X > 0);
            for (k += 4; k < n && m.roadSize[k].X <= 0; ++k)
            {
                if (m.roadSize[k].X < 0)
                    assert(m.roadSize[k].X == -w && m.verts[k].Y == PavingHeight && m.normals[k].Y == 1);
                else
                {
                    assert(std::abs(m.roadSize[k].Y) == w && m.uv[k].X == m.verts[k].Y);
                    assert(m.normals[k].Y == 0 && (m.verts[k].Y == PavingHeight || m.verts[k].Y == TerrainHeight));
                }
            }
        }
        assert(k == n);
        g.city.meshes.erase(batch.road);
    }
    g.city.nextRoad = first;
}

static void validateWaterView(Game& g)
{
    g.scene.screen = {1440, 900};
    g.avatar.center = {-184.47f, 482.4f};
    g.scene.view(at(g.avatar.center, .33f), 78, 15, .76f, false);
    assert(g.scene.waterInView());
    g.avatar.inside = true;
    assert(!g.scene.waterInView());
    g.avatar.inside = false;
    g.scene.view(at(g.avatar.center), 0, 90, 10, true);
    assert(!g.scene.waterInView());
    g.explore(g.city.home);
}

static void validateStreetContact()
{
    StreetContact map({-10, 4});
    V2 centre{-10, 4};
    map.stamp(centre, {1, 0}, .04f, .14f, .8f);
    auto atPixel = [&](int x, int y) { return map.pixels[(256 + y) * 512 + 256 + x].shadow; };
    auto peak = atPixel(0, 0);
    assert(peak > 175 && atPixel(4, 0) > 0 && atPixel(0, 4) == 0);
    map.stamp(centre, {0, 1}, .04f, .14f, .4f);
    assert(atPixel(0, 0) == peak && atPixel(0, 4) > 0);
    map.ring(centre, .5f, 1);
    auto water = [&](int x) { return map.pixels[256 * map.Side + 256 + x].water; };
    assert(water(7) > 90 && !water(0) && !water(10) && atPixel(0, 0) == peak);
    map.ring({-14, 4}, .25f, 1);
    assert(!water(255));
    map.stamp({-14, 4}, {0, 1}, .11f, .19f, .7f);
    assert(atPixel(-256, 0) && !atPixel(255, 0));
}

static void validateJunction()
{
    Game g;
    // Two approaches stored backwards, plus a duplicate link.
    g.city.nodes = {{-100, 0}, {0, 0}, {100, 0}, {0, 100}, {0, -100}};
    g.city.edges = {0, 1, 3, 2, 1, 3, 3, 1, 3, 1, 4, 3, 1, 4, 3};
    g.city.buildStreets();
    g.city.water.assign(4096 * 4096, 0);
    auto spawn = g.transport.nearestSidewalk({-4, 0});
    assert(std::abs(spawn.X + 4) < .001f && std::abs(spawn.Y) > roadWidth(3));
    assert(g.city.graph[1].size() == 4 && g.city.graph[4].size() == 1);
    auto straight = g.city.path(0, 2);
    V2 dir{};
    auto sample = [&](float metres, int sign, TravelWay way)
    {
        return g.city.followStreet(straight, metres, sign, way, dir);
    };
    assert(sample(50, 1, TravelWay::Lane).Y < 0 && dir.X > .99f);
    assert(sample(150, -1, TravelWay::Lane).Y > 0 && dir.X < -.99f);
    auto foot = sample(50, 1, TravelWay::Sidewalk);
    assert(foot.Y > roadWidth(3) && g.city.streetHeight(foot) == PavingHeight);
    assert((foot - sample(50, -1, TravelWay::Sidewalk)).length() < .001f);
    // A walker starts moving aside before the obstruction and returns
    // to the same line. Block one side and the other must remain usable.
    vector<PavementObstacle> obstacles{{foot, {1, 0}, .123f, .123f}};
    auto passing = [&](float along)
    {
        V2 p = foot + V2{along, 0};
        assert(passOnPavement(g.city, obstacles, p, {0, 1}, 0));
        assert(g.city.streetHeight(p) == PavingHeight);
        return p.Y - foot.Y;
    };
    assert(passing(-.65f) == 0 && passing(-.4f) > 0 && passing(-.4f) < passing(0));
    assert(passing(0) > .19f && passing(.65f) == 0);
    obstacles.push_back({foot + V2{0, .25f}, {1, 0}, .08f, .12f});
    assert(passing(0) < -.19f);
    auto stripe = sample(100, 1, TravelWay::Sidewalk);
    assert(std::abs(stripe.X) < .001f && std::abs(stripe.Y - g.city.streets[2].setback[1] - .25f) < .001f);
    assert(isAsphalt(g.city.streetHeight(stripe)));
    Block junction;
    junction.ownedEdges = {0, 3, 6, 9, 12};
    g.city.roadMesh(junction);
    const auto& mesh = g.city.meshes.at(junction.road);
    bool raised = false, kerbFace = false;
    for (size_t i = 0; i < mesh.tris.size(); i += 3)
    {
        int a = mesh.tris[i], b = mesh.tris[i + 1], c = mesh.tris[i + 2];
        kerbFace |= mesh.roadSize[a].X == 0 && mesh.verts[a].Y > mesh.verts[c].Y;
        if (mesh.roadSize[a].X >= 0)
            continue;
        raised = true;
        V2 centre = (mesh.verts[a] + mesh.verts[b] + mesh.verts[c]).flat() * (1.f / 3);
        assert(g.city.streetHeight(centre) == PavingHeight);
        assert(mesh.verts[a].Y > g.city.streetHeight(stripe));
    }
    assert(raised && kerbFace);
    Crossing crossing;
    g.city.followStreet(straight, 100, -1, TravelWay::Sidewalk, dir, &crossing);
    assert(crossing.street == 2 && (stripe - crossing.centre).length() < .001f);
    g.city.followStreet(straight, 150, -1, TravelWay::Sidewalk, dir, &crossing);
    assert(crossing.street == -1);
    for (int goal : {3, 4})
    {
        auto turn = g.city.path(0, goal);
        for (int sign : {-1, 1})
        {
            auto prev = g.city.followStreet(turn, 80, sign, TravelWay::Lane, dir);
            for (int i = 801; i <= 1200; ++i)
            {
                V2 next = g.city.followStreet(turn, .1f * i, sign, TravelWay::Lane, dir);
                assert((next - prev).length() < .025f && std::abs(dir.length() - 1) < .001f);
                assert(isAsphalt(g.city.streetHeight(next)));
                prev = next;
            }
        }
    }
    // Walk across a tile seam on a bridge sidewalk, then stop at the water.
    g.city.water.assign(4096 * 4096, 255);
    V2 start{-5, 1.12f};
    V2 end = g.transport.walk(start, {2, 0});
    assert(std::abs(end.X + 3) < .001f);
    V2 bank = g.transport.walk(end, {0, 2});
    assert(bank.Y > 1.4f && bank.Y < 1.47f);
    // Utility spans collide only at the posts. Walking below the wire
    // midway across the gap must be unaffected.
    g.city.sites.push_back({{-4, 1.12f}, 90, .34f, 1.67f, 1, 22});
    g.city.blocks[{-1, 0}].sites.push_back(0);
    assert(g.transport.walk(start, {2, 0}).X < -4.59f);
    assert(g.transport.walk({-4, .91f}, {0, .4f}).Y > 1.3f);

    // A long walk leaves the initial 3x3 block neighbourhood. The new
    // block's wall must stop it, and moving the wall must free the next walk.
    Game path;
    path.city.water.assign(4096 * 4096, 0);
    path.city.sites.push_back({{33, 2}, 0, 1, 1, 1, 1});
    path.city.blocks[{2, 0}].sites.push_back(0);
    auto walkToWall = [&] { return path.transport.walk({15, 2}, {20, 0}).X; };
    assert(std::abs(walkToWall() - 32.429f) < .001f);
    WalkCache crowd;
    for (float x : {15.f, 16.2f, 30.f, 32.2f})
    {
        V2 from{x, 2}, toWall{35 - x, 0};
        auto expected = path.transport.walk(from, toWall);
        assert((path.transport.walk(from, toWall, &crowd) - expected).length() == 0);
    }
    assert(crowd.blocks.size() == 3);
    path.city.sites[0].point.Y = 5;
    assert(std::abs(walkToWall() - 35) < .001f);
}

static void validateDividedRoad()
{
    // Opposite directions in neighbouring blocks, eight map metres apart.
    Game g;
    g.city.nodes = {{196, 0}, {196, 80}, {204, 80}, {204, 0}};
    g.city.edges = {0, 1, 3, 2, 3, 3};
    g.city.buildStreets();
    auto& west = g.city.blocks.at({0, 0});
    auto& east = g.city.blocks.at({1, 0});
    g.city.roadMesh(west);
    g.city.roadMesh(east);
    const auto& a = g.city.meshes.at(west.road);
    const auto& b = g.city.meshes.at(east.road);
    assert(a.roadSize[0].Y < 0 && b.roadSize[0].Y < 0);
    assert(a.verts[0].X < 16 && b.verts[0].X > 16);
    assert(std::abs(a.verts[3].X - (196 * Units - roadWidth(3))) < .001f);
}

static void validateIdleGaze()
{
    Game g;
    for (int member : {0, 1})
    {
        ActorKey key{Role::Family, member};
        auto& scene = g.scene;
        scene.animationDt = 1.f / 60;
        auto pose = [&](Performance activity = {})
        {
            scene.draws.clear();
            scene.faceTime += scene.animationDt;
            scene.actor(key, member, {}, 180, 1, Clip::Idle, -1, activity);
        };
        float travel = 0;
        for (int i = 0; i < 720; ++i)
        {
            pose();
            const auto& state = scene.animations.at(key);
            travel = std::max(travel, std::abs(state.eyeSide));
            assert(std::abs(state.headYaw) < .27f);
        }
        assert(travel > .01f);
        // Turning to a speaker takes priority over idle glances.
        Performance listener;
        listener.lookAt = forward(30);
        listener.conversation = 1;
        for (int i = 0; i < 60; ++i)
            pose(listener);
        const auto& state = scene.animations.at(key);
        assert(state.headYaw > .36f && state.eyeSide < 0);
        const float yaw = state.headYaw, eyes = state.eyeSide;
        scene.animationDt = 0;
        pose();
        assert(state.headYaw == yaw && state.eyeSide == eyes);
    }
}

static void validateFootwork()
{
    for (float scale : {1.f, .195f})
        for (int fps : {20, 30, 60, 120})
        {
            Game g;
            auto& scene = g.scene;
            ActorKey key{Role::Player, 0};
            auto& pose = scene.animations[key];
            float dt = scene.frameDt = scene.animationDt = 1.f / fps;
            V2 p{4, -2};
            float yaw = 168;
            auto tick = [&](Clip clip)
            {
                const auto prev = pose.footing;
                scene.draws.clear();
                scene.actor(key, 0, at(p), yaw, scale, clip);
                const auto& feet = pose.footing;
                assert(feet.active && !(feet.feet[0].airborne && feet.feet[1].airborne));
                for (int i : {0, 1})
                {
                    const auto& foot = feet.feet[i];
                    assert(foot.lift >= 0 && foot.lift < .12f);
                    if (foot.airborne || !prev.active || prev.feet[i].airborne)
                        continue;
                    assert(foot.lift == 0 && foot.yaw == prev.feet[i].yaw);
                    assert((foot.point - prev.feet[i].point).length() == 0);
                }
            };
            tick(Clip::Idle);
            int supports[2]{};
            float drive = 0, bank = 0;
            for (int i = 0; i < fps * 2; ++i)
            {
                if (i >= fps)
                    yaw += 65 * dt;
                p = p - forward(yaw) * (scale * 1.65f * dt);
                tick(Clip::Walk);
                drive = std::max(drive, pose.footing.drive);
                bank = std::max(bank, pose.footing.bank);
                for (int side : {0, 1})
                    supports[side] += !pose.footing.feet[side].airborne;
            }
            assert(drive > .3f && bank > .3f && supports[0] > .7f * fps && supports[1] > .7f * fps);
            tick(Clip::Idle);
            assert(pose.footing.drive < 0);
            // Restart during the closing step, stop, then pivot on the spot.
            p = p - forward(yaw) * (scale * 1.65f * dt);
            tick(Clip::Walk);
            for (int i = 0; i < fps; ++i)
                tick(Clip::Idle);
            yaw -= 85;
            bool shuffled[2]{};
            for (int i = 0; i < fps; ++i)
            {
                tick(Clip::Idle);
                for (int side : {0, 1})
                    shuffled[side] |= pose.footing.feet[side].airborne;
            }
            for (int side : {0, 1})
            {
                const auto& foot = pose.footing.feet[side];
                V2 neutral = p + forward(yaw).side() * (scale * (side ? .093f : -.093f));
                assert(shuffled[side] && !foot.airborne && (foot.point - neutral).length() < .013f * scale);
            }
            p.X += 10;
            scene.actor(key, 0, at(p), yaw, scale, Clip::Idle);
            assert((pose.footing.feet[0].point - p).length() < .1f * scale);
            scene.actor(key, 0, at(p), yaw, scale, Clip::Sit);
            assert(!pose.footing.active);
        }
}

static void validateDinnerExpressions()
{
    Game g;
    g.city.stores[1].push_back({"Restaurant", "hotel", 0, {}});
    g.city.sites.push_back({{}, 0, 1, 1, 1, 1});
    g.household.profile.district = 0;
    g.avatar.room = {0, 0};
    g.avatar.room.table = -1;
    g.sim.clock = 1140;
    g.population.people.resize(1);
    g.population.people[0].age = 30;
    g.player.dinner = {0, 0, 0, 1130, 1130, 1150};
    auto& scene = g.scene;
    scene.screen = {1280, 720};
    scene.animationDt = 1.f / 60;
    const ActorKey pair[] = {{Role::Player, g.household.selected}, {Role::Customer, 0}};
    for (int turn : {0, 1})
    {
        float rest = 0, voice = 0;
        for (int frame = 0; frame < 144; ++frame)
        {
            scene.seconds = scene.faceTime = (144 * turn + frame) / 60.f;
            scene.draws.clear();
            scene.drawRoom();
            const auto& speaker = scene.animations.at(pair[turn]);
            const auto& listener = scene.animations.at(pair[1 - turn]);
            assert(speaker.clip == Clip::Sit && listener.clip == Clip::Sit && !speaker.reach && !listener.reach);
            assert(listener.speech == 0 && (frame < 133 || speaker.speech == 0));
            voice = std::max(voice, speaker.speech);
            if (!frame)
                rest = listener.smile;
            if (frame == 18) // Eyes lead the head into the glance.
                assert(std::abs(speaker.eyeSide) > .05f && std::abs(speaker.headYaw) < .16f);
            if (frame == 36)
                assert(std::abs(speaker.headYaw) > .1f && speaker.headPitch < -.08f);
            assert(speaker.acting.paired && listener.acting.paired);
            if (frame == 46)
                assert(speaker.acting.brow > .35f && listener.acting.brow == 0);
            if (frame == 58)
            {
                assert(speaker.acting.gesture > .7f && speaker.acting.shift > .55f);
                auto hand = Cast::gesture(speaker.acting.gesture);
                assert(hand.spread > .5f && hand.index < hand.ring && hand.thumb > 0);
            }
            if (frame == 73)
                assert(listener.acting.brow > .34f && listener.acting.lean > 0 && listener.acting.shift < 0);
            if (frame == 140)
                assert(!speaker.acting.gesture && !listener.acting.gesture && !listener.acting.brow);
            if (frame == 99) // Eye contact is back by the answering nod.
                assert(std::abs(speaker.headYaw) < .01f && listener.smile > rest + .25f && listener.headPitch < -.05f);
        }
        assert(voice > .8f);
    }
    g.avatar.room.table = 1;
    scene.seconds = .35f;
    scene.drawRoom();
    for (auto key : pair)
        assert(!scene.animations.at(key).speech && !scene.animations.at(key).acting.paired);
}

static void validateCharacterControls()
{
    Game g;
    Request input{1280, 720};
    input.Dt = g.scene.frameDt = g.scene.animationDt = 1.f / 60;
    ActorKey player{Role::Player, 0};
    auto move = [&](V2 direction)
    {
        V2 step = g.avatar.footStep(direction, input);
        g.avatar.center = g.avatar.center + step;
        g.scene.draws.clear();
        g.scene.actor(player, 0, at(g.avatar.center), 0, 1, Clip::Walk);
        return g.avatar.velocity.length();
    };
    V2 diagonal{1, 1};
    assert(move(diagonal) < .2f);
    for (int i = 0; i < 30; ++i)
        move(diagonal);
    auto& pose = g.scene.animations.at(player);
    assert(std::abs(move(diagonal) - 1.65f) < .001f && pose.jog < .01f);
    input.Jog = true;
    for (int i = 0; i < 36; ++i)
        move(diagonal);
    assert(pose.jog > .99f && pose.sprint < .01f);
    input.Sprint = true;
    for (int i = 0; i < 40; ++i)
        move(diagonal);
    assert(pose.sprint > .99f && move({}) > 5);
    for (int i = 0; i < 30; ++i)
        move({});
    assert(g.avatar.velocity.length() < .001f && pose.jog < .01f);
    g.scene.actor(player, 0, at(g.avatar.center), 90, 1, Clip::Idle);
    assert(pose.pivot > 0 && pose.turnPhase > 0);
    g.household.bag.push_back(0);
    g.sim.weather.rain = 1;
    g.scene.actor(player, 0, at(g.avatar.center), 90, 1, Clip::Idle);
    assert(pose.bag && pose.carry == Carry::Umbrella);
    g.menus.open(Panel::Phone);
    g.scene.actor(player, 0, at(g.avatar.center), 90, 1, Clip::Idle);
    assert(pose.bag && pose.carry == Carry::Phone && g.scene.draws.back().Id == 29);
    g.menus.open(Panel::None);
    g.avatar.center = {};
    g.scene.screen = {1280, 720};
    g.city.sites.push_back({{0, .6f}, 0, 2, 2, .2f, 1});
    g.city.blocks[{0, 0}].sites.push_back(0);
    g.scene.followCamera();
    float hit = g.avatar.armLength;
    assert(hit < .5f && hit > .4f);
    g.city.blocks.clear();
    g.avatar.shoulder = 1;
    g.scene.followCamera();
    assert(g.avatar.armLength > hit && g.avatar.armLength < 1 && g.scene.camera.Position.X > 0);
    g.avatar.shoulder = -1;
    for (int i = 0; i < 60; ++i)
        g.scene.followCamera();
    assert(g.scene.camera.Position.X < -.11f);

    // Crossing centre during a swap must not pull back to the wide view.
    g.avatar.shoulder = 1;
    for (int i = 0; i < 60; ++i)
    {
        g.scene.followCamera();
        assert(g.avatar.armLength < .66f);
    }
    const auto clear = g.scene.camera.Position;
    auto& car = g.player.sedan;
    car.model = 37;
    car.dir = forward(90);
    car.pos = {0, .44f};
    g.city.meshes[37].size = {.28f, .64f, .82f};
    g.scene.followCamera();
    assert(g.avatar.armLength > .25f && g.avatar.armLength < .31f);
    car = {};
    for (int i = 0; i < 90; ++i)
        g.scene.followCamera();
    assert((clear - g.scene.camera.Position).flat().length() < .001f);

    // A nearby walker in front must stay visible without moving the lens.
    // Cross behind the player, then leave. Avoid any change to the path.
    g.scene.draws.clear();
    auto& walker = g.scene.actor({Role::Walker, 42}, 5, at({0, -.32f}), 0, .195f, Clip::Walk);
    g.scene.clearCrowd();
    assert(g.avatar.armLength > .63f);
    walker.Origin = at({.11f, .32f}, PavingHeight);
    g.scene.clearCrowd();
    float squeezed = g.avatar.armLength;
    assert(squeezed > .2f && squeezed < .27f && g.avatar.center.length() == 0);
    g.scene.draws.clear();
    g.scene.followCamera();
    assert(g.avatar.armLength > squeezed && g.avatar.armLength < .4f);
}

static void validateAnimation(Game& g)
{
    // Hold one ankle planted for the middle of stance, including the sample
    // boundary at phase zero. Starting on different ticks must give the same gait.
    ActorKey key{Role::Player, 0};
    auto step = [&](Clip clip, float distance, float dt, float angle = 0)
    {
        g.scene.draws.clear();
        g.scene.animationDt = dt;
        g.scene.actor(key, 0, {0, 0, -distance}, angle, 1, clip);
        auto& state = g.scene.animations.at(key);
        return sample(g, clip, state.phase, state.activityTime * tau / 6);
    };
    auto& track = g.scene.animations[key];
    step(Clip::Walk, 0, 0);
    track.phase = .8f;
    V3 ankle{-.093f, .089f, 0};
    for (int i = 0; i <= 40; ++i)
    {
        float distance = 1.32f * i / 100;
        auto pose = step(Clip::Walk, distance, .01f);
        V3 foot = pose[14].point(ankle);
        assert(std::abs(foot.Z - distance + .264f) < .001f);
        assert(std::abs(foot.X - ankle.X) < .001f && std::abs(foot.Y - ankle.Y) < .001f);
    }
    auto previous = sample(g, Clip::Walk, track.phase, track.activityTime * tau / 6);
    auto paused = step(Clip::Walk, .528f, 0);
    V3 delta = previous[14].offset - paused[14].offset;
    assert(delta.dot(delta) < 1e-10f);
    track.phase = .8f;
    track.target = {};
    for (int i = 1; i <= 10; ++i)
        step(Clip::Walk, .0528f * i, .04f);
    delta = sample(g, Clip::Walk, track.phase, track.activityTime * tau / 6)[14].point(ankle) - previous[14].point(ankle);
    assert(delta.dot(delta) < 1e-9f);
    step(Clip::Idle, .528f, .08f, 90);
    assert(track.yaw > 0 && track.yaw < 90 && track.elapsed < track.duration);
    step(Clip::Idle, .528f, .08f, 90);
    assert(track.elapsed >= track.duration);
    auto talk = step(Clip::StandTalk, .528f, .2f);
    assert(talk[0].point({0, .925f, 0}).Y > .9f);
    auto pedal = step(Clip::Pedal, .528f, .2f);
    float left = pedal[14].point(ankle).Y;
    float right = pedal[15].point({.093f, .089f, 0}).Y;
    pedal = step(Clip::Pedal, 2.578f, .25f);
    assert(std::abs(pedal[14].point(ankle).Y - right) < .001f && std::abs(left - right) > .05f);
    g.scene.animations.clear();
    g.scene.draws.clear();
    for (int i = 0; i < 320; ++i)
    {
        auto& d = g.scene.actor({Role::Resident, i}, 1, {}, 0, 1, Clip(i % int(Clip::Count)));
        assert(d.character && d.actorKey.second == i);
        assert(g.scene.animations.at(d.actorKey).clip == Clip(i % int(Clip::Count)));
    }
    g.scene.animations.clear();
    g.scene.draws.clear();
}

static void validateTraffic()
{
    Game g;
    g.city.nodes = {{-200, 0}, {0, 0}, {200, 0}, {0, 200}, {0, -200}};
    g.city.edges = {0, 1, 4, 1, 2, 4, 3, 1, 4, 1, 4, 4};
    g.city.buildStreets();
    g.city.prepareTraffic();
    g.avatar.center = {20, 20};
    g.population.people.resize(2);
    g.population.people[0].primary = g.city.path(0, 2);
    g.population.people[0].local = g.city.path(3, 4);
    g.city.meshes[37].size = {.39f, .36f, .85f};
    g.city.meshes[21].size = {.394f, .6f, .8f};
    auto car = [&](int route, float distance, int model = 37)
    {
        Vehicle v{route, model, 1, distance};
        v.pos = g.city.followStreet(g.population.corridorRoute(route), distance, 1, TravelWay::Lane, v.dir);
        v.driver.velocity = model == 21 ? 1.8f : 5.f;
        return v;
    };
    auto run = [&](int n, float time)
    {
        for (int i = 0; i < n; ++i)
            g.transport.trafficStep(.125f, time, true);
    };
    assert(g.city.signalAt(1, {1, 0}, 0) == Signal::Amber);
    assert(g.city.signalAt(1, {-1, 0}, 6) == Signal::Red);
    assert(g.city.signalAt(1, {0, 1}, 6) == Signal::Green);
    g.avatar.center = {};
    for (int second : {0, 6, 24})
    {
        g.sim.fraction = second / 60.f;
        g.scene.draws.clear();
        g.scene.drawSignals();
        assert(g.scene.draws.size() == 4);
        for (const auto& draw : g.scene.draws)
        {
            int phase = int(g.city.signalAt(1, draw.Z.flat(), second));
            assert(draw.Id == 899 + phase && !g.city.meshes.at(draw.Id).tris.empty());
        }
    }
    g.sim.fraction = 0;
    g.avatar.center = {20, 20};
    g.transport.traffic = {car(0, 165), car(0, 145)};
    run(120, 6);
    auto& lead = g.transport.traffic[0];
    auto& rear = g.transport.traffic[1];
    assert(lead.driver.velocity == 0 && lead.driver.brake == Brake::Signal);
    assert(lead.pos.X < -1.85f && rear.pos.X < lead.pos.X - .78f && rear.driver.velocity < .1f);
    run(1, 24);
    assert(lead.driver.velocity > 0 && lead.driver.velocity < 1);
    run(112, 24);
    assert(rear.distance > 200 && lead.distance > rear.distance);

    // A bus on the far side of the city still follows the signal when
    // the local simulation is disabled. The map uses its stopped position.
    g.transport.buses.push_back({g.population.people[0].primary, 154});
    g.transport.buses.front().driver.velocity = 5;
    for (int i = 0; i < 64; ++i)
        g.transport.trafficStep(.25f, 6, false);
    auto& bus = g.transport.buses.front();
    assert(bus.driver.velocity == 0 && bus.driver.brake == Brake::Signal);
    V2 heading;
    auto stopped = g.city.busPosition(bus, heading);
    assert(stopped.X < -2.34f && heading.X > .99f);
    g.sim.fraction = .9f;
    assert((stopped - g.city.busPosition(bus, heading)).length() < .001f);
    for (int i = 0; i < 60; ++i)
        g.transport.trafficStep(.25f, 24, false);
    assert(bus.distance > 200);
    g.transport.buses.clear();
    g.sim.fraction = 0;

    // Uncontrolled junctions grant the box to one approach until its tail clears.
    g.city.signalAxis[1] = {};
    g.transport.traffic = {car(0, 165), car(1, 165)};
    bool held = false;
    for (int i = 0; i < 220; ++i)
    {
        run(1, 0);
        const auto& a = g.transport.traffic[0];
        const auto& b = g.transport.traffic[1];
        held |= a.driver.brake == Brake::Junction || b.driver.brake == Brake::Junction;
        assert(!(a.driver.junction == 1 && b.driver.junction == 1));
        assert((a.pos - b.pos).length() > .75f);
    }
    assert(held && g.transport.traffic[0].distance > 200 && g.transport.traffic[1].distance > 200);

    g.transport.traffic = {car(0, 35)};
    g.population.people[1].pos = {-11, -.475f};
    g.population.nearby[1].task = Behaviour::Cross;
    run(80, 0);
    assert(g.transport.traffic[0].driver.brake == Brake::Pedestrian && g.transport.traffic[0].pos.X < -11.5f);
    g.population.nearby.clear();
    run(32, 0);
    assert(g.transport.traffic[0].pos.X > -11);

    // A slow rickshaw can be passed without entering the opposing lane.
    g.transport.traffic = {car(0, 40, 21), car(0, 20)};
    bool passed = false;
    for (int i = 0; i < 160; ++i)
    {
        run(1, 0);
        const auto& bike = g.transport.traffic[0];
        const auto& taxi = g.transport.traffic[1];
        if (std::abs(bike.pos.X - taxi.pos.X) < .63f)
            assert(taxi.pos.Y - bike.pos.Y > .3f && taxi.pos.Y < -.18f);
        passed |= taxi.distance > bike.distance + 10;
    }
    assert(passed);

    // Player collision still works with an empty draw list.
    g.city.water.assign(4096 * 4096, 0);
    g.transport.traffic = {car(0, 40)};
    V2 start = g.transport.traffic[0].pos - V2{2, 0};
    assert(g.transport.walk(start, {4, 0}).X < g.transport.traffic[0].pos.X - .37f);
    g.avatar.center = g.transport.traffic[0].pos + V2{1.4f, 0};
    run(80, 0);
    assert(g.transport.traffic[0].driver.brake == Brake::Pedestrian && g.transport.traffic[0].driver.velocity == 0);

    // The same trip covers less ground in a downpour and surfaces the delay.
    g.avatar.tracked = 0;
    g.transport.traffic = {car(0, 30)};
    run(24, 0);
    float fairDistance = g.transport.traffic[0].distance;
    g.transport.traffic = {car(0, 30)};
    g.sim.weather.rain = g.sim.weather.puddles = g.sim.weather.wetness = 1;
    run(24, 0);
    assert(g.transport.traffic[0].distance < fairDistance && g.transport.traffic[0].driver.brake == Brake::Weather);
}

static void validateResidents()
{
    Game g;
    g.city.nodes = {{-100, 0}, {0, 0}, {100, 0}, {0, 100}, {0, -100}};
    g.city.edges = {0, 1, 3, 1, 2, 3, 1, 3, 3, 1, 4, 3};
    g.city.buildStreets();
    g.population.people.resize(3);
    auto& adult = g.population.people[0];
    auto& child = g.population.people[1];
    auto& neighbour = g.population.people[2];
    adult.companion = neighbour.companion = -1;
    child.companion = 0;
    adult.primary = g.city.path(0, 2);
    adult.first = child.first = {&adult.primary, Shopping, 480, 10, 20};
    g.avatar.tracked = 0;
    auto step = [&](float time)
    {
        g.sim.clock = 480 + int(time);
        g.sim.fraction = time - int(time);
        g.population.updatePeople();
        g.population.updateResidents(g.transport);
    };
    step(1);
    assert(g.population.nearby.size() == 1 && g.population.residentAction(1, g.player.actorId).clip == Clip::Walk);
    assert(std::abs((child.pos - adult.pos).length() - .19f) < .001f);
    // The player walks up to a resident, who turns and pauses, then catches up.
    g.avatar.tracked = -1;
    g.avatar.center = adult.pos + adult.dir * .5f;
    step(1.01f);
    assert(g.population.nearby.at(0).task == Behaviour::Greet);
    assert(g.player.met.at({0, 0}).wave == 0 && !g.player.met.at({0, 0}).days);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::Wave);
    V2 hello = adult.pos;
    step(1.08f);
    assert((adult.pos - hello).length() < .001f && g.population.residentAction(1, g.player.actorId).clip == Clip::Idle);
    step(1.25f);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::Walk && adult.pos.X > hello.X);
    g.avatar.tracked = 0;
    step(1.45f);
    step(1.65f);
    assert(std::abs(g.population.nearby.at(0).progress - 1.65f) < .001f);

    // Two neighbours at different points on the same pavement stop together.
    neighbour.primary = adult.primary;
    neighbour.first = {&neighbour.primary, Working, 480, 11, 30};
    step(3);
    assert(g.population.nearby.at(0).partner == 2 && g.population.nearby.at(2).partner == 0);
    assert(adult.life.chatPartner == 2 && neighbour.life.chatPartner == 0);
    int joy = adult.life.happiness;
    g.population.converse(0, 2);
    assert(adult.life.happiness == joy);
    assert(g.population.nearby.at(0).facing.dot(g.population.nearby.at(2).facing) < -.99f);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::StandTalk);
    V2 chat = neighbour.pos;
    step(3.2f);
    assert((neighbour.pos - chat).length() < .001f);
    step(3.4f);
    assert(g.population.nearby.at(0).partner == -1 && g.population.nearby.at(2).partner == -1);
    assert(g.population.nearby.at(0).walkingWith == 2 && g.population.nearby.at(2).walkingWith == 0);
    V2 start = adult.pos;
    for (int k = 1; k <= 10; ++k)
        step(3.4f + k * .01f);
    assert(adult.pos.X > start.X && neighbour.pos.X > chat.X && std::abs(adult.pos.Y - neighbour.pos.Y) > .2f);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::Walk && adult.life.happiness == joy);
    assert((child.pos - neighbour.pos).length() > .2f);
    neighbour.first = {};

    // Approach the marked crossing, hold at the kerb for a bus, then clear it.
    float t = 4;
    step(t);
    while (t < 5 && g.population.nearby.at(0).task != Behaviour::Check)
        step(t += .01f);
    assert(g.population.nearby.at(0).task == Behaviour::Check);
    assert(g.population.nearby.at(0).walkingWith == -1 && g.population.residentAction(0, g.player.actorId).gesture == Gesture::None);
    V2 kerb = adult.pos;
    assert(kerb.X < -roadWidth(3) && g.population.residentAction(0, g.player.actorId).clip == Clip::CheckRoad);
    g.transport.buses.push_back({g.city.path(3, 4)});
    g.transport.buses[0].distance = 73;
    g.transport.buses[0].driver.velocity = 3;
    step(t += .11f);
    assert(g.population.nearby.at(0).task == Behaviour::Yield && (adult.pos - kerb).length() < .001f);
    g.transport.buses.clear();
    Vehicle car;
    car.pos = {0, 2};
    car.dir = {0, -1};
    car.driver.velocity = 3;
    g.transport.traffic.push_back(car);
    step(t += .01f);
    assert(g.population.nearby.at(0).task == Behaviour::Yield);
    g.transport.traffic.clear();
    step(t += .01f);
    assert(g.population.nearby.at(0).task == Behaviour::Cross && adult.pos.X > kerb.X);
    for (; t < 6.5f; t += .02f)
        step(t);
    assert(g.population.nearby.at(0).task == Behaviour::Walk &&
           std::abs(g.population.nearby.at(0).progress - (t - .02f)) < .001f);

    // An open shop with a lone vendor gets a conversation. Without a
    // vendor, the resident looks at the same storefront instead.
    step(7);
    g.city.catalog.push_back({"Milk tea", "drink", "milk-tea", 20});
    g.city.stores[19].push_back({"Tea stall", "stall", 0, {0}});
    adult.life.wallet = 50;
    g.city.sites.push_back({adult.pos + V2{0, .65f}, 180, 1, 1, .5f, 19});
    g.city.blocks[{0, 0}].sites.push_back(0);
    step(7.05f);
    assert(g.population.nearby.at(0).shop == 0 && g.population.nearby.at(0).task == Behaviour::Order);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::Order);
    assert(adult.life.wallet == 30 && adult.life.inventory == vector<int>{0});
    g.population.orderSnack(0, 0);
    assert(adult.life.wallet == 30 && g.shops.sold.empty());
    g.population.nearby.clear();
    g.city.sites[0].point.X -= 2.f / 113;
    step(7.05f);
    assert(g.population.nearby.at(0).task == Behaviour::Browse && g.population.nearby.at(0).facing.Y > .95f);
    assert(g.population.residentAction(0, g.player.actorId).clip == Clip::Browse);
    step(10);
    assert(adult.activity == Shopping && g.population.nearby.empty());
    assert(adult.life.chatPartner == 2 && adult.life.inventory == vector<int>{0});
    step(34);
    for (int i = 1; i <= 100 && g.population.nearby.at(0).task != Behaviour::Check; ++i)
        step(34 + .01f * i);
    assert(g.population.nearby.at(0).task == Behaviour::Check && adult.pos.X > roadWidth(3));
    g.avatar.zoom = 20;
    step(35);
    assert(g.population.nearby.empty());
    step(40);
    assert(adult.activity != Travel && child.activity != Travel);

    g.avatar.zoom = .56f;
    g.sim.weather.rain = 1;
    g.city.water.assign(4096 * 4096, 0);
    neighbour.first = {&neighbour.primary, Working, 480, 10, 20};
    step(7);
    assert(!g.population.residentUmbrella(1));
    assert(g.population.residentUmbrella(0) == (weatherSeed(0) % 10 < 7));
    g.city.sites[0].point = adult.pos + V2{0, .65f};
    step(7.02f);
    assert(g.population.nearby.at(0).task == Behaviour::SeekShelter);
    step(7.10f);
    assert(g.population.nearby.at(0).task == Behaviour::Shelter && !g.population.residentUmbrella(0));
    assert(g.population.nearby.at(2).task == Behaviour::Shelter && (adult.pos - neighbour.pos).length() > .3f);
    assert(g.city.underAwning(adult.pos) && g.city.underAwning(neighbour.pos));
    assert(std::abs((child.pos - adult.pos).length() - .19f) < .001f);
    g.sim.weather.rain = 0;
    step(7.12f);
    assert(g.population.nearby.at(0).task == Behaviour::LeaveShelter);
    step(7.22f);
    assert(g.population.nearby.at(0).task == Behaviour::Walk);
}

static void validateStreetWeather()
{
    Game g;
    g.city.nodes = {{0, 0}, {100, 0}, {200, 0}, {300, 0}, {400, 0}, {500, 0}};
    g.city.edges = {0, 1, 1, 1, 2, 1, 2, 3, 1, 3, 4, 1, 4, 5, 1};
    g.city.buildStreets();
    g.city.water.assign(4096 * 4096, 0);
    auto& weather = g.sim.weather;
    V2 lane{1, .18f}, feet{1, .68f}, dir{1, 0};
    auto depth = [&]() { return g.city.waterDepth(lane, weather); };
    assert(depth() == 0 && (g.transport.avoidPuddle(feet, dir) - feet).length() == 0);
    weather.wetness = weather.puddles = weather.rain = 1;
    float full = depth();
    assert(full > 12 && g.city.waterDepth({9, .18f}, weather) < full);
    vector<Monsoon::Runoff> streams;
    weather.wind = {-.6f, .5f};
    Monsoon::collect(streams, g.city, weather, lane, at(lane, 1), {1, 0}, 1, 7);
    assert(streams.size() == 1);
    auto stream = streams.front();
    assert(stream.drop(0).Y == 1 && stream.ground.X > lane.X && stream.ground.flat().Y > lane.Y);
    assert(std::abs(stream.drop(1).Y - g.city.streetHeight(stream.ground.flat())) < .0001f);
    assert(stream.depth == g.city.waterDepth(stream.ground.flat(), weather));
    Monsoon::collect(streams, g.city, {}, lane, at(lane, 1), {1, 0}, 1, 7);
    assert(streams.size() == 1);
    Animation pose;
    pose.footing.active = true;
    pose.footing.feet[1].point = lane;
    pose.phase = .26f;
    vector<Monsoon::Splash> hits;
    Monsoon::strike(hits, g.city, weather, pose, .24f, .195f, 7);
    Monsoon::strike(hits, g.city, weather, pose, .26f, .195f, 7);
    Monsoon::strike(hits, g.city, {}, pose, .24f, .195f, 7);
    assert(hits.size() == 1 && hits[0].strength == 1 && (hits[0].ground.flat()-lane).length() < .01f);
    assert(Monsoon::landing(.98f, .27f) == 1 && Monsoon::landing(.69f, .08f) == 0);
    assert(Monsoon::landing(.73f, .77f) == 0 && Monsoon::landing(.98f, .02f) < 0);
    auto detour = g.transport.avoidPuddle(feet, dir);
    assert(g.city.streetHeight(detour) == PavingHeight);
    assert(g.city.waterDepth(detour, weather) < g.city.waterDepth(feet, weather));
    weather.rain = weather.wetness = 0;
    weather.puddles = .6f;
    assert(depth() > 0 && depth() < full);
    weather.puddles = 0;
    assert(depth() == 0);
    // Runoff remains after the storm, then falls over successive game minutes.
    int draining = 0;
    for (int t = 35 * 1440; t < 44 * 1440 && draining < 10; ++t)
    {
        weather = weatherAt(t);
        float before = depth();
        weather = weatherAt(t + 1);
        draining = weather.rain == 0 && depth() < before && depth() > 0 ? draining + 1 : 0;
    }
    assert(draining == 10);

    weather = {};
    g.avatar.center = lane;
    for (int i = 2; i <= 5; ++i)
    {
        Place place{};
        place.spawn = g.city.nodes[i] * Units;
        std::fill_n(place.traffic, 96, 1.f);
        g.city.places.push_back(place);
    }
    g.menus.open(Panel::Lines);
    auto fair = g.actions.menu.actions;
    assert(fair.size() == 4 && fair.front().price == 30);
    weather.rain = 1;
    g.menus.open(Panel::Lines);
    auto wet = g.actions.menu.actions;
    assert(wet.size() == 2 && wet.front().price > fair.front().price && wet.front().minutes > fair.front().minutes);
    weather.wetness = weather.puddles = 1;
    g.menus.open(Panel::Lines);
    assert(g.actions.menu.actions.empty() && g.actions.menu.detail.find("flooded") != string::npos);
    g.menus.open(Panel::None);

    auto& member = g.household.family[0];
    Request input{1280, 720};
    input.Dt = .1f;
    input.Horizontal = 1;
    g.avatar.velocity = {1.65f, 0};
    g.navigate(input);
    assert(g.avatar.walking && (g.avatar.center - lane).length() < .025f);
    assert(member.clean < 68 && member.clothes.mud > 0);
    g.updateExposure(2);
    float soaked = member.clothes.wet;
    assert(soaked > 0 && g.household.family[1].clothes.wet == 0);
    g.city.sites.push_back({g.avatar.center + V2{0, .37f}, 180, 1, 1, .5f, 19});
    g.city.blocks[{0, 0}].sites.push_back(0);
    g.updateExposure(1);
    assert(member.clothes.wet < soaked && member.clothes.wet > 0);
    g.household.finish(0, g.household.make(Shower));
    assert(member.clothes.wet == 0 && member.clothes.mud == 0 && member.clean == 100);

    Vehicle v;
    v.pos = lane;
    v.dir = dir;
    v.model = 36;
    for (int axle : {0, 1})
    {
        auto& wheels = g.city.meshes[680 + axle];
        wheels.size.X = .34f;
        wheels.pivot.Z = axle ? .25f : -.25f;
    }
    g.transport.traffic.push_back(v);
    g.player.updateSpray();
    assert(g.player.spray.empty());
    g.transport.traffic.front().driver.velocity = 4;
    weather.rain = 0;
    g.avatar.center = {1.15f, .5f};
    assert(g.player.updateSpray() > 0 && g.player.spray.size() == 4);
    g.transport.traffic.clear();
    g.player.sedan = v;
    g.avatar.driving = true;
    for (float speed : {-3.f, 4.f})
    {
        g.player.sedan.driver.velocity = speed;
        assert(g.player.updateSpray() == 0 && g.player.spray.size() == 4);
        for (const auto& jet : g.player.spray)
            assert(jet.backward.dot(dir) * speed < 0);
    }
    weather = {};
    assert(g.player.updateSpray() == 0 && g.player.spray.empty());
}

static void validateClimate(Game& g)
{
    const auto winter = weatherAt(230 * 1440 + 406);
    const auto winterNoon = weatherAt(230 * 1440 + 720);
    const auto summer = weatherAt(52 * 1440 + 720);
    assert(winter.season == Season::Winter && winter.fog > .2f && winterNoon.fog == 0.f);
    assert(winter.rain < .15f);
    assert(summer.season == Season::Monsoon && summer.sunrise < winter.sunrise && summer.sunset > winter.sunset);
    assert(weatherAt(170 * 1440).season == Season::PostMonsoon);
    assert(weatherAt(480).season == Season::PreMonsoon);
    bool storm = false, drying = false;
    for (int minute = 35 * 1440; minute < 44 * 1440; minute += 2)
    {
        auto state = weatherAt(minute);
        storm |= state.storm > .45f;
        drying |= state.rain < .05f && state.wetness > .12f && state.puddles > .12f;
        assert(state.humidity >= 0 && state.humidity <= 1 && state.wind.length() <= 1.001f);
    }
    assert(storm && drying);
    int clock = g.sim.clock;
    bool cancelled = false, delayed = false;
    for (int day = 35; day < 44 && (!cancelled || !delayed); ++day)
    {
        g.sim.clock = day * 1440;
        g.population.planDay();
        cancelled |= std::any_of(g.population.people.begin(), g.population.people.end(),
                                 [](const Citizen& p) { return p.cancelledByWeather; });
        delayed |= std::any_of(g.population.people.begin(), g.population.people.end(),
                               [](const Citizen& p) { return p.first.weatherDelay; });
    }
    assert(cancelled && delayed);
    g.sim.clock = clock;
    g.population.planDay();
    g.population.updatePeople();
}

static void validateContinuity(Game& g)
{
    g.explore(g.city.home);
    g.household.autonomy = false;
    g.household.budget.funds = 20000;
    g.sim.clock = 1440 + 480; // Monday
    g.population.planDay();
    g.population.updatePeople();
    auto nextDay = [&]()
    {
        g.sim.clock = (g.sim.clock / 1440 + 1) * 1440 - 1;
        g.minute();
        g.sim.clock += 480;
        g.population.updatePeople();
    };
    auto action = [&](Verb verb)
    {
        for (int i = 0; i < int(g.actions.menu.actions.size()); ++i)
            if (g.actions.menu.actions[i].verb == verb)
                return i;
        return -1;
    };
    int id = 0;
    while (g.population.people.at(id).role != 2 || g.population.people[id].nights ||
           g.population.people[id].life.friendId < 0)
        ++id;
    auto& life = g.population.people[id].life;
    assert(g.population.people[life.friendId].life.friendId == id);
    assert(g.population.people[life.friendId].family != g.population.people[id].family);
    int pay = life.income, wallet = life.wallet, favourite = life.favourite;
    assert(pay > 0 && favourite >= 0);
    auto meet = [&]()
    {
        g.menus.open(Panel::None);
        g.actions.prompt = {Target::Resident, id, -1, g.avatar.center, 0, g.population.people[id].name};
        g.actions.interact();
    };
    meet();
    g.actions.choose(action(Verb::Greet));
    const string firstGreeting = g.notices.cues.back().name;
    assert(firstGreeting.starts_with("Dialogue/") && firstGreeting.ends_with("/hello"));
    g.household.bag = {favourite};
    meet();
    assert(action(Verb::Greet) < 0 && action(Verb::Share) >= 0);
    g.actions.choose(action(Verb::Share));
    assert(g.household.bag.empty() && life.inventory.size() == 2);
    int affinity = g.player.met.at({0, id}).affinity;
    assert(affinity >= 29 && g.player.met.at({0, id}).gift == favourite);
    g.household.selected = 1;
    meet();
    assert(action(Verb::Greet) >= 0 && !g.player.met.count({1, id}));
    g.household.selected = 0;
    meet();
    g.actions.choose(action(Verb::Profile));
    assert(g.menus.panel == Panel::Profile && g.menus.focus == id);
    g.menus.open(Panel::None);

    int site = 0;
    while (g.city.sites.at(site).model != 1)
        ++site;
    auto shop = [&](Target target = Target::Store, int sign = 1)
    {
        g.menus.open(Panel::None);
        g.avatar.room = {site, sign};
        g.actions.prompt = {target, site, sign, {}, 0, ""};
        g.actions.interact();
    };
    std::array key{0, site, 1};
    shop();
    g.household.bag.assign(Household::Capacity, favourite);
    g.actions.choose(action(Verb::Pack));
    assert(g.player.customers.empty());
    g.household.bag.clear();
    g.actions.choose(action(Verb::Eat));
    shop(Target::Table);
    g.actions.choose(action(Verb::Eat));
    assert(g.player.customers.at(key).days == 1);
    int happiness = life.happiness, stress = life.stress;
    assert(g.save());
    g.player.met.clear();
    g.player.customers.clear();
    life = {};
    assert(g.restore());
    assert(life.happiness == happiness && life.stress == stress && life.favourite == favourite &&
           life.inventory.size() == 2 && g.player.met.at({0, id}).affinity == affinity);
    nextDay();
    assert(life.wallet >= wallet + pay - 100 && life.progress == life.wallet);
    g.actions.exitBuilding();
    meet();
    g.actions.choose(action(Verb::Greet));
    assert(g.player.met.at({0, id}).days == 2 && g.player.met.at({0, id}).affinity > affinity);
    assert(g.notices.cues.back().name == firstGreeting.substr(0, firstGreeting.rfind('/')) + "/reunion");
    g.menus.open(Panel::None);
    for (int day = 2; day <= 4; ++day)
    {
        shop();
        assert(g.actions.menu.actions.at(0).price == (day == 4 ? 18 : 20));
        assert(action(Verb::AcceptTea) < 0);
        g.actions.choose(action(Verb::Eat));
        nextDay();
    }
    assert(g.sim.clock / 1440 == 5 && g.player.customers.at(key).days == 4);
    assert(g.save());
    g.player.customers.clear();
    assert(g.restore());
    g.household.selected = 1;
    shop();
    assert(g.actions.menu.actions.at(0).price == 20 && action(Verb::AcceptTea) < 0);
    g.household.selected = 0;
    shop(Target::Store, 0);
    assert(g.actions.menu.actions.at(0).price == 20 && action(Verb::AcceptTea) < 0);
    shop(Target::Table);
    assert(g.actions.menu.detail.find("Milk tea") != string::npos && action(Verb::AcceptTea) >= 0);
    int cash = g.household.budget.funds;
    g.actions.choose(action(Verb::Pack));
    assert(g.household.budget.funds == cash - 18 && g.household.budget.statements[0].net() == -18);
    shop();
    int before = g.sim.clock;
    g.actions.choose(action(Verb::AcceptTea));
    assert(g.sim.clock == before + 15 && g.household.budget.funds == cash - 18);
    g.household.family[1].clothes = {.75f, .5f};
    assert(g.save());
    g.household.family[1].clothes = {};
    assert(g.restore());
    assert(g.household.family[1].clothes.wet == .75f && g.household.family[1].clothes.mud == .5f);
    shop();
    assert(action(Verb::AcceptTea) < 0 && g.player.customers.at(key).teaDay == 5);
    g.menus.open(Panel::Acquaintances);
    assert(g.menus.directory.size() == 2 && g.menus.directory.front().id == site);
    // Remote check-ins share the daily limit with street greetings. Friendship
    // now affects a first introduction to the resident's own friend.
    g.player.greetResident(id, true);
    assert(g.player.met.at({0, id}).days == 3);
    g.player.greetResident(id);
    assert(g.player.met.at({0, id}).days == 3);
    assert(g.player.greetResident(life.friendId).find("told me about you") != string::npos);
    // An invalid social record must not partially replace the live household.
    std::ifstream input(g.saves.saveFile);
    string data((std::istreambuf_iterator<char>(input)), {});
    string header = "\n" + to_string(g.population.people.size()) + " \n";
    size_t start = data.find(header);
    assert(start != string::npos);
    std::ofstream(g.saves.saveFile) << data.substr(0, start + header.size()) << "0 101 0 0 0 -1 -1 -1 0\nEND";
    ++g.household.budget.funds;
    assert(!g.restore() && g.household.budget.funds == cash - 17 && g.player.customers.at(key).teaDay == 5);
    assert(data.starts_with("DhakaNative10 "));
    auto reject = [&](const string& contents)
    {
        std::ofstream(g.saves.saveFile) << contents;
        assert(!g.restore() && g.household.budget.funds == cash - 17 && g.player.customers.at(key).teaDay == 5);
        assert(g.player.met.at({0, id}).days == 3);
    };
    for (int version = 1; version < 10; ++version)
        reject("DhakaNative" + to_string(version) + data.substr(data.find(' ')));
    reject(data.substr(0, data.rfind("END")));
    reject(data + "unexpected");
}

static void validatePopulation(Game& g)
{
    const auto& city = g.city;
    assert(city.censusPopulation == 10295786 && city.fringePopulation == 2318377);
    const int total = city.censusPopulation + city.fringePopulation;
    vector<bool> seen(total);
    std::array<int, 8> counts{};
    // Check the compact timetable against a full enumeration. Every resident
    // must have a unique ID and exactly one activity, including the named row.
    for (const auto& d : city.districts)
        for (int i = 0; i < int(d.profiles.size()); ++i)
        {
            seen[d.first + i] = true;
            ++counts[g.population.people[d.profiles[i]].activity];
        }
    for (size_t street = 0; street < city.footfall.size(); ++street)
    {
        auto range = city.footfall[street];
        for (int i = 0; i < range.count; ++i)
        {
            auto [home, local] = city.districts[city.districtByStreet[street]].personAt(range.start + i);
            const auto& d = city.districts[home];
            assert(local >= int(d.profiles.size()) && local < d.count && !seen[d.first + local]);
            seen[d.first + local] = true;
            ++counts[g.population.localActivity(home, local)];
        }
    }
    assert(std::count(seen.begin(), seen.end(), true) == total);
    assert(counts == g.population.fullTotals);
    g.scene.refreshWalkers();
    assert(!g.scene.walkers.empty());
    for (const auto& w : g.scene.walkers)
    {
        assert(seen.at(w.id));
        seen[w.id] = false;
        assert(w.activity == Travel || w.activity == Shopping || w.activity == Visiting);
    }
}

static void validateMannerisms()
{
    Game g;
    g.population.people.resize(2);
    auto& young = g.population.people[0];
    auto& older = g.population.people[1];
    young.age = 19;
    older.age = 74;
    young.companion = older.companion = -1;
    assert(young.walkingPace() > older.walkingPace());
    float brisk = older.walkingPace();
    older.life.personality = Temperament::Reserved;
    assert(older.walkingPace() < brisk && older.expressiveness() < young.expressiveness());
    g.sim.clock = 720;
    g.sim.weather.humidity = .8f;
    g.scene.animationDt = .1f;
    auto walk = [&](int id, Performance act)
    {
        ActorKey key{Role::Resident, id};
        g.scene.actor(key, 0, at(g.population.people[id].pos), 180, .195f, Clip::Walk, id, act);
        return g.scene.animations.at(key);
    };
    bool phone = false, wipe = false;
    for (int i = 0; i < 510; ++i)
    {
        g.sim.clock = 720 + i / 100;
        g.sim.fraction = (i % 100) * .01f;
        auto action = g.population.walkingAction(0, 0);
        Performance act;
        act.gesture = action.gesture;
        act.progress = action.progress;
        auto motion = walk(0, act);
        if (act.gesture == Gesture::Phone)
        {
            assert(motion.carry == Carry::Phone && g.scene.draws.back().Id == 29);
            phone = true;
        }
        if (act.gesture == Gesture::Wipe && act.progress > .4f && act.progress < .6f)
        {
            assert(motion.wiping && motion.reach > .95f && motion.hand.Y > .16f && motion.carry == Carry::None);
            g.sim.weather.season = Season::Winter;
            assert(g.population.walkingAction(0, 0).gesture == Gesture::None);
            g.sim.weather.season = Season::PreMonsoon;
            wipe = true;
        }
        g.sim.weather.rain = .6f;
        assert(g.population.walkingAction(0, 0).gesture == Gesture::None);
        g.sim.weather.rain = 0;
    }
    assert(phone && wipe);
    young.activity = older.activity = Travel;
    young.current = {&young.primary, Shopping, 680, 10, 20};
    auto bag = walk(0, {});
    assert(bag.bag && g.scene.draws.back().Id == GroceryBag);
    assert(walk(1, {}).lean > bag.lean);
    young.pos = {0, 0};
    older.pos = {.23f, 0};
    g.population.nearby[0].walkingWith = 1;
    g.population.nearby[1].walkingWith = 0;
    for (float t : {1.f, 3.4f})
    {
        g.scene.seconds = g.scene.faceTime = t;
        auto a = walk(0, {}), b = walk(1, {});
        assert(a.headYaw > 0 && b.headYaw < 0 && a.eyeSide < 0 && b.eyeSide > 0);
        assert((a.reach > 0) == (t < 2) && (b.reach > 0) == (t > 2));
        assert(a.speech * b.speech == 0);
    }
    auto& mind = g.population.nearby[0];
    mind.walkingWith = -1;
    mind.task = Behaviour::Greet;
    mind.greeting = g.player.actorId;
    auto& memory = g.player.met[{0, 0}];
    memory.days = 1;
    memory.last = 0;
    assert(g.population.residentAction(0, g.player.actorId).gesture == Gesture::Nod);
    memory.giftDay = 0;
    memory.gift = 0;
    assert(string(g.population.residentAction(0, g.player.actorId).label) == "Remembered your gift");
    {
        PlayerState passerby(g.world);
        assert(string(g.population.residentAction(0, passerby.actorId).label) == "Saying hello");
    }
    g.household.selected = 1;
    assert(string(g.population.residentAction(0, g.player.actorId).label) == "Saying hello");
    young.life.favourite = 0;
    g.city.catalog.resize(1);
    g.player.met[{1, 0}].wave = 0;
    g.sim.clock += 1440;
    assert(g.player.greetResident(0).find("remember you waving") != string::npos);
    g.sim.clock += 7 * 1440;
    assert(g.player.greetResident(0).find("been a while") != string::npos);

    g.city.stores[1].push_back({"Shop", "market", 0, {0}});
    g.city.sites.push_back({{}, 0, 1, 1, 1, 1});
    g.avatar.room = {0, 0};
    g.scene.screen = {1280, 720};
    for (int i = 0; i < 10; ++i)
        g.scene.drawRoom();
    auto& clerk = g.scene.animations.at({Role::Clerk, 0});
    assert(clerk.reach > .9f && clerk.headPitch < 0);
    float paused = clerk.sortingTime;
    g.avatar.room.pos = {.6f, -.8f};
    g.scene.drawRoom();
    assert(clerk.clip == Clip::StandTalk && clerk.sortingTime == paused);
    g.avatar.counterReach = true;
    g.avatar.gestureUntil = g.scene.seconds + 1.45f;
    g.scene.drawRoom();
    assert(clerk.clip == Clip::Order && clerk.reach > 0 && clerk.counterOffset.Y > 0);
    V2 served = clerk.counterOffset;
    g.avatar.gestureUntil = 0;
    g.scene.drawRoom();
    assert(clerk.counterOffset.Y == served.Y && clerk.sortingTime == paused);
    g.avatar.room.pos = {0, 2.35f};
    g.scene.drawRoom();
    assert(clerk.counterOffset.Y < served.Y && clerk.sortingTime > paused);
}

static void validateJourneySave(const string& save)
{
    Game g;
    g.saves.saveFile = save;
    g.city.nodes = {{0, 0}, {500, 0}, {1000, 0}, {1500, 0}, {2000, 0}};
    g.city.edges = {0,1,3, 1,2,3, 2,3,3, 3,4,3};
    g.city.buildStreets();
    g.city.prepareTraffic();
    g.population.people.resize(2);
    for (auto& p : g.population.people)
    {
        p.age = 30;
        p.role = 2;
        p.companion = -1;
        p.primary = g.city.path(1, 3);
        p.local = g.city.path(1, 2);
        p.life.wallet = 100;
        p.first = {&p.primary, Working, g.sim.clock, 12, 120};
    }
    auto& t = g.transport;
    auto& rider = g.population.people.front();
    g.player.preview = g.city.path(0, 4);
    assert(g.player.launch());
    t.commuteMinute();
    g.minute();
    assert(t.buses.front().waiting == vector<int>({0, 1}));
    assert(g.save() && g.restore());
    assert(t.buses.front().waiting == vector<int>({0, 1}));
    for (int i = 0; i < 6 && rider.journey.leg != JourneyStage::OnBus; ++i)
        g.minute();
    assert(rider.journey.leg == JourneyStage::OnBus && rider.life.wallet == 90);
    t.advanceTraffic(3, false);
    g.sim.fraction = .05f;
    V2 before = rider.pos;
    assert(g.save() && g.restore());
    assert(t.buses.front().passengers == vector<int>({0, 1}) && t.buses.front().receipts == 20);
    assert((rider.pos - before).length() < .001f && g.sim.fraction == .05f);
    for (int i = 0; i < 10 && rider.journey.leg == JourneyStage::OnBus; ++i)
        g.minute();
    assert(t.buses.front().riders == 0 && t.buses.front().trips == 0);
    assert(rider.life.wallet == 90 && rider.commute[0].mode == TravelMode::Bus);
    assert(g.save() && g.restore() && rider.commute[0].fare == 10 && rider.activity == Working);
    g.sim.clock = rider.journey.visit.end() - rider.journey.visit.travel;
    t.commuteMinute();
    assert(rider.journey.returning && rider.journey.board == 3 && rider.journey.exit == 1);
    g.player.retire();
    assert(rider.journey.line == -1 && rider.journey.result.missed);
}

static int servings(Game& g, int id, float y)
{
    g.scene.drawWorld();
    return std::count_if(g.scene.draws.begin(), g.scene.draws.end(), [&](const Draw& d)
                         { return d.Id == id && std::abs(d.Origin.Y - y) < .001f; });
}

static int playerPlate(Game& g)
{
    g.scene.drawWorld();
    for (const auto& d : g.scene.draws)
        if (d.Origin.Z < RoomLayout::islandZ && d.Origin.Y == RoomLayout::tableTop &&
            d.Id >= Food::EggRice && d.Id <= Food::Bakarkhani)
            return d.Id;
    return 0;
}

static void validateKitchen(Game& g)
{
    auto& h = g.household;
    auto& member = h.family[h.selected];
    auto& a = g.actions;
    auto visit = [&](const string& product, Target target)
    {
        for (int i = 0; i < int(g.city.sites.size()); ++i)
        {
            int model = g.city.sites[i].model;
            if (size_t(model) >= g.city.stores.size())
                continue;
            for (int j = 0; j < int(g.city.stores[model].size()); ++j)
                for (int k : g.city.shopAt(i, j).stock)
                    if (g.city.catalog[k].id == product)
                    {
                        g.avatar.room = {i, j};
                        a.prompt = {target, i, j, {-1, 1}, 0, "Order"};
                        a.interact();
                        return k;
                    }
        }
        assert(false);
        return -1;
    };
    auto choose = [&](Verb verb, int index)
    {
        for (int i = 0; i < int(a.menu.actions.size()); ++i)
            if (a.menu.actions[i].verb == verb && a.menu.actions[i].index == index)
            {
                a.choose(i);
                return;
            }
        assert(false);
    };
    int funds = h.budget.funds, start = g.sim.clock;
    member.food = 10;
    int meal = visit("kacchi", Target::Table);
    choose(Verb::Eat, meal);
    assert(h.budget.funds == funds && g.sim.clock == start);
    choose(Verb::Serve, meal);
    funds -= g.city.catalog[meal].price;
    assert(g.avatar.room.table == -1 && member.food > 75 && g.sim.clock == start + 20);
    assert(h.budget.funds == funds && g.shops.remainingStock(a.prompt, meal) == 4);
    assert(g.avatar.room.serving == meal && servings(g, Food::Kacchi, RoomLayout::tableTop) >= 1);
    assert(servings(g, Food::Kacchi, RoomLayout::counterTop) == 1);
    auto& sold = g.shops.sold.at({g.avatar.room.site, g.avatar.room.sign, meal});
    sold = 5;
    assert(!servings(g, Food::Kacchi, RoomLayout::counterTop));
    assert(servings(g, Food::Kacchi, RoomLayout::tableTop) == 1);
    sold = 1;
    // A later purchase at the same shop must not change the saved plate.
    auto& room = g.avatar.room;
    auto key = std::array{h.selected, room.site, room.sign};
    for (int item : g.city.shopAt(room.site, room.sign).stock)
        if (item != meal)
            g.player.customers.at(key).product = item;
    assert(g.player.customers.at(key).product != meal);
    assert(g.save() && g.restore() && room.serving == meal && playerPlate(g) == Food::Kacchi);
    room.serving = -1;
    assert(g.save() && g.restore() && room.serving == -1 && !playerPlate(g));
    int takeaway = visit("tehari", Target::Store);
    float food = member.food;
    choose(Verb::Pack, takeaway);
    funds -= g.city.catalog[takeaway].price;
    assert(g.sim.clock == start + 30 && member.food < food && !g.avatar.room.table);
    assert(h.bag == vector<int>{takeaway} && h.budget.funds == funds);
    g.avatar.room.pos = {0, -.8f};
    assert(g.avatar.room.takeaway && servings(g, FoodBox, RoomLayout::counterTop) == 1);
    a.openBag();
    choose(Verb::Use, 0);
    assert(h.bag.empty() && member.food > food - 1);
    g.menus.open(Panel::None);
    int rice = visit("rice", Target::Store);
    for (auto id : {"rice", "broiler", "milk"})
    {
        int item = -1;
        for (int k : a.venue().stock)
            if (g.city.catalog[k].id == id)
                item = k;
        assert(item >= 0 && g.menus.panel == Panel::Interact);
        choose(Verb::Pack, item);
        funds -= g.city.catalog[item].price;
        assert(h.budget.funds == funds && h.bag.back() == item);
    }
    g.avatar.room = {};
    g.toggleHome();
    a.openKitchen();
    choose(Verb::Prepare, 0);
    assert(!member.current() && !a.menu.feedback.empty());
    choose(Verb::StoreFood, -1);
    assert(h.bag.empty() && h.pantry.size() == 3 && h.canPrepare(0) && h.canPrepare(1));
    assert(servings(g, Food::RiceSack, .94f) == 1 && servings(g, Food::MilkCarton, .94f) == 1);
    choose(Verb::Prepare, 0);
    assert(member.current() && !h.canPrepare(1));
    h.cancel(h.selected, 0);
    assert(h.canPrepare(1));
    a.openKitchen();
    choose(Verb::Prepare, 0);
    member.food = 12;
    int cooking = member.cooking;
    g.minute(true);
    assert(g.save());
    h.pantry.clear();
    assert(g.restore() && h.pantry.size() == 3 && !h.canPrepare(1));
    assert(member.current() && member.current()->elapsed == 1);
    assert(servings(g, Food::MorogPolao, .94f) == 1 && !servings(g, Food::RiceSack, .94f));
    a.openKitchen(true);
    choose(Verb::Retrieve, 0);
    assert(h.bag.empty() && h.pantry.size() == 3 && a.menu.feedback == "Reserved for cooking");
    g.menus.open(Panel::None);
    for (int i = 1; i < Household::recipes[0].minutes; ++i)
        g.minute(true);
    assert(!member.current());
    assert(h.pantry.size() == 1 && member.cooking == cooking + 1 && member.food > 70);
    assert(!servings(g, Food::MorogPolao, .94f) && servings(g, Food::MilkCarton, .94f) == 1);
    assert(h.budget.funds == funds);
    a.openKitchen();
    assert(std::any_of(a.menu.actions.begin(), a.menu.actions.end(), [](const Choice& c)
                       { return c.verb == Verb::Prepare && c.index == 1 && c.label.ends_with("Need rice"); }));
    a.openKitchen(true);
    choose(Verb::Retrieve, 0);
    assert(h.pantry.empty() && h.bag.size() == 1 && g.city.catalog[h.bag[0]].id == "milk");
    g.menus.open(Panel::None);
    assert(g.save());
    h.pantry = h.bag;
    assert(g.restore() && h.pantry.empty() && h.bag.size() == 1);

    // Uncooked ingredients cannot be eaten to clear a full bag.
    h.bag.assign(Household::Capacity, rice);
    h.pantry = h.bag;
    a.openBag();
    choose(Verb::InspectItem, 2);
    choose(Verb::BackToBag, -1);
    assert(h.bag.size() == Household::Capacity);
    choose(Verb::InspectItem, 2);
    choose(Verb::Discard, 2);
    assert(h.bag.size() == Household::Capacity - 1 && h.budget.funds == funds);
    a.openKitchen(true);
    choose(Verb::Retrieve, 0);
    assert(h.pantry.size() == Household::Capacity - 1 && h.bag.size() == Household::Capacity);
}

static auto playerClick(Game& g)
{
    return [&g](const string& prefix)
    {
        auto& ui = g.menus;
        g.tick({1280, 720});
        for (auto& label : ui.labels)
            if (label.caption.starts_with(prefix))
            {
                Request e{};
                e.X = label.Area.X + label.Area.W * .5f;
                e.Y = label.Area.Y + label.Area.H * .5f;
                e.Kind = 2;
                g.event(e);
                e.Kind = 4;
                g.event(e);
                return;
            }
        std::cerr << "Missing control " << prefix << "\n";
        for (auto& label : ui.labels)
            if (!label.caption.empty())
                std::cerr << label.caption << "\n";
        std::abort();
    };
}

static void validateWork(Game& g)
{
    auto& ui = g.menus;
    auto& h = g.household;
    auto& stall = h.stall;
    auto& budget = h.budget;
    auto& a = g.actions;
    auto click = playerClick(g);
    auto counter = [&]()
    {
        g.tick({1280, 720});
        assert(a.prompt.kind == Target::Store && g.avatar.room);
        g.event({1280, 720, 1, 6});
        assert(ui.panel == Panel::Interact);
    };
    auto visit = [&](int site, int sign)
    {
        ui.open(Panel::None);
        g.avatar.center = g.city.shopDoor(site, sign);
        g.avatar.yaw = g.city.sites[site].yaw;
        g.tick({1280, 720});
        assert(a.prompt.kind == Target::Store && a.prompt.id == site && a.prompt.sign == sign);
        g.event({1280, 720, 1, 6});
        assert(g.avatar.room.site == site);
        Request step{1280, 720};
        step.Dt = .1f;
        step.Vertical = 1;
        for (int i = 0; i < 24; ++i)
            g.avatar.walkRoom(step);
        counter();
    };
    g.resetView();
    g.avatar.center = h.profile.entrance;
    g.avatar.zoom = .56f;
    budget.funds = 6000;
    assert(h.rent == Economy::rent(2) && !h.prepaid);
    ui.open(Panel::Phone);
    click("Marketplace");
    click("Apartment rental");
    click("Prepay rent");
    int cash = 6000 - h.rentOffer();
    assert(budget.funds == cash && h.prepaid == 3 && !h.prepayRent());
    click("All apps");
    click("Careers");
    click("Courier jobs");
    auto shop = ui.directory.at(0);
    click(shop.title);
    assert(ui.waypointName == shop.title);
    visit(shop.id, shop.sign);
    click("Rent tea stall");
    assert(stall.paid && stall.at(shop.id, shop.sign) && ui.panel == Panel::Stall);
    click("Buy kettle");
    click("Grocer");
    click("Tk 25");
    cash -= Economy::StallRent + Economy::Kettle + 100;
    assert(budget.funds == cash && stall.kettle && stall.price == 25 && stall.stock == 10);
    click("Close");
    counter();
    int buyer = g.player.teaBuyer();
    assert(buyer >= 0);
    auto& life = g.population.people[buyer].life;
    int wallet = life.wallet;
    click("Serve ");
    cash += 25;
    assert(life.wallet == wallet - 25 && g.city.catalog[life.inventory.back()].id == "milk-tea");
    assert(budget.funds == cash && stall.stock == 9 && stall.sold == 1 && !stall.wages);
    counter();
    click("Manage tea stall");
    click("Tk 15");
    click("Hire ");
    click("Close");
    counter();
    click("Pick up a delivery");
    assert(a.menu.actions.size() >= 2);
    auto dest = ui.directory.at(a.menu.actions[0].index);
    click(dest.title + "   /");
    assert(ui.panel == Panel::None && h.parcel.at(dest.id, dest.sign) && budget.funds == cash);
    assert((ui.waypoint - dest.point).length() < .001f);
    assert(g.save());
    h.parcel = {};
    h.stall = {};
    h.prepaid = 0;
    assert(g.restore() && h.parcel.at(dest.id, dest.sign) && stall.staffed && stall.stock == 9 && h.prepaid == 3);
    assert(budget.statements[0].amounts[size_t(Account::Stall)] == 25 - Economy::StallRent - Economy::Kettle - 100);
    counter();
    assert(std::none_of(a.menu.actions.begin(), a.menu.actions.end(), [](const Choice& c)
                        { return c.verb == Verb::Deliver || c.verb == Verb::DeliveryList; }));
    ui.open(Panel::None);
    a.exitBuilding();
    for (int i = 0; i < 30; ++i)
        g.minute();
    assert(stall.stock == 6 && stall.sold == 4 && stall.wages == 12 && stall.receipts == 70);
    cash += 33;
    assert(budget.funds == cash);
    visit(dest.id, dest.sign);
    cash += h.parcel.pay;
    click("Hand over parcel   +");
    assert(budget.funds == cash && h.parcel.site < 0 && h.deliveries == 1);
    counter();
    assert(std::none_of(a.menu.actions.begin(), a.menu.actions.end(),
                        [](const Choice& c) { return c.verb == Verb::Deliver; }));
    ui.open(Panel::None);
    a.exitBuilding();
    visit(shop.id, shop.sign);
    click("Pick up a delivery");
    click(dest.title + "   /");
    ui.open(Panel::SideJobs);
    click("Cancel delivery");
    assert(h.parcel.site < 0 && ui.waypointName.empty() && budget.funds == cash);
    ui.open(Panel::None);
    counter();
    click("Pick up a delivery");
    click(dest.title + "   /");
    a.exitBuilding();
    while (g.sim.clock % 1440)
        g.minute();
    assert(h.parcel.site < 0 && ui.waypointName.empty() && h.deliveries == 1);
    cash += 6 * 11 - Economy::StallRent - Economy::Pantry;
    assert(stall.paid && !stall.stock && !stall.sold && !stall.wages && budget.funds == cash && h.prepaid == 2);
    ui.open(Panel::SideJobs);
    click("Manage stall");
    click("Wholesale");
    assert(stall.stock == 30);
    for (int i = 0; i < 120; ++i)
        g.minute();
    assert(stall.stock == 30);
    click("End stall lease");
    click("Keep stall");
    assert(stall.paid && stall.stock == 30);
    assert(g.save());
    std::ifstream input(g.saves.saveFile);
    string data((std::istreambuf_iterator<char>(input)), {});
    size_t start = data.find("WORK 2 ");
    assert(start != string::npos);
    std::ofstream(g.saves.saveFile) << string(data).replace(start, 7, "WORK 4 ");
    assert(!g.restore() && stall.stock == 30 && h.prepaid == 2);
    std::ofstream(g.saves.saveFile) << data.substr(0, start) << "END";
    assert(!g.restore() && h.rent == Economy::rent(2) && h.prepaid == 2 && h.deliveries == 1);
    click("End stall lease");
    click("End lease and give up supplies");
    assert(stall.site < 0 && g.save());
    ui.open(Panel::None);
    std::cout << "Solo lease, courier, tea sales, wages, midnight and work saves passed" << std::endl;
}

static void validateSocial(Game& g)
{
    auto& ui = g.menus;
    auto& pop = g.population;
    auto& room = g.avatar.room;
    auto& h = g.household;
    auto& a = g.actions;
    Request frame{1280, 720};
    auto click = playerClick(g);
    auto table = [&]()
    {
        room.pos = {-2, 1.6f};
        g.tick(frame);
        assert(a.prompt.kind == Target::Table);
        g.event({1280, 720, 1, 6});
    };
    ui.open(Panel::Businesses);
    auto tea = std::find_if(ui.directory.begin(), ui.directory.end(), [&](const Prompt& p)
                            { return g.city.shopAt(p.id, p.sign).kind == "tea"; });
    assert(tea != ui.directory.end());
    a.prompt = *tea;
    a.enterBuilding();
    table();
    int id = room.patron;
    assert(id >= 0);
    click("Drink");
    table();
    click("Talk to ");
    click("Introduce yourself");
    assert(ui.panel == Panel::Interact && a.menu.target.id == id);
    const auto greeting = g.notices.cues.back().name;
    assert(greeting.starts_with("Dialogue/") && greeting.ends_with("/hello"));
    click("I’m well");
    assert(!a.menu.feedback.empty() && g.notices.cues.back().name == greeting.substr(0, greeting.rfind('/')) + "/well");
    click("Exchange numbers");
    auto key = std::make_pair(h.selected, id);
    assert(g.player.met.at(key).exchanged == g.sim.clock);
    a.exitBuilding();
    for (int i = 0; i < 30; ++i)
        g.minute();
    assert(g.notices.news.find("Dinner tonight") != string::npos);
    g.event({1280, 720, 1, 17});
    click("Messages");
    click("Acquaintances");
    click(pop.people[id].name);
    click("Dinner plans");
    assert(ui.panel == Panel::Dinner && !ui.directory.empty());
    auto venue = ui.directory.front();
    click("Not tonight");
    assert(g.player.dinner.guest < 0);
    ui.open(Panel::Dinner);
    click(venue.title);
    assert(g.player.dinner.guest == id && ui.waypointName == venue.title);
    ui.open(Panel::Plans);
    click("Dinner ");
    click("Cancel dinner");
    assert(g.player.dinner.guest < 0 && g.player.met.at(key).exchanged >= 0);
    ui.open(Panel::Dinner);
    click(venue.title);
    assert(g.save());
    g.player.dinner = {};
    g.player.met.clear();
    assert(g.restore() && g.player.dinner.guest == id && g.player.met.at(key).exchanged >= 0);
    a.prompt = venue;
    a.enterBuilding();
    int arrival = g.sim.clock;
    table();
    click("Wait for dinner");
    assert(g.sim.clock == g.player.dinner.arrival && pop.people[id].activity == Visiting && room.serving < 0);
    table();
    assert(a.menu.actions.front().verb == Verb::Talk && a.menu.actions.front().index == id);
    int funds = h.budget.funds, affinity = g.player.met.at(key).affinity;
    pop.people[id].life.wallet = 1000;
    click("Order or take away");
    int meal = a.menu.actions.front().index;
    int price = a.menu.actions.front().price;
    int stock = g.shops.remainingStock(venue, meal);
    assert(g.save());
    g.shops.sold[{venue.id, venue.sign, meal}] = 4;
    click("Split ");
    assert(h.budget.funds == funds && pop.people[id].life.wallet == 1000 && g.player.dinner.meal == -1);
    assert(a.menu.feedback.find("Only one") != string::npos);
    g.shops.sold[{venue.id, venue.sign, meal}] = 5 - stock;
    click("Split ");
    assert(pop.people[id].life.wallet == 1000 - price && h.budget.funds == funds - price);
    assert(g.shops.remainingStock(venue, meal) == stock - 2);
    assert(g.player.receipt.paid == price && g.player.receipt.bill == 2 * price);
    assert(g.restore());
    while (g.player.dinner.guest >= 0)
        g.minute();
    assert(g.player.met.at(key).affinity == affinity - 3 && h.budget.funds == funds);
    assert(g.restore());
    pop.people[id].life.wallet = 0;
    table();
    click("Order or take away");
    assert(std::none_of(a.menu.actions.begin(), a.menu.actions.end(),
                        [](const Choice& c) { return c.verb == Verb::Split; }));
    click("Pay for both");
    assert(pop.people[id].life.wallet == 0 && h.budget.funds == funds - 2 * price);
    assert(room.table == -1 && g.player.met.at(key).affinity > affinity);
    assert(g.save());
    g.player.receipt = {};
    assert(g.restore() && g.player.receipt.player == arrival && g.player.receipt.guest == id);
    assert(g.player.receipt.paid == price * 2 && g.player.receipt.meal == meal && g.player.met.at(key).dinners == 1);
    assert(servings(g, Food::model(g.city.catalog.at(meal).id), RoomLayout::tableTop) == 2);
    for (int i = 0; i < 6; ++i)
        g.minute();
    assert(g.player.dinner.guest < 0 && g.player.receipt.guest == id);
    assert(playerPlate(g) == Food::model(g.city.catalog.at(meal).id));
}

static void validateCarrom()
{
    auto shot = [](float dt)
    {
        Match m;
        m.start(Match::Carrom, -1, 5);
        m.aimAt({190, 414});
        m.aimAt({250, 235});
        m.play();
        for (int i = 0; i < 500 && m.phase == Match::Rolling; ++i)
            m.advance(dt);
        assert(m.phase == Match::Break);
        return m;
    };
    auto fine = shot(1.f / 60), coarse = shot(.091f);
    for (size_t i = 0; i < fine.pieces.size(); ++i)
    {
        assert(fine.pieces[i].pocketed == coarse.pieces[i].pocketed);
        assert((fine.pieces[i].pos - coarse.pieces[i].pos).length() < .001f);
    }
    assert((fine.pieces[1].pos - V2{250, 250}).length() > 1);
    Match m;
    m.start(Match::Carrom, -1, 5);
    m.phase = Match::Rolling;
    m.pieces[1].pos = {39, 39};
    m.advance(.05f);
    assert(m.score == 2 && m.pieces[1].pocketed);
    m.turns = 2;
    m.phase = Match::Rolling;
    m.captured = 0;
    m.pieces[0].pos = {42, 42};
    m.advance(.05f);
    assert(m.score == 1 && m.pieces[0].pocketed);
}

static void validateSports(Game& g)
{
    auto& ui = g.menus;
    auto& m = ui.match;
    auto& h = g.household;
    auto& pop = g.population;
    auto click = playerClick(g);
    auto key = [&](int k) { g.event({1280, 720, 1, k}); };
    g.toggleHome();
    assert(g.avatar.inside);
    key(17);
    click("Messages");
    click("Sports club");
    assert(ui.panel == Panel::Recreation);
    ui.joinMatch(-1);
    assert(ui.panel == Panel::Recreation);
    click("Pin ");
    assert(ui.waypointName.ends_with("sports club"));
    g.toggleHome();
    g.avatar.center = ui.waypoint;
    g.tick({1280, 720});
    if (g.actions.prompt.kind == Target::Club)
        key(6);
    else
    {
        key(17);
        click("Messages");
        click("Sports club");
    }
    assert(ui.panel == Panel::Recreation);
    int guest = g.player.receipt.guest;
    assert(guest >= 0 && ui.clubWait(guest) < 0); // still asleep
    while (g.sim.clock % 1440 < 510)
        g.minute();
    // Find a free resident and use the regular introduction and exchange actions.
    for (int i = 0; i < int(pop.people.size()) && ui.clubWait(guest) < 0; ++i)
    {
        if (pop.people[i].age < 18 || pop.people[i].first.route || pop.people[i].nights)
            continue;
        ui.open(Panel::None);
        g.actions.prompt = {Target::Resident, i, -1, g.avatar.center, 0, pop.people[i].name};
        g.actions.interact();
        click("Introduce yourself");
        click("Exchange numbers");
        guest = i;
        ui.open(Panel::Recreation);
    }
    int wait = ui.clubWait(guest), start = g.sim.clock;
    assert(wait >= 5);
    auto contact = std::make_pair(h.selected, guest);
    int affinity = g.player.met.at(contact).affinity;
    g.player.dinner.guest = guest;
    assert(ui.clubWait(guest) < 0);
    g.player.dinner = {};
    click("Invite " + pop.people[guest].name);
    assert(ui.panel == Panel::Match && m.guest == guest && g.sim.clock == start + wait + Match::Minutes);
    int speed = g.sim.speed;
    key(11);
    key(17);
    assert(ui.panel == Panel::Match && !g.avatar.inside);
    auto run = [&](bool hit)
    {
        for (int n = 0; n < 2400 && m.phase != Match::Finished; ++n)
        {
            if (m.phase == Match::Ready)
                key(13);
            if (hit && m.phase == Match::Incoming && m.ball().Y >= 382)
                key(m.sport == Match::Cricket ? 2 + m.lane : m.opponent >= 250 ? 2 : 4);
            ui.updateMatch(.05f);
        }
        assert(m.phase == Match::Finished);
        ui.updateMatch(.1f);
    };
    run(true);
    assert(m.score == 12 && m.turns == 2 && h.sports[0].won == 1 && h.sports[0].played == 1);
    assert(g.sim.speed == speed && g.player.met.at(contact).games == 1 && g.player.met.at(contact).affinity == affinity + 6);
    click("Back to club");
    click("Badminton");
    click("Join Badminton");
    run(true);
    assert(m.score == 3 && m.rival == 0 && h.sports[2].won == 1);
    click("Back to club");
    click("Carrom");
    click("Join Carrom");
    auto board = [&](float x, float y)
    {
        g.tick({1280, 720});
        Request e{};
        e.X = 640 + (x - 455) * ui.ui;
        e.Y = 360 + (y - 250) * ui.ui;
        e.Kind = 2;
        g.event(e);
        e.Kind = 4;
        g.event(e);
    };
    board(190, 414);
    board(250, 235);
    assert(std::abs(m.pieces[0].pos.X - 190) < .1f && std::abs(m.aim.Y - 235) < .1f);
    click("Hard");
    click("Strike");
    assert(m.phase == Match::Rolling && m.power > 1);
    run(false);
    assert(m.turns == 10 && h.sports[1].played == 1);
    click("Back to club");
    click("Join Cricket");
    run(false);
    assert(m.wickets == 2 && !m.score && h.sports[0].played == 2);
    click("Back to club");
    click("Join Cricket");
    key(13);
    key(7);
    assert(ui.panel == Panel::None && h.sports[0].played == 2 && g.sim.speed == speed);
    assert(g.save());
    h.sports = {};
    g.player.met.at(contact).games = 0;
    assert(g.restore() && h.sports[0].won == 1 && h.sports[1].played == 1 && h.sports[2].won == 1);
    assert(g.player.met.at(contact).games == 1);
    std::ifstream input(g.saves.saveFile);
    string data((std::istreambuf_iterator<char>(input)), {});
    size_t sports = data.find("SPORTS ");
    assert(sports != string::npos);
    std::ofstream(g.saves.saveFile) << data.substr(0, sports) << "SPORTS 1 2 0 0 0 0 " << data.substr(data.find("SERVICES "));
    assert(!g.restore() && h.sports[0].played == 2);
    std::ofstream(g.saves.saveFile) << data.substr(0, sports) << "END";
    assert(!g.restore() && h.sports[0].played == 2 && g.player.met.at(contact).games == 1);
    std::cout << "Solo club, contact invitation, cricket, carrom, badminton and sports saves passed" << std::endl;
}

static void validateCulture(Game& g)
{
    auto& ui = g.menus;
    auto& h = g.household;
    auto& pop = g.population;
    auto click = playerClick(g);
    g.explore(g.city.home);
    h.budget.funds = 2500;
    // Sample independent dates, discarding in-progress travel from the previous snapshot.
    auto at = [&](int day, int minute)
    {
        for (auto& p : pop.people)
            p.journey = {};
        for (auto& b : g.transport.buses)
        {
            b.passengers.clear();
            b.waiting.clear();
        }
        g.transport.cycles.clear();
        g.transport.hired.clear();
        g.transport.traffic.clear();
        pop.nearby.clear();
        g.sim.clock = day * 1440 + minute;
        g.sim.weather = weatherAt(g.sim.clock);
        pop.planDay();
        pop.updatePeople();
        ui.open(Panel::None);
    };
    assert(g.sim.culture && CityDay::forDay(365).dateLabel() == "1 May");
    at(5, 749);
    assert(g.sim.openNow());
    ui.open(Panel::Businesses);
    auto shop = std::find_if(ui.directory.begin(), ui.directory.end(), [&](const Prompt& p)
        { return g.city.shopAt(p.id, p.sign).kind == "store"; });
    assert(shop != ui.directory.end());
    auto destination = *shop;
    h.parcel = {destination.id, destination.sign, 100};
    g.minute();
    assert(!g.sim.openNow() && h.parcel.pay && g.sim.service().find("13:30") != string::npos);
    assert(g.save() && g.restore() && !g.sim.openNow() && h.parcel.pay);
    ui.open(Panel::None);
    g.actions.prompt = destination;
    g.actions.interact();
    assert(!g.avatar.room && g.actions.menu.actions.empty());
    ui.open(Panel::None);
    for (int i = 0; i < 60; ++i)
        g.minute();
    assert(g.sim.openNow() && h.parcel.pay);
    g.actions.prompt = destination;
    g.actions.interact();
    assert(g.avatar.room);
    g.actions.exitBuilding();

    at(245, 1020);
    assert(g.sim.today().dateLabel() == "1 Jan");
    g.toggleHome();
    ui.open(Panel::Phone);
    click("Calendar");
    click("City events");
    assert(ui.panel == Panel::Events);
    click("Pin ");
    assert(ui.waypointName == "Winter pitha stalls");
    g.toggleHome();
    g.avatar.center = ui.waypoint;
    click("Until ");
    assert(ui.panel == Panel::Events);
    auto& player = h.family[h.selected];
    player.food = 40;
    int before = g.sim.clock, cash = h.budget.funds;
    click("Eat warm pitha");
    assert(ui.panel == Panel::None && g.sim.clock == before + 15);
    assert(h.budget.funds == cash - 25 && player.food > 60);
    at(245, 1380);
    assert(g.sim.openNow() && g.save() && g.restore() && h.parcel.pay);
    g.minute();
    assert(!g.sim.openNow() && !h.parcel.pay);

    at(276, 1020);
    auto active = g.city.events(g.sim);
    auto fair = active.festival;
    assert(fair.place >= 0 && g.city.places[fair.place].name == "Bangla Academy");
    ui.open(Panel::Events);
    click("Pin Bangla Academy");
    assert((ui.waypoint - fair.centre).length() < .001f);
    auto nearby = g.city.nearestDistrict(fair.centre);
    g.explore(nearby);
    ui.open(Panel::Lines);
    assert(!g.actions.menu.actions.empty() && g.actions.menu.actions.front().index == fair.place);
    g.explore(fair.place);
    g.scene.refreshWalkers();
    size_t busy = g.scene.walkers.size();
    // Same people, time, camera and weather without the calendar.
    g.sim.culture = false;
    g.scene.crowdMinute = -1;
    g.scene.refreshWalkers();
    size_t quiet = g.scene.walkers.size();
    assert(busy > quiet);
    assert(std::any_of(pop.people.begin(), pop.people.end(), [&](const Citizen& p)
    {
        return p.second.purpose == Visiting && fair.contains(p.seat[2]) && fair.event.live(p.second.start);
    }));
    g.sim.culture = true;
    g.scene.crowdMinute = -1;
    click("Until ");
    click("Browse the books");
    assert(g.sim.clock % 1440 == 1035 && h.budget.funds == cash - 25);

    // A route crossing the fair should favour an uncrowded alternative.
    // The quoted length must stay in physical metres, not weighted metres.
    int detours = 0;
    for (int i = 0; i < 12; ++i)
    {
        auto origin = fair.centre * (1 / Units);
        auto delta = forward(i * 15.f) * 650;
        int a = g.city.closest(origin - delta), b = g.city.closest(origin + delta);
        float cost = 0;
        auto direct = g.city.path(a, b);
        auto ride = g.city.path(a, b, active, cost);
        if (direct.nodes.empty())
            continue;
        assert(!ride.nodes.empty() && cost >= ride.length() - .01f);
        detours += ride.length() > direct.length() + 1;
    }
    assert(detours > 0);
    ui.open(Panel::Lines);
    assert(g.actions.menu.detail.find("Crowds") != string::npos);
    auto quote = g.actions.menu.actions.front();
    g.actions.choose(0);
    auto preview = g.actions.menu.itinerary.nodes;
    assert(!preview.empty());
    g.actions.choose(0);
    assert(g.avatar.hire.nodes == preview && h.budget.funds == cash - 25 - quote.price);
    g.avatar.hire = {};
    at(304, 1000);
    auto calendar = g.sim.today();
    assert(calendar.ramadan && !calendar.open(calendar.sunset) && calendar.open(calendar.pause.end));
    auto meal = g.city.gathering(calendar.festival, g.avatar.center);
    assert(meal.place >= 0);
    g.explore(meal.place);
    ui.open(Panel::Events);
    int money = h.budget.funds;
    ui.attend(meal);
    assert(ui.panel == Panel::Events && h.budget.funds == money);
    assert(calendar.festival.available(calendar.sunset) && !calendar.festival.available(calendar.sunset + 31));
    auto& guest = pop.people.front();
    guest.first = guest.previous = guest.second = {};
    guest.nights = false;
    int family = guest.family;
    guest.family = 1;
    guest.bed = 1380;
    int dinner = g.player.dinnerTime(0, guest.seat[0]) % 1440;
    assert(dinner >= calendar.sunset + 50);
    guest.family = family;
    at(304, calendar.sunset);
    click("Until ");
    click("Share iftar");
    assert(h.budget.funds == money - 40 && g.sim.clock % 1440 == calendar.sunset + 15);
    at(334, 600);
    assert(g.sim.today().holiday && !g.sim.openNow() && !pop.totals[School]);
    for (int day : {156, 229, 276, 348})
    {
        auto event = CityDay::forDay(day).festival;
        assert(event.venue && g.city.gathering(event, {}).place >= 0);
    }
    assert(CityDay::forDay(1).reserved(5, 745, 770));
    assert(!CityDay::forDay(1).reserved(1, 745, 770));
    std::cout << "City events passed, Book Fair walkers " << quiet << " -> " << busy
              << ", detours " << detours << "/12, Ramadan dinner " << dinner << std::endl;
}

// Use the same shoulder, traffic and clock as the packaged photo pass.
// Submitting two actors alone doesn't prove that either face is on screen.
static void validateGuideViews(const string& data, bool tea, bool opposite = false)
{
    Game g;
    g.start(data);
    g.menus.setup.begin(g);
    g.menus.setup.finish(g);
    g.toggleHome();
    while (!tea && g.sim.clock < 810)
        g.minute();
    g.population.updatePeople();
    g.sim.speed = 0;
    Request frame{1440, 900};
    frame.Dt = .05f;
    int views = 0;
    for (int i = 0; i < int(g.city.places.size()); ++i)
    {
        if (g.city.places[i].kind != "district")
            continue;
        auto& door = g.city.guideDoor({i, tea});
        auto* stop = g.shops.busyStop(door.id, g.sim);
        assert(stop && stop->district == i && stop->tea == tea && stop->staffed);
        frameCounter(g, *stop, opposite);
        for (int n = 0; n < 10; ++n)
            g.tick(frame);
        V2 p = g.avatar.center;
        assert(walkableGround(g.city, p) && (g.transport.walk(p, {}) - p).length() < .001f);
        int actors = 0;
        for (const auto& d : g.scene.draws)
            if (d.character && d.actorKey.first == Role::Shop && d.actorKey.second / 2 == door.id)
            {
                V2 face = g.scene.project(d.Origin + d.Y * 1.51f);
                assert(face.X > 0 && face.X < frame.Width && face.Y > 0 && face.Y < frame.Height);
                ++actors;
            }
        assert(actors == 2);
        const auto& name = g.city.places[i].name;
        if (tea && (name == "Armanitola" || name == "Postogola"))
        {
            // A projected face can still be behind a tree or a wall. Check
            // the view from the actual lens, including the cup between them.
            const auto eye = g.scene.camera.Position.flat();
            assert((eye - p).dot(g.scene.right) * g.avatar.shoulder > .08f);
            for (V2 subject : {stop->seller, stop->handoff, stop->buyer})
            {
                auto ray = subject - eye;
                for (const auto& s : g.city.sites)
                {
                    if ((s.point - eye).length() > 5 || s.h < .24f)
                        continue;
                    streetFootprints(g.city, s, [&](V2 centre, V2 axis, float w, float depth)
                    {
                        for (int sample = 0; sample <= 100; ++sample)
                        {
                            auto d = eye + ray * (.01f * sample) - centre;
                            assert(std::abs(d.dot(axis.side())) > w + .025f ||
                                   std::abs(d.dot(axis)) > depth + .025f);
                        }
                    });
                }
                for (const auto& d : g.scene.draws)
                    if (d.character && d.actorKey.first == Role::Walker)
                    {
                        V2 offset = d.Origin.flat() - eye;
                        float t = std::clamp(offset.dot(ray) / ray.dot(ray), 0.f, 1.f);
                        assert((offset - ray * t).length() > .05f);
                    }
            }
        }
        ++views;
    }
    assert(views == 150);
}

static void validateLocalGuide(const string& data)
{
    Game g;
    g.start(data);
    g.menus.setup.begin(g);
    g.menus.setup.finish(g);
    auto& ui = g.menus;
    auto& a = g.avatar;
    auto& scene = g.scene;
    auto& shops = g.shops;
    auto click = playerClick(g);
    int home = g.city.home;
    const auto& route = g.city.suppliers[home];
    const auto& tea = g.city.guideDoor({home, true});
    assert((tea.point - g.city.places[home].spawn).length() < 320 * Units);
    a.dest = home;
    // The new shop windows are scenery. The pin and both states of
    // the guide still belong to Shital's original left-hand sign.
    assert(tea.sign == 0 && tea.title == "SHITAL TEA HOUSE");
    assert(g.city.shopAt(tea.id, tea.sign).name == tea.title);
    const auto day = g.sim.today();
    auto guideLabel = [&](const string& text)
    {
        return std::any_of(ui.labels.begin(), ui.labels.end(), [&](const Overlay& o) { return o.caption == text; });
    };
    for (int minute : {day.opens - 1, day.opens, 480, day.closes, day.closes + 1})
    {
        g.sim.clock = minute;
        const bool open = minute >= day.opens && minute <= day.closes;
        assert(g.sim.openNow() == open);
        // Supper switches the rush to the kitchen before shops close.
        assert(shops.localPick({home, true}, g.sim).busy == (open && minute <= 480));
        ui.open(Panel::LocalGuide);
        ui.hud();
        assert(guideLabel(tea.title) && guideLabel(g.sim.service()));
        assert(g.sim.service().starts_with(open ? "Open" : "Closed"));
        ui.open(Panel::None);
    }
    g.sim.clock = 480;
    V2 origin = a.center;
    ui.open(Panel::Search);
    click("Local guide");
    assert(ui.panel == Panel::LocalGuide);
    click("Pin tea counter");
    assert(ui.panel == Panel::None && ui.waypointName == tea.title &&
           (ui.waypoint - tea.point).length() < .001f && (a.center - origin).length() < .001f);
    ui.open(Panel::Search);
    click("Local guide");
    click("Pin kitchen");
    assert((ui.waypoint - route.kitchen.point).length() < .001f && a.inside);
    ui.waypointName.clear();
    g.toggleHome();
    int stops = 0, paved = 0, lowRails = 0;
    // Test against the fixed obstacles only. A bus or a passing car is not
    // part of the footprint of a shop.
    Players nobody;
    Transport emptyStreet{g.city, g.sim, g.population, nobody};
    std::array<int, ServingLantern - FirstCanopy> styles{};
    auto visit = [&](const Prompt& door)
    {
        a.yaw = g.city.sites[door.id].yaw;
        a.center = door.point - forward(a.yaw) * .52f;
        a.armLength = 100;
        scene.seconds = 8.1f - door.id % 11;
        scene.drawWorld();
    };
    for (const auto& [site, entries] : g.city.localStops)
        for (auto stop : entries)
        {
            const auto& profile = streetProfile(g.city.places[stop.district]);
            const auto& door = g.city.guideDoor(stop);
            assert(door.id == site);
            ++styles[profile.canopy - FirstCanopy];
            const auto& lot = g.city.sites[site];
            V2 axis = forward(lot.yaw);
            assert(stop.staffed && walkableGround(g.city, stop.handoff));
            assert(stop.lanternHeight() > 0 && stop.rail - stop.lanternHeight() >= .4599f);
            assert(std::abs((stop.handoff - door.point).dot(axis.side())) <= stop.width * .5f);
            float floor = g.city.streetHeight(stop.handoff);
            paved += floor == PavingHeight;
            for (V2 foot : {stop.seller, stop.buyer})
            {
                assert((emptyStreet.walk(foot, {}) - foot).length() < .001f);
                for (float z : {-.04f, 0.f, .04f})
                {
                    assert(walkableGround(g.city, foot + axis * z));
                    assert(g.city.streetHeight(foot + axis * z) == floor);
                }
            }
            if (stop.lanternHeight() < .131f)
            {
                // Look away from a low canopy. The boom must retract before
                // reaching either the fabric or the hanging light.
                ++lowRails;
                a.center = door.point - axis * .78f;
                a.yaw = lot.yaw + 180;
                a.armLength = 100;
                a.zoom = .56f;
                scene.followCamera();
                V3 eye = scene.camera.Position;
                assert(eye.Y < stop.rail - .062f || (eye.flat() - door.point).dot(axis) < -.19f);
            }
            for (int minute : {480, profile.lunch, profile.afternoonTea, profile.supper, 1410})
            {
                g.sim.clock = minute;
                auto pick = shops.localPick(stop, g.sim);
                const auto& stock = g.city.shopAt(site, door.sign).stock;
                assert(std::find(stock.begin(), stock.end(), pick.item) != stock.end());
                assert(pick.count == shops.remainingStock(door, pick.item));
                bool teaTime = minute == 480 || minute == profile.afternoonTea;
                assert(pick.busy == (minute != 1410 && teaTime == stop.tea));
            }
            g.sim.clock = stop.tea ? 480 : 810;
            visit(door);
            if (styles[profile.canopy - FirstCanopy] == 1)
            {
                const auto& canopy = g.city.meshes.at(profile.canopy);
                assert(canopy.colors.size() == canopy.verts.size());
                for (int swatch : {profile.cloth, profile.trim, Palette::Mango})
                    assert(std::any_of(canopy.colors.begin(), canopy.colors.end(), [=](Tint c)
                    { return (c.R << 16 | c.G << 8 | c.B) == swatch; }));
                for (int index : canopy.tris)
                    assert(size_t(index) < canopy.verts.size());
                // Below the rail, each scallop repeats the phone stripe
                // from 37% to 63% of its bay, even on the smallest stop.
                vector<float> visibleTrim;
                for (size_t i = 0; i < canopy.verts.size(); ++i)
                {
                    auto v = canopy.verts[i];
                    auto c = canopy.colors[i];
                    if (v.Y < 0 && (c.R << 16 | c.G << 8 | c.B) == profile.trim)
                        visibleTrim.push_back((v.X + .5f) * profile.stripes);
                }
                assert(int(visibleTrim.size()) == 3 * profile.stripes);
                for (int j = 0; j < profile.stripes; ++j)
                {
                    assert(std::abs(visibleTrim[j*3] - j - .37f) < .0001f);
                    assert(std::abs(visibleTrim[j*3+2] - j - .63f) < .0001f);
                }
            }
            assert(scene.lights.size() <= 12);
            assert(std::any_of(scene.draws.begin(), scene.draws.end(), [&](const Draw& draw)
            {
                return draw.Id == profile.canopy && (draw.Origin.flat() - door.point).length() < .19f;
            }));
            assert(std::any_of(scene.draws.begin(), scene.draws.end(), [&](const Draw& draw)
            { return draw.Id == ServingLantern && (draw.Origin.flat() - door.point).length() < 3; }));
            // The stripes used to disappear at the 14-unit cutoff, even
            // though the underlying shop and street were still on screen.
            a.center = door.point - axis * 15;
            a.armLength = 100;
            scene.drawWorld();
            assert(std::any_of(scene.draws.begin(), scene.draws.end(), [&](const Draw& d)
            {
                return d.Id == profile.canopy && (d.Origin.flat() - door.point).length() < .19f &&
                       std::abs(d.X.flat().length() - stop.width) < .001f && d.Origin.Y == stop.rail;
            }));
            // Approach from each side with street collision enabled. Resolve
            // the live prompt so a neighbouring sign cannot pass for this door.
            V2 facing = forward(a.yaw);
            for (float side : {-.32f, .32f})
            {
                V2 start = door.point + facing.side() * side - facing * .16f;
                start = g.transport.walk(start, {});
                a.center = g.transport.walk(start, door.point - start);
                scene.drawWorld();
                const auto& target = g.actions.prompt;
                assert(target.kind == Target::Store && target.id == site && target.sign == door.sign);
                V2 position = a.center;
                g.actions.interact();
                assert(a.room.site == site && a.room.sign == door.sign);
                g.actions.exitBuilding();
                assert(!a.room && (a.center - position).length() < .001f);
            }
            ++stops;
        }
    assert(paved > 200 && lowRails > 0);
    std::cout << "G10 handoffs on level ground, " << paved << " paved, " << lowRails << " low rails" << std::endl;
    assert(stops == 300 && std::all_of(styles.begin(), styles.end(), [](int count) { return count > 0; }));
    g.sim.clock = 480;
    visit(tea);
    assert(std::any_of(scene.draws.begin(), scene.draws.end(), [&](const Draw& draw)
    { return draw.Id == RoomLayout::Cup && draw.actorKey == ActorKey{Role::Shop, 2 * tea.id}; }));
    for (int role : {0, 1})
    {
        const auto& actor = scene.animations.at({Role::Shop, 2 * tea.id + role});
        assert(actor.reach > .95f && actor.hand.Z < -.5f);
    }
    g.sim.clock = 5 * 1440 + 755;
    assert(!shops.localPick({home, false}, g.sim).busy); // Friday break
    g.sim.clock = 810;
    auto dish = shops.localPick({home, false}, g.sim);
    assert(dish.item == route.meal);
    auto sold = shops.sold;
    shops.sold[{route.kitchen.id, route.kitchen.sign, dish.item}] = 5;
    auto fallback = shops.localPick({home, false}, g.sim);
    assert(fallback.item != dish.item && fallback.count);
    for (int k : g.city.shopAt(route.kitchen.id, route.kitchen.sign).stock)
        shops.sold[{route.kitchen.id, route.kitchen.sign, k}] = 5;
    assert(!shops.localPick({home, false}, g.sim).busy);
    shops.sold = std::move(sold);
    g.sim.clock = 480;
    Driver motor;
    auto lamps = [&]()
    {
        scene.draws.clear();
        scene.drawVehicle(38, a.center, forward(a.yaw), .87f, motor, 0);
        return std::count_if(scene.draws.begin(), scene.draws.end(), [](const Draw& d) { return d.Id == ReverseLamp; });
    };
    assert(!lamps());
    motor.velocity = -1;
    assert(lamps() == 2);
    // Approach from the pavement. Use the normal E prompts and compare
    // the guide's regular price and stock before and after a real purchase.
    a.center = tea.point - forward(a.yaw) * .35f;
    scene.drawWorld();
    g.event({1280, 720, 1, 6});
    assert(a.room.site == tea.id && a.room.sign == tea.sign);
    auto pick = shops.localPick({home, true}, g.sim);
    auto& history = g.player.customers[{g.household.selected, tea.id, tea.sign}];
    history.regularFrom = 0;
    int price = history.price(0, g.city.catalog[pick.item].price);
    int cash = g.household.budget.funds;
    auto listed = [&](int count)
    {
        ui.open(Panel::LocalGuide);
        ui.hud();
        string label = g.city.catalog[pick.item].name + "   /   Tk " + to_string(price) +
                       "   /   " + to_string(count) + " left";
        assert(std::any_of(ui.labels.begin(), ui.labels.end(), [&](const Overlay& o) { return o.caption == label; }));
        ui.open(Panel::None);
    };
    listed(pick.count);
    a.room.pos = {0, -.8f};
    scene.drawWorld();
    g.event({1280, 720, 1, 6});
    auto& options = g.actions.menu.actions;
    auto order = std::find_if(options.begin(), options.end(), [&](const Choice& c)
    { return c.verb == Verb::Pack && c.index == pick.item; });
    assert(order != options.end() && order->price == price);
    g.actions.choose(int(order - options.begin()));
    assert(g.household.budget.funds == cash - price && g.household.bag.back() == pick.item);
    listed(pick.count - 1);
    std::cout << tea.title << " sign " << tea.sign << ", " << g.city.catalog[pick.item].name
              << " regular Tk " << price << ", stock " << pick.count << " to " << pick.count - 1
              << ", inclusive hours " << day.hours() << std::endl;
    std::cout << "Local guide passed, " << stops << " storefronts, " << 2 * stops
              << " approaches, " << styles.size()
              << " profiles, handoff, closures, stock and reversing lights" << std::endl;
}

static void validateInfrastructure(const string& data, const string& file)
{
    Game g;
    g.start(data, file);
    auto& ui = g.menus;
    auto& h = g.household;
    auto& pop = g.population;
    auto& a = g.avatar;
    auto click = playerClick(g);
    ui.setup.finish(g);
    int district = h.profile.district;
    const auto& route = g.city.suppliers[district];
    assert(g.city.places[district].name == "Banasree");
    std::map<std::pair<int, int>, int> doors;
    for (size_t i = 0; i < g.city.places.size(); ++i)
        if (g.city.places[i].kind == "district")
        {
            const auto& line = g.city.suppliers[i];
            assert(line.street >= 0 && line.meal >= 0 && line.drink >= 0);
            for (const auto& stop : {line.kitchen, line.tea})
                assert(doors.emplace(std::make_pair(stop.id, stop.sign), int(i)).second);
        }
    assert(doors.size() == 300);
    auto rice = [&]() { return g.shops.remainingStock(route.kitchen, route.meal); };
    auto tea = [&]() { return g.shops.remainingStock(route.tea, route.drink); };
    auto until = [&](int minute)
    {
        while (g.sim.clock % 1440 < minute)
            g.minute();
        pop.updatePeople();
    };
    // Compare this district at lunch on a dry day and in the following storm.
    until(719);
    assert(!rice() && tea() == 5);
    until(720);
    assert(rice() == 5 && !h.blackout());
    while (g.sim.clock < 1440)
        g.minute();
    assert(rice() == 5 && tea() == 5);
    until(719);
    assert(h.liftOn() && !rice());
    a.home.pos = {2, 0, 9};
    g.useHome();
    assert(a.home.moving());
    until(720);
    assert(h.blackout() && !h.pumpOn() && !h.liftOn());
    // A car already in motion must finish at a safe landing.
    Request frame{1280, 720};
    frame.Dt = .2f;
    g.sim.speed = 0;
    for (int i = 0; i < 12; ++i)
        g.tick(frame);
    assert(!a.home.moving() && a.home.lift == HomeWalk::ground);
    // During a power cut only the two original landing lights remain.
    assert(g.scene.lights.size() == 2);
    for (const auto& light : g.scene.lights)
        assert(light.kind == Fixture::Interior && light.position.Z >= 6 && light.range == 3);
    g.useHome();
    assert(ui.panel == Panel::Services && !a.home.moving());
    click("Pin supply road");
    const auto& road = g.city.streets[route.street];
    assert((ui.waypoint - road.deliveryLane()).length() < .001f && road.flooded(g.sim.weather));
    int from = g.city.edges[3 * route.street], to = g.city.edges[3 * route.street + 1];
    float cost = 0;
    auto ride = g.city.path(from, to, g.city.events(g.sim), cost);
    assert(!ride.nodes.empty() && cost > (g.city.nodes[from] - g.city.nodes[to]).length());
    assert(!rice() && tea() == 4 && h.supply[district].diverted == 1);
    int buyer = h.supply[district].lastBuyer;
    auto& life = pop.people[buyer].life;
    int wallet = life.wallet;
    assert(life.orderDay == 1 && life.inventory.back() == route.drink);
    assert(!pop.buyAt(buyer, route.tea, route.drink) && life.wallet == wallet && tea() == 4);
    h.profile.building = 1;
    assert(h.pumpOn() && !h.liftOn());
    h.profile.building = 2;
    assert(h.pumpOn() && h.liftOn());
    h.profile.building = 0;
    a.home = {};
    a.home.pos = {-4, 0, .28f};
    g.useHome();
    int water = h.water;
    g.minute();
    assert(h.water == water - Household::ShowerLitres);
    assert(g.save());
    h.water = 0;
    g.shops.sold.clear();
    h.supply.clear();
    assert(g.restore() && h.blackout() && !rice() && tea() == 4 && life.wallet == wallet);
    assert(h.supply[district].lastBuyer == buyer && h.water == water - Household::ShowerLitres);
    g.minute();
    assert(h.water == water - Household::ShowerLitres);
    until(750);
    ui.open(Panel::Phone);
    click("Calendar");
    click("City services");
    click("Pin restaurant");
    assert((ui.waypoint - route.kitchen.point).length() < .001f);
    g.toggleHome();
    a.center = ui.waypoint;
    g.actions.prompt = route.kitchen;
    g.actions.interact();
    assert(a.room);
    a.room.pos = {2, 1.6f};
    g.tick({1280, 720});
    g.event({1280, 720, 1, 6});
    assert(ui.panel == Panel::Interact && g.actions.menu.detail.find("Flooded") != string::npos);
    int cash = h.budget.funds;
    auto& actions = g.actions.menu.actions;
    auto order = std::find_if(actions.begin(), actions.end(), [&](const Choice& c)
        { return c.index == route.meal && c.verb == Verb::Pack; });
    assert(order != actions.end());
    g.actions.choose(int(order - actions.begin()));
    assert(h.budget.funds == cash && g.actions.menu.feedback.starts_with("Sold out"));
    ui.open(Panel::None);
    until(839);
    assert(!h.water && !h.add(h.selected, h.make(Shower)));
    until(855);
    assert(h.water == Household::Tank - 5 && !h.blackout() && h.liftOn());
    int arrival = h.supply[district].arrival;
    assert(arrival > 855 && !rice());
    until(arrival);
    assert(rice() == 5);
    g.tick({1280, 720});
    g.event({1280, 720, 1, 6});
    click("Order or take away");
    click("Take away");
    assert(rice() == 4 && h.bag.back() == route.meal && h.budget.funds == cash - g.city.catalog[route.meal].price);
    assert(g.save() && g.restore() && rice() == 4);
    std::ifstream saved(file);
    string text((std::istreambuf_iterator<char>(saved)), {});
    auto section = text.find("SERVICES ");
    assert(section != string::npos);
    water = h.water;
    std::ofstream(file) << text.substr(0, section) << "SERVICES -1 0 END";
    assert(!g.restore() && rice() == 4 && h.water == water);
    std::ofstream(file) << text.substr(0, section) << "END";
    assert(!g.restore() && h.water == water);
    assert(std::remove(file.c_str()) == 0);

    // Independent Saturday snapshot at the host club.
    g.explore(district);
    g.sim.clock = 6 * 1440 + 839;
    for (auto& person : pop.people)
        person.journey = {};
    g.transport.cycles.clear();
    g.transport.hired.clear();
    g.transport.buses.clear();
    g.shops.sold.clear();
    pop.planDay();
    until(840);
    auto festival = g.city.events(g.sim).festival;
    assert(festival.place == district && festival.event.cricket && festival.contains(route.clubTea.point));
    assert(g.shops.remainingStock(route.clubTea, route.drink) == 4);
    h.stall = {route.clubTea.id, route.clubTea.sign, 5};
    h.stall.paid = h.stall.kettle = h.stall.staffed = true;
    assert(g.player.teaInterval() * 2 == h.stall.serviceInterval());
    assert(std::any_of(pop.people.begin(), pop.people.end(), [&](const Citizen& person)
    {
        return person.second.purpose == Visiting && festival.contains(person.seat[2]) &&
               festival.event.live(person.second.start);
    }));
    click("Until ");
    click("Watch cricket");
    assert(g.sim.clock % 1440 == 855 && h.stall.sold == 1);
    click("Until ");
    click("Play   /");
    assert(ui.panel == Panel::Match && ui.match.sport == Match::Cricket && g.sim.clock % 1440 == 875);
    std::cout << "Infrastructure passed, " << doors.size() << " counters, Banasree delivery "
              << arrival << " min, lift, tank, reload and tournament" << std::endl;
}

// Exercise the renderer's lookups on the first frame of each room. A prop
// must be available even if no earlier room needed that mesh or texture.
static void validateInteriorViews(const string& data)
{
    Game g;
    g.start(data);
    g.menus.setup.begin(g);
    for (const auto& view : InteriorPreview::views)
    {
        InteriorPreview::enter(g, view);
        g.tick({1440, 900});
        InteriorPreview::compose(g, view);
        for (const auto& d : g.scene.draws)
        {
            if (d.character)
                assert(g.scene.animations.count(d.actorKey));
            else
                assert(!g.city.meshes.at(d.Id).tris.empty());
            assert(!d.Texture || g.city.images.count(d.Texture));
        }
        for (const auto& label : g.menus.labels)
            assert(!label.Texture || label.Texture == Ui::InterfaceAtlas || g.city.images.count(label.Texture));
    }
}

static void validateInterface(const string& data)
{
    Game g;
    g.start(data);
    auto& ui = g.menus;
    ui.setup.begin(g);
    constexpr Request sizes[] = {{1180, 700}, {1280, 720}, {1440, 900}, {2880, 1800}};
    auto check = [&](Request frame, int minIcons, bool bilingual = false)
    {
        g.tick(frame);
        auto fits = [&](Box b)
        {
            return b.X >= 0 && b.Y >= 0 && b.W > 0 && b.H > 0 &&
                   b.X + b.W <= frame.Width + .01f && b.Y + b.H <= frame.Height + .01f;
        };
        for (auto& hit : ui.hits)
            assert(fits(hit.box));
        int icons = 0, captions = 0;
        for (auto& label : ui.labels)
        {
            if (!label.caption.empty())
                assert(fits(label.Area));
            if (label.Texture != Ui::InterfaceAtlas)
                continue;
            assert(fits(label.Area));
            auto uv = label.UV;
            assert(uv.X >= 0 && uv.Y >= 0 && uv.X + uv.W <= 1.00001f && uv.Y + uv.H <= 1.00001f);
            if (uv.W == 1.f / 6)
            {
                assert(uv.H == 1.f / 7 && uv.Y > .42f);
                ++icons;
            }
            else
            {
                assert(uv.W == 1.f / 3 && uv.H == 1.f / 14 && uv.Y < .36f);
                ++captions;
            }
        }
        assert(icons >= minIcons && (!bilingual || captions == 1));
    };
    for (auto frame : sizes)
    {
        ui.setup.step = CharacterSetup::Identity;
        check(frame, 2);
        ui.setup.step = CharacterSetup::Appearance;
        check(frame, 1);
        ui.setup.step = CharacterSetup::Address;
        check(frame, 3, true);
    }
    // A click at each painted point must move the tip of the home pin there.
    const auto frame = sizes[3];
    vector<V2> points;
    for (const auto& dot : ui.labels)
        if (dot.Area.W == 8 * ui.ui && dot.Area.H == 8 * ui.ui)
            points.push_back({dot.Area.X + dot.Area.W / 2, dot.Area.Y + dot.Area.H / 2});
    assert(points.size() == ui.setup.districts.size());
    for (size_t i = 0; i < points.size(); ++i)
    {
        Request mouse = frame;
        mouse.X = points[i].X;
        mouse.Y = points[i].Y;
        mouse.Kind = 2;
        g.event(mouse);
        mouse.Kind = 4;
        g.event(mouse);
        assert(g.household.profile.district == ui.setup.districts[i]);
        check(frame, 3, true);
        auto pin = std::find_if(ui.labels.begin(), ui.labels.end(), [](const Overlay& o)
            { return o.Texture == Ui::InterfaceAtlas && o.UV.X == .5f && o.UV.H == 1.f / 7; });
        assert(pin != ui.labels.end());
        auto b = pin->Area;
        assert(std::abs(b.X + b.W * .5f - mouse.X) < 1 && std::abs(b.Y + b.H * .94f - mouse.Y) < 1);
    }
    ui.setup.finish(g);
    g.household.bag.assign(Household::Capacity, 0);
    for (auto display : sizes)
    {
        g.actions.openBag();
        check(display, 4 + Household::Capacity, true);
        ui.open(Panel::Settings);
        check(display, 4, true);
        // Use the actual hit regions at each UI scale, after hud() has returned.
        auto adjust = [&](const string& sign)
        {
            int count = 0;
            for (const auto& l : ui.labels)
                if (l.caption == sign)
                {
                    auto it = std::find_if(ui.hits.begin(), ui.hits.end(), [&](const Hit& hit)
                    {
                        auto b = hit.box;
                        float x = l.Area.X + l.Area.W/2, y = l.Area.Y + l.Area.H/2;
                        return x >= b.X && x < b.X+b.W && y >= b.Y && y < b.Y+b.H;
                    });
                    assert(it != ui.hits.end());
                    it->click();
                    ++count;
                }
            assert(count == 4);
        };
        adjust("-");
        assert((g.levels == AudioLevels{90, 90, 90, 90}));
        adjust("+");
        assert(g.levels == AudioLevels{});
        constexpr Panel grid[] = {Panel::Search, Panel::Messages, Panel::Budget, Panel::Lines, Panel::Careers,
                                  Panel::Marketplace, Panel::Plans, Panel::Photo, Panel::Contacts};
        for (int i = 0; i < int(std::size(grid)); ++i)
        {
            auto panel = grid[i];
            ui.open(Panel::Phone);
            check(display, 12);
            // Click the artwork itself, independently of the English label.
            auto tile = std::find_if(ui.labels.begin(), ui.labels.end(), [&](const Overlay& o)
                { return o.Texture == Ui::InterfaceAtlas && o.Area.W >= 59 * ui.ui &&
                         int(std::round(o.UV.X * 6)) == i % 6 && int(std::round(6 - o.UV.Y * 7)) == i / 6; });
            assert(tile != ui.labels.end());
            Request mouse = display;
            mouse.X = tile->Area.X + tile->Area.W / 2;
            mouse.Y = tile->Area.Y + tile->Area.H / 2;
            mouse.Kind = 2;
            g.event(mouse);
            mouse.Kind = 4;
            g.event(mouse);
            assert(ui.panel == panel);
            check(display, 1, true);
        }
    }
    std::cout << "Interface passed, 150 home pins, hit areas, full bag and nine app icons at four resolutions" << std::endl;
}

static void validateSoloControls(const string& data, const string& file)
{
    Game g;
    g.start(data, file);
    auto& ui = g.menus;
    auto& a = g.avatar;
    auto& home = g.household;
    ui.setup.money = "999999999";
    ui.setup.finish(g);
    auto gate = home.profile.entrance;
    Request frame{1440, 900};
    frame.Dt = 1.f / 60;
    auto key = [&](int code) { g.event({1440, 900, 1, code}); };
    auto click = [&](V2 point)
    {
        Request mouse = frame;
        mouse.X = point.X;
        mouse.Y = point.Y;
        mouse.Kind = 2;
        g.event(mouse);
        g.tick(frame); // Press and release on different frames, as in the Mac input loop.
        mouse.Kind = 4;
        g.event(mouse);
        g.tick(frame);
    };
    key(11);
    g.tick(frame);
    assert(g.actions.prompt.kind == Target::Home && g.actions.talk.kind != Target::None);
    click({frame.Width - 155 * ui.ui, frame.Height - 40 * ui.ui});
    assert(ui.panel == Panel::Phone);
    key(7);
    key(13);
    g.cityView();
    g.tick(frame);
    assert(a.previewing && (a.center - gate).length() > 1);
    ui.open(Panel::Businesses);
    assert(!ui.directory.empty());
    const auto& shop = ui.directory.front();
    assert(std::abs(shop.score - (shop.point - gate).length()) < .001f);
    key(7);
    g.tick(frame);
    // At city scale most destination clicks also hit a moving resident.
    auto id = g.population.travellers.front();
    auto target = g.population.people[id].pos;
    auto pixel = g.scene.project(at(target));
    click(pixel);
    assert(ui.panel == Panel::None);
    for (int i = 0; i < 22; ++i)
        g.tick(frame);
    assert(ui.panel == Panel::Residents && g.population.people[ui.focus].activity == Travel);
    key(7);
    g.tick(frame);
    click(pixel);
    click(pixel);
    assert(ui.panel == Panel::None && ui.waypointName == "Map pin");
    assert((ui.waypoint - target).length() < .001f && a.onFoot() && (a.center - gate).length() < .001f);

    // An outing can interrupt a drive. The encounter must release vehicle controls.
    key(10);
    playerClick(g)("Plan outing");
    key(8);
    assert(a.driving);
    key(4);
    for (int i = 0; i < 100 && home.pending() < 0; ++i)
        g.tick(frame);
    assert(ui.panel == Panel::Encounter && a.inside && !a.driving);
    g.answer(true);
    key(11);
    assert(a.onFoot());
    home.cancel(home.selected, 0);
    g.explore(0);
    key(11);
    assert(a.inside && (a.center - gate).length() < .001f);
    assert(home.add(home.selected, home.make(Work)));
    for (int i = 0; i < Economy::CommissionMinutes; ++i)
        g.minute();
    const int paid = home.budget.funds;
    assert(paid > 1'000'000'000 && g.save());
    home.budget.funds = 0;
    assert(g.restore() && home.budget.funds == paid);
    assert(std::remove(file.c_str()) == 0);
    std::cout << "Solo phone, map clicks, outing during a drive and high-balance reload passed" << std::endl;
}

static void validateCharacterSetup(const string& data, const string& file)
{
    Game g;
    g.start(data, file);
    auto& setup = g.menus.setup;
    auto& h = g.household;
    auto& p = h.profile;
    assert(setup.step == CharacterSetup::Identity && h.selected == 1);
    assert(g.city.places[p.district].name == "Banasree" && p.country == "Canada");
    assert(setup.districts.size() == 150);
    int buildings = 0;
    for (int district : setup.districts)
        for (int site : setup.homes[district])
        {
            assert(g.city.buildings[site].course != BuildingPlan::Construction);
            V2 entrance = g.transport.nearestSidewalk(g.city.sites[site].point);
            assert(g.city.streetHeight(entrance) == PavingHeight);
            assert((g.transport.walk(entrance, {}) - entrance).length() < .001f);
            g.player.initTransport(entrance);
            assert(g.player.sedan.model && isAsphalt(g.city.streetHeight(g.player.sedan.pos)));
            assert(g.transport.buses.size() == 1 && g.transport.buses.front().publicLine);
            g.player.sedan = {};
            g.transport.buses.clear();
            ++buildings;
        }
    assert(buildings == 3 * int(setup.districts.size()));
    std::cout << buildings << " apartment entrances in " << setup.districts.size() << " districts" << std::endl;
    Request frame{1180, 700};
    frame.Dt = .2f;
    auto click = [&](float x, float y)
    {
        g.tick(frame);
        Request mouse = frame;
        mouse.X = x;
        mouse.Y = y;
        mouse.Kind = 2;
        g.event(mouse);
        mouse.Kind = 4;
        g.event(mouse);
    };
    auto fill = [&](int field, const string& text)
    {
        click(950, 170 + field * 61);
        for (char ch : text)
            g.event({1180, 700, 6, ch});
    };
    fill(0, "Nila Khan");
    fill(1, "17");
    click(950, 600);
    assert(setup.step == CharacterSetup::Identity);
    fill(1, "25");
    fill(2, "Bangladesh");
    fill(3, "Artist");
    fill(4, "7250");
    click(900, 480);
    assert(h.selected == 0 && p.name == "Nila Khan");
    click(950, 600);
    assert(setup.step == CharacterSetup::Appearance);
    click(1080, 250);
    click(1000, 550);
    assert(setup.step == CharacterSetup::Address && h.looks[0].design == 1);
    int initial = p.district;
    click(1080, 190);
    assert(p.district != initial);
    click(950, 300);
    click(1050, 410);
    assert(p.building == 1 && p.apartment == 2);
    assert(g.save() && !std::ifstream(file));
    click(970, 600);
    assert(setup.step == CharacterSetup::Off && g.avatar.inside && g.city.home == p.district);
    g.actions.openBag();
    click(1020, 378);
    assert(!g.avatar.inside && g.menus.panel == Panel::None);
    g.toggleHome();
    assert(h.budget.funds == 7250 && h.upgrades == 27 && p.age == 25);
    assert(!h.add(0, h.make(Chat)) && !h.add(1, h.make(Work)));
    g.event({1180, 700, 1, 14});
    assert(h.selected == 0);
    g.tick(frame);
    assert(g.save());
    Game restored;
    restored.start(data, file);
    auto& profile = restored.household.profile;
    assert(profile.name == "Nila Khan" && profile.country == "Bangladesh" && profile.occupation == "Artist");
    assert(restored.avatar.inside && restored.city.home == p.district && restored.household.looks[0].design == 1);
    // Follow the selected apartment's route with real walking input.
    auto& a = restored.avatar;
    auto& home = a.home;
    Request walk{1180, 700};
    walk.Dt = .05f;
    auto stride = [&](float x, float z, int steps)
    {
        a.homeYaw = 0;
        walk.Horizontal = x;
        walk.Vertical = z;
        restored.scene.frameDt = walk.Dt;
        for (int i = 0; i < steps; ++i)
            restored.navigate(walk);
        a.velocity = {};
    };
    auto tap = [&](string label)
    {
        restored.tick(frame);
        assert(restored.actions.prompt.kind == Target::Home && restored.actions.prompt.title == label);
        restored.event({1180, 700, 1, 6});
    };
    stride(1, 0, 19);
    stride(0, 1, 54);
    stride(-1, 0, 7);
    stride(0, 1, 20);
    assert(!home.door && home.pos.Z > 3.3f && home.pos.Z < 3.5f);
    tap("Open apartment door");
    stride(0, 1, 88);
    assert(home.pos.Y < -1 && home.pos.Y > -2);
    stride(0, 1, 64);
    assert(a.inside && home.pos.Y == home.ground && home.pos.Z < 15);
    tap("Open street gate");
    stride(0, 1, 6);
    assert(!a.inside && (a.center - p.entrance).length() < .001f);
    tap("Enter home gate");
    stride(0, -1, 11);
    stride(1, 0, 28);
    stride(0, -1, 54);
    assert(!home.riding() && home.pos.Z > 10);
    tap("Call lift");
    stride(0, 0, 42);
    stride(0, -1, 13);
    assert(home.riding());
    tap("Lift to apartment");
    stride(0, -1, 20);
    assert(home.riding() && home.pos.Y > -2 && home.pos.Y < -1);
    stride(0, -1, 58);
    assert(!home.riding() && home.pos.Y == 0);
    stride(-1, 0, 26);
    stride(0, -1, 27);
    tap("Open apartment door");
    stride(0, -1, 26);
    assert(a.inside && !home.hall());
    stride(-1, 0, 39);
    // The gold marker over the hob and the keyboard offer open the same kitchen.
    restored.tick(frame);
    auto marker = restored.scene.project(restored.actions.prompt.marker);
    marker.Y -= 22 * restored.menus.ui;
    assert(restored.actions.prompt.id == Cook);
    assert(std::any_of(restored.menus.hits.begin(), restored.menus.hits.end(),
                       [&](const Hit& hit) { return hit.box.contains(marker); }));
    Request mouse{1180, 700, 4};
    mouse.X = marker.X;
    mouse.Y = marker.Y;
    restored.event(mouse);
    assert(restored.menus.panel == Panel::Interact);
    restored.menus.open(Panel::None);
    tap("Cook at stove");
    assert(restored.menus.panel == Panel::Interact);
    restored.actions.choose(int(restored.actions.menu.actions.size()) - 1);
    assert(restored.household.family[0].current()->kind == Cook);
    restored.household.family[0].queue.clear();
    // The default solo appearance uses the second household slot.
    restored.household.selected = 1;
    tap("Cook at stove");
    assert(restored.menus.panel == Panel::Interact);
    restored.actions.choose(int(restored.actions.menu.actions.size()) - 1);
    assert(restored.household.family[1].current() && restored.household.family[1].current()->kind == Cook);
    assert(restored.homePrompt().kind == Target::None);
    restored.household.family[1].queue.clear();
    restored.household.selected = 0;
    stride(1, 0, 39);
    stride(0, 1, 47);
    stride(1, 0, 26);
    stride(0, 1, 39);
    assert(home.riding());
    tap("Lift to ground floor");
    stride(0, 0, 42);
    assert(home.pos.Y == home.ground);
    stride(0, -1, 20);
    assert(home.riding()); // Cannot leave through the upper exit below the landing.
    stride(0, 1, 70);
    stride(-1, 0, 26);
    stride(0, -1, 95);
    assert(home.pos.Y == 0 && home.hall());
    stride(0, -1, 37);
    assert(!home.hall());
    restored.toggleHome();
    assert((restored.avatar.center - p.entrance).length() < .001f);
    assert(restored.city.streetHeight(restored.avatar.center) == PavingHeight);
    auto& transit = restored.transport;
    assert(transit.buses.size() == 1 && transit.buses.front().publicLine && !restored.player.ownedLines());
    restored.player.retire();
    assert(transit.buses.size() == 1);
    assert(restored.player.sedan.model == 38 && restored.player.besideCar());
    V2 start = restored.player.sedan.pos, heading = restored.player.sedan.dir;
    walk.Horizontal = 1;
    restored.event({1180, 700, 1, 8});
    assert(a.driving && !a.onFoot());
    walk.Vertical = 1;
    for (int i = 0; i < 6; ++i)
        restored.navigate(walk);
    assert(restored.player.sedan.driver.acceleration > 0);
    assert((restored.player.sedan.pos - start).length() > .01f && (restored.player.sedan.dir - heading).length() > .01f);
    walk.Horizontal = 0;
    restored.sim.speed = 0;
    V2 stopped = restored.player.sedan.pos;
    restored.tick(walk);
    assert((restored.player.sedan.pos - stopped).length() == 0);
    restored.sim.speed = 1;
    restored.event({1180, 700, 1, 8});
    assert(a.driving);
    walk.Vertical = 0;
    for (int i = 0; i < 15; ++i)
        restored.navigate(walk);
    restored.event({1180, 700, 1, 8});
    assert(a.onFoot() && restored.player.besideCar());
    V2 curb = a.center;
    restored.cityView();
    a.center = a.center + V2{50, 24};
    restored.cityView();
    assert(a.onFoot() && (a.center - curb).length() < .001f);
    V2 parked = restored.player.sedan.pos;
    assert(restored.save() && restored.restore());
    assert((restored.player.sedan.pos - parked).length() < .001f && transit.buses.size() == 1);
    int cash = restored.household.budget.funds;
    restored.menus.open(Panel::Lines);
    auto& fares = restored.actions.menu.actions;
    assert(!fares.empty() && fares.front().verb == Verb::Quote);
    restored.actions.choose(0);
    assert(fares.size() == 2 && fares[1].price < fares[0].price && fares[1].minutes > fares[0].minutes);
    assert(restored.actions.menu.itinerary.nodes.size() > 1);
    restored.tick(walk);
    int fare = fares[1].price;
    restored.actions.choose(1);
    assert(!a.hire.nodes.empty() && restored.household.budget.funds == cash - fare);
    restored.tick(walk);
    assert(a.travelled > 0 && a.inVehicle());
    // The moving hire carries two animated people. Resolve their origins
    // back into chassis space so a sloping road doesn't change the test.
    const auto& draws = restored.scene.draws;
    auto chassis = std::find_if(draws.begin(), draws.end(), [&](const Draw& d)
    {
        return d.Id == 621 && (d.Origin.flat() - a.center).length() < .001f;
    });
    assert(chassis != draws.end());
    auto mounted = [&](ActorKey key, Clip clip, V3 seat)
    {
        auto& motion = restored.scene.animations.at(key);
        assert(motion.clip == clip);
        V3 delta = motion.origin - Rickshaw::mount(*chassis, seat);
        assert(delta.dot(delta) < .000001f);
        auto pose = sample(restored, clip, motion.phase, motion.activityTime * tau / 6);
        auto socket = [&](int i)
        {
            V3 p = pose[i].point(bind[i]) * (Rickshaw::RiderScale / Rickshaw::Scale);
            return seat + V3{-p.X, p.Y, -p.Z};
        };
        if (clip == Clip::Sit)
        {
            assert(std::abs(socket(0).Y - .308f) < .025f);
            for (int foot : {14, 15})
            {
                auto ankle = socket(foot);
                assert(ankle.Z > -.13f && ankle.Z < -.04f);
                assert(std::abs(ankle.Y - .19f) < .01f);
            }
        }
        else
            assert(std::abs(socket(0).Y - .253f) < .04f && std::abs(socket(0).Z - .038f) < .01f);
    };
    mounted({Role::Rider, -1}, Clip::Pedal, Rickshaw::Saddle);
    mounted({Role::Player, restored.household.selected}, Clip::Sit, Rickshaw::Bench);
    restored.sim.speed = 3;
    for (int i = 0; i < 500 && a.inVehicle(); ++i)
        restored.navigate(walk);
    restored.sim.speed = 1;
    assert(a.transfer.phase == Transfer::ExitRickshaw);
    restored.advanceTransfer(2);
    assert(a.onFoot() && (restored.player.sedan.pos - parked).length() < .001f);
    auto& service = transit.buses.front();
    float before = service.distance;
    transit.advanceTraffic(75, false);
    assert(service.distance != before);
    service.receipts = 500;
    transit.arrive(service);
    assert(restored.household.budget.funds == cash - fare);
    V2 direction;
    V2 stop = restored.city.busPosition(service, direction);
    a.center = stop + direction.side() * .45f;
    a.yaw = (stop - a.center).yaw();
    restored.actions.prompt = {};
    restored.actions.offer(Target::Bus, 0, stop);
    restored.actions.interact();
    assert(fares.size() == 1 && fares.front().verb == Verb::Board);
    int ticket = fares.front().price;
    restored.actions.choose(0);
    assert(a.riding == service.trips && restored.household.budget.funds == cash - fare - ticket);
    assert(a.zoom >= 1.65f);
    restored.advanceTransfer(2);
    restored.actions.leaveBus();
    restored.advanceTransfer(2);
    assert(a.onFoot());
    restored.explore(initial);
    restored.toggleHome();
    restored.toggleHome();
    assert((restored.avatar.center - p.entrance).length() < .001f);
    validateKitchen(restored);
    assert(restored.avatar.inside);
    restored.toggleHome(); // Leave the apartment before entering the tea shop.
    validateSocial(restored);
    // Re-open the same address and restaurant in a freshly loaded city.
    // Rebuilding the planting and counter layout must not renumber a lot.
    assert(restored.save());
    {
        Game next;
        next.start(data, file);
        const auto& receipt = restored.player.receipt;
        assert(next.household.solo() && next.sim.clock == restored.sim.clock);
        assert(next.household.budget.funds == restored.household.budget.funds);
        assert(next.household.pantry == restored.household.pantry && !next.household.pantry.empty());
        assert(next.avatar.room.site == restored.avatar.room.site && next.avatar.room.sign == restored.avatar.room.sign);
        assert(next.player.receipt.guest == receipt.guest && next.player.receipt.paid == receipt.paid);
        assert(next.player.met.at({next.household.selected, receipt.guest}).dinners == 1);
        assert((next.player.sedan.pos - parked).length() < .001f);
    }
    validateWork(restored);
    validateSports(restored);
    validateCulture(restored);
    assert(std::remove(file.c_str()) == 0);
}

// Exercise the draw path on real lots, including neighbourhoods whose
// default spawn faces away from the nearest dressed building.
static void validateDistrictBays(Game& g)
{
    auto& scene = g.scene;
    const auto& city = g.city;
    auto camera = scene.camera;
    std::map<int, int> lots, finishes;
    int dressed = 0, sideBays = 0, pairs = 0;
    for (size_t j = 0; j < city.sites.size(); ++j)
    {
        const auto& s = city.sites[j];
        assert(!districtFitting(s.model)); // never a new collider or address
        if (s.model > 16 || s.w <= 1 || s.d <= 1)
            continue;
        const auto plan = city.buildings[j];
        int district = city.nearestDistrict(s.point);
        const auto& area = city.neighbourhoods.at(district);
        auto eastern = scene.eastern.lots.find(int(j));
        int gate = eastern == scene.eastern.lots.end() ? 0 : eastern->second.gate;
        const auto west = scene.western.fronts.find(int(j));
        const auto central = scene.central.fronts.find(int(j));
        auto lake = scene.lakeside.fronts.find(int(j));
        bool service = scene.southeast.lanes.contains(int(j)) || scene.southeast.bays.contains(int(j));
        bool van = scene.northern.shops.contains(int(j));
        int expected = van || service || lake != scene.lakeside.fronts.end() || central != scene.central.fronts.end() || west != scene.western.fronts.end() || plan.minaret() || plan.course >= BuildingPlan::Construction || gate ||
                       city.apartmentGates.count(j) || city.shopHouses.count(j) || scene.historic.fronts.count(int(j))
                       ? 0 : area.fitting(s.treeSeed());
        V2 f = forward(s.yaw);
        auto check = [&](V2 direction, bool near)
        {
            scene.camera.Position = at(s.point + direction * (s.w + s.d), .55f);
            scene.draws.clear();
            scene.drawBuilding(s, plan, near ? 0 : 2, near ? 500 : 120, near, int(j));
            int count = 0;
            const auto& shell = scene.draws.front();
            if (gate) assert(shell.Id == gate && shell.Texture == Frontage);
            if (van) assert(shell.Id == Northern::VanBay && shell.Texture == Frontage && !expected);
            if (service)
                assert(shell.Id == (scene.southeast.bays.contains(int(j)) ? Southeast::Stand : Southeast::Shutters) &&
                       shell.Texture == Frontage && !expected);
            if (lake != scene.lakeside.fronts.end())
                assert(shell.Id == lake->second && shell.Texture == Frontage && !expected);
            if (central != scene.central.fronts.end())
                assert(shell.Id == central->second && shell.Texture == Frontage && !expected);
            if (west != scene.western.fronts.end())
                assert(shell.Id == west->second && shell.Texture == Frontage && !expected);
            for (const auto& d : scene.draws)
            {
                if (!districtFitting(d.Id))
                    continue;
                const int alternate = int(area.kit) + (expected == int(area.kit));
                assert(near && expected && d.Id == (count ? alternate : expected) && d.Texture == Frontage);
                const auto& m = city.meshes.at(d.Id);
                assert(!m.tris.empty() && m.uv.size() == m.verts.size());
                float bottom = d.Origin.Y + m.pivot.Y * d.Y.Y;
                assert(bottom >= city.meshes.at(s.model).size.Y * shell.Y.Y);
                assert(bottom + m.size.Y*d.Y.Y < s.h);
                assert(d.Z.flat().dot(direction) < 0);
                if (std::abs(direction.dot(f)) < .01f)
                {
                    ++sideBays;
                    pairs += count;
                    // Project both bounds onto the wall. Both attachments
                    // protrude from the same plane, including their runners.
                    for (const auto& t : scene.draws)
                    {
                        if (t.Id != WideShutter && t.Id != NarrowShutter)
                            continue;
                        const auto& h = city.meshes.at(t.Id);
                        float gap = std::abs((d.Origin + d.X*m.pivot.X - t.Origin - t.X*h.pivot.X).flat().dot(f));
                        float sill = t.Origin.Y + h.pivot.Y*t.Y.Y;
                        assert(gap >= .5f*(m.size.X*d.X.flat().length() + h.size.X*t.X.flat().length()) ||
                               bottom + m.size.Y*d.Y.Y <= sill || sill + h.size.Y*t.Y.Y <= bottom);
                    }
                }
                if (direction.dot(f) < -.99f && city.localStops.count(j))
                    for (const auto& stop : city.localStops.at(j))
                        assert(bottom > stop.rail + .096f);
                ++count;
            }
            return count;
        };
        assert(check(f, true) == int(expected != 0));
        if (!expected)
            continue;
        ++dressed;
        ++finishes[expected];
        if (++lots[district] <= 3 || city.localStops.count(j))
        {
            assert(check(f, false) == 0);
            bool front = plan.frontage != Streetscape::Dhanmondi && plan.frontage != Streetscape::Mirpur;
            int count = check(f * -1, true);
            if (!city.localStops.count(j) || Banasree::teaHouse(s))
                assert(count == int(front));
        }
        for (int side : {-1, 1})
            assert((check(f.side() * side, true) > 0) == (plan.frontage != Streetscape::Mirpur));
    }
    assert(sideBays > 0 && pairs > 0);
    std::cout << "G35 " << sideBays << " side displays clear of shutters, " << pairs
              << " pairs with distinct finishes" << std::endl;
    for (int i = 0; i < int(city.places.size()); ++i)
    {
        const auto& p = city.places[i];
        if (p.kind != "district") continue;
        assert(lots.at(i) > 0);
        auto kit = city.neighbourhoods[i].kit;
        if (p.name == "Banasree") assert(kit == DistrictKit::Garden);
        if (p.name == "Old Dhaka") assert(kit == DistrictKit::Bazaar);
        if (p.name == "Gulshan") assert(kit == DistrictKit::Avenue);
        if (p.name == "Hatirjheel") assert(kit == DistrictKit::Lake);
    }
    assert(lots.size() == 150 && finishes.size() == 10);
    std::cout << "G34 " << dressed << " lots across " << lots.size() << " districts, "
              << finishes.size() << " finishes" << std::endl;
    scene.camera = camera;
    scene.draws.clear();
}

static void validateNeighbourhoods(Game& g)
{
    const auto& city = g.city;
    std::unordered_set<int> districts;
    std::map<int, int> counts;
    vector<int> localEdges(city.places.size());
    for (const auto& site : city.sites)
    {
        if (!neighbourhoodProp(site.model) && !tradeWindow(site.model))
            continue;
        ++counts[site.model];
        int district = city.nearestDistrict(site.point);
        districts.insert(district);
        localEdges[district] += site.model == city.neighbourhoods[district].edge;
        assert(site.solid() && site.d <= .241f && !city.meshes.at(site.model).tris.empty());
        V2 out = forward(site.yaw);
        V2 lane = site.point - out * (.59f - WalkingOffset);
        for (float x : {-.5f, 0.f, .5f})
        {
            V2 p = site.point + out.side() * (x * site.w);
            for (float z : {-.5f, .5f})
                assert(city.streetHeight(p + out * (z * site.d)) == PavingHeight);
        }
        V2 step = out.side() * (site.w * .5f + .11f);
        // Repeated .055 strides accumulate up to .0011 rounding error
        // at the far map boundary. Walk both ways along the full frontage.
        for (float sign : {-1.f, 1.f})
            assert((g.transport.walk(lane - step * sign, step * (2 * sign)) - (lane + step * sign)).length() < .002f);
        if (site.model == LakeRail)
        {
            bool lake = false;
            for (float gap : {1.f, 2.f, 3.f})
                lake |= !walkableGround(city, site.point + out * (gap - .59f));
            assert(lake);
        }
    }
    assert(districts.size() == 150 && !districts.count(-1));
    std::unordered_set<int> edges;
    int kiosks = 0;
    for (auto [model, count] : counts)
        if (tradeWindow(model)) kiosks += count;
    for (size_t i = 0; i < city.places.size(); ++i)
    {
        const auto& p = city.places[i];
        if (p.kind != "district") continue;
        const auto& area = city.neighbourhoods[i];
        for (int model : area.trades)
            assert(tradeWindow(model) && city.meshes.count(model));
        assert(area.trade(0) == area.specialty);
        if (p.name == "Banasree" || p.name == "Old Dhaka" || p.name == "Gulshan" || p.name == "Hatirjheel")
        {
            assert(neighbourhoodProp(area.edge) && localEdges[i] > 0);
            edges.insert(area.edge);
        }
    }
    assert(edges.size() == 4 && kiosks > 0);
    std::cout << "G15 across " << districts.size() << " districts, " << kiosks << " kiosks, "
              << counts[CourtyardPots] << " planted walls, " << counts[ClothRack] << " cloth racks, "
              << counts[AvenueHedge] << " hedges, " << counts[LakeRail] << " lake rails" << std::endl;
}

static void validatePavement(Game& g)
{
    auto& city = g.city;
    int ramps = 0, covers = 0, carts = 0, stacks = 0;
    std::unordered_set<int> districts;
    for (int j : city.transformers)
    {
        const Site& span = city.sites.at(j);
        assert(span.model == 22);
        V2 pole = span.point + forward(span.yaw) * (.5f * span.d);
        assert(city.streetHeight(pole) == PavingHeight);
        districts.insert(city.nearestDistrict(pole));
    }
    assert(!city.meshes.at(Transformer).tris.empty());
    for (const auto& site : city.sites)
    {
        if (pavementSurface(site.model))
        {
            districts.insert(city.nearestDistrict(site.point));
            assert(!site.solid());
            streetFootprints(city, site, [](V2, V2, float, float) { assert(false); });
            V2 out = forward(site.yaw);
            if (site.model == DrainCovers)
            {
                ++covers;
                assert(site.h < .01f);
                for (float x : {-.5f, 0.f, .5f})
                    for (float z : {-.5f, .5f})
                        assert(city.streetHeight(site.point + out.side() * (site.w * x) + out * (site.d * z)) == PavingHeight);
                continue;
            }
            ++ramps;
            // The whole slope must track the rendered wedge, even if the
            // toe and the top of a wheel track fall in different tiles.
            for (float x : {-.45f, 0.f, .45f})
            {
                V2 p = site.point + out.side() * (site.w * x);
                for (float t : {-.49f, -.25f, 0.f, .25f, .49f})
                {
                    float h = city.streetHeight(p + out * (site.d * t));
                    assert(isAsphalt(h) && std::abs(h - (PavingHeight - site.h * (.5f - t))) < .0001f);
                }
                assert(city.streetHeight(p + out * (site.d * .52f)) == PavingHeight);
            }
        }
        // Contextual carts and deliveries follow the first fitted surface.
        else if ((ramps || covers) && (site.model == FruitCart || site.model == Bricks))
        {
            carts += site.model == FruitCart;
            stacks += site.model == Bricks;
            V2 out = forward(site.yaw);
            V2 lane = site.point - out * (.59f - WalkingOffset);
            vector<PavementObstacle> obstacles;
            streetFootprints(city, site, [&](V2 p, V2 f, float w, float d) { obstacles.push_back({p, f, w, d}); });
            assert(obstacles.size() == 1);
            V2 walker = lane;
            assert(passOnPavement(city, obstacles, walker, out, 0) && (walker - lane).length() < .001f);
            // The crowd also uses an outer lane .47 from the kerb.
            // Its walkers must step around the load without leaving paving.
            walker = lane + out * (.47f - WalkingOffset);
            assert(passOnPavement(city, obstacles, walker, out, 0));
            assert((site.point - walker).dot(out) > .5f * site.d + .071f);
            V2 step = out.side() * (site.w * .5f + .11f);
            assert((g.transport.walk(lane - step, step * 2) - (lane + step)).length() < .001f);
        }
    }
    assert(ramps && covers && carts && stacks && !city.transformers.empty());
    assert(districts.size() == 150 && !districts.count(-1));
    std::cout << "G12 across " << districts.size() << " districts, " << covers << " drain runs, "
              << ramps << " ramps, " << city.transformers.size() << " transformers, " << carts
              << " additional carts and " << stacks << " deliveries" << std::endl;
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    if (string(argv[2]) == "--population")
    {
        Game city;
        city.start(argv[1]);
        validatePopulation(city);
        Request input{1440, 900};
        auto walkers = [&]()
        {
            city.tick(input);
            vector<V2> crowd;
            for (const auto& d : city.scene.draws)
                if (d.character && d.actorKey.first == Role::Walker)
                {
                    V2 p = d.Origin.flat();
                    assert(city.city.streetHeight(p) == PavingHeight);
                    assert((p - city.avatar.center).length() >= .14f);
                    for (auto q : crowd)
                        assert((p - q).length() >= .145f);
                    crowd.push_back(p);
                }
            return std::count_if(city.scene.draws.begin(), city.scene.draws.end(), [](const Draw& d)
                                 { return d.character && d.actorKey.first == Role::Walker; });
        };
        int morning = int(walkers());
        assert(morning > 4);
        vector<int> counts;
        for (int i = 0; i < int(city.city.places.size()); ++i)
        {
            city.explore(i);
            counts.push_back(int(walkers()));
        }
        std::sort(counts.begin(), counts.end());
        city.explore(city.city.home);
        assert(walkers() == morning);
        city.sim.clock = 120;
        assert(walkers() < morning);
        std::cout << "Verified all " << city.city.censusPopulation + city.city.fringePopulation
                  << " IDs and activity counts. Morning walkers at Sadarghat " << morning
                  << ", median across " << counts.size() << " spawns " << counts[counts.size()/2] << "\n";
        return 0;
    }
    validateCarrom();
    checkApartment();
    validateInteriorViews(argv[1]);
    validateInterface(argv[1]);
    validateSoloControls(argv[1], string(argv[2]) + ".solo");
    validateStreetWeather();
    validateResidents();
    validateMannerisms();
    validateDividedRoad();
    validateStreetContact();
    validateJunction();
    validateTraffic();
    Game g;
    validateCharacterSetup(argv[1], string(argv[2]) + ".solo");
    validateLocalGuide(argv[1]);
    for (bool tea : {true, false})
        validateGuideViews(argv[1], tea);
    validateGuideViews(argv[1], true, true);
    validateInfrastructure(argv[1], string(argv[2]) + ".solo");
    g.start(argv[1], argv[2], false, false);
    // Reuse the initial household and its real morning journeys for independent playtests.
    assert(g.save());
    std::ifstream snapshot(argv[2]);
    const string morning((std::istreambuf_iterator<char>(snapshot)), {});
    snapshot.close();
    auto freshHousehold = [&]()
    {
        std::ofstream(argv[2]) << morning;
        assert(g.restore() && !g.household.solo() && g.sim.clock == 480 && g.player.met.empty());
        g.household.budget.funds = 999;
    };
    validatePopulation(g);
    validateClimate(g);
    assert(g.sim.clock == 480 && g.population.people.size() == 12614 && g.population.totals[Travel] == 2770);
    assert(!g.transport.cycles.empty());
    // The baker checks the base lot count. Retention rules can remove individual sites.
    assert(g.city.places.size() == 201 && !g.city.sites.empty() && g.city.nodes.size() == 121923);
    for (const auto& site : g.city.sites)
    {
        assert(((site.model >= 1 && site.model <= 22) || streetAddition(site.model) || site.parkedCar()) &&
               site.w > 0 && site.h > 0 && site.d > 0);
        assert(std::isfinite(site.point.dot(site.point)) && std::isfinite(site.yaw));
        assert(std::isfinite(site.w + site.h + site.d));
    }
    // Check every planted lot and every storey kit, including models
    // outside the camera frusta of all 201 standard spawn views.
    assert(g.city.treeKind.size() == g.city.sites.size());
    int planted = 0, buildings = 0, frames = 0, plaster = 0, gardens = 0;
    for (size_t j = 0; j < g.city.sites.size(); ++j)
    {
        const auto& s = g.city.sites[j];
        if (s.model == 17 || s.model == 18)
        {
            ++planted;
            int kind = g.city.treeKind[j];
            for (int level = 0; level < 3; ++level)
            {
                int id = kind < 0 ? s.model + (level ? 600 + 100 * level : 0) : TreeMeshes[kind] + level;
                assert(streetModel(id) == s.model && !g.city.meshes.at(id).tris.empty());
            }
        }
        if (s.model <= 16)
        {
            ++buildings;
            auto plan = g.city.buildings[j];
            frames += plan.course == BuildingPlan::Construction;
            plaster += plan.course == BuildingPlan::Weathered;
            gardens += plan.course >= BuildingPlan::Planted;
            for (int level = 0; level < 3; ++level)
            {
                for (int id : {s.model + (level ? 600 + 100 * level : 0), plan.row(level), plan.roof() + (level == 2 ? 10 : 0)})
                    assert(!g.city.meshes.at(id).tris.empty());
                if (!plan.roofDetail(level))
                    continue;
                g.scene.draws.clear();
                g.scene.drawBuilding(s, plan, level, 80, false);
                const auto& deck = g.scene.draws.back();
                assert(deck.Id == plan.roofDetail(level) && !g.city.meshes.at(deck.Id).tris.empty());
                bool frame = plan.course == BuildingPlan::Construction;
                assert(!frame || plan.crown == 6);
                float width = plan.floors < 4 ? 1.f : 1.f - .1f * plan.setback();
                assert(std::abs(deck.X.flat().length() * 15 - width * s.w) < .0001f);
                for (int i = 0; i < plan.floors; ++i)
                    assert(!g.city.meshes.at(plan.row(level, i)).tris.empty());
            }
        }
    }
    std::cout << "G10 three detail levels, " << planted << " trees, " << buildings << " buildings" << std::endl;
    assert(frames > 1 && plaster > 2 && gardens > 3);
    std::cout << "G11 fitted roofs, " << frames << " frames, " << plaster << " weathered, " << gardens << " gardens" << std::endl;
    validateRoads(g);
    validateWallFittings();
    validateShopfronts(g);
    validateMarket(g);
    assert(g.city.siteDetail.size() == g.city.sites.size());
    // All elevations share the same storey sockets and roof height at
    // every detail level. Use a rotated lot with an upper setback.
    Site testLot{{1, 3}, 37, 1.7f, 6.2f, 1.5f, 2};
    BuildingPlan plan{Streetscape::Old, 3, 32, 6};
    for (int level = 0; level < 3; ++level)
    {
        g.scene.draws.clear();
        g.scene.drawBuilding(testLot, plan, level, 80, false);
        const auto& parts = g.scene.draws;
        assert(parts.size() == 9 && parts.front().Texture == testLot.model);
        assert(parts[5].Id == SetbackSlab && parts[6].X.flat().length() < parts[4].X.flat().length());
        float y = 0;
        for (const auto& part : parts)
        {
            assert(std::abs(part.Origin.Y - y) < (part.Id == SetbackSlab ? .01f : .0001f));
            if (part.Id != SetbackSlab)
                y += g.city.meshes.at(part.Id).size.Y * part.Y.Y;
        }
        assert(std::abs(y - testLot.h) < .001f);
    }
    g.scene.draws.clear();
    assert(g.city.images.count(Frontage));
    validatePavement(g);
    validateNeighbourhoods(g);
    validateDistrictBays(g);
    int propCounts[NoticeBin - TeaCart + 1]{};
    for (const auto& s : g.city.sites)
        if (streetAddition(s.model) && !skylineBase(s.model) && !pavementSurface(s.model) && !neighbourhoodProp(s.model) && !tradeWindow(s.model))
        {
            assert(s.solid() && ((s.model >= TeaCart && s.model <= Bricks) ||
                                 (s.model >= Bicycle && s.model <= NoticeBin)));
            if (s.model >= Bicycle)
            {
                assert(s.d <= .241f);
                V2 f = forward(s.yaw);
                for (float x : {-.5f, .5f})
                    for (float z : {-.5f, .5f})
                        assert(g.city.streetHeight(s.point + f.side() * (s.w * x) + f * (s.d * z)) == PavingHeight);
            }
            assert(g.city.streetHeight(s.point) == PavingHeight);
            ++propCounts[s.model - TeaCart];
        }
    assert(propCounts[0] && propCounts[1] && propCounts[2]);
    for (int model : {Bicycle, BenchPot, FruitCart, NoticeBin})
    {
        assert(propCounts[model - TeaCart] > 0);
        std::cout << "Pavement model " << model << " placements " << propCounts[model - TeaCart] << "\n";
    }
    validateIdleGaze();
    validateFootwork();
    validateDinnerExpressions();
    validateCharacterControls();
    validateCastPose();
    validateAnimation(g);
    validateWaterView(g);
    assert(detailLevel(400, 2) == 0 && detailLevel(200, 0) == 1 && detailLevel(100, 0) == 2);
    for (uint8_t previous : {0, 1})
    {
        assert(detailLevel(300, previous) == previous);
        assert(detailLevel(145, previous + 1) == previous + 1);
    }
    for (const auto& [id, mesh] : g.city.meshes)
    {
        int base = treeVariant(id) ? id-id%3 : streetModel(id);
        if (base == id)
            continue;
        assert(!mesh.tris.empty() && mesh.tris.size() < g.city.meshes.at(base).tris.size());
        assert(mesh.uv.empty() == g.city.meshes.at(base).uv.empty() && !g.city.images.count(id));
    }
    assert(g.city.images.at(-3).side == 192 && g.city.images.at(-4).side == 192);
    for (int i = 50; i < 50 + DesignCount; ++i)
    {
        validateCast(i - 50);
        const auto& inputMesh = g.city.meshes.at(i);
        assert(inputMesh.weights.size() == inputMesh.verts.size());
        if (i < 52)
        {
            const auto lead = Leads::build(inputMesh, i-50, "Intermediate/Leads");
            const auto size = lead.verts.size();
            assert(lead.normals.size() == size && lead.weights.size() == size);
            assert(lead.dye.size() == size && lead.uv.size() == size && lead.colors.size() == size);
            int eyes[2]{}, drape = 0, headVertices = 0, hairVertices = 0;
            bool onShoulder = false;
            for (size_t j=0; j<size; ++j)
            {
                const auto& point = lead.verts[j];
                assert(std::isfinite(point.dot(point)));
                int sum = 0;
                for (auto w : lead.weights[j])
                {
                    assert((w >> 11) < 16);
                    sum += w & 2047;
                }
                assert(std::abs(sum-2047) <= 2);
                if (lead.dye[j].X > -4) continue;
                auto n = lead.normals[j];
                assert(std::abs(n.dot(n)-1) < .002f);
                if (lead.dye[j].X == -4)
                {
                    ++headVertices;
                    assert(lead.uv[j].X >= 0 && lead.uv[j].X <= 1);
                    assert(lead.uv[j].Y >= 0 && lead.uv[j].Y <= 1);
                    assert(lead.dye[j].Y == (i == 50 ? 0 : -1));
                    if (point.Z < -.07f && std::abs(point.Y-1.616f)<.009f &&
                        std::abs(std::abs(point.X)-.034f)<.015f)
                    {
                        assert((lead.weights[j][0] >> 11) == 2 && (lead.weights[j][0] & 2047) == 2047);
                        ++eyes[point.X > 0];
                    }
                }
                if (lead.dye[j].X == -6)
                {
                    ++hairVertices;
                    assert(lead.uv[j].X >= 0 && lead.uv[j].X <= 1);
                    assert(lead.uv[j].Y >= 0 && lead.uv[j].Y <= 1);
                    assert(lead.dye[j].Y == (i == 50 ? 0 : -1));
                    if (point.Y < 1.42f && point.Z < -.12f)
                    {
                        assert((lead.weights[j][1] & 2047) == 2047);
                        onShoulder = true;
                    }
                }
                if (lead.dye[j].X == -10) ++drape;
            }
            assert(eyes[0] > 0 && eyes[1] > 0);
            assert(headVertices == (i == 50 ? 12138 : 12309));
            assert(hairVertices > 1000 && onShoulder == (i == 50));
            assert((drape > 0) == (i == 50));
            for (int index : lead.tris)
                assert(index >= 0 && size_t(index) < size);
        }
        const auto model = Portrait::sculpt(inputMesh, i-50);
        const auto count = model.verts.size();
        assert(model.weights.size() == count && model.normals.size() == count);
        assert(model.dye.size() == count && model.colors.size() == count);
        int lids = 0, strands = 0;
        for (size_t j = 0; j < count; ++j)
        {
            const auto n = model.normals[j];
            assert(std::abs(n.dot(n)-1) < .002f);
            if (j < inputMesh.verts.size())
                continue;
            if (model.dye[j].X < 0)
            {
                ++strands;
                assert((model.weights[j][0] >> 11) == 2 && model.colors[j].A < 255);
            }
            else
            {
                ++lids;
                assert((model.weights[j][0] >> 11) == 3);
            }
        }
        assert(lids > 0 && (i > 51 || strands > 0));
        if (i < 54)
        {
            // The first four source wardrobes have no dye UVs. Keep the
            // regenerated cloth and piping off faces, hands and footwear.
            int cloth = 0, trim = 0;
            for (size_t j = 0; j < inputMesh.verts.size(); ++j)
            {
                auto mask = model.dye[j];
                assert(mask.X * mask.Y == 0);
                if (mask.X || mask.Y)
                {
                    int bone = model.weights[j][0] >> 11;
                    assert(bone < 8 && bone != 2 && bone != 3);
                    assert(model.verts[j].Y < 1.48f);
                    cloth += mask.X == 1;
                    trim += mask.Y == 1;
                }
            }
            assert(cloth == (i % 2 ? 1600 : 1640));
            assert(trim == (i % 2 ? 408 : 3358));
            assert(strands > 4600 && strands <= 11500);
        }
        for (auto corner : model.tris)
            assert(size_t(corner) < count);
    }
    for (auto v : g.city.bones)
        assert(std::isfinite(v.dot(v)));
    for (auto& [id, m] : g.city.meshes)
        for (auto& w : m.weights)
            for (auto weight : w)
                assert(weight < 32768);
    Request input{1280, 720};
    input.Dt = 1.f / 60;
    auto validate = [&]()
    {
        g.tick(input);
        assert(!g.scene.draws.empty() && !g.menus.labels.empty() && !g.menus.hits.empty());
        for (auto& d : g.scene.draws)
        {
            assert(g.city.meshes.count(d.Id) && std::isfinite(d.Origin.dot(d.Origin)));
            assert(!d.Texture || g.city.images.count(d.Texture));
            if (!d.character)
                continue;
            auto& state = g.scene.animations.at(d.actorKey);
            assert(state.phase >= 0 && state.phase < 1 && state.activityTime >= 0 && state.activityTime < 6);
            auto pose = sample(g, state.clip, state.phase, state.activityTime * tau / 6);
            for (auto& j : pose)
            {
                assert(std::isfinite(j.offset.dot(j.offset)));
                assert(std::abs(j.x.dot(j.x) - 1) < .001f && std::abs(j.z.dot(j.z) - 1) < .001f);
                assert(std::abs(j.x.dot(j.y)) < .001f);
            }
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
    auto click = [&](string text, string row = "")
    {
        float top = -1;
        if (!row.empty())
        {
            auto match =
                std::find_if(g.menus.labels.begin(), g.menus.labels.end(), [&](auto& l) { return l.caption == row; });
            assert(match != g.menus.labels.end());
            top = match->Area.Y;
        }
        for (auto it = g.menus.labels.rbegin(); it != g.menus.labels.rend(); ++it)
            if (it->caption == text && (row.empty() || top == it->Area.Y))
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
    assert(g.menus.panel == Panel::Settings);
    for (int choice : RenderScales)
    {
        click(choice ? to_string(choice) + "%" : "Auto");
        assert(g.renderScale == choice && g.scene.screen.X == 2880 && g.scene.screen.Y == 1800);
        assert(renderPercent(g.renderScale, g.scene.screen.X, g.scene.screen.Y) == (choice ? choice : 80));
    }
    click("Performance");
    assert(g.performanceMode && g.renderScale == 100);
    click("Full effects");
    assert(!g.performanceMode && g.renderScale == 100);
    click("Auto");
    click("Resume");
    key(19);
    click("Next");
    click("Jade");
    click("Copper");
    click("Done");
    assert(g.save());
    g.household.looks[0] = {};
    assert(g.restore() && g.household.looks[0].design == 1 && g.household.looks[0].dye == 5 &&
           g.household.looks[0].hair == 2);
    g.household.looks[0] = {};
    assert(!g.renderScale && g.menus.panel == Panel::None);
    input.Width = 1280;
    input.Height = 720;
    validate();
    auto t = std::chrono::steady_clock::now();
    size_t actors = 0;
    for (int i = 0; i < 600; ++i)
    {
        g.tick(input);
        actors += std::count_if(g.scene.draws.begin(), g.scene.draws.end(), [](auto& d) { return d.character; });
    }
    auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    std::cout << "Native simulation + scene submission data, 600 frames: " << ms / 600 << " ms/frame, "
              << actors / 600 << " people, " << g.scene.draws.size() << " visible objects (excludes Unreal and GPU)\n";
    V2 start = g.avatar.center;
    input.Vertical = 1;
    for (int i = 0; i < 30; ++i)
        validate();
    input.Vertical = 0;
    assert((start - g.avatar.center).length() > .025f);
    key(13);
    int stop = g.sim.clock;
    auto pausedResidents = g.population.nearby;
    for (int i = 0; i < 30; ++i)
        validate();
    assert(g.sim.clock == stop && pausedResidents.size() == g.population.nearby.size());
    for (const auto& [id, state] : pausedResidents)
        assert(g.population.nearby.at(id).task == state.task && g.population.nearby.at(id).progress == state.progress);
    key(13);
    // The phone owns the management controls. The street has a live, cropped map.
    auto visible = [&](const string& text) {
        return std::any_of(g.menus.labels.begin(), g.menus.labels.end(),
                           [&](const auto& item) { return item.caption == text; });
    };
    assert(visible("Phone") && !visible("Citywide") && !visible("Run a bus line") && !visible("Pause"));
    assert(std::any_of(g.menus.labels.begin(), g.menus.labels.end(), [](const Overlay& l)
    {
        return l.Texture == -2 && l.UV.W < .01f && l.UV.H == l.UV.W;
    }));
    click("Phone");
    assert(g.menus.panel == Panel::Phone);
    auto phoneCenter = g.avatar.center;
    auto phoneTime = g.sim.fraction;
    input.Vertical = 1;
    validate();
    input.Vertical = 0;
    assert(g.sim.fraction == phoneTime && (g.avatar.center - phoneCenter).length() == 0);
    for (auto app : {"Maps", "Messages", "Wallet", "Transport", "Careers", "Marketplace", "Calendar", "Camera", "Contacts"})
        assert(visible(app));
    click("Wallet");
    int initial = g.household.budget.funds;
    click("Withdraw Tk 500");
    assert(!g.household.budget.savings && g.household.budget.funds == initial && visible("Not enough savings"));
    click("Deposit Tk 100");
    assert(g.household.budget.savings == 100 && g.household.budget.funds == initial - 100);
    click("Withdraw Tk 100");
    assert(!g.household.budget.savings && g.household.budget.funds == initial &&
           !g.household.budget.statements.front().net());
    click("All apps");
    click("Messages");
    click("Chat together");
    assert(g.household.family[0].current()->kind == Chat);
    key(17);
    click("Calendar");
    click("View Rafi");
    assert(g.household.selected == 1);
    click("View Maya");
    click("Cancel");
    assert(!g.household.family[0].current());
    click("Invitations");
    auto invite = std::find_if(g.menus.labels.begin(), g.menus.labels.end(), [](const Overlay& l)
    {
        return l.caption.starts_with("Join   Tk ");
    });
    assert(invite != g.menus.labels.end());
    click(invite->caption);
    assert(g.household.family[0].current()->kind == Trip && g.household.budget.available() < initial);
    g.household.cancel(0, 0);
    key(17);
    click("Careers");
    assert(!g.menus.directory.empty());
    click("Practice design   /   80 min");
    assert(g.household.family[0].current()->kind == Learn);
    g.household.cancel(0, 0);
    key(17);
    click("Marketplace");
    click("Decor and upgrades");
    click("Indigo");
    assert(g.household.palette == 2);
    click("Jade");
    click("<  Back");
    click("Find local shops");
    click("<  Back");
    assert(g.menus.panel == Panel::Marketplace);
    click("All apps");
    click("Contacts");
    click("Businesses");
    assert(!g.menus.directory.empty());
    click("All apps");
    click("Camera");
    assert(g.menus.panel == Panel::Photo && !visible("Phone"));
    Request shutter{};
    shutter.Kind = 1;
    shutter.Key = 13;
    g.event(shutter);
    g.tick(input);
    assert(g.menus.photoRequested && g.menus.labels.empty() && g.menus.hits.empty());
    g.menus.photoRequested = false;
    key(7);
    key(17);
    click("Maps");
    click("Pin destination");
    assert(g.menus.waypointName == g.city.places[g.avatar.dest].name);
    key(10);
    click("Clear pin");
    assert(g.menus.waypointName.empty());
    click("Citywide");
    assert(g.avatar.zoom >= 1000);
    auto place = g.city.places[g.city.home].spawn;
    auto uv = g.scene.project(at(place));
    assert((g.scene.ground(uv) - place).length() < .001f);
    g.mapClick(uv, true);
    validate();
    assert(g.avatar.zoom < 1 && g.city.streetHeight(g.avatar.center) == PavingHeight);
    click("Phone");
    click("Home");
    assert(g.avatar.inside);
    click("Activities");
    click("Read a novel");
    assert(g.household.family[0].current()->kind == Read);
    assert(!g.scene.movement[0].path.empty());
    for (int i = 0; i < 300; ++i)
    {
        validate();
        const auto& anim = g.scene.animations.at({Role::Family, 0});
        auto pose = sample(g, anim.clip, anim.phase, anim.activityTime * tau / 6);
        for (int side : {0, 1})
            assert(pose[14 + side].point({side ? .093f : -.093f, .089f, 0}).Y >= .088f);
    }
    assert(g.scene.movement[0].path.empty() && g.scene.animations.at({Role::Family, 0}).clip == Clip::Read);
    assert(g.scene.movement[0].pos.Z < g.scene.animations.at({Role::Family, 0}).origin.Z);
    assert(std::any_of(g.scene.draws.begin(), g.scene.draws.end(), [](auto& d) { return d.Id == 27; }));
    click("Plans   1");
    click("Cancel");
    key(7);
    g.household.autonomy = false;
    assert(g.household.add(0, g.household.make(Sleep)) && g.household.add(1, g.household.make(Nap)) &&
           g.household.waiting(1));
    g.minute();
    assert(g.household.family[1].current()->elapsed == 0);
    g.household.cancel(0, 0);
    g.household.cancel(1, 0);
    assert(g.household.add(0, g.household.make(Meal)) && !g.household.add(1, g.household.make(Read)));
    assert(g.household.budget.available() < g.household.budget.funds);
    g.household.cancel(0, 0);
    auto trip = g.household.make(Trip, g.city.home);
    assert(trip.cost > 0 && g.household.add(0, trip));
    for (int i = 0; i < 6; ++i)
        g.minute();
    assert(g.household.pending() == 0);
    // Visit each neighbour without spending the pending outing or advancing the clock.
    auto& destination = g.household.family[0].current()->target;
    const int original = destination;
    for (int k = 0; k < 10; ++k)
    {
        const auto& contact = g.city.contacts[k];
        auto it = std::find_if(g.city.places.begin(), g.city.places.end(), [k](const Place& p) { return p.contact == k; });
        assert(it != g.city.places.end());
        destination = int(it - g.city.places.begin());
        g.notices.cues.clear();
        g.menus.open(Panel::Encounter);
        assert(!g.notices.cues.empty() && g.notices.cues.back().name == contact.recording());
        validate();
        assert(std::any_of(g.menus.labels.begin(), g.menus.labels.end(),
                           [&](const Overlay& l) { return l.caption == contact.reply; }));
        g.notices.cues.clear();
        click("Listen again");
        assert(g.household.pending() == 0);
        assert(std::any_of(g.notices.cues.begin(), g.notices.cues.end(),
                           [&](const Audio& a) { return a.Channel == 2 && a.name == contact.recording(); }));
    }
    destination = original;
    g.menus.open(Panel::Encounter);
    validate();
    auto paused = g.sim.clock;
    g.minute();
    assert(g.sim.clock == paused);
    assert(g.save());
    click(g.city.contacts[g.city.places[original].contact].reply);
    assert(g.household.pending() < 0);
    assert(g.restore() && g.household.pending() == 0);
    int funds = g.household.budget.funds;
    g.answer(false);
    g.household.cancel(0, 0);
    assert(g.household.budget.funds == funds - trip.cost);
    validate();
    click("Phone");
    click("Explore 3D");
    click("Phone");
    click("Contacts");
    click("Residents");
    click("Find a walker");
    assert(g.avatar.tracked >= 0);
    auto action = g.population.residentAction(g.avatar.tracked, g.player.actorId);
    assert(std::any_of(g.menus.labels.begin(), g.menus.labels.end(),
                       [&](const auto& item) { return item.caption == action.label; }));
    assert(g.scene.animations.at({Role::Resident, g.avatar.tracked}).clip == action.clip);
    click("See day");
    click("Next");
    click("Follow in 3D");
    key(7);
    key(10);
    assert(g.menus.panel == Panel::Search);
    key(7);
    size_t fullTriangles = 0, drawnTriangles = 0;
    int populated = 0, vehicles = 0, shopLights = 0;
    std::array<int, 5> wallParts{};
    bool evicted = false;
    int levels[3]{};
    int varieties[TreeMeshes.size()]{};
    for (int i = 0; i < int(g.city.places.size()); ++i)
    {
        g.explore(i);
        validate();
        for (const auto& d : g.scene.draws)
            if (d.Id >= Condenser && d.Id <= ServiceDoor)
            {
                assert(d.Texture == d.Id && d.Y.Y > 0);
                ++wallParts[d.Id - Condenser];
            }
        // Check each fixture against its source shop, including lights whose
        // buildings are behind the camera and absent from the draw list.
        assert(g.scene.lights.size() <= 12);
        for (const auto& light : g.scene.lights)
        {
            assert(light.fade >= 0 && light.fade <= 1);
            assert((light.position.flat() - g.avatar.center).length() < 12);
            if (light.kind != Fixture::Shop || light.signAtlas == 19)
                continue; // fruit stalls use a plain lamp
            assert(light.signAtlas >= 1 && light.signAtlas <= 16 && g.city.images.count(light.signAtlas));
            V2 door = light.position.flat();
            bool matched = false;
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                {
                    auto block = g.city.blocks.find({int(std::floor(door.X / 16)) + x, int(std::floor(door.Y / 16)) + y});
                    if (block == g.city.blocks.end())
                        continue;
                    for (int id : block->second.sites)
                    {
                        const auto& shop = g.city.sites[id];
                        if (shop.model == light.signAtlas)
                            matched |= (shop.point - forward(shop.yaw) * (.5f * shop.d + .22f) - door).length() < .001f &&
                                       (light.wallNormal + forward(shop.yaw)).length() < .0001f;
                    }
                }
            assert(matched);
            ++shopLights;
        }
        const auto& area = g.city.places[i].name;
        int expected = area == "Old Dhaka" ? 1 : area == "Gulshan" ? 2 :
                       area == "Mirpur" ? 3 : area == "Dhanmondi" ? 4 : 0;
        if (expected)
        {
            int fronts = 0;
            for (const auto& d : g.scene.draws)
                if (d.Id >= Frontage && d.Id < TeaCart && (d.Id - Frontage) / 4 == expected)
                {
                    assert(d.Texture == Frontage);
                    ++fronts;
                }
            std::cout << area << " visible local frontages: " << fronts << std::endl;
            assert(fronts > 0);
        }
        evicted |= !g.scene.release.empty();
        for (int id : g.scene.release)
            assert(!g.city.meshes.count(id));
        for (auto* tile : g.scene.cachedRoads)
        {
            assert(tile->road >= 1000 && g.city.meshes.count(tile->road));
            assert(g.scene.cachedRoads.size() <= 150 || tile->lastDraw == g.scene.roadFrame);
        }
        // A stationary camera must never rebuild a visible road on rollover.
        int next = g.city.nextRoad;
        g.scene.drawWorld();
        assert(g.city.nextRoad == next && g.scene.release.empty());
        // Advance one simulated second at every place. A list of parked
        // models alone must not count as a working traffic system.
        const auto beforeTraffic = g.transport.traffic;
        g.transport.advanceTraffic(1);
        bool moving = false;
        for (size_t j = 0; j < g.transport.traffic.size(); ++j)
        {
            const auto& v = g.transport.traffic[j];
            assert(v.driver.velocity >= 0 && std::isfinite(v.driver.velocity));
            moving |= (v.pos - beforeTraffic[j].pos).length() > .001f;
        }
        populated += moving;
        vehicles += int(g.transport.traffic.size());
        for (auto& v : g.transport.traffic)
            assert(v.distance >= 0 && v.distance <= g.population.corridorRoute(v.route).length() && std::isfinite(v.pos.X));
        V2 sidewalk = g.transport.nearestSidewalk(g.avatar.center);
        assert(g.city.streetHeight(sidewalk) == PavingHeight);
        assert((g.transport.walk(sidewalk, {}) - sidewalk).length() < .001f);
        for (const auto& d : g.scene.draws)
        {
            const int base = streetModel(d.Id);
            if (base < 1 || base > 20)
                continue;
            assert(d.Texture == (g.city.images.count(base) ? base : 0));
            int level = d.Id == base ? 0 : d.Id / 100 - 6;
            int full = base;
            if (treeVariant(d.Id))
            {
                level = d.Id % 3;
                full = d.Id-level;
                auto species = std::find(TreeMeshes.begin(), TreeMeshes.end(), full);
                assert(species != TreeMeshes.end());
                ++varieties[species - TreeMeshes.begin()];
            }
            fullTriangles += g.city.meshes.at(full).tris.size() / 3;
            drawnTriangles += g.city.meshes.at(d.Id).tris.size() / 3;
            ++levels[level];
        }
    }
    for (int count : wallParts)
        assert(count > 0);
    assert(evicted && populated == int(g.city.places.size()) && shopLights > 0);
    std::cout << "Traffic at " << populated << " spawns, " << vehicles << " drivers, "
              << std::count_if(g.city.signalAxis.begin(), g.city.signalAxis.end(), [](V2 d) { return d.dot(d) > 0; })
              << " signalized junctions\n";
    for (int count : varieties)
        assert(count > 0);
    assert(levels[0] && levels[1] && levels[2] && drawnTriangles < fullTriangles);
    std::cout << "Street scenery at 201 spawns: " << drawnTriangles << " of " << fullTriangles
              << " full-detail triangles, instances by level " << levels[0] << ", " << levels[1] << ", "
              << levels[2] << "\n";
    g.explore(g.city.home);
    validate();
    click("Phone");
    click("Transport");
    assert(!g.actions.menu.actions.empty() && g.actions.menu.actions.front().verb == Verb::Ride);
    click("Run a bus line");
    assert(g.avatar.planning);
    g.mapClick(g.scene.project(at(g.city.places[g.city.home].point * Units)), false);
    assert(g.player.firstStop == g.city.closest(g.city.places[g.city.home].point));
    for (int i = 0; i < int(g.city.places.size()); ++i)
    {
        g.player.preview =
            g.city.path(g.city.closest(g.city.places[g.city.home].point), g.city.closest(g.city.places[i].point));
        if (!g.player.preview.nodes.empty() && g.player.preview.length() >= 300 && g.player.preview.length() < 5000)
            break;
    }
    assert(!g.player.preview.nodes.empty());
    V2 end = g.city.nodes[g.player.preview.nodes.back()] * Units;
    g.mapClick(g.scene.project(at(end)), false);
    validate();
    assert(!g.player.preview.nodes.empty() && g.player.preview.length() >= 300);
    int launchCost = g.player.launchFee();
    int beforeLaunch = g.household.budget.funds;
    click("Launch   Tk " + to_string(launchCost));
    assert(g.transport.buses.size() == 1 && !g.avatar.planning);
    assert(g.household.budget.funds == beforeLaunch - launchCost);
    g.player.preview = g.city.path(g.transport.buses[0].route.nodes.back(), g.transport.buses[0].route.nodes.front());
    assert(!g.player.launch() && g.household.budget.funds == beforeLaunch - launchCost);
    g.player.preview = {};
    g.sim.speed = 0;
    float pausedDistance = g.transport.buses[0].distance;
    validate();
    assert(g.transport.buses[0].distance == pausedDistance);
    for (int i = 0; i < 100 && g.transport.buses[0].trips < 2; ++i)
        g.minute();
    assert(g.transport.buses[0].trips == 2);
    assert(g.transport.buses[0].riders == int(g.transport.buses[0].passengers.size()));
    int earnings = g.transport.buses[0].earnings;
    int fraction = g.transport.buses[0].milliTaka;
    assert(g.household.budget.funds == beforeLaunch - launchCost + earnings);
    assert(g.save());
    g.transport.buses.clear();
    assert(g.restore() && g.transport.buses.size() == 1 && g.transport.buses[0].earnings == earnings);
    assert(g.transport.buses[0].milliTaka == fraction);
    for (int day = 0; day < 7; ++day)
    {
        g.sim.clock = day * 1440;
        g.population.planDay();
        for (int m = 0; m < 1440; m += 30)
        {
            g.sim.clock = day * 1440 + m;
            g.population.updatePeople();
            assert(int(g.population.travellers.size()) == g.population.totals[Travel]);
            assert(std::is_sorted(g.population.travellers.begin(), g.population.travellers.end()));
            for (int id : g.population.travellers)
                assert(g.population.people[id].activity == Travel);
            assert(std::accumulate(g.population.totals, g.population.totals + 8, 0) == int(g.population.people.size()));
            const auto& all = g.population.fullTotals;
            assert(std::accumulate(all.begin(), all.end(), 0) == g.city.censusPopulation + g.city.fringePopulation);
        }
    }
    for (int i = 0; i < int(g.population.people.size()); i += 127)
    {
        g.avatar.tracked = i;
        validate();
    }
    g.avatar.tracked = -1;
    g.avatar.inside = true;
    for (int palette = 0; palette < 3; ++palette)
        for (int flags = 0; flags < 32; ++flags)
        {
            g.household.palette = palette;
            g.household.upgrades = flags & 27;
            validate();
        }
    for (int k = Cook; k <= Tea; ++k)
    {
        g.household.family[0].queue = {g.household.make(Task(k), 0)};
        validate();
        if (k == Trip)
        {
            for (int i = 0; i < 6; ++i)
                g.minute();
            validate();
            g.answer(true);
        }
    }
    // The following fixtures rewind the clock. Do not carry future trips
    // or their completion dates into the earlier save.
    auto resetJourneys = [&]()
    {
        g.transport.cycles.clear();
        for (auto& p : g.population.people)
        {
            p.journey = {};
            p.commute = {};
        }
    };
    resetJourneys();
    // Play a counter transaction through the actual street prompt, HUD and save.
    g.explore(g.city.home);
    g.transport.buses.clear();
    g.household.family[0] = g.household.family[1] = {};
    g.household.autonomy = false;
    g.sim.speed = 0;
    g.household.selected = 0;
    g.sim.clock = 480;
    g.population.planDay();
    g.population.updatePeople();
    g.household.budget.funds = 500;
    g.household.budget.statements = {};
    auto moveInside = [&](float horizontal, float vertical)
    {
        input.Dt = .1f;
        input.Horizontal = horizontal;
        input.Vertical = vertical;
        for (int i = 0; i < 26; ++i)
            validate();
        input.Vertical = input.Horizontal = 0;
        input.Dt = 1.f / 60;
        validate();
    };
    auto enter = [&]()
    {
        string name = g.actions.prompt.title;
        V2 street = g.avatar.center;
        key(6);
        assert(g.avatar.room && g.actions.venue().name == name && g.menus.panel == Panel::None);
        assert(g.actions.prompt.kind == Target::None && !g.avatar.onFoot());
        moveInside(1, 0);
        assert(g.avatar.room.pos.X > 1 && g.avatar.room.pos.X < 2.11f); // shelf collision
        g.avatar.room.pos.X = 0;
        moveInside(0, 1);
        assert(g.actions.prompt.kind == Target::Store && g.avatar.room.pos.Y >= -.94f);
        assert((g.avatar.center - street).length() == 0);
    };
    auto counter = [&](int model, int sign)
    {
        if (g.avatar.room)
            g.actions.exitBuilding();
        auto it = std::find_if(g.city.sites.begin(), g.city.sites.end(), [&](auto& site) { return site.model == model; });
        assert(it != g.city.sites.end());
        auto& mesh = g.city.meshes.at(model);
        auto& store = g.city.stores[model][sign];
        g.avatar.yaw = it->yaw;
        V2 f = forward(it->yaw);
        g.avatar.center = it->point - f * (it->d * .5f + .29f) +
                   f.side() * ((store.offset - mesh.pivot.X) * it->w / mesh.size.X);
        validate();
        assert(g.actions.prompt.title == store.name);
    };
    counter(1, 1);
    assert(g.actions.prompt.title == "CHA GHOR");
    g.avatar.center = g.avatar.center + forward(g.avatar.yaw) * (.29f - .071f);
    validate();
    assert(g.actions.prompt.title == "CHA GHOR");
    enter();
    key(6);
    assert(g.menus.panel == Panel::Interact && g.actions.menu.actions.front().verb == Verb::Eat);
    int tea = g.actions.menu.actions.front().index;
    assert(g.city.catalog[tea].id == "milk-tea");
    click("Pack", "Milk tea");
    assert(g.household.bag == vector<int>{tea} && g.household.budget.funds == 480 && g.menus.panel == Panel::None);
    click("E");
    click("Drink   2 min", "Milk tea");
    assert(g.sim.clock == 482 && g.household.budget.funds == 460 && g.household.family[0].food > 70);
    assert(g.household.budget.statements[0].amounts[size_t(Account::Food)] == -40);
    key(16);
    assert(g.menus.panel == Panel::Budget);
    assert(std::any_of(g.menus.labels.begin(), g.menus.labels.end(),
                       [](const auto& label) { return label.caption == "Net change"; }));
    key(16);
    assert(g.menus.panel == Panel::None);
    assert(g.household.add(0, g.household.make(Tea, tea)));
    g.household.budget.funds = 40;
    key(6);
    click("Pack", "Milk tea");
    assert(g.household.budget.funds == 40 && g.household.bag.size() == 1 &&
           g.actions.menu.feedback == "Not enough unreserved money");
    key(7);
    g.household.cancel(0, 0);
    assert(g.shops.remainingStock(g.actions.prompt, tea) == 3);
    auto shop = g.actions.prompt;
    V2 door = g.avatar.center;
    assert(g.save());
    g.shops.sold.clear();
    g.actions.exitBuilding();
    assert(g.restore() && g.avatar.room && g.avatar.room.site == shop.id && g.avatar.room.sign == 1);
    assert(g.shops.remainingStock(shop, tea) == 3);
    moveInside(0, -1);
    assert(g.actions.prompt.kind == Target::Exit);
    click("E");
    assert(!g.avatar.room && (g.avatar.center - door).length() == 0);
    g.household.budget.funds = 500;
    counter(8, 0);
    enter();
    key(6);
    click("Deposit   Tk 100");
    assert(g.household.budget.savings == 100 && g.household.budget.funds == 400);
    key(6);
    click("Withdraw Tk 500");
    assert(g.household.budget.savings == 100 && g.household.budget.funds == 400);
    key(7);
    click("Exit to street");
    g.actions.prompt = {};
    g.actions.offer(Target::Resident, 0, g.avatar.center);
    key(6);
    click("Introduce yourself");
    assert(g.player.met.at({0, 0}).last == 0 && g.household.family[0].social > 63);
    assert(g.menus.panel == Panel::Interact && g.actions.menu.actions.front().verb == Verb::Well);
    click("Ask about the nearest landmark");
    assert(g.actions.menu.feedback.find(" m ") != string::npos);
    key(7);
    assert(g.save());
    {
        Game next;
        next.start(argv[1], argv[2]);
        assert(!next.household.solo() && next.menus.setup.step == CharacterSetup::Off);
        assert(next.household.budget.savings == 100 && next.household.bag == vector<int>{tea});
        assert(next.player.met.at({0, 0}).last == 0 && next.sim.clock == g.sim.clock);
        assert(next.shops.remainingStock(shop, tea) == g.shops.remainingStock(shop, tea));
    }
    g.household.bag.clear();
    g.player.met.clear();
    g.household.budget.savings = 0;
    assert(g.restore() && g.household.budget.savings == 100 && g.household.bag == vector<int>{tea} &&
           g.player.met.at({0, 0}).last == 0);
    key(9);
    click("People & shops");
    click(g.population.people[0].name + "   /   Acquaintance");
    assert(g.menus.focus == 0 && g.menus.panel == Panel::Profile);
    click("People & shops");
    click(g.city.keeper(shop.id, shop.sign) + "   /   CHA GHOR   /   1/3 days");
    assert(g.menus.waypointName == "CHA GHOR" && g.menus.panel == Panel::None);
    key(15);
    key(14);
    click("Drink   Milk tea");
    assert(g.household.bag.empty() && g.household.budget.funds == 400 && g.household.family[1].food > 70);
    key(7);
    counter(8, 0);
    enter();
    key(6);
    click("Withdraw Tk 100");
    assert(g.household.budget.funds == 500 && g.household.budget.savings == 0);
    assert(g.household.budget.statements[0].net() == -40);
    counter(5, 0);
    enter();
    g.household.bag.assign(Household::Capacity, tea);
    key(6);
    click("Pack", "Milk tea");
    assert(g.household.budget.funds == 500 && g.household.bag.size() == Household::Capacity &&
           g.actions.menu.feedback.starts_with("Bag full"));
    key(7);
    g.household.bag.clear();
    g.household.budget.funds = 5000;
    counter(4, 0);
    enter();
    key(6);
    int colour = g.actions.menu.actions.at(0).index;
    assert(g.city.catalog[colour].category == "apparel");
    g.actions.choose(0);
    key(15);
    assert(g.actions.menu.actions.at(0).verb == Verb::Wear);
    g.actions.choose(0);
    assert(g.household.outfit[1] == colour && g.household.bag.empty());
    key(7);
    counter(3, 0);
    enter();
    key(6);
    g.actions.choose(0);
    key(15);
    assert(g.actions.menu.actions.at(0).verb == Verb::Gift);
    g.household.bond = 50;
    g.actions.choose(0);
    assert(g.household.bond == 62 && g.household.bag.empty());
    key(7);
    counter(14, 0);
    enter();
    key(6);
    int beforePay = g.household.budget.funds;
    click("Help pack orders   +Tk 53   60 min");
    assert(g.household.budget.funds == beforePay + 53 && g.sim.clock == 542);
    assert(g.household.budget.statements[0].amounts[size_t(Account::Work)] == 53);
    assert(g.save());
    g.household.outfit[1] = -1;
    assert(g.restore() && g.household.outfit[1] == colour);
    g.household.budget.funds = 400;
    counter(5, 0);
    enter();
    assert(g.shops.remainingStock(g.actions.prompt, tea) == 5);
    for (int j = 0; j < 5; ++j)
    {
        key(6);
        click("Pack", "Milk tea");
    }
    assert(g.shops.remainingStock(g.actions.prompt, tea) == 0 && g.shops.remainingStock(shop, tea) == 3);
    key(6);
    g.actions.choose(1);
    assert(g.household.budget.funds == 300 && g.household.bag.size() == 5 &&
           g.actions.menu.feedback.starts_with("Sold out"));
    key(7);
    g.household.budget.funds = Economy::DailyBills + 400;
    g.sim.clock = 1439;
    g.minute();
    validate();
    assert(g.household.budget.funds == 400 && !g.household.budget.overdue);
    assert(g.shops.sold.empty() && g.avatar.room && g.actions.prompt.kind == Target::None);
    click("Exit to street");
    assert(!g.avatar.room);
    resetJourneys();
    g.sim.clock = 0;
    counter(1, 1);
    key(6);
    assert(g.actions.menu.actions.empty() && g.actions.menu.detail.starts_with("Closed"));
    key(7);
    g.avatar.zoom = 10;
    validate();
    key(6);
    assert(g.menus.panel == Panel::None && g.actions.prompt.kind == Target::None);
    g.explore(g.city.home);
    g.actions.prompt = {};
    auto parked = std::find_if(g.city.sites.begin(), g.city.sites.end(), [](auto& s) { return s.model == 21; });
    assert(parked != g.city.sites.end());
    g.avatar.center = parked->point + forward(parked->yaw).side() * .32f;
    g.avatar.yaw = (parked->point - g.avatar.center).yaw();
    g.actions.offer(Target::Rickshaw, int(parked - g.city.sites.begin()), g.avatar.center);
    key(6);
    auto ride = g.actions.menu.actions.at(0);
    assert(ride.verb == Verb::Ride && ride.price > 0);
    g.actions.choose(0);
    assert(g.avatar.dest == ride.index && g.sim.clock == ride.minutes && g.household.budget.funds == 400 - ride.price);
    assert(g.avatar.transfer.phase == Transfer::EnterRickshaw);
    bool seated = false, stepping = false;
    for (int i = 0; i < 180 && g.avatar.transfer; ++i)
    {
        validate();
        if (g.avatar.transfer)
        {
            auto& motion = g.scene.animations.at({Role::Player, g.household.selected});
            seated |= motion.clip == Clip::Sit;
            stepping |= motion.step > .6f && motion.reach > .5f;
        }
    }
    assert(seated && stepping && !g.avatar.transfer && (g.avatar.center - g.city.places[ride.index].spawn).length() < .01f);
    auto route = g.city.path(g.city.closest(g.city.places[g.city.home].point),
                             g.city.closest(g.city.places[g.avatar.dest].point));
    assert(!route.nodes.empty());
    g.transport.buses.push_back({route});
    V2 dir;
    auto busStop = g.city.busPosition(g.transport.buses[0], dir);
    g.avatar.center = busStop + dir.side() * .46f;
    g.avatar.yaw = (busStop - g.avatar.center).yaw();
    validate();
    assert(g.actions.prompt.kind == Target::Bus);
    key(6);
    assert(g.actions.menu.actions.at(0).price == Economy::busFare(route.length()));
    g.actions.choose(0);
    assert(g.avatar.riding == 0 && g.avatar.bus == 0);
    assert(g.avatar.transfer.phase == Transfer::EnterBus);
    for (int i = 0; i < 90 && g.avatar.transfer; ++i)
        validate();
    assert(!g.avatar.transfer && g.transport.buses[0].distance == 0);
    g.transport.arrive(g.transport.buses[0]);
    validate();
    assert(g.avatar.bus == -1 && g.avatar.riding == -1 && g.avatar.transfer.phase == Transfer::ExitBus);
    for (int i = 0; i < 90 && g.avatar.transfer; ++i)
        validate();
    assert(!g.avatar.transfer);
    // Walk into every building model and both signs on a shared frontage.
    g.transport.buses.clear();
    g.sim.clock = 480;
    for (int model = 1; model <= 16; ++model)
        for (int sign = 0; sign < int(g.city.stores[model].size()); ++sign)
        {
            counter(model, sign);
            enter();
            auto instances = [&](int mesh, int texture)
            {
                return std::count_if(g.scene.draws.begin(), g.scene.draws.end(), [&](const Draw& draw)
                                     { return draw.Id == mesh && draw.Texture == texture; });
            };
            assert(instances(RoomLayout::Planter, RoomLayout::Planter) == 4);
            assert(instances(RoomLayout::Foliage, RoomLayout::Foliage) == 4);
            assert(instances(RoomLayout::Succulent, RoomLayout::Succulent) >= 1);
            auto& venue = g.actions.venue();
            if (venue.kind == "tea" || venue.kind == "hotel")
            {
                assert(instances(RoomLayout::Jug, RoomLayout::Jug) == 1);
                assert(instances(RoomLayout::Chair, 0) == 4);
                assert(instances(RoomLayout::TeaTable, 0) == 2);
                assert(instances(RoomLayout::Teapot, 0) == 1);
                assert(instances(RoomLayout::Cup, 0) + instances(Food::Borhani, 0) == (venue.stock.empty() ? 4 : 5));
                for (int k : venue.stock)
                {
                    const auto& item = g.city.catalog[k];
                    const int dish = Food::model(item.id);
                    assert(dish && g.city.meshes.count(dish));
                    if (item.category == "meal" || item.category == "snack")
                        assert(instances(dish, 0) >= 1);
                }
                for (const Draw& draw : g.scene.draws)
                    if (draw.Id == RoomLayout::Chair)
                        assert((draw.Origin.Z - RoomLayout::islandZ) * draw.Z.Z > 0);
            }
            if (venue.kind == "home" || venue.kind == "transit" || venue.kind == "salon" || venue.kind == "bank")
            {
                int seat = venue.kind == "home" ? RoomLayout::Sofa
                         : venue.kind == "transit" ? RoomLayout::Bench : RoomLayout::Settee;
                assert(instances(seat, 0) == 2);
            }
            if (venue.kind == "market")
            {
                assert(instances(RoomLayout::Crate, RoomLayout::Crate) == 2);
                for (int fruit : {RoomLayout::Apple, RoomLayout::Lemon, RoomLayout::Lime})
                    assert(instances(fruit, fruit) > 0);
            }
            key(6);
            assert(g.menus.panel == Panel::Interact && g.actions.menu.target.title == g.actions.venue().name);
            assert(!g.actions.menu.actions.empty() || g.actions.venue().kind == "transit");
            key(7);
            click("Exit to street");
        }
    // Table service uses the same stock as the main counter. On movement
    // the player stands in the aisle instead of walking through a chair.
    counter(5, 0);
    click("E");
    moveInside(1, 0);
    assert(g.actions.prompt.kind == Target::Table);
    auto table = g.actions.prompt;
    click("E");
    click("Drink   2 min", "Milk tea");
    assert(g.avatar.room.table == 1 && g.shops.remainingStock(table, tea) == 4);
    assert(g.save());
    g.actions.exitBuilding();
    assert(g.restore() && g.avatar.room.table == 1 && g.shops.remainingStock(table, tea) == 4);
    moveInside(-1, 0);
    assert(g.avatar.room.table == 0);
    counter(7, 0);
    key(6);
    moveInside(-1, 0);
    assert(g.actions.prompt.kind == Target::Store && g.actions.prompt.title == "Browse goods");
    key(6);
    assert(g.actions.menu.actions.front().verb == Verb::Eat);
    key(7);
    click("Exit to street");
    counter(19, 0);
    key(6);
    assert(!g.avatar.room && g.menus.panel == Panel::Interact && !g.actions.menu.actions.empty());
    key(7);
    freshHousehold();
    g.household.budget.savings = 100;
    g.household.autonomy = false;
    g.toggleHome();
    validate();
    click("Activities");
    click("Food delivery");
    click("Milk tea   /   Tk 35");
    assert(g.household.budget.available() == 964 && !g.household.budget.statements[0].net());
    int nonFood = 0;
    while (g.city.catalog.at(nonFood).edible())
        ++nonFood;
    assert(!g.household.add(0, g.household.make(Tea, nonFood)));
    g.sim.clock = 1439;
    g.household.budget.funds = Economy::DailyBills - 225 + 35;
    g.minute();
    assert(!g.household.budget.available() && g.household.budget.funds == 35 && g.household.budget.savings == 100 &&
           g.household.budget.overdue == 225);
    assert(g.household.budget.statements[1].net() == 225 - Economy::DailyBills && !g.household.budget.statements[0].net());
    assert(g.save());
    g.household.cancel(0, 0);
    assert(g.household.budget.overdue == 190 && !g.household.budget.funds && g.household.budget.statements[0].net() == -35);
    assert(g.restore() && g.household.budget.overdue == 225 &&
           g.household.budget.statements[1].net() == 225 - Economy::DailyBills);
    for (int i = 0; i < 14; ++i)
        g.minute();
    assert(!g.household.budget.funds && g.household.budget.overdue == 225 && !g.household.family[0].current());
    assert(g.household.add(0, g.household.make(Work)));
    for (int i = 0; i < 150; ++i)
        g.minute();
    assert(!g.household.budget.overdue && g.household.budget.funds == 75 && g.household.budget.savings == 100);
    assert(g.household.budget.statements[0].net() == 40 &&
           g.household.budget.statements[0].amounts[size_t(Account::Bills)] == -225);
    assert(Economy::payoutMilliTaka(0, 0) == 0);
    assert(Economy::payoutMilliTaka(10, 1000) == 1738);
    assert(std::abs(Economy::payoutMilliTaka(10, 1000) * 10 - Economy::payoutMilliTaka(100, 10000)) <= 5);
    g.household.family[0].craft = 100000;
    assert(g.household.family[0].pay() == 361);
    assert(Economy::DailyBills == 908 && Economy::commission(1) == 300);
    assert(Economy::busFare(400) == 10 && Economy::busFare(10000) == 27);
    // Recovery after missing the old 09:00 work window, then two full weeks.
    g.sim.clock = 601;
    g.household.budget.funds = 0;
    g.household.autonomy = true;
    g.household.family[0] = g.household.family[1] = {};
    g.household.budget.statements = {};
    for (int i = 0; i < 14; ++i)
        g.minute();
    assert(g.household.family[0].current() && g.household.family[0].current()->kind == Work);
    assert(!g.household.family[1].current() || g.household.family[1].current()->kind != Work);
    int opening = 0;
    for (int i = 0; i < 14 * 1440; ++i)
    {
        g.minute();
        assert(g.household.budget.available() >= 0 && !g.household.budget.overdue);
        if (g.sim.clock == 8 * 1440)
            opening = g.household.budget.funds;
    }
    int change = 0;
    for (const auto& day : g.household.budget.statements)
        change += day.net();
    assert(g.household.budget.funds == opening + change && g.household.budget.funds > 0 &&
           g.household.budget.funds < 3 * Economy::DailyBills);
    freshHousehold();
    g.explore(g.city.home);
    key(17);
    click("Transport");
    const auto booking = g.actions.menu.actions.at(0);
    int departure = g.sim.clock;
    click(booking.label + "   /   " + to_string(booking.minutes) + " min   /   Tk " + to_string(booking.price));
    assert(g.menus.panel == Panel::None && g.avatar.dest == booking.index && g.sim.clock == departure + booking.minutes);
    assert(g.household.budget.funds == 999 - booking.price &&
           g.household.budget.statements.front().amounts[size_t(Account::Travel)] == -booking.price);
    validateContinuity(g);
    validateJourneySave(argv[2]);
    std::ofstream(argv[2]) << "DhakaNative10 0 999999";
    assert(!g.restore());
    std::cout
        << "Passed city, input, phone, animation, route, household, economy, weekly schedules, interactions and save checks\n";
}
