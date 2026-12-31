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

    // Allow a little extra room at a grazing angle. A ray just clear of
    // a corner should give nearly the same framing as a direct hit.
    float margin = 0;
    void box(V2 p, V2 f, V3 size, float base = 0)
    {
        V2 d = anchor.flat() - p;
        V3 start{d.dot(f.side()), anchor.Y - base - size.Y * .5f, d.dot(f)};
        V3 delta{ray.flat().dot(f.side()), ray.Y, ray.flat().dot(f)};
        V3 half = size * .5f + V3{padding, padding, padding};
        auto entry = [&](float extra)
        {
            float near = 0, far = 1;
            auto slab = [&](float origin, float step, float radius)
            {
                if (std::abs(step) < .000001f)
                    return std::abs(origin) < radius;
                float a = (-radius - origin) / step, b = (radius - origin) / step;
                near = std::max(near, std::min(a, b));
                far = std::min(far, std::max(a, b));
                return near < far;
            };
            return slab(start.X, delta.X, half.X + extra) &&
                   slab(start.Y, delta.Y, half.Y + .35f * extra) &&
                   slab(start.Z, delta.Z, half.Z + extra) ? near : 1.f;
        };
        float hit = entry(0);
        // Never obstruct a ray leaving a box that already contains the pivot.
        if (hit == 0) return;
        if (hit == 1 && margin > 0)
        {
            float outer = entry(margin);
            if (outer >= fraction) return;
            float lo = 0, hi = margin;
            for (int i = 0; i < 6; ++i)
            {
                float mid = (lo + hi) * .5f;
                float t = entry(mid);
                if (t == 1) lo = mid;
                else { hi = mid; outer = t; }
            }
            if (outer == 0) return;
            float u = hi / margin;
            // Taper the extra margin to zero at the pivot. A walker
            // skimming a trunk must not lose the player on a near miss.
            float reach = std::min(1.f, outer * std::sqrt(ray.dot(ray)) / (2 * margin));
            hit = 1 - (1 - outer) * (1 - u * u * (3 - 2 * u)) * reach * reach;
        }
        fraction = std::min(fraction, hit);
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
        float limit = fraction * length;
        arm = std::min(limit, arm + (limit - arm) * (1 - std::exp(-7 * dt)));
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
    boom.margin = .22f;
    boom.room(city.meshes.at(shell));
    for (const auto& d : draws)
    {
        // drawHall emits the door, jambs, moving lift, landings and gate
        // as unit boxes with an origin at the minimum corner.
        if (d.Id >= 991 && d.Id <= 995 && d.Z.Y == 0)
            boom.block(d.Origin, {d.X.X, d.Y.Y, d.Z.Z});
        if (d.character && (d.actorKey.first == Role::Customer || d.actorKey.first == Role::Remote))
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

// Orbit through the short arc between a shoulder, the boarding animation
// and the chase view. Interpolate in camera space so opposite views never
// take a straight line through the vehicle. Follow the moving pivot.
void Scene::travelCamera(V3 pivot)
{
    using Blend = TravelBlend;
    auto mode = avatar.transfer ? Blend::Boarding : avatar.onFoot() ? Blend::Walking :
                avatar.inVehicle() || avatar.ride || avatar.riding >= 0 ? Blend::Riding : Blend::Off;
    if (mode == Blend::Off || camera.Ortho || avatar.previewing || avatar.tracked >= 0)
    {
        travelBlend = {};
        return;
    }
    V2 facing = camera.Forward.flat().unit();
    V3 delta = camera.Position - pivot;
    Blend::Pose pose{pivot, {delta.flat().dot(right), delta.Y, delta.flat().dot(facing)},
                     facing.yaw(), -std::asin(camera.Forward.Y) / Rad};
    constexpr float duration = .95f;
    if (mode != travelBlend.mode)
    {
        travelBlend.start = travelBlend.previous;
        travelBlend.start.pivot = travelBlend.start.pivot - pivot;
        // Cut on teleport (e.g. an instant rickshaw trip), never fly across town.
        travelBlend.elapsed = travelBlend.mode == Blend::Off || travelBlend.start.pivot.flat().length() > 2 ? duration : 0;
        travelBlend.mode = mode;
    }
    if (travelBlend.elapsed < duration)
    {
        // Keep the radius short during the turn. Pull in first on exit
        // and pull back last on entry to avoid a fast, wide sideways pan.
        auto ease = [](float t)
        {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3 - 2 * t);
        };
        const auto& start = travelBlend.start;
        bool pullBack = mode == Blend::Riding || (mode == Blend::Boarding && start.offset.dot(start.offset) < 1);
        auto turn = [&](float t) { return ease((t - (pullBack ? 0 : .27f)) / .68f); };
        float before = turn(travelBlend.elapsed);
        travelBlend.elapsed += frameDt;
        float pan = turn(travelBlend.elapsed);
        float dolly = ease((travelBlend.elapsed - (pullBack ? .37f : 0.f)) / .58f);
        float shift = ease(travelBlend.elapsed / duration);
        pose.pivot = pivot + start.pivot * (1 - shift);
        // Clear the roof and passengers as the pivot crosses the kerb.
        pose.pivot.Y += .68f * shift * (1 - shift);
        pose.offset = start.offset + (pose.offset - start.offset) * dolly;
        pose.pitch += (start.pitch - pose.pitch) * (1 - dolly);
        // Use the last rendered heading to unwrap a moving destination
        // crossing +/-180 degrees without reversing the orbit.
        if (pan < 1)
            pose.yaw = travelBlend.previous.yaw + std::remainder(pose.yaw - travelBlend.previous.yaw, 360.f) *
                       ((pan - before) / (1 - before));
        view(pose.pivot, pose.yaw, pose.pitch, 1, false);
        V3 ray = at(right * pose.offset.X + forward(pose.yaw) * pose.offset.Z, pose.offset.Y);
        // The boarding pivot can be on the vehicle itself. Both endpoints
        // already account for the vehicle, but check the orbit against walls.
        float clear = streetClearance(pose.pivot, ray, false);
        camera.Position = pose.pivot + ray * clear;
        pose.offset = pose.offset * clear;
    }
    travelBlend.previous = pose;
}

// The dialogue sheet occupies the right edge. Aim into the open part of
// the screen using the actual speaker draw, including children and diners.
// Only turn the lens. The swept eye and the player's controls stay put.
void Scene::frameSpeaker()
{
    V2 goal{};
    const auto& target = actions.menu.target;
    if (menus.panel == Panel::Interact && (target.kind == Target::Walker || target.kind == Target::Resident))
    {
        for (const auto& d : draws)
        {
            if (!d.character || d.actorKey != target.speaker) continue;
            auto it = animations.find(d.actorKey);
            bool seated = it != animations.end() && it->second.clip == Clip::Sit;
            V3 face = d.Origin + d.Y * (seated ? 1.19f : 1.51f) - camera.Position;
            if (face.dot(camera.Forward) <= .01f) break;
            float lead = std::atan(255 * menus.ui * .82842712f / screen.Y) / Rad;
            float angle = std::remainder(face.flat().yaw() - camera.Forward.flat().yaw(), 360.f);
            goal.X = std::clamp(angle + lead, -45.f, 45.f);
            float pitch = -std::atan2(face.Y, face.flat().length()) / Rad;
            goal.Y = std::clamp(pitch + 5 + std::asin(camera.Forward.Y) / Rad, -18.f, 18.f);
            break;
        }
    }
    conversationAngles = conversationAngles + (goal - conversationAngles) * (1 - std::exp(-10 * frameDt));
    if (conversationAngles.dot(conversationAngles) < .0001f)
    {
        conversationAngles = {};
        return;
    }
    V3 eye = camera.Position;
    view(eye, camera.Forward.flat().yaw() + conversationAngles.X,
         -std::asin(camera.Forward.Y) / Rad + conversationAngles.Y, 1, false);
    camera.Position = eye;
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
    float side = std::min(.385f, .24f * aspect) * avatar.shoulderOffset;
    float span = avatar.zoom * (1 - .53f * tight);
    // Move beside the player at a busy counter. Keep the boom short so
    // walkers can pass behind it, then aim back towards the exchange.
    float focus = counterView * tight * std::clamp((aspect - 1) * 3, 0.f, 1.f);
    side += 1.015f * focus * avatar.shoulderOffset;
    span += (.18f * .41421356f - span) * focus;
    float pitch = 10 + avatar.zoom * 7 - tight * 4;
    view(anchor, avatar.yaw, pitch, span, false);
    V3 back = camera.Position - anchor;
    float length = std::sqrt(back.dot(back));
    auto aim = [&](float shift)
    {
        return (back + at(right * (length * shift))) * (1 / std::sqrt(1 + shift * shift));
    };
    // Test the requested shoulder independently of the correction. Easing
    // towards centre cannot flip the user's choice or oscillate at a post.
    Boom boom{anchor, aim(side), .035f};
    boom.fraction = streetClearance(anchor, boom.ray);
    float tuck = 0;
    if (focus == 0 && std::abs(side) > .01f && boom.fraction * length < .46f)
    {
        float gain = (streetClearance(anchor, back) - boom.fraction) * length;
        tuck = std::clamp(gain / .16f, 0.f, 1.f) *
               std::clamp((.46f - boom.fraction * length) / .24f, 0.f, 1.f);
    }
    shoulderTuck += (tuck - shoulderTuck) * (1 - std::exp(-(tuck > shoulderTuck ? 16 : 6) * frameDt));
    if (shoulderTuck > .001f)
    {
        boom.ray = aim(side * (1 - shoulderTuck * (1 - focus)));
        boom.fraction = streetClearance(anchor, boom.ray);
    }
    if (focus > 0)
        view(anchor, avatar.yaw - 20 * focus * avatar.shoulderOffset, pitch, span, false);
    camera.Position = boom.resolve(avatar.armLength, frameDt);
}

float Scene::streetClearance(V3 anchor, V3 ray, bool vehicles) const
{
    Boom boom{anchor, ray, .035f};
    boom.margin = .085f;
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
    if (!vehicles) return boom.fraction;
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
    if (travelBlend.mode == TravelBlend::Walking)
        anchor = travelBlend.previous.pivot;
    Boom boom{anchor, camera.Position - anchor, .03f};
    boom.margin = .105f;
    // Stage folds the actual wrist-mounted canopy at the lens. A
    // second, rigid umbrella at the feet would zoom twice per crossing.
    for (const auto& d : draws)
    {
        if (!d.character || d.actorKey.first == Role::Player)
            continue;
        float scale = d.Y.Y;
        boom.box(d.Origin.flat(), {0, -1}, V3{.49f, 1.8f, .49f} * scale, d.Origin.Y);
    }
    if (boom.fraction < 1)
    {
        travelBlend.previous.offset = travelBlend.previous.offset * boom.fraction;
        avatar.armLength = std::min(avatar.armLength, std::sqrt(boom.ray.dot(boom.ray)) * boom.fraction);
        camera.Position = anchor + boom.ray * boom.fraction;
    }
}
}
