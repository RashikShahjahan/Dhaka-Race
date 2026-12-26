#include "Simulation.h"
#include "RoomLayout.h"

namespace Dhaka
{
// Author movement in character metres per second. Both street and interior
// collision consume the same displacement, scaled once at the call site.
V2 Player::footStep(V2 direction, const Request& input)
{
    float dt = std::clamp(input.Dt, 0.f, .1f);
    float pace = input.Sprint ? 5.65f : input.Jog ? 3.15f : 1.65f;
    V2 difference = direction.unit() * pace - velocity;
    float limit = (direction.length() < .01f ? 15.f : 11.f) * dt;
    velocity = velocity + difference * std::min(1.f, limit / std::max(.00001f, difference.length()));
    return velocity * dt;
}

void Player::walkRoom(const Request& input)
{
    float dt = std::clamp(input.Dt, 0.f, .1f);
    room.angle = std::clamp(room.angle + input.Turn * 80 * dt, -22.f, 22.f);
    V2 direction = forward(room.angle);
    V2 motion = direction * input.Vertical + direction.side() * input.Horizontal;
    V2 step = footStep(motion, input);
    if (step.length() < .00001f)
        return;
    room.table = 0;
    room.serving = -1;
    V2 before = room.pos;

    auto clear = [](V2 pos)
    {
        using namespace RoomLayout;
        float x = std::abs(pos.X);
        if (x > 4.46f || pos.Y < -counterFront + .32f || pos.Y > 3.68f)
            return false;
        if (std::abs(x - islandX) < 1.02f && std::abs(pos.Y + islandZ) < 1.7f)
            return false;
        return x < 3.77f || pos.Y < 2.75f;
    };
    if (clear({room.pos.X + step.X, room.pos.Y}))
        room.pos.X += step.X;
    if (clear({room.pos.X, room.pos.Y + step.Y}))
        room.pos.Y += step.Y;
    walking = (room.pos - before).length() > .0001f;
    if (!walking)
        velocity = {};
    else
    {
        gestureUntil = 0;
        heading = (room.pos - before).yaw();
    }
}

// Fare and trip state commit once in choose(). Hold the vehicle stationary
// during the short boarding shot, including at accelerated clock speeds.
void Player::startTransfer(Transfer::Phase phase, V2 vehicle, V2 dir, int destination)
{
    float side = (center - vehicle).dot(dir.side()) < 0 ? -1.f : 1.f;
    transfer = {phase, vehicle, dir, center, side, 0, destination};
    velocity = {};
    gestureUntil = 0;
}
} // namespace Dhaka
