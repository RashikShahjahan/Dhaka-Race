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
// Grip is the local origin. The tote hangs below the wrist and the phone's
// screen faces back towards its owner (+Z).
Mesh accessory(int id)
{
    Mesh m;
    auto panel = [&](V3 p, V3 a, V3 b, Tint colour)
    {
        const int i = int(m.verts.size());
        V3 n = unit(cross(a, b));
        for (auto v : {p, p + a, p + a + b, p + b})
        {
            m.verts.push_back(v);
            m.normals.push_back(n);
            m.colors.push_back(colour);
            m.uv.push_back({-2, 0});
        }
        for (int j : {0, 1, 2, 0, 2, 3})
            m.tris.push_back(i + j);
    };
    auto box = [&](V3 centre, V3 size, Tint colour)
    {
        V3 axes[] = {{size.X, 0, 0}, {0, size.Y, 0}, {0, 0, size.Z}};
        V3 p = centre - size * .5f;
        for (int i = 0; i < 3; ++i)
        {
            V3 a = axes[(i + 1) % 3], b = axes[(i + 2) % 3];
            panel(p, b, a, colour);
            panel(p + axes[i], a, b, colour);
        }
    };
    if (id == 907)
    {
        box({0, .308f, 0}, {.244f, .446f, .014f}, rgb(0x10171a));
        for (float side : {-1.f, 1.f})
        {
            box({side * .118f, .307f, .007f}, {.012f, .446f, .013f}, rgb(0x3a444a, 75));
            box({side * .105f, .302f, .02f}, {.009f, .32f, .009f}, rgb(0xffb138));
        }
        for (int i = 0; i < 2; ++i)
            box({0, .079f + i * .046f, .028f - i * .018f}, {.224f, .012f, .045f}, rgb(0x697471, 75));
    }
    else if (id == 908)
    {
        box({0, .313f, .028f}, {.226f, .422f, .009f}, rgb(0x33424c));
        box({0, .38f, .028f}, {.202f, .243f, .012f}, rgb(0x223c49, 201));
        box({0, .226f, .028f}, {.214f, .012f, .013f}, rgb(0xffb138));
    }
    else if (id == 29)
    {
        box({0, .039f, 0}, {.083f, .161f, .014f}, rgb(0x182737, 75));
        box({0, .039f, .007f}, {.075f, .143f, .002f}, rgb(0x51a6b5, 0));
        box({-.021f, .096f, -.01f}, {.027f, .031f, .007f}, rgb(0x0d1321, 201));
        for (int i = 0; i < 3; ++i)
            box({0, .078f - i * .03f, .009f}, {.055f, .018f, .001f}, rgb(0xeeece1, 0));
    }
    else
    {
        box({0, -.296f, 0}, {.164f, .322f, .373f}, rgb(0xcc874b));
        box({0, -.406f, 0}, {.169f, .103f, .38f}, rgb(0x175657));
        box({0, -.145f, 0}, {.168f, .025f, .378f}, rgb(0x723f32));
        for (float s : {-1.f, 1.f})
        {
            box({s * .037f, 0, 0}, {.019f, .02f, .158f}, rgb(0x653725));
            for (float z : {-.079f, .079f})
                panel({s * .037f, 0, z}, {0, 0, .022f}, {s * .046f, -.22f, 0}, rgb(0x653725));
        }
    }
    return m;
}
} // namespace

// Fare and trip state commit once in choose(). Hold the vehicle stationary
// during the short boarding shot, including at accelerated clock speeds.
void Game::startTransfer(Transfer::Phase phase, V2 vehicle, V2 dir, int destination)
{
    float side = (center - vehicle).dot(dir.side()) < 0 ? -1.f : 1.f;
    transfer = {phase, vehicle, dir, center, side, 0, destination};
    velocity = {};
    gestureUntil = 0;
}

void Game::advanceTransfer(float dt)
{
    transfer.elapsed += dt;
    if (transfer.elapsed < 1.35f)
        return;
    if (transfer.phase == Transfer::EnterRickshaw)
    {
        explore(transfer.destination);
        V2 dir = forward(yaw);
        startTransfer(Transfer::ExitRickshaw, center - dir.side() * .41f + dir * .07f, dir);
    }
    else
        transfer = {};
}

