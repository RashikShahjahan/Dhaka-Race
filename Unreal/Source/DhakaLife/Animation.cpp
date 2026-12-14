#include "Life.h"

namespace Dhaka
{
namespace
{
constexpr float tau = 360 * Rad;

float wrap(float t) { return t - std::floor(t); }
float ease(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
V3 unit(V3 v) { return v * (1 / std::sqrt(std::max(.000001f, v.dot(v)))); }
V3 cross(V3 a, V3 b)
{
    return {a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X};
}
constexpr float stride = 1.32f;

// Two page blocks joined at the spine. The reader looks down along -Z.
constexpr int bookId = 27;
Mesh openBook()
{
    Mesh m;
    auto face = [&](V3 p, V3 u, V3 v, int color)
    {
        int first = int(m.verts.size());
        V3 normal = unit(cross(u, v));
        for (V3 corner : {p, p + u, p + u + v, p + v})
        {
            m.verts.push_back(corner);
            m.normals.push_back(normal);
            m.colors.push_back(rgb(color));
        }
        for (int i : {0, 1, 2, 0, 2, 3})
            m.tris.push_back(first + i);
    };
    for (float side : {-1.f, 1.f})
    {
        V3 width{side * .152f, .044f, .034f}, height{0, .143f, -.183f}, thickness{0, .017f, .013f};
        V3 p = height * -.5f;
        auto surface = [&](V3 start, int color, bool top)
        {
            if ((side > 0) == top)
                face(start, width, height, color);
            else
                face(start, height, width, color);
        };
        surface(p, 0x174353, false);
        surface(p + thickness, 0xffefcf, true);
        face(p, width, thickness, 0xdcb181);
        face(p + height, thickness, width, 0xffefcf);
        face(p + width, height, thickness, 0xe7c896);
        for (float line : {.08f, .86f})
            face(p + height * line - thickness * .05f, width, height * .026f, 0xffbc57);
    }
    return m;
}
} // namespace

Draw& Game::actor(ActorKey key, int model, V3 p, float angle, float scale, Clip clip, int who)
{
    auto& state = animations[key];
    float distance = (p - state.target).flat().length() / scale;
    uint32_t seed = (uint32_t(key.second) + 101u * uint32_t(key.first) + 1u) * 2654435761u;
    float offset = float(seed >> 16) / 65536.f;
    float dt = animationDt;
    bool familyActor = key.first == Role::Family;
    // A time-compressed route can cover many strides in one tick. Only
    // reset for a relocated player or a switch between rooms and the street.
    bool relocated = key.first == Role::Player || (key.first == Role::Resident && state.clip != clip);
    if (state.clip == Clip::Count || (relocated && distance > 3))
    {
        state.clip = clip;
        state.phase = offset;
        state.yaw = angle;
        state.duration = 0;
        distance = 0;
    }
    if (state.clip != clip)
    {
        state.start = state.origin;
        state.startRecline = state.recline;
        state.elapsed = 0;
        state.duration = clip == Clip::Sleep || state.clip == Clip::Sleep ? .65f
                         : familyActor && (clip != Clip::Walk || state.clip != Clip::Idle) ? .38f : .16f;
        state.clip = clip;
    }
    state.elapsed += dt;
    float blend = state.duration > 0 ? ease(state.elapsed / state.duration) : 1;
    state.target = p;
    state.origin = familyActor && state.duration > .2f ? mix(state.start, p, blend) : p;
    state.recline = state.startRecline + ((clip == Clip::Sleep ? 1.f : 0.f) - state.startRecline) * blend;
    // Riders must stay aligned with the rickshaw even on a tight corner.
    state.yaw += std::remainder(angle - state.yaw, 360.f) * (clip == Clip::Pedal ? 1.f : 1 - std::exp(-15 * dt));
    if (clip == Clip::Walk || clip == Clip::Pedal)
    {
        // Bound playback at accelerated clock speeds and across route jumps.
        float travel = clip == Clip::Walk ? stride : 4.1f;
        state.phase = wrap(state.phase + std::min(distance / travel, 2.4f * dt));
    }
    float time = seconds * (.94f + .12f * float(seed & 255) / 255) + tau * offset;
    // Short interactions start at the beginning of the gesture, even when
    // a resident enters view mid-trip. Longer shop visits repeat naturally.
    if (clip == Clip::Wave || clip == Clip::CheckRoad || clip == Clip::Browse || clip == Clip::Order)
        state.activityTime = std::fmod(state.elapsed, 6.f);
    else
        state.activityTime = wrap(time / tau) * 6.f;
    state.visible = true;

    const size_t index = draws.size();
    auto& d = draw(50 + model, state.origin, state.yaw, {scale, scale, scale});
    if (who >= 0)
    {
        d.Cloth = people[who].cloth;
        d.Trim = people[who].trim;
    }
    if ((key.first == Role::Player || key.first == Role::Family) && outfit[key.second] >= 0)
    {
        const auto& id = catalog[outfit[key.second]].id;
        d.Cloth = rgb(id == "tee" ? 0x15766c : id == "shirt" ? 0x31579a : 0x894284);
        d.Trim = rgb(0xffcf77);
    }
    if (state.recline > 0)
    {
        float tilt = state.recline * 90 * Rad;
        V3 up = d.Y;
        d.Y = up * std::cos(tilt) + d.Z * std::sin(tilt);
        d.Z = d.Z * std::cos(tilt) - up * std::sin(tilt);
    }
    d.character = true;
    d.actorKey = key;
    if (clip == Clip::Read && blend > .55f)
    {
        if (!meshes.count(bookId))
            meshes.emplace(bookId, openBook());
        // The stage positions the prop from the evaluated hand bones.
        float size = scale * ease((blend - .55f) / .45f);
        draw(bookId, state.origin, state.yaw, {size, size, size}).actorKey = key;
    }
    return draws[index];
}
} // namespace Dhaka
