#include "Life.h"
#include "Footwork.h"
#include "Palette.h"
#include "Rickshaw.h"
#include "Serving.h"
#include "Stairs.h"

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
    if (id == 29)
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
        if (id == GroceryBag)
        {
            // A carton, two mangoes and leafy greens above the rim.
            box({0, -.098f, -.112f}, {.104f, .144f, .094f}, rgb(0xf6e8c8));
            box({0, -.045f, -.112f}, {.107f, .034f, .097f}, rgb(0x298592));
            for (float s : {-1.f, 1.f})
            {
                box({s * .034f, -.131f, -.016f}, {.063f, .069f, .079f}, rgb(s > 0 ? 0xffb429 : 0xf58029));
                for (int i = 0; i < 3; ++i)
                    panel({s * .01f, -.15f, .053f + i * .036f}, {s * .07f, .12f + i * .024f, .016f},
                          {0, .012f, .052f}, rgb(i % 2 ? 0x51913e : 0x87bb42));
            }
        }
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

void Scene::drawTransfer()
{
    auto& t = avatar.transfer;
    bool cycle = t.phase == Transfer::EnterRickshaw || t.phase == Transfer::ExitRickshaw;
    bool entering = t.phase == Transfer::EnterRickshaw || t.phase == Transfer::EnterBus;
    float u = t.progress();
    V2 out = t.dir.side() * t.side;
    const size_t body = draws.size();
    if (cycle)
    {
        drawVehicle(21, t.vehicle, t.dir, Rickshaw::Scale, {}, 0);
        Rickshaw::rider(*this, body, {Role::Rider, -1}, Rickshaw::HireDriver, Clip::Pedal);
    }
    // Step onto the open front of the footboard before sliding back to
    // the cushion. The rear wheel and side rail sit alongside the bench.
    V3 seat = cycle ? Rickshaw::mount(draws[body], Rickshaw::Bench)
                    : at(t.vehicle + t.dir * .22f, city.streetHeight(t.vehicle) + .168f);
    V2 door = cycle ? Rickshaw::mount(draws[body], {0, Rickshaw::Bench.Y, -.067f}).flat() : seat.flat();
    V2 sill = door + out * (cycle ? .146f : .25f);
    V2 approach = sill + out * .105f;
    float step = ease((u - .4f) / .49f);
    V2 feet = t.pavement + (approach - t.pavement) * ease(u / .43f);
    feet = feet + (sill - approach - out * (cycle ? .146f : .065f)) * step;
    if (cycle)
        feet = feet + (seat.flat() - door) * ease((u - .66f) / .23f);
    float floor = city.streetHeight(t.pavement) + .004f;
    float height = floor + (seat.Y - floor) * ease((u - .48f) / .3f);
    float angle = out.yaw() + (entering ? 0 : 180);
    if ((approach - t.pavement).length() > .05f)
    {
        float travel = (t.pavement - approach).yaw() + (entering ? 0 : 180);
        angle += std::remainder(travel - angle, 360.f) * (1 - ease((u - .23f) / .23f));
    }
    if (cycle)
        angle += std::remainder(t.dir.yaw() + 180 - angle, 360.f) * ease((u - .66f) / .25f);
    constexpr float scale = Rickshaw::RiderScale;
    auto& passenger = actor({Role::Player, household.selected}, household.selected, at(feet, height), angle, scale,
                            cycle && u > .58f ? Clip::Sit : Clip::Walk);
    if (cycle)
    {
        // Take the weight on the tilted footboard as the passenger turns.
        V3 up = unit(mix({0, Rickshaw::Scale, 0}, draws[body].Y, step));
        V3 lateral = unit(cross(up, passenger.Z));
        passenger.X = lateral * scale;
        passenger.Y = up * scale;
        passenger.Z = cross(lateral, up) * scale;
    }
    auto& motion = animations.at({Role::Player, household.selected});
    motion.step = std::sin(step * 180 * Rad);
    motion.reach = ease((u - .27f) / .19f) * (1 - ease((u - .69f) / .18f));
    V3 rail = cycle ? Rickshaw::mount(draws[body], {.164f * t.side, .39f, -.092f})
                    : at(sill + t.dir * ((entering ? 1 : -1) * t.side * .105f), .35f);
    V3 offset = (rail - passenger.Origin) * (1 / (scale * scale));
    motion.hand = {offset.dot(passenger.X), offset.dot(passenger.Y), offset.dot(passenger.Z)};
}

