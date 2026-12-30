#include "Life.h"
#include "Pavement.h"

namespace Dhaka
{
namespace
{
// All coordinates are in the active scene's units. Sweep the full segment
// even when a turn moves the lens past a thin wall in a single frame.
struct Boom
{
    V3 anchor, ray;
    float padding;
    float fraction = 1;

    void box(V2 p, V2 f, V3 size, float base = 0)
    {
        V2 d = anchor.flat() - p;
        float near = 0, far = fraction;
        auto slab = [&](float start, float delta, float radius)
        {
            radius += padding;
            if (std::abs(delta) < .000001f)
                return std::abs(start) < radius;
            float a = (-radius - start) / delta, b = (radius - start) / delta;
            near = std::max(near, std::min(a, b));
            far = std::min(far, std::max(a, b));
            return near < far;
        };
        if (slab(d.dot(f), ray.flat().dot(f), size.Z * .5f) &&
            slab(d.dot(f.side()), ray.flat().dot(f.side()), size.X * .5f) &&
            slab(anchor.Y - base - size.Y * .5f, ray.Y, size.Y * .5f) && near > 0)
            fraction = near;
    }

    void overhead(const City& city, const Block& tile)
    {
        if (anchor.Y + ray.Y < 1.79f)
            return;
        for (const auto& part : tile.spans)
        {
            if (part.model == RailCrossing)
                continue;
            const auto& mesh = city.meshes.at(part.model);
            box(part.origin.flat(), forward(part.yaw), {mesh.size.X, mesh.size.Y, part.length},
                part.origin.Y + mesh.pivot.Y);
        }
    }

    void block(V3 corner, V3 size)
    {
        box((corner + size * .5f).flat(), {0, -1}, size, corner.Y);
    }

    // The apartment and shop are each a single mesh at the origin. Use
    // conservative bounds of individual faces, leaving the doorway open.
    void room(const Mesh& mesh)
    {
        float floor = std::min(anchor.Y, anchor.Y + ray.Y) - padding;
        float ceiling = std::max(anchor.Y, anchor.Y + ray.Y) + padding;
        for (size_t i = 0; i < mesh.tris.size(); i += 3)
        {
            V3 a = mesh.verts[mesh.tris[i]], b = mesh.verts[mesh.tris[i + 1]], c = mesh.verts[mesh.tris[i + 2]];
            if (std::max({a.Y, b.Y, c.Y}) < floor || std::min({a.Y, b.Y, c.Y}) > ceiling)
                continue;
            V3 lo{std::min({a.X, b.X, c.X}), std::min({a.Y, b.Y, c.Y}), std::min({a.Z, b.Z, c.Z})};
            V3 hi{std::max({a.X, b.X, c.X}), std::max({a.Y, b.Y, c.Y}), std::max({a.Z, b.Z, c.Z})};
            block(lo, hi - lo);
        }
    }