void Game::drawTransfer()
{
    auto& t = transfer;
    bool cycle = t.phase == Transfer::EnterRickshaw || t.phase == Transfer::ExitRickshaw;
    bool entering = t.phase == Transfer::EnterRickshaw || t.phase == Transfer::EnterBus;
    float u = std::clamp(t.elapsed / 1.35f, 0.f, 1.f);
    if (!entering)
        u = 1 - u;
    auto smooth = [](float x)
    {
        x = std::clamp(x, 0.f, 1.f);
        return x * x * (3 - 2 * x);
    };
    V2 out = t.dir.side() * t.side;
    V2 door = t.vehicle + t.dir * (cycle ? -.143f : .22f);
    V2 sill = door + out * (cycle ? .146f : .25f);
    V2 approach = sill + out * .105f;
    float step = smooth((u - .4f) / .49f);
    V2 feet = t.pavement + (approach - t.pavement) * smooth(u / .43f);
    feet = feet + (sill - approach - out * (cycle ? .144f : .09f)) * step;
    float floor = streetHeight(t.pavement) + .004f;
    float seat = cycle ? .084f + (t.phase == Transfer::ExitRickshaw ? streetHeight(t.vehicle) : .018f) : .172f;
    float height = floor + (seat - floor) * smooth((u - .48f) / .3f);
    float angle = out.yaw() + (entering ? 0 : 180);
    if ((approach - t.pavement).length() > .05f)
    {
        float travel = (t.pavement - approach).yaw() + (entering ? 0 : 180);
        angle += std::remainder(travel - angle, 360.f) * (1 - smooth((u - .23f) / .23f));
    }
    if (cycle)
        angle += std::remainder(t.dir.yaw() + 180 - angle, 360.f) * smooth((u - .66f) / .25f);
    if (!cycle)
    {
        // The actual body is narrower than the bus's mirror clearance.
        // Slide the glazed panel clear before the first foot crosses the sill.
        if (!meshes.count(907))
            for (int id : {907, 908})
                meshes.emplace(id, accessory(id));
        const float openDoor = smooth((u - .05f) / .31f);
        draw(907, at(sill, .045f), out.yaw());
        draw(908, at(sill - t.dir * (.224f * openDoor), .045f), out.yaw());
    }
    if (t.phase == Transfer::ExitRickshaw)
        draw(21, at(t.vehicle, streetHeight(t.vehicle)), t.dir.yaw(), {.722f, .722f, .722f});
    actor({Role::Player, selected}, selected, at(feet, height), angle, .195f,
          cycle && u > .79f ? Clip::Sit : Clip::Walk);
    auto& motion = animations.at({Role::Player, selected});
    motion.step = std::sin(step * 180 * Rad);
    motion.reach = smooth((u - .27f) / .19f) * (1 - smooth((u - .69f) / .18f));
    V2 rail = sill + t.dir * ((entering ? 1 : -1) * t.side * (cycle ? .05f : .105f));
    V2 offset = (rail - feet) * (1 / .195f);
    V2 facing = forward(motion.yaw);
    motion.hand = {offset.dot(facing.side()), ((cycle ? .28f : .35f) - height) / .195f, offset.dot(facing)};
}

bool Game::phoneVisible() const
{
    return panel != Panel::None && panel != Panel::Wardrobe && panel != Panel::Settings &&
           panel != Panel::Bag && panel != Panel::Interact && panel != Panel::Encounter;
}