bool GameUI::phoneVisible() const
{
    return panel != Panel::None && panel != Panel::Wardrobe && panel != Panel::Settings &&
           panel != Panel::Match && panel != Panel::Bag && panel != Panel::Interact && panel != Panel::Encounter;
}

void Scene::expression(Animation& state, const Performance& act, float energy, float time, float dt, float scale)
{
    auto& acting = state.acting;
    acting = {};
    acting.paired = act.conversation >= 0;
    float yaw = 0, pitch = 0;
    float look = 1;
    // Let the buyer start after the saucer has changed hands. Both turns
    // finish before the next handoff, including the pause between them.
    const float exchange = act.servingPlane ? handoffBeat(seconds, act.conversation) : 0;
    if (act.servingPlane && exchange < 2.4f)
    {
        Serving::pose(state, exchange, act.replies, act.servingPlane, scale);
        // Look down before receiving the dish, then return to the other
        // face. The free hand relaxes while the serving pads stay flat.
        float focus = ease((exchange - (act.replies ? 0.f : .12f)) / .23f) *
                      ease(((act.replies ? 1.57f : 1.83f) - exchange) / .36f);
        pitch = -.265f * focus;
        acting.brow = .34f * focus;
        acting.shift = .75f * state.reach;
        acting.gesture = .42f * ease((exchange - 1.23f) / .35f) * ease((2.22f - exchange) / .4f);
        if (!act.replies)
            pitch -= .19f * ease(1 - std::abs(exchange - 1.93f) / .33f);
        state.speech = 0;
        const float thanks = ease((exchange - 1.15f) / .43f) * ease((2.4f - exchange) / .4f);
        state.smile = std::min(1.f, .46f * state.smile + (act.replies ? .42f : .66f) * thanks);
    }
    else if (act.conversation >= 0)
    {
        // Both speakers use one clock, independent of their stride and of
        // when they entered view. Leave a little silence between turns.
        float turn = act.servingPlane ? exchange - 2.4f : std::fmod(seconds + (act.conversation % 79) * .1f, 4.8f);
        bool speaking = (turn >= 2.4f) == act.replies;
        float beat = std::fmod(turn, 2.4f);
        float emphasis = ease(beat / .32f) * ease((2.2f - beat) / .46f);
        // The speaker looks aside while thinking, then makes eye contact
        // again. A listener's smile follows the phrase and leads their nod.
        float glance = ease((beat - .18f) / .12f) * ease((.85f - beat) / .18f);
        float response = ease((beat - (speaking ? .68f : 1.04f)) / .44f) * ease((2.25f - beat) / .53f);
        float warmth = .13f * emphasis + (speaking ? .31f : .55f) * response;
        state.smile = std::clamp(.46f * state.smile + energy * warmth, -.7f, 1.f);
        if (speaking)
        {
            // Anticipate the stressed syllable with the brow, then open
            // the hand and shift over it. Release before the next turn.
            const float accent = ease(1 - std::abs(beat - .96f) / .41f);
            acting.brow = energy * (.24f * glance + .54f * ease(1 - std::abs(beat - .78f) / .38f));
            acting.gesture = std::min(1.f, energy * (.76f * accent + .43f * response));
            acting.shift = .82f * acting.gesture;
            acting.lean = .09f * energy * response;
            float syllable = 23 * beat + (act.replies ? 1.7f : 0);
            state.speech = emphasis * ease(.45f + .53f * std::sin(syllable) + .28f * std::sin(37 * beat));
            if (state.clip != Clip::Walk)
                yaw = ((act.conversation % 2 == 0) == act.replies ? 1 : -1) * .25f * energy * glance;
            pitch = -.14f * glance + .065f * response;
        }
        else
        {
            state.speech = 0;
            const float nod = ease(1 - std::abs(beat - 1.57f) / .31f);
            acting.brow = .50f * energy * ease(1 - std::abs(beat - 1.21f) / .36f);
            acting.gesture = .31f * response;
            acting.shift = -.55f * response;
            acting.lean = energy * (.065f * response + .04f * nod);
            pitch = -.19f * energy * nod;
        }
        if (state.clip == Clip::Walk)
        {
            acting.shift = 0;
            look = emphasis * (speaking ? .7f - .52f * glance : 1.f);
            if (speaking)
            {
                state.reach = (.55f * emphasis + .45f * acting.gesture) * std::min(1.f, energy);
                state.hand = {.26f, 1.14f + .074f * std::sin(beat * 7), -.37f};
            }
        }
    }
    if (act.lookAt.dot(act.lookAt) > .0001f)
    {
        float delta = std::remainder(act.lookAt.yaw() - state.yaw - 180, 360.f) * Rad;
        yaw += std::clamp(delta, -.84f, .84f) * look;
        yaw = std::clamp(yaw, -.84f, .84f);
        if (act.conversation < 0)
            yaw += .12f * std::sin(1.9f * time) * ease((std::sin(2.3f * time) - .56f) * 2.3f);
    }
    state.wiping = act.gesture == Gesture::Wipe;
    if (act.gesture == Gesture::Phone)
    {
        state.carry = Carry::Phone;
        yaw = -.19f;
        pitch = -.18f + .026f * std::sin(5 * time);
    }
    else if (act.gesture == Gesture::Wipe)
    {
        float t = act.progress;
        state.reach = ease(t / .28f) * ease((1 - t) / .28f);
        // Forehead target in head space, so the hand follows each step.
        state.hand = {std::lerp(-.075f, .075f, ease((t - .27f) / .46f)), .19f, -.155f};
        yaw = 0;
        pitch = -.095f * state.reach;
        state.smile = -.45f * state.reach;
        state.blink = std::max(state.blink, .72f * ease(1 - std::abs(t - .45f) * 6));
    }
    else if (act.gesture == Gesture::Nod)
        pitch -= .24f * ease(1 - std::abs(state.elapsed - .42f) / .37f);
    // The eye bone carries both pupils. Lead the head by a few millimetres.
    float eyes = 1 - std::exp(-28 * dt), head = 1 - std::exp(-8 * dt);
    state.eyeSide += (std::clamp((state.headYaw * .75f - yaw) * .6f, -.28f, .28f) - state.eyeSide) * eyes;
    state.eyeUp += (std::clamp(pitch * .7f, -.16f, .16f) - state.eyeUp) * eyes;
    state.headYaw += (yaw - state.headYaw) * head;
    state.headPitch += (pitch - state.headPitch) * head;
}

