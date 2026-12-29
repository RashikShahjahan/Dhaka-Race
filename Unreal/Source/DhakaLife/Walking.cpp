#include "Walking.h"

namespace Dhaka
{
WalkInput WalkInput::make(int64_t number, V2 direction, bool jog, bool sprint, bool wave)
{
    int angle = direction.length() < .01f ? 0 : 1 + (3600 + int(std::round(direction.yaw() * 10))) % 3600;
    return {number, uint16_t(angle | (sprint ? Sprint : jog ? Jog : 0) | (wave ? Wave : 0))};
}

bool WalkInput::valid() const
{
    return sequence > 0 && buttons < 32768 && (buttons & 4095) <= 3600 && (buttons & (Jog | Sprint)) != (Jog | Sprint);
}

void WalkInput::apply(Player& avatar, const Transport& transport, int& wave, Member* member) const
{
    Request input{};
    input.Dt = ServerClock::Step;
    input.Jog = buttons & Jog;
    input.Sprint = buttons & Sprint;
    int angle = buttons & 4095;
    avatar.moveOutside(transport, angle ? forward((angle - 1) * .1f) : V2{}, input, member);
    if (avatar.walking)
        wave = 0;
    else if (!wave && (buttons & Wave))
        wave = 24;
    else if (wave)
        --wave;
}

bool WalkSession::submit(WalkInput input)
{
    if (!input.valid() || input.sequence <= (queue.empty() ? acknowledged : queue.back().sequence))
        return false;
    if (queue.size() == 4)
        queue.pop_front();
    queue.push_back(input);
    return true;
}

void WalkSession::step()
{
    WalkInput input;
    if (!queue.empty())
    {
        input = queue.front();
        queue.pop_front();
        acknowledged = input.sequence;
    }
    input.apply(player.avatar, player.world.transport, wave, &player.household.family[0]);
    player.gesturing = wave > 0;
}

Walker WalkSession::snapshot() const
{
    const auto& a = player.avatar;
    return {int(player.actorId), player.household.profile.name, player.household.looks[0],
            a.location(), a.velocity, a.heading, a.walking, wave};
}

bool WalkSession::dress(Look look)
{
    if (look.design < 0 || look.design >= FirstVendor / 2 || look.dye < 0 || look.dye > 5 ||
        look.hair < 0 || look.hair > 3)
        return false;
    player.household.looks[0] = look;
    return true;
}
} // namespace Dhaka
