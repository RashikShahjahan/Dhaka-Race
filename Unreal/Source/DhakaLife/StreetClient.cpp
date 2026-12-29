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
    if (unit || game.avatar.ride)
        return -1;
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
void StreetClient::receive(int64_t tick, int64_t ack, const vector<Walker>& players, int room)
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
    if (unit != room)
    {
        unit = room;
        game.avatar.inside = prediction.inside = unit != 0;
        history.clear();
        nearby.clear();
        building = map = phone = false;
        game.avatar.homeYaw = 0;
        if (unit)
        {
            selected = unit;
            game.avatar.home.pos = at(self.position);
            environment(tick, {});
        }
        else
            game.avatar.center = self.position;
    }
    if (game.avatar.ride != self.ride)
    {
        history.clear();
        game.avatar.center = self.position;
        game.avatar.ride = self.ride;
        game.avatar.seat = self.seat;
        game.avatar.zoom = self.ride == Transit::Express ? 2.6f : self.ride ? 1.65f : .56f;
        transportPanel = building = map = phone = false;
        if (!self.ride)
            notify("Back on the pavement   /   Z   Transport");
    }
    gate = !self.ride && !unit && Housing::atGate(self.position);
    game.household.looks[0] = self.look;
    // A predicted sprint can reach the door several ticks before the
    // server. Offer a purchase only from the last confirmed position.
    game.avatar.counterReach = !self.ride && !unit && game.shops.teaDistrict >= 0 && game.shops.atCounter(self.position);
    const int day = game.sim.clock / 1440;
    game.sim.clock = 480 + int(tick / ServerClock::TicksPerMinute);
    game.sim.fraction = float(tick % ServerClock::TicksPerMinute) / ServerClock::TicksPerMinute;
    game.sim.weather = weatherAt(game.sim.clock + double(game.sim.fraction));
    if (lastTick < 0 || day != game.sim.clock / 1440)
        game.population.planDay();

    acknowledged = ack;
    while (!history.empty() && history.front().sequence <= ack)
        history.pop_front();
    if (unit)
    {
        prediction.home.pos = at(self.position);
        prediction.home.facing = self.heading + 180;
    }
    else
        prediction.center = self.position;
    prediction.velocity = self.velocity;
    prediction.heading = self.heading;
    prediction.walking = self.walking;
    predictedWave = self.wave;
    if (!self.ride)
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
    const bool paused = transportPanel || a.ride || building || map || phone || resting();
    auto& yaw = unit ? a.homeYaw : a.yaw;
    if (!paused)
        yaw += input.Turn * dt * 90;
    V2 f = forward(yaw);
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
        if (!a.ride)
            command.apply(prediction, game.transport, predictedWave);
        send(command);
    }
    // Smooth only the displayed position. Never feed a visual correction
    // back into the next collision test or move the private camera on ack.
    V2 error = unit ? prediction.home.pos.flat() - a.home.pos.flat() : prediction.center - a.center;
    V2 correction = error * (error.length() > .65f ? 1.f : 1 - std::exp(-32 * dt));
    if (unit)
    {
        a.home.pos = a.home.pos + at(correction);
        a.home.facing = prediction.home.facing;
    }
    else
        a.center = a.center + correction;
    a.velocity = prediction.velocity;
    a.walking = prediction.walking;
    a.heading = prediction.heading;
    if (a.ride)
    {
        a.yaw += std::remainder(a.heading - a.yaw, 360.f) * (1 - std::exp(-9 * dt));
        for (auto& v : game.transport.traffic)
            if (v.route == Transit::StreetBase + a.ride)
            {
                v.pos = a.center;
                v.dir = forward(a.heading);
            }
    }
    a.gesture = Clip::Wave;
    a.gestureYaw = a.heading;
    a.gestureUntil = predictedWave ? game.scene.seconds + dt + .1f : 0;
    game.scene.visitors.clear();
    for (auto& [id, remote] : nearby)
    {
        Walker pose = remote.target;
        if (pose.ride)
            continue;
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

void StreetClient::selectGuest(bool nextPlayer, bool nextKey)
{
    auto select = [](int current, const vector<int>& ids, bool cycle)
    {
        if (ids.empty())
            return 0;
        auto found = std::find(ids.begin(), ids.end(), current);
        if (found == ids.end() || (cycle && ++found == ids.end()))
            return ids.front();
        return *found;
    };
    vector<int> candidates, issued;
    if (gate)
        for (const auto& [id, remote] : nearby)
            if (Housing::atGate(remote.target.position))
                candidates.push_back(id);
    for (const auto& guest : homes.keys)
        issued.push_back(guest.id);
    invitee = select(invitee, candidates, nextPlayer);
    key = select(key, issued, nextKey);
}

void StreetClient::drawBuilding()
{
    using namespace Ui;
    using namespace Housing;
    Canvas c{game.menus, game.scene.screen.X / game.menus.ui - 502, 76};
    c.sheet({0, 0, 480, 492});
    c.heading({22, 15, 318, 40}, "Road 5 apartments", Icon::Home);
    c.label({336, 15, 122, 40}, "Tk " + to_string(funds), 18, teal, true);
    const char* status[] = {"Available", "Locked", "Guest", "Guest + decor", "Your lease"};
    for (int i = 0; i < Flats; ++i)
    {
        float x = 20 + 148 * i;
        bool active = i + 1 == selected;
        c.rect({x, 64, 142, 62}, active ? teal : mint);
        c.label({x, 66, 142, 30}, door(i + 1), 21, active ? paper : ink, true);
        c.label({x, 96, 142, 26}, status[homes.access[i]], 15, active ? mint : teal, true);
    }
    float y = 140;
    auto line = [&](string text, int colour = ink)
    {
        c.label({26, y, 430, 28}, text, 17, colour);
        y += 32;
    };
    auto access = homes.access[selected - 1];
    if (unit)
        line("X   Return to the street", teal);
    else if (!gate)
        line("Walk to the gate   /   " + to_string(int((game.avatar.center - entrance()).length() / Units)) + " m", teal);
    else if (access >= Housing::Visit)
        line("Enter   Go inside " + door(selected), teal);
    if (access == Vacant)
    {
        line("Rent   Tk " + to_string(Daily) + " per game day");
        line("First two days free. Bills stop at three days.");
        line("Rent accrues while away. Pay manually.");
        line("You keep your flat and belongings.");
        if (homes.owned)
            line("One lease per character", teal);
        else if (gate)
            line("L   Accept lease for " + door(selected), teal);
    }
    else if (access == Locked)
        line("Ask the leaseholder for a key at the gate.");
    else if (access == Owner)
    {
        line("Day " + to_string(homes.days + 1) + "   /   Tk " + to_string(homes.daily) + " daily   /   First two days free");
        line("Due   Tk " + to_string(homes.due) + "   /   Limit   Tk " + to_string(homes.daily * Cap) +
             (homes.due ? "     Y   Pay" : ""), teal);
        line("Milk tea    Pantry " + to_string(homes.pantry) + " / 12     Bag " + to_string(teas));
        if (unit)
            line("J   Store tea      U   Take tea");
        else if (gate && invitee)
        {
            line("N   Choose guest    " + nearby.at(invitee).target.name + " #" + to_string(invitee));
            line("I   Visit only      O   Visit and decorate", teal);
        }
        else if (gate)
            line("Meet a guest at the gate to issue a key.");
        for (const auto& guest : homes.keys)
            if (guest.id == key)
            {
                line("K   Key #" + to_string(key) + "    " + guest.name);
                line(string(guest.decorate ? "Visit and decorate" : "Visit only") + "      R   Revoke key", teal);
            }
    }
    else
        line("Guest key   /   The pantry is private.");
    if (unit && access >= Decorate)
        line("F   Change fabrics      T   Toggle bedside rug", teal);
    c.rect({16, 438, 448, 38}, ink);
    c.label({16, 438, 448, 38}, unit ? "B   Close" : "1   2   3    Select a flat         B   Close", 17, paper, true);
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
    if (!unit)
        menus.minimap();
    if (transportPanel || game.avatar.ride)
        drawTransport();
    for (const auto& other : scene.visitors)
    {
        V2 p = scene.project(at(other.position, unit ? 2.05f : game.city.streetHeight(other.position) + .42f)) * (1 / menus.ui);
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
        else if (!unit && !building && !transportPanel && !game.avatar.ride && metres < 250)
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
    if (building)
    {
        if (!unit && !gate)
        {
            const auto door = Housing::entrance();
            auto tip = scene.project(at(door, game.city.streetHeight(door) + .7f)) * (1 / menus.ui);
            if (tip.X >= 0 && tip.Y >= 0 && tip.X < w && tip.Y < h)
                c.pin(tip, 36);
        }
        drawBuilding();
    }
    else if (!transportPanel && !phone && (gate || unit))
    {
        c.rect({18, 142, 300, 42}, ink, 230);
        c.label({32, 142, 276, 42}, unit ? "Flat " + Housing::door(unit) + "    B  Home    X  Exit" :
                "B   Road 5 apartments", 18, mint);
    }
    int id = neighbour();
    string note = resting() ? "Resting   /   " + to_string((restUntil - lastTick + 15) / 16) + " seconds" :
                  scene.seconds < messageUntil ? message :
                  id >= 0 && !phone && !building && !transportPanel ? "F   Greet " + game.population.people[id].name : "";
    if (!note.empty())
    {
        c.rect({w / 2 - 320, h - 114, 640, 40}, ink, 232);
        c.label({w / 2 - 320, h - 114, 640, 40}, note, 17, mint, true);
    }
    if (!building && !phone && !transportPanel && !game.avatar.ride)
    {
        string controls = "G  Wave     V  Outfit     K  Colour     H  Hair     P  Phone     B  Home";
        controls += unit ? "     X  Exit flat" : "     M  Map     Z  Travel";
        c.rect({w - 724, h - 58, 706, 40}, ink, 232);
        c.label({w - 724, h - 58, 706, 40}, controls + "     Esc  Leave", 16, paper, true);
    }
}
} // namespace Dhaka

namespace Dhaka
{
void StreetClient::drawTransport()
{
    using namespace Ui;
    using namespace Transit;
    const auto& a = game.avatar;
    const auto& r = travel;
    float w = game.scene.screen.X / game.menus.ui;
    Canvas c{game.menus, w - 470, 78};
    auto timer = [](int seconds)
    {
        int real = (seconds * 8 + 59) / 60;
        return to_string(real / 60) + ":" + (real % 60 < 10 ? "0" : "") + to_string(real % 60);
    };
    float y = 64;
    auto row = [&](const string& text, int colour = ink)
    {
        c.label({22, y, 402, 32}, text, 17, colour);
        y += 34;
    };
    if (a.ride)
    {
        c.sheet({0, 0, 448, 182});
        c.heading({20, 12, 408, 40}, "To " + name(r.destination), Icon::Bus);
        if (a.ride == Sedan)
        {
            string guest = "Guest seat open";
            if (r.passenger)
            {
                guest = "Travelling together";
                for (const auto& [id, other] : nearby)
                    if (other.target.ride == Sedan)
                        guest = "With " + other.target.name;
            }
            row(string(a.seat == 1 ? "Driver" : "Guest") + "   /   " + guest);
            row(r.arrived ? (a.seat == 1 ? "Enter   Park and get out" : "X   Get out") :
                r.moving ? "Arrival in " + timer(r.remaining) :
                a.seat == 1 ? "Enter   Depart     X   Get out" : "Waiting for driver     X   Get out", teal);
        }
        else
        {
            row(a.ride == Cycle ? "Hired rickshaw" : "Bus seat " + to_string(a.seat) + "   /   Residents " + to_string(r.residents));
            row("Arrival in " + timer(r.remaining), teal);
        }
        row("Wallet   Tk " + to_string(funds) + "       Esc   Leave server");
        return;
    }
    auto location = [](int stop) -> string { return stop ? name(stop) : "In transit"; };
    c.sheet({0, 0, 448, 394});
    c.heading({20, 12, 408, 40}, name(r.nearest) + " to " + name(3 - r.nearest), Icon::Bus);
    if (r.stop)
        row("At the stop   /   Wallet Tk " + to_string(funds), teal);
    else
    {
        row("Walk to " + name(r.nearest) + "   /   " + to_string(int((r.platform - a.center).length() / Units)) + " m", teal);
        auto tip = game.scene.project(at(r.platform, .7f)) * (1 / game.menus.ui);
        if (tip.X > 0 && tip.X < w - 478 && tip.Y > 0 && tip.Y < game.scene.screen.Y / game.menus.ui)
            Canvas{game.menus}.pin(tip, 36);
    }
    row("Sedan   /   " + location(r.car));
    row(!r.claimed ? "1   Claim sedan and take the wheel" : r.mine ? "1   Drive your sedan" : "Only the owner can drive");
    row(r.driver && !r.moving && !r.passenger ? "2   Take the guest seat" : r.passenger ? "Guest seat taken" : "Wait for the driver", teal);
    row("3   Rickshaw   /   Tk " + to_string(r.hire) + "   /   " + location(r.cycle));
    row("4   Bus   /   Tk " + to_string(r.fare) + "   /   " + to_string(r.free) + " seats free");
    row((r.bus == r.nearest ? "Bus leaves in " : "Next bus in ") + timer(r.seconds), teal);
    row("Board within 10 m of the stop.");
    c.rect({16, 340, 416, 38}, ink);
    c.label({16, 340, 416, 38}, "Z   Close and walk", 17, paper, true);
}
}