    V3 resolve(float& arm, float dt) const
    {
        float length = std::sqrt(ray.dot(ray));
        arm = std::min(fraction * length, arm + (length - arm) * (1 - std::exp(-7 * dt)));
        return anchor + ray * (arm / length);
    }
};
}

// The standard driving camera already fits below the piers. When
// zooming out, stop the lens just below any span crossing its sightline.
void Scene::clearOverhead(V3 anchor)
{
    Boom boom{anchor, camera.Position - anchor, .06f};
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
        {
            auto it = city.blocks.find({int(std::floor(anchor.X / 16)) + x, int(std::floor(-anchor.Z / 16)) + y});
            if (it == city.blocks.end()) continue;
            boom.overhead(city, it->second);
        }
    camera.Position = anchor + boom.ray * boom.fraction;
}

void Scene::interiorCamera(int shell, V3 feet, float yaw, float zoom)
{
    // Match a street shoulder at walking scale. Ease the horizontal shift
    // separately from distance so a shoulder swap does not zoom out.
    auto& side = avatar.indoorSide;
    side += (avatar.shoulder - side) * (1 - std::exp(-12 * frameDt));
    float pitch = 8;
    float distance = std::clamp(zoom, 1.1f, 3.6f);
    float offset = std::min(avatar.room ? .42f : .26f, .27f * screen.X / std::max(1.f, screen.Y)) * distance * side;
    if (avatar.inside)
    {
        float stair = std::clamp(std::min(feet.Z - 6, 14 - feet.Z), 0.f, 1.f);
        if (feet.X < 1.2f)
            pitch += 24 * stair * std::max(0.f, -forward(yaw).Y);
        // Centre the lens as it passes between the two jambs.
        float gap = std::clamp(std::abs(feet.Z - 4) - distance, 0.f, 1.f);
        offset *= .21f + .79f * gap;
    }
    V3 anchor = feet + V3{0, 1.48f, 0};
    view(anchor, yaw, pitch, distance * .41421356f, false);
    Boom boom{anchor, camera.Position + at(right * offset) - anchor, .075f};
    boom.room(city.meshes.at(shell));
    for (const auto& d : draws)
    {
        // drawHall emits the door, jambs, moving lift, landings and gate
        // as unit boxes with an origin at the minimum corner.
        if (d.Id >= 991 && d.Id <= 995 && d.Z.Y == 0)
            boom.block(d.Origin, {d.X.X, d.Y.Y, d.Z.Z});
        if (d.character && d.actorKey.first == Role::Customer)
            boom.box(d.Origin.flat(), {0, -1}, {.52f, 1.48f, .52f}, d.Origin.Y);
    }
    camera.Position = boom.resolve(avatar.indoorArm, frameDt);
    if (avatar.indoorArm < .55f)
    {
        ActorKey playerKey{avatar.inside ? Role::Family : Role::Player, household.selected};
        // Consume retires skeletal components by animation key. Omitting
        // only the draw would leave the last pose parked in the doorway.
        animations.erase(playerKey);
        std::erase_if(draws, [&](const Draw& d)
        {
            return d.actorKey == playerKey && (d.character || d.Id == 28 || d.Id == 29);
        });
    }
}

void Scene::followCamera()
{
    float close = std::clamp((1.1f - avatar.zoom) / .54f, 0.f, 1.f);
    avatar.shoulderOffset += (avatar.shoulder * close - avatar.shoulderOffset) * (1 - std::exp(-12 * frameDt));
    auto& tight = avatar.shoulderTight;
    tight += (std::abs(avatar.shoulder) * close - tight) * (1 - std::exp(-12 * frameDt));
    V3 anchor = at(avatar.center, city.streetHeight(avatar.center) + .29f + .023f * tight);
    // Keep a constant angle off the player's head when the boom retracts.
    // A fixed lateral displacement at the default zoom hid the cup during
    // a crowded handoff. Bound the shift on narrow displays.
    float aspect = screen.X / std::max(1.f, screen.Y);
    float side = std::min(.36f, .235f * aspect) * avatar.shoulderOffset;
    float span = avatar.zoom * (1 - .53f * tight);
    // Move beside the player at a busy counter. Keep the boom short so
    // walkers can pass behind it, then aim back towards the exchange.
    float focus = counterView * tight * std::clamp((aspect - 1) * 3, 0.f, 1.f);
    side += 1.04f * focus * avatar.shoulderOffset;
    span += (.18f * .41421356f - span) * focus;
    float pitch = 10 + avatar.zoom * 7 - tight * 4;
    view(anchor, avatar.yaw, pitch, span, false);
    V3 ray = camera.Position - anchor;
    float length = std::sqrt(ray.dot(ray));
    ray = (ray + at(right * (length * side))) * (1 / std::sqrt(1 + side * side));
    if (focus > 0)
        view(anchor, avatar.yaw - 20 * focus * avatar.shoulderOffset, pitch, span, false);
    Boom boom{anchor, ray, .035f, streetClearance(anchor, ray)};
    // A narrow post can catch just the shoulder ray. Sweep alternatives
    // before retracting into the player. Restore the shoulder gradually.
    if (boom.fraction * length < .20f && std::abs(side) > .01f && focus == 0)
    {
        const float original = avatar.shoulderOffset;
        for (float offset : {0.f, -side})
        {
            V3 alternate = (camera.Position - anchor + at(right * (length * offset))) *
                           (1 / std::sqrt(1 + offset * offset));
            float clearance = streetClearance(anchor, alternate);
            if (clearance > boom.fraction)
            {
                boom.ray = alternate;
                boom.fraction = clearance;
                avatar.shoulderOffset = original * (offset / side);
                if (clearance * length >= .20f)
                    break;
            }
        }
    }
    camera.Position = boom.resolve(avatar.armLength, frameDt);
}

float Scene::streetClearance(V3 anchor, V3 ray) const
{
    Boom boom{anchor, ray, .035f};
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
        {
            auto it = city.blocks.find(
                {int(std::floor(avatar.center.X / 16)) + x, int(std::floor(avatar.center.Y / 16)) + y});
            if (it == city.blocks.end())
                continue;
            boom.overhead(city, it->second);
            for (int j : it->second.sites)
            {
                auto& s = city.sites[j];
                streetFootprints(city, s, [&](V2 p, V2 axis, float w, float d)
                {
                    boom.box(p, axis, {2 * w, s.h, 2 * d}, streetAddition(s.model) ? PavingHeight : 0);
                    // Only the lens can rise into the projecting transformer.
                    if (s.model == 22 && city.transformers.count(j) && (p - s.point).dot(axis) > 0)
                    {
                        const auto& rack = city.meshes.at(Transformer);
                        boom.box(p + axis * (.18f * rack.pivot.Z), axis, rack.size * .18f,
                                 PavingHeight + .18f * rack.pivot.Y);
                    }
                });
                // Mast trees have a narrow skirt of leaves almost down to
                // eye level. Keep its lower tiers out of the lens while
                // retaining the original trunk footprint for pedestrians.
                if (s.model == 17 && !city.treeKind.empty() && city.treeKind[j] == Debdaru)
                    boom.box(s.point, forward(s.yaw), {.35f * s.w, .87f * s.h, .35f * s.d}, .13f * s.h);
                // A shoulder turn can put the lens under the projecting
                // cloth before the boom ever reaches the shop wall.
                if (household.solo() && s.model <= 16 && (s.point - avatar.center).length() < s.w + s.d + 6)
                {
                    auto guide = city.localStops.find(j);
                    if (guide == city.localStops.end())
                        continue;
                    V2 f = forward(s.yaw);
                    for (const auto& stop : guide->second)
                    {
                        V2 door = city.guideDoor(stop).point;
                        boom.box(door, f, {stop.width, .16f, .38f}, stop.rail - .062f);
                        if (actions.game.shops.localPick(stop, sim).busy)
                            for (float edge : {-.41f, .41f})
                                boom.box(door - f * .16f + f.side() * (edge * stop.width), f,
                                         {.057f, stop.lanternHeight(), .057f}, stop.rail - stop.lanternHeight());
                    }
                }
            }
            for (auto& post : it->second.signals)
                boom.box(post.point, post.approach, {.1f, .95f, .1f});
        }
    for (int i = 0; i < int(city.places.size()); ++i)
        if (auto it = city.meshes.find(200 + i); it != city.meshes.end())
        {
            V3 size = it->second.size;
            float k = std::min({.195f, 8 / size.X, 7 / size.Z});
            boom.box(city.places[i].point * Units, forward(0), {size.X * k, size.Y * .195f, size.Z * k});
        }
    for (auto& car : transport.traffic)
        boom.box(car.pos, car.dir, city.meshes.at(car.model).size * car.scale(), .04f);
    for (auto& service : transport.buses)
    {
        V2 f;
        auto p = city.busPosition(service, f);
        boom.box(p, f, {.606f, .637f, 1.688f}, .045f);
    }
    const auto& parked = player.sedan;
    if (parked.model)
        boom.box(parked.pos, parked.dir, city.meshes.at(parked.model).size * parked.scale(), .04f);
    return boom.fraction;
}

// Use this frame's actual pedestrians after pavement avoidance and pairing.
// Keep the culling view independent of a passer-by crossing behind the player.
void Scene::clearCrowd()
{
    if (avatar.shoulderTight < .01f)
        return;
    V3 anchor = at(avatar.center, city.streetHeight(avatar.center) + .29f + .023f * avatar.shoulderTight);
    Boom boom{anchor, camera.Position - anchor, .03f};
    for (const auto& d : draws)
    {
        if (!d.character || d.actorKey.first == Role::Player)
            continue;
        float scale = d.Y.Y;
        boom.box(d.Origin.flat(), {0, -1}, V3{.49f, 1.8f, .49f} * scale, d.Origin.Y);
        if (auto it = animations.find(d.actorKey); it != animations.end() && it->second.carry == Carry::Umbrella)
            boom.box(d.Origin.flat(), {0, -1}, {.26f, .10f, .26f}, d.Origin.Y + .36f);
    }
    if (boom.fraction < 1)
    {
        avatar.armLength *= boom.fraction;
        camera.Position = anchor + boom.ray * boom.fraction;
    }
}
}
