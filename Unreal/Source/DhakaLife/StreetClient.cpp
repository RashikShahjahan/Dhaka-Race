#include "Walking.h"
#include "HudCanvas.h"

namespace Dhaka
{
// Every packet is a complete view for its recipient, with the owner first.
// Neither joining nor removing a player depends on any one packet arriving.
void StreetClient::receive(int64_t tick, int64_t ack, const vector<Walker>& players)
{
    if (tick <= lastTick || ack < acknowledged || ack > sequence || players.empty())
        return;
    const auto& self = players.front();
    if (lastTick < 0)
    {
        game.avatar.center = game.household.profile.entrance = self.position;
        game.avatar.yaw = self.heading;
        game.avatar.shoulder = 1;
        game.household.profile.name = self.name;
        game.avatar.dest = game.household.profile.district = game.city.nearestDistrict(self.position);
    }
    game.household.looks[0] = self.look;
    game.sim.clock = 480 + int(tick / ServerClock::TicksPerMinute);
    game.sim.fraction = float(tick % ServerClock::TicksPerMinute) / ServerClock::TicksPerMinute;
    game.sim.weather = weatherAt(game.sim.clock + double(game.sim.fraction));

    acknowledged = ack;
    while (!history.empty() && history.front().sequence <= ack)
        history.pop_front();
    prediction.center = self.position;
    prediction.velocity = self.velocity;
    prediction.heading = self.heading;
    prediction.walking = self.walking;
    predictedWave = self.wave;
    for (auto command : history)
        command.apply(prediction, game.transport, predictedWave);

    std::map<int, Remote> next;
    for (size_t i = 1; i < players.size(); ++i)
    {
        const auto& other = players[i];
        if (other.id == self.id)
            continue;
        Remote remote{other, other.position};
        auto old = nearby.find(other.id);
        if (old != nearby.end() && (old->second.displayed - other.position).length() < 1)
        {
            remote.displayed = old->second.displayed;
            remote.remaining = float(std::min<int64_t>(3, tick - lastTick) * ServerClock::Step);
        }
        next.emplace(other.id, remote);
    }
    nearby.swap(next);
    lastTick = tick;
}

void StreetClient::update(const Request& input, const std::function<void(WalkInput)>& send)
{
    if (lastTick < 0)
        return;
    float dt = std::clamp(input.Dt, 0.f, .25f);
    auto& a = game.avatar;
    if (!map)
        a.yaw += input.Turn * dt * 90;
    V2 f = forward(a.yaw);
    V2 direction = map ? V2{} : f * input.Vertical + f.side() * input.Horizontal;
    pending += dt;
    while (pending >= ServerClock::Step)
    {
        pending -= ServerClock::Step;
        WalkInput command = WalkInput::make(++sequence, direction, input.Jog, input.Sprint, wave && !map);
        wave = false;
        if (history.size() == 32)
            history.pop_front();
        history.push_back(command);
        command.apply(prediction, game.transport, predictedWave);
        send(command);
    }
    // Smooth only the displayed position. Never feed a visual correction
    // back into the next collision test or move the private camera on ack.
    V2 error = prediction.center - a.center;
    a.center = a.center + error * (error.length() > .65f ? 1.f : 1 - std::exp(-32 * dt));
    a.velocity = prediction.velocity;
    a.walking = prediction.walking;
    a.heading = prediction.heading;
    a.gesture = Clip::Wave;
    a.gestureYaw = a.heading;
    a.gestureUntil = predictedWave ? game.scene.seconds + dt + .1f : 0;
    game.scene.visitors.clear();
    for (auto& [id, remote] : nearby)
    {
        Walker pose = remote.target;
        if (remote.remaining > dt)
        {
            remote.displayed = remote.displayed + (pose.position - remote.displayed) * (dt / remote.remaining);
            remote.remaining -= dt;
        }
        else
        {
            remote.remaining = 0;
            remote.displayed = pose.position;
        }
        pose.position = remote.displayed;
        game.scene.visitors.push_back(pose);
    }
}

void StreetClient::draw(const Request& input)
{
    using namespace Ui;
    auto& scene = game.scene;
    auto& menus = game.menus;
    scene.screen = {float(input.Width), float(input.Height)};
    scene.frameDt = scene.animationDt = std::clamp(input.Dt, 0.f, .25f);
    scene.seconds += scene.frameDt;
    scene.faceTime = scene.seconds;
    menus.ui = std::min(scene.screen.X / 1180, scene.screen.Y / 700);
    menus.labels.clear();
    menus.hits.clear();
    scene.drawWorld();
    Canvas c{menus};
    float w = scene.screen.X / menus.ui, h = scene.screen.Y / menus.ui;
    c.rect({18, 16, 300, 44}, ink, 235);
    c.label({32, 16, 176, 44}, game.household.profile.name, 19, paper);
    c.label({208, 16, 100, 44}, to_string(nearby.size()) + " nearby", 16, mint, true);
    if (map)
    {
        // A north-up city preview. The physical avatar stays on the street.
        float side = h - 100, left = (w - side) * .5f;
        c.sheet({left - 8, 42, side + 16, side + 56});
        c.image({left, 50, side, side}, -2, {0, 0, 1, 1});
        V2 here = game.avatar.center;
        c.pin({left + side * (.46f + here.X / 2560), 50 + side * (.435f + here.Y / 2560)}, 24);
        c.label({left, h - 48, side, 36}, "M   Return to " + game.city.areaName(here), 18, ink, true);
        return;
    }
    menus.minimap();
    for (const auto& other : scene.visitors)
    {
        V2 p = scene.project(at(other.position, game.city.streetHeight(other.position) + .42f)) * (1 / menus.ui);
        if (p.X < 0 || p.Y < 0 || p.X > w || p.Y > h)
            continue;
        Box label{p.X - 68, p.Y - 28, 136, 28};
        c.rect(label, ink, 220);
        c.label(label, other.name, 16, mint, true);
    }
    c.rect({w - 526, h - 58, 508, 40}, ink, 232);
    c.label({w - 526, h - 58, 508, 40}, "G  Wave     V  Outfit     K  Colour     H  Hair     M  Map     Esc  Leave",
            16, paper, true);
}
} // namespace Dhaka