Draw& Game::actor(ActorKey key, int model, V3 p, float angle, float scale, Clip clip, int who)
{
    auto& state = animations[key];
    float distance = (p - state.target).flat().length() / scale;
    uint32_t seed = (uint32_t(key.second) + 101u * uint32_t(key.first) + 1u) * 2654435761u;
    float offset = float(seed >> 16) / 65536.f;
    // The player can still walk or rotate while the city clock is stopped.
    float dt = key.first == Role::Player && frameDt > 0 && panel == Panel::None ? frameDt : animationDt;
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
    float rotation = std::remainder(angle - state.yaw, 360.f) * (clip == Clip::Pedal ? 1.f : 1 - std::exp(-15 * dt));
    state.yaw += rotation;
    if (dt > 0)
    {
        float turn = clip == Clip::Idle ? std::clamp(rotation / (80 * dt), -1.f, 1.f) : 0;
        state.pivot += (turn - state.pivot) * (1 - std::exp(-17 * dt));
        state.turnPhase = wrap(state.turnPhase + std::min(std::abs(rotation) / 68, 2.1f * dt));
        float pace = key.first == Role::Player && clip == Clip::Walk && !transfer ? distance / dt : 0;
        float weight = 1 - std::exp(-19 * dt);
        state.jog += (ease((pace - 1.75f) / 1.08f) - state.jog) * weight;
        state.sprint += (ease((pace - 3.5f) / 1.75f) - state.sprint) * weight;
    }
    if (clip == Clip::Walk || clip == Clip::Pedal)
    {
        // Bound playback at accelerated clock speeds and across route jumps.
        float travel = clip == Clip::Walk ? stride + .65f * state.jog + .85f * state.sprint : 4.1f;
        state.phase = wrap(state.phase + std::min(distance / travel, 2.4f * dt));
    }
    float time = (key.first == Role::Outing || key.first == Role::Preview ? faceTime : seconds) * (.94f + .12f * float(seed & 255) / 255) + tau * offset;
    // Short interactions start at the beginning of the gesture, even when
    // a resident enters view mid-trip. Longer shop visits repeat naturally.
    if (clip == Clip::Wave || clip == Clip::CheckRoad || clip == Clip::Browse || clip == Clip::Order)
        state.activityTime = std::fmod(state.elapsed, 6.f);
    else
        state.activityTime = wrap(time / tau) * 6.f;
    state.visible = true;

    const bool player = key.first == Role::Player;
    const bool household = player || familyActor || key.first == Role::Preview || (key.first == Role::Outing && !key.second);
    const int member = key.first == Role::Outing ? model : key.second;
    if (household)
    {
        model = member + 2 * looks[member].design;
        state.hair = looks[member].hair;
    }
    // Drive the eyelid bone independently of the looping stride evaluator.
    float t = faceTime + 7 * offset;
    float cycle = std::fmod(t, 3.1f + 1.6f * offset);
    state.blink = clip == Clip::Sleep ? 1 : 1 - ease(std::abs(cycle - .11f) / .098f);
    bool talking = clip == Clip::Talk || clip == Clip::StandTalk;
    state.smile = clip == Clip::Wave ? 1.f : talking ? .6f :
                  household ? std::clamp((family[member].joy - 50) / 50, -1.f, 1.f) : 0;
    if (who >= 0 && clip != Clip::Wave && clip != Clip::Sleep)
    {
        const auto& life = people[who].life;
        state.smile = std::clamp(state.smile + (life.happiness - life.stress - 25) / 75.f, -1.f, 1.f);
    }
    state.speech = talking && panel != Panel::Encounter
                       ? ease(.45f + .56f * std::sin(23 * t) + .23f * std::sin(37 * t)) * ease(.5f + std::sin(3 * t))
                       : 0;
    state.step = state.reach = 0;
    if (player && counterReach && clip == Clip::Order)
    {
        V2 f = forward(state.yaw), delta = interactionPoint - p.flat();
        state.hand = {delta.dot(f.side()) + .14f, 1.08f, delta.dot(f)};
        state.reach = ease(state.elapsed / .44f) * (1 - ease((state.elapsed - .94f) / .45f));
    }
    const bool free = (clip == Clip::Idle || clip == Clip::Walk) && !transfer && panel != Panel::Wardrobe;
    state.carry = Carry::None;
    state.bag = player && !transfer && !bag.empty() && (free || clip == Clip::Order || clip == Clip::Wave);
    if (who >= 0 && free && people[who].life.inventory.size() > 1)
        state.bag = true;
    if (free && (player || (familyActor && member == selected)) && phoneVisible())
        state.carry = Carry::Phone;
    else if (familyActor && free && family[member].current() && family[member].current()->kind == Call)
        state.carry = Carry::Phone;
    else if (free && player && !room && weather.rain >= .17f)
        state.carry = Carry::Umbrella;
    const size_t index = draws.size();
    auto& d = draw(50 + model, state.origin, state.yaw, {scale, scale, scale});
    if (who >= 0)
    {
        d.Cloth = people[who].cloth;
        d.Trim = people[who].trim;
    }
    if (household && looks[member].dye)
    {
        constexpr int cloth[] = {0, 0x127a84, 0xbd385d, 0xe68a22, 0x394a94, 0x24805c};
        constexpr int trim[] = {0, 0xfee0a2, 0xffc9b4, 0x652745, 0x9ed5df, 0xf9cb52};
        d.Cloth = rgb(cloth[looks[member].dye]);
        d.Trim = rgb(trim[looks[member].dye]);
    }
    else if (household && outfit[member] >= 0)
    {
        const auto& id = catalog[outfit[member]].id;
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

    for (int id : {28, 29})
        if (id == 28 ? state.bag : state.carry == Carry::Phone)
        {
            if (!meshes.count(id))
                meshes.emplace(id, accessory(id));
            draw(id, state.origin, state.yaw, {scale, scale, scale}).actorKey = key;
        }
    if (state.carry == Carry::Umbrella)
        draw(903 + member, state.origin).actorKey = key;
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