int Scene::fabricColour(int dye)
{
    constexpr int cloth[] = {0, Palette::Peacock, Palette::Rose, Palette::Saffron, Palette::Indigo, Palette::Jade};
    return cloth[dye];
}

void Scene::dyeColours(int dye, Tint& fabric, Tint& edge)
{
    if (dye)
    {
        constexpr int trim[] = {0, Palette::Butter, Palette::Peach, Palette::Plum, Palette::Sky, Palette::Mango};
        fabric = rgb(fabricColour(dye));
        edge = rgb(trim[dye]);
    }
}

void Scene::wardrobeColours(int member, Tint& fabric, Tint& edge) const
{
    if (household.looks[member].dye)
        dyeColours(household.looks[member].dye, fabric, edge);
    else if (household.outfit[member] >= 0)
    {
        const auto& id = city.catalog[household.outfit[member]].id;
        fabric = rgb(id == "tee" ? Palette::Bottle : id == "shirt" ? Palette::River : Palette::Plum);
        edge = rgb(Palette::Butter);
    }
}

Draw& Scene::actor(ActorKey key, int model, V3 p, float angle, float scale, Clip clip, int who, Performance act)
{
    const auto& target = actions.menu.target;
    const bool chatting = menus.panel == Panel::Interact &&
                          (target.kind == Target::Walker || target.kind == Target::Resident) &&
                          (key == target.speaker || key.first == Role::Player);
    if (chatting && clip != Clip::Sit)
    {
        V2 other = key.first == Role::Player ? target.point : avatar.room ? avatar.room.pos : avatar.center;
        angle = (other - p.flat()).yaw() + 180;
        clip = Clip::StandTalk;
        act = {other - p.flat()};
    }
    auto& state = animations[key];
    float distance = (p - state.target).flat().length() / scale;
    uint32_t seed = (uint32_t(key.second) + 101u * uint32_t(key.first) + 1u) * 2654435761u;
    float offset = float(seed >> 16) / 65536.f;
    // The player can still walk or rotate while the city clock is stopped.
    bool familyActor = key.first == Role::Family;
    const bool atHome = familyActor && household.solo() && avatar.home.hall();
    float dt = chatting || ((key.first == Role::Player || atHome) && frameDt > 0 && menus.panel == Panel::None)
                   ? frameDt : animationDt;
    // A time-compressed route can cover many strides in one tick. Only
    // reset for a relocated player or a switch between rooms and the street.
    bool relocated = key.first == Role::Player || key.first == Role::Remote || (key.first == Role::Resident && state.clip != clip);
    if (state.clip == Clip::Count || (relocated && distance > 3))
    {
        state.clip = clip;
        state.footing = {};
        state.phase = offset;
        state.yaw = angle;
        state.duration = 0;
        distance = 0;
    }
    if (state.clip != clip)
    {
        if (clip == Clip::Walk && (state.footing.active || state.clip == Clip::Idle))
            Steps::start(state, scale);
        state.start = state.origin;
        state.startRecline = state.recline;
        state.elapsed = 0;
        state.duration = clip == Clip::Sleep || state.clip == Clip::Sleep ? .65f
                         : familyActor && !(clip == Clip::Walk && state.clip == Clip::Idle) &&
                         !(clip == Clip::Idle && state.clip == Clip::Walk) ? .38f : .16f;
        state.clip = clip;
    }
    state.elapsed += dt;
    float blend = state.duration > 0 ? ease(state.elapsed / state.duration) : 1;
    state.target = p;
    state.origin = familyActor && state.duration > .2f ? mix(state.start, p, blend) : p;
    state.recline = state.startRecline + ((clip == Clip::Sleep ? 1.f : 0.f) - state.startRecline) * blend;
    // Riders must stay aligned with the rickshaw even on a tight corner.
    bool mounted = clip == Clip::Pedal || (clip == Clip::Sit && !avatar.inside && !avatar.room);
    float rotation = std::remainder(angle - state.yaw, 360.f) * (mounted ? 1.f : 1 - std::exp(-15 * dt));
    state.yaw += rotation;
    if (dt > 0)
    {
        float turn = clip == Clip::Idle ? std::clamp(rotation / (80 * dt), -1.f, 1.f) : 0;
        state.pivot += (turn - state.pivot) * (1 - std::exp(-17 * dt));
        state.turnPhase = wrap(state.turnPhase + std::min(std::abs(rotation) / 68, 2.1f * dt));
        float pace = (key.first == Role::Player || key.first == Role::Remote) && clip == Clip::Walk &&
                     !avatar.transfer ? distance / dt : 0;
        float weight = 1 - std::exp(-19 * dt);
        state.jog += (ease((pace - 1.75f) / 1.08f) - state.jog) * weight;
        state.sprint += (ease((pace - 3.5f) / 1.75f) - state.sprint) * weight;
    }
    const float previousPhase = state.phase;
    // Cadence belongs to the silhouette. Feed the same step length to
    // playback and heel prediction, even when a shared pose is on screen.
    const bool ambient = key.first == Role::Walker || key.first == Role::StreetLife;
    float stride = Steps::Stride;
    if (ambient && clip == Clip::Walk)
        stride *= .92f + .16f * offset;
    if (clip == Clip::Walk || clip == Clip::Pedal)
    {
        // Bound playback at accelerated clock speeds and across route jumps.
        float travel = clip == Clip::Walk ? stride + .65f * state.jog + .85f * state.sprint : 4.1f;
        float limit = who >= 0 && clip == Clip::Walk ? 2.1f * population.people[who].walkingPace() : 2.4f;
        state.phase = wrap(state.phase + std::min(distance / travel, limit * dt));
    }
    // Match the walk evaluator's blend time. Lock its arm swing to the
    // alternating supports on the stairs, easing in over the landing.
    state.walk = std::clamp(state.walk + (clip == Clip::Walk ? dt : -dt) / .16f, 0.f, 1.f);
    state.stairs = atHome && (clip == Clip::Walk || clip == Clip::Idle) ? Stairs::weight(state.origin) : 0;
    if (state.stairs && clip == Clip::Walk)
    {
        const float direction = forward(state.yaw).Y;
        const float phase = Stairs::cycle(state.origin.Z) * (direction < 0 ? -1 : 1);
        state.phase = wrap(state.phase + std::remainder(phase - state.phase, 1.f) *
                           state.stairs * Stairs::alignment(direction));
    }
    Steps::update(state, scale, distance, rotation, dt, key.first == Role::Player && avatar.transfer, stride,
                  key.first == Role::Shop && clip == Clip::Browse && act.groceries);
    if (clip == Clip::Walk && dt > 0 && distance > 0 && distance <= 7 * dt &&
        !avatar.inside && !avatar.room && avatar.zoom < 10 && menus.panel != Panel::Wardrobe &&
        !(key.first == Role::Player && avatar.transfer) && (p.flat() - avatar.center).length() < 4 &&
        (sim.weather.wetness > 0 || sim.weather.puddles > 0))
        Monsoon::strike(splashes, city, sim.weather, state, previousPhase, scale, int(seed >> 8));
    float time = (chatting || key.first == Role::Outing || key.first == Role::Preview ? faceTime : seconds) *
                     (.94f + .12f * float(seed & 255) / 255) +
                 tau * offset;
    // Short interactions start at the beginning of the gesture, even when
    // a resident enters view mid-trip. Longer shop visits repeat naturally.
    if (clip == Clip::Wave || clip == Clip::CheckRoad || clip == Clip::Browse || clip == Clip::Order)
        state.activityTime = std::fmod(state.elapsed, 6.f);
    else
        state.activityTime = wrap(time / tau) * 6.f;
    state.visible = true;

    const bool isPlayer = key.first == Role::Player;
    const bool isHousehold =
        isPlayer || familyActor || key.first == Role::Preview || (key.first == Role::Outing && !key.second);
    const int member = key.first == Role::Outing ? model : key.second;
    if (isHousehold)
    {
        model = member + 2 * household.looks[member].design;
        state.hair = household.looks[member].hair;
        state.clothes = household.family[member].clothes;
    }
    else
    {
        bool outdoors = !avatar.inside && !avatar.room &&
                        (key.first != Role::Resident || population.people[key.second].activity == Travel);
        float rain = outdoors && sim.weather.rain > 0 && !city.underAwning(p.flat()) ? sim.weather.rain : 0;
        if (key.first == Role::Resident && population.residentUmbrella(key.second))
            rain *= .35f;
        float depth = outdoors && clip == Clip::Walk ? city.waterDepth(p.flat(), sim.weather) : 0;
        state.clothes.advance(dt * .125f, rain, depth, std::min(distance, .5f), !outdoors);
    }
    // Drive the eyelid bone independently of the looping stride evaluator.
    float t = faceTime + 7 * offset;
    float cycle = std::fmod(t, 3.1f + 1.6f * offset);
    state.blink = clip == Clip::Sleep ? 1 : 1 - ease(std::abs(cycle - .11f) / .098f);
    bool talking = clip == Clip::Talk || clip == Clip::StandTalk;
    state.smile = clip == Clip::Wave ? 1.f : talking ? .6f :
                  isHousehold ? std::clamp((household.family[member].joy - 50) / 50, -1.f, 1.f) : 0;
    if (who >= 0 && clip != Clip::Wave && clip != Clip::Sleep)
    {
        const auto& life = population.people[who].life;
        state.smile = std::clamp(state.smile + (life.happiness - life.stress - 25) / 75.f, -1.f, 1.f);
    }
    state.speech = talking && menus.panel != Panel::Encounter
                       ? ease(.45f + .56f * std::sin(23 * t) + .23f * std::sin(37 * t)) * ease(.5f + std::sin(3 * t))
                       : 0;
    state.step = state.reach = 0;
    if (isPlayer && avatar.counterReach && clip == Clip::Order)
    {
        V2 f = forward(state.yaw), delta = avatar.interactionPoint - p.flat();
        state.hand = {delta.dot(f.side()) + .14f, 1.08f, delta.dot(f)};
        state.reach = ease(state.elapsed / .44f) * (1 - ease((state.elapsed - .94f) / .45f));
    }
    const bool free = (clip == Clip::Idle || clip == Clip::Walk) && !avatar.transfer && menus.panel != Panel::Wardrobe;
    state.carry = Carry::None;
    state.bag = isPlayer && !avatar.transfer && !household.bag.empty() && (free || clip == Clip::Order || clip == Clip::Wave);
    float energy = who >= 0 ? population.people[who].expressiveness() : 1;
    state.lean = state.swing = 0;
    if (who >= 0 && (key.first == Role::Resident || key.first == Role::Walker))
    {
        const auto& person = population.people[who];
        if (clip == Clip::Walk || clip == Clip::Idle || clip == Clip::StandTalk || clip == Clip::Wave)
        {
            state.lean = (person.age >= 65 ? .125f : person.age < 18 ? .045f : .012f)
                         + (person.life.personality == Temperament::Reserved ? .055f : 0);
            if (clip == Clip::Walk)
                state.swing = (energy - .85f) * .38f;
        }
        if (key.first == Role::Resident && person.activity == Travel)
        {
            const auto& v = person.current;
            bool returning = person.journey.leg == JourneyStage::None ? sim.clock % 1440 >= v.end() - v.travel
                                                                      : person.journey.returning;
            act.groceries = !person.journey.riding() && person.companion < 0 &&
                            ((v.purpose == Shopping && returning) || person.life.inventory.size() > 1);
            if (auto it = population.nearby.find(who); it != population.nearby.end())
            {
                const auto& mind = it->second;
                int other = mind.task == Behaviour::Converse ? mind.partner : mind.walkingWith;
                if (other >= 0)
                {
                    act.lookAt = population.people[other].pos - person.pos;
                    act.conversation = std::min(who, other);
                    act.replies = who > other;
                }
                else if (mind.task == Behaviour::Greet)
                {
                    act.lookAt = avatar.center - person.pos;
                    auto memory = player.met.find({household.selected, who});
                    float warmth = memory == player.met.end() ? 0 : memory->second.affinity * .01f;
                    state.smile = std::min(1.f, .34f * energy + warmth + (clip == Clip::Wave ? .22f : 0));
                    state.activityTime = std::fmod(state.elapsed * (.71f + .32f * energy), 6.f);
                }
                else if (mind.task == Behaviour::Order)
                {
                    act.lookAt = mind.facing;
                    act.conversation = mind.shop;
                }
            }
        }
        if (act.conversation < 0 && clip == Clip::Walk && act.gesture == Gesture::None &&
            key.first == Role::Walker)
        {
            auto action = population.walkingAction(who, key.second);
            act.gesture = action.gesture;
            act.progress = action.progress;
        }
        if (clip == Clip::Walk && act.conversation < 0 && act.gesture == Gesture::None &&
            (key.first == Role::Walker || (population.nearby.count(who) &&
                                          population.nearby.at(who).task == Behaviour::Walk)) &&
            avatar.onFoot() && (avatar.center - p.flat()).length() < .88f &&
            (avatar.center - p.flat()).dot(forward(angle)) < -.1f && person.life.personality != Temperament::Reserved)
            act.lookAt = avatar.center - p.flat();
    }
    state.bag |= act.groceries;
    if (free && (isPlayer || (familyActor && member == household.selected)) && menus.phoneVisible())
        state.carry = Carry::Phone;
    else if (familyActor && free && household.family[member].current() && household.family[member].current()->kind == Call)
        state.carry = Carry::Phone;
    else if (free && isPlayer && !avatar.room && sim.weather.rain >= .17f && !city.underAwning(p.flat()))
        state.carry = Carry::Umbrella;
    // Give the leads a short glance between longer holds at rest. Use
    // the same eye-leading head turn as conversations, on the face clock.
    if (isHousehold && model < 2 && clip == Clip::Idle && state.carry == Carry::None &&
        !act.servingPlane && act.conversation < 0 && act.gesture == Gesture::None &&
        act.lookAt.dot(act.lookAt) <= .0001f && !avatar.transfer)
    {
        const float beat = std::fmod(t, 5.8f + offset);
        const float glance = ease((beat - 1.7f) / .13f) * ease((2.82f - beat) / .19f);
        const float turn = 6.5f * glance * std::cos(.47f*t) + 1.1f * std::sin(1.37f*t);
        act.lookAt = forward(state.yaw + 180.f + turn);
    }
    // A quiet glance across the road or a weight shift between longer
    // holds. Don't compete with a conversation, greeting or held prop.
    float idle = 0;
    const float side = seed & 1 ? 1.f : -1.f;
    if (ambient && clip == Clip::Idle && act.conversation < 0 && act.gesture == Gesture::None &&
        act.lookAt.dot(act.lookAt) == 0)
    {
        const float beat = std::fmod(time, 3.8f + 2.4f * offset);
        idle = ease((beat - .35f) / .55f) * ease((2.3f - beat) / .7f) * (1 - state.walk);
        act.lookAt = forward(state.yaw + 180 + side * idle * (seed & 2 ? 34.f : 13.f));
    }
    expression(state, act, energy, t, dt, scale);
    if (idle > 0)
    {
        state.acting.shift = side * .84f * idle;
        state.acting.lean = (seed & 2 ? .035f : .105f) * idle;
        state.acting.brow = .38f * idle;
    }
    const size_t index = draws.size();
    auto& d = draw(50 + model, state.origin, state.yaw, {scale, scale, scale});
    if (who >= 0)
    {
        d.Cloth = population.people[who].cloth;
        d.Trim = population.people[who].trim;
    }
    if (isHousehold)
        wardrobeColours(member, d.Cloth, d.Trim);
    if (state.recline > 0)
    {
        float tilt = state.recline * 90 * Rad;
        V3 up = d.Y;
        d.Y = up * std::cos(tilt) + d.Z * std::sin(tilt);
        d.Z = d.Z * std::cos(tilt) - up * std::sin(tilt);
    }
    d.character = true;
    d.actorKey = key;
    if (who >= 0 && (key.first == Role::Resident || key.first == Role::Customer || key.first == Role::Walker))
        d.castAge = population.people[who].age;
    else if (key.first == Role::Shop)
        d.castAge = 22 + weatherSeed(key.second) % 49;

    for (int id : {act.groceries ? GroceryBag : 28, 29})
        if (id == 29 ? state.carry == Carry::Phone : state.bag)
        {
            if (!city.meshes.count(id))
                city.meshes.emplace(id, accessory(id));
            draw(id, state.origin, state.yaw, {scale, scale, scale}).actorKey = key;
        }
    if (state.carry == Carry::Umbrella)
        draw(903 + member, state.origin).actorKey = key;
    if (clip == Clip::Read && blend > .55f)
    {
        if (!city.meshes.count(bookId))
            city.meshes.emplace(bookId, openBook());
        // The stage positions the prop from the evaluated hand bones.
        float size = scale * ease((blend - .55f) / .45f);
        draw(bookId, state.origin, state.yaw, {size, size, size}).actorKey = key;
    }
    return draws[index];
}
} // namespace Dhaka
