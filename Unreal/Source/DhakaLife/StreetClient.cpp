#include "Walking.h"
#include "HudCanvas.h"

namespace Dhaka
{
void StreetClient::notify(const string& text)
{
    message = text;
    messageUntil = game.scene.seconds + 4;
}

int StreetClient::neighbour() const
{
    int nearest = -1;
    float best = 1;
    for (const auto& [id, person] : game.scene.streetPeople)
    {
        float d = (person.pos - game.avatar.center).length();
        if (person.leg != JourneyStage::Rickshaw && d < best)
        {
            nearest = id;
            best = d;
        }
    }
    return nearest;
}

void StreetClient::environment(int64_t tick, StreetFrame frame)
{
    if (tick <= lastStreet)
        return;
    lastStreet = tick;
    auto& population = game.population;
    auto& poses = game.scene.streetPeople;
    poses.clear();
    population.nearby.clear();
    population.travellers.clear();
    for (const auto& pose : frame.people)
    {
        if (size_t(pose.id) >= population.people.size() || pose.clip >= Clip::Count ||
            !poses.emplace(pose.id, pose).second)
            continue;
        auto& person = population.people[pose.id];
        person.activity = Travel;
        person.pos = pose.pos;
        person.dir = pose.facing;
        person.journey.leg = pose.leg;
        person.journey.distance = pose.distance;
        population.travellers.push_back(pose.id);
        if (pose.shop >= 0)
        {
            auto& mind = population.nearby[pose.id];
            mind.shop = pose.shop;
            mind.facing = pose.facing;
        }
    }
    // Replace membership on every complete snapshot, including empty ones.
    // Public services are already present in this single collision list.
    std::unordered_set<int> seen;
    std::erase_if(frame.traffic, [&](const Vehicle& v)
    {
        return v.route < 0 || (v.model != 21 && (v.model < 30 || v.model > TrafficMotorcycle)) ||
               (v.distance > 0 && size_t(v.route) >= population.people.size() * 2) ||
               !seen.insert(v.route).second;
    });
    game.transport.traffic.swap(frame.traffic);
}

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
    // A predicted sprint can reach the door several ticks before the
    // server. Offer a purchase only from the last confirmed position.
    game.avatar.counterReach = game.shops.teaDistrict >= 0 && game.shops.atCounter(self.position);
    const int day = game.sim.clock / 1440;
    game.sim.clock = 480 + int(tick / ServerClock::TicksPerMinute);
    game.sim.fraction = float(tick % ServerClock::TicksPerMinute) / ServerClock::TicksPerMinute;
    game.sim.weather = weatherAt(game.sim.clock + double(game.sim.fraction));
    if (lastTick < 0 || day != game.sim.clock / 1440)
        game.population.planDay();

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
    const bool paused = map || phone || resting();
    if (!paused)
        a.yaw += input.Turn * dt * 90;
    V2 f = forward(a.yaw);
    V2 direction = paused ? V2{} : f * input.Vertical + f.side() * input.Horizontal;
    pending += dt;
    while (pending >= ServerClock::Step)
    {
        pending -= ServerClock::Step;
        WalkInput command = WalkInput::make(++sequence, direction, input.Jog, input.Sprint, wave && !paused);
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
    const auto& sim = game.sim;
    const string clock = sim.today().dateLabel() + "   " + timeOf(sim.clock) + "   /   " + sim.weather.conditions();
    c.rect({332, 16, 292, 44}, ink, 235);
    c.label({332, 16, 292, 44}, clock, 17, paper, true);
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
    const auto& shops = game.shops;
    if (shops.teaDistrict >= 0)
    {
        V2 door = shops.counter().point;
        int price = game.city.catalog[shops.teaItem()].price;
        float metres = (door - game.avatar.center).length() / Units;
        string status = !sim.openNow() ? sim.service() : to_string(cups) + " left   /   Tk " + to_string(price);
        if (phone)
        {
            float left = w - 374;
            c.sheet({left, 84, 348, 400});
            c.rect({left + 10, 94, 328, 80}, teal);
            c.label({left + 26, 100, 296, 38}, game.household.profile.name, 24, paper);
            c.label({left + 26, 138, 296, 26}, clock, 16, mint);
            c.label({left + 26, 182, 296, 40}, "Tk " + to_string(funds) + "     /     Milk tea in bag   " + to_string(teas), 19);
            c.label({left + 26, 226, 296, 32}, "Road 5 tong    " + to_string(int(metres)) + " m", 20, teal);
            c.label({left + 26, 258, 296, 28}, status, 17);
            c.label({left + 26, 286, 296, 28}, "Next batch   " + timeOf((sim.clock / 60 + 1) * 60), 17);
            c.label({left + 26, 331, 296, 32}, "Energy   " + to_string(energy) + " / 100", 18);
            c.label({left + 26, 363, 296, 32}, resting() ? "Resting" : "R   Rest for one game minute", 17, teal);
            c.label({left, 425, 348, 32}, "P   Close phone", 17, ink, true);
        }
        else if (metres < 250)
        {
            c.rect({18, 70, 300, 62}, ink, 224);
            c.label({32, 74, 276, 26}, "Road 5 tong    " + to_string(int(metres)) + " m", 17, mint);
            c.label({32, 100, 276, 26}, (game.avatar.counterReach && sim.openNow() && cups ?
                    "T   Buy milk tea   /   " : "") + status, 16, paper);
            V2 tip = scene.project(at(door, game.city.streetHeight(door) + .64f)) * (1 / menus.ui);
            if (tip.X >= 0 && tip.Y >= 0 && tip.X < w && tip.Y < h)
                c.pin(tip, 34);
        }
    }
    int id = neighbour();
    string note = resting() ? "Resting   /   " + to_string((restUntil - lastTick + 15) / 16) + " seconds" :
                  scene.seconds < messageUntil ? message :
                  id >= 0 && !phone ? "F   Greet " + game.population.people[id].name : "";
    if (!note.empty())
    {
        c.rect({w / 2 - 320, h - 114, 640, 40}, ink, 232);
        c.label({w / 2 - 320, h - 114, 640, 40}, note, 17, mint, true);
    }
    c.rect({w - 626, h - 58, 608, 40}, ink, 232);
    c.label({w - 626, h - 58, 608, 40}, "G  Wave     V  Outfit     K  Colour     H  Hair     P  Phone     M  Map     Esc  Leave",
            16, paper, true);
}
} // namespace Dhaka
