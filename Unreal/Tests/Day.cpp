#include "Banasree.h"
#include "StreetDetail.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

// Drive the native game with the same inputs as the Road 5 replay. The
// harness aims the camera and chooses real menu entries. Only Game moves
// the player, charges the wallet and advances the clock after setup.
struct Day
{
    Game g;
    Player& a = g.avatar;
    Household& h = g.household;
    bool invited = false;
    int guest = -1;
    V2 parked{};
    int parkingTime = 0;
    int paidFare = 0;
    int warmed = 0, demand = 0, burst = 0;

    void key(int k) { g.event({1440, 900, 1, k}); }

    void tick(float dt = .1f, float vertical = 0, float horizontal = 0, bool sprint = false)
    {
        Request r{1440, 900};
        r.Dt = dt;
        r.Vertical = vertical;
        r.Horizontal = horizontal;
        r.Sprint = sprint;
        int previous = g.city.nextRoad;
        V2 from = a.center;
        g.tick(r);
        if (a.driving && !a.previewing && !g.scene.camera.Ortho)
        {
            // Model the Mac renderer's one-owner warmup without invoking
            // Unreal. A cold cache, sudden zoom or teleport can still miss.
            int onDemand = g.city.nextRoad - previous;
            demand += onDemand;
            V2 motion = a.center - from;
            int built = onDemand;
            if (motion.length() > .0001f && motion.length() < 1.f)
                if (Block* tile = nextRoadTile(g.city.blocks, a.center, motion, a.zoom))
                {
                    assert(!tile->road);
                    g.city.roadMesh(*tile);
                    tile->lastDraw = g.city.roadFrame - 1;
                    g.city.cachedRoads.push_back(tile);
                    ++warmed;
                    ++built;
                }
            burst = std::max(burst, built);
        }
        if (g.notices.news.find("Dinner tonight") != string::npos)
            invited = true;
    }

    void waitUntil(int minute, float dt)
    {
        for (int n = 0; n < 1440 && g.sim.clock % 1440 < minute; ++n)
            tick(dt);
        assert(g.sim.clock % 1440 >= minute);
    }

    void note(const string& msg)
    {
        V2 p = a.center * (1 / Units);
        std::cerr << g.sim.clock % 1440 << " " << msg << " " << p.X << "," << p.Y << " rain " << g.sim.weather.rain
                  << " Tk " << h.budget.funds << "\n";
    }

    void click(const string& prefix)
    {
        tick(0);
        for (const auto& label : g.menus.labels)
            if (label.caption.starts_with(prefix))
            {
                Request e{};
                e.X = label.Area.X + label.Area.W * .5f;
                e.Y = label.Area.Y + label.Area.H * .5f;
                e.Kind = 2;
                g.event(e);
                e.Kind = 4;
                g.event(e);
                return;
            }
        for (auto& label : g.menus.labels)
            std::cerr << label.caption << "\n";
        throw std::runtime_error("Missing " + prefix);
    }

    Choice choose(Verb verb, int id = -2)
    {
        tick(0);
        auto& actions = g.actions.menu.actions;
        for (int i = 0; i < int(actions.size()); ++i)
        {
            Choice c = actions[i];
            if (c.verb == verb && (id == -2 || c.index == id))
            {
                g.actions.choose(i);
                return c;
            }
        }
        for (const auto& c : actions)
            std::cerr << c.label << "\n";
        throw std::runtime_error("Missing action " + to_string(int(verb)) + " at " + g.actions.prompt.title);
    }

    void move(V2 goal, float tolerance = .10f)
    {
        for (int i = 0; i < 180; ++i)
        {
            V2 p = a.inside ? a.home.pos.flat() : a.room ? a.room.pos : a.center;
            auto v = goal - p;
            if (v.length() < tolerance)
            {
                tick();
                return;
            }
            V2 f = forward(a.inside ? a.homeYaw : a.room ? a.room.angle : a.yaw);
            tick(.08f, v.unit().dot(f), v.unit().dot(f.side()));
            if (i == 179)
                std::cerr << "stuck " << p.X << "," << p.Y << " to " << goal.X << "," << goal.Y << " "
                          << g.actions.prompt.title << "\n";
        }
        throw std::runtime_error("Walking");
    }

    void flat(float x, float z)
    {
        assert(a.inside);
        move({x, -z});
    }

    void use(const string& title)
    {
        if (g.homePrompt().title != title)
            throw std::runtime_error("Expected " + title + ", found " + g.homePrompt().title);
        key(6);
    }

    void activity(Task task)
    {
        auto& player = h.family[h.selected];
        assert(player.current() && player.current()->kind == task);
        for (int i = 0; player.current() && i < 500; ++i)
            tick(.25f);
        assert(!player.current());
    }

    void morning()
    {
        key(2);
        flat(-.8f, -1.48f);
        flat(-2, -1.48f);
        flat(-4.1f, 0);
        use("Take shower");
        activity(Shower);
        key(19);
        click("Jade");
        key(19);
        assert(h.looks[h.selected].dye == 5);
        flat(-3, 2.3f);
        use("Cook at stove");
        choose(Verb::Prepare, -1);
        float hunger = h.family[h.selected].food;
        activity(Cook);
        assert(h.family[h.selected].food > hunger);
        flat(.16f, 2.3f);
        flat(.16f, 3);
        use("Open apartment door");
        flat(.16f, 6);
        flat(2.2f, 6);
        flat(2.2f, 9);
        use("Lift to ground floor");
        for (int i = 0; i < 25; ++i)
            tick();
        assert(a.home.pos.Y == a.home.ground);
        flat(2.2f, 13.3f);
        flat(0, 13.3f);
        flat(0, 14);
        use("Open street gate");
        for (int i = 0; a.inside && i < 20; ++i)
            tick(.1f, 1);
        assert(a.onFoot());
        note("gate");
    }

    void enter(const Prompt& door)
    {
        auto yaw = g.city.sites[door.id].yaw;
        if (g.actions.prompt.id != door.id)
            move(door.point - forward(yaw) * .18f, .045f);
        a.yaw = yaw;
        tick();
        if (g.actions.prompt.id != door.id)
            throw std::runtime_error("Wrong door " + g.actions.prompt.title);
        key(6);
        assert(a.room.site == door.id && a.room.sign == door.sign);
        tick();
    }

    void table()
    {
        move({0, 1.55f});
        move({-2, 1.55f});
        assert(g.actions.prompt.kind == Target::Table);
        key(6);
    }

    void tea()
    {
        const auto& door = g.city.guideDoor({g.city.home, true});
        enter(door);
        table();
        guest = a.room.patron;
        assert(guest >= 0);
        int drink = g.city.suppliers[g.city.home].drink;
        int stock = g.shops.remainingStock(door, drink), cash = h.budget.funds;
        auto cup = choose(Verb::Eat, drink);
        assert(cup.price == 20 && h.budget.funds == cash - cup.price &&
               g.shops.remainingStock(door, drink) == stock - 1);
        // Keep the original two unpaused frames before the road replay.
        tick();
        tick();
        key(20);
        assert(g.actions.menu.target.kind == Target::Resident && g.actions.menu.target.id == guest);
        click("Introduce yourself");
        click("Exchange numbers");
        assert(g.player.met.at({h.selected, guest}).exchanged == g.sim.clock);
        // Linger over tea while a bus passes the parked car.
        for (int i = 0; i < 60; i++)
            tick(.2f);
        click("Exit to street");
        note("tea with " + g.population.people[guest].name);
    }

    void board()
    {
        auto& car = g.player.sedan;
        // Cross the pavement after the first wave of dry traffic.
        if (g.sim.weather.rain < .5f)
            for (int i = 0; i < 15; ++i)
                tick(.2f);
        move(car.pos + car.dir.side() * .37f, .055f);
        key(8);
        assert(a.driving);
        note("board");
    }

    void drive()
    {
        auto& car = g.player.sedan;
        auto& city = g.city;
        auto pos = [&]() { return car.pos * (1 / Units); };
        auto steering = [&]() { return std::remainder(car.dir.yaw() - Banasree::axis(1).yaw(), 360.f); };
        // Let the approaching rickshaw clear the dry junction. In the
        // monsoon we can pull out first and cruise more slowly.
        bool raining = g.sim.weather.rain > .5f;
        if (!raining)
            for (int i = 0; i < 15; ++i)
                tick(.2f);
        // Back onto Avenue 03, then pull forward to head west on Road 5.
        for (int i = 0; i < 140 && steering() < 86; ++i)
        {
            float dist = (pos() - Banasree::Junction).dot(Banasree::axis(1));
            float right = (pos() - Banasree::Junction).dot(Banasree::axis(1).side());
            float correction = std::clamp((steering() + (1.6f - right) * 9.f) / 25.f, -1.f, 1.f);
            tick(.2f, -1, dist > 8.5f && steering() < 10 ? correction : -1);
        }
        assert(steering() >= 86);
        for (int i = 0; i < 40 && steering() > 0 && steering() < 165; ++i)
            tick(.15f, .35f, 1);
        assert(steering() >= 165);
        auto lake = std::find_if(city.places.begin(), city.places.end(),
                                 [](const Place& p) { return p.name == "Hatirjheel"; });
        assert(lake != city.places.end());
        auto route = city.path(city.closest(Banasree::Junction), city.closest(lake->point));
        vector<V2> road;
        for (int n : route.nodes)
        {
            V2 p = city.nodes[n];
            // Follow the curve through the divided junction in map metres.
            // The shortest graph path turns too sharply here for the sedan.
            if (n == 20908)
            {
                road.insert(road.end(), {{2269, 3750},
                                         {2295, 3701},
                                         {2300, 3687},
                                         {2311, 3664},
                                         {2313, 3643},
                                         {2313, 3602},
                                         {2304, 3579}});
                continue;
            }
            if (p.X > 2250 && p.X < 2400 && p.Y < 3740 && p.Y > 3559)
                continue;
            road.push_back(p);
            if (n == 15359)
                break; // waterfront parking before the bend
        }
        int stall = 0;
        for (size_t j = 1; j < road.size(); ++j)
        {
            // Yield after turning out in dry traffic and again before
            // the sharp left. Keep the clock and all queues running.
            int yieldTicks = j == 7 ? 115 : j == 1 && !raining ? 65 : 0;
            for (int i = 0; i < yieldTicks; ++i)
                tick(.2f);
            auto axis = (road[j] - road[j - 1]).unit();
            for (int i = 0; i < 500; ++i)
            {
                float left = (road[j] - pos()).dot(axis);
                if (left < 1)
                    break;
                V2 aim = road[j] - axis * std::max(0.f, left - 9);
                if (left < 9 && j + 1 < road.size())
                    aim = aim + (road[j + 1] - road[j]).unit() * (9 - left);
                // Give oncoming cars room on Road 5 and at the bend.
                // The queue on the last approach only forms in the dry.
                float lane = j >= 21 ? -5.f : j == 1 || j == 10 ? -2.6f : -2.25f;
                if (j == 12 || j == 13)
                    lane = raining ? -2.6f : 4.12f;
                aim = aim + axis.side() * lane;
                float delta = std::remainder((aim - pos()).yaw() - car.dir.yaw(), 360.f);
                float target = std::min(raining ? 8.f : 14.f, std::sqrt(8 * left + 16));
                float pedal = std::min(1.f, target / (16 * g.sim.weather.trafficFactor()));
                tick(.2f, pedal, std::clamp(delta / 32.f, -1.f, 1.f));
                if (car.driver.velocity == 0)
                    ++stall;
                else
                    stall = 0;
                if (stall > 85 || i == 499)
                {
                    for (auto& v : g.transport.traffic)
                        if ((v.pos - car.pos).length() < 1.7f)
                            std::cerr << "car " << v.model << " " << v.pos.X / Units << "," << v.pos.Y / Units << " " << v.dir.yaw()
                                      << " vel " << v.driver.velocity << "\n";
                    note("stuck " + to_string(j) + " yaw " + to_string(car.dir.yaw()) + " to " +
                         to_string(road[j].X) + "," + to_string(road[j].Y));
                    throw std::runtime_error("drive");
                }
            }
        }
        for (int i = 0; i < 25; ++i)
            tick(.2f);
        key(8);
        assert(!a.driving);
        parked = car.pos;
        parkingTime = g.sim.clock;
        note("parked " + city.places[city.nearestDistrict(a.center)].name);
        assert(invited && city.places[city.nearestDistrict(a.center)].name == "Hatirjheel");
    }

    void street(V2 goal, float radius)
    {
        float best = (goal - a.center).length();
        int stuck = 0;
        for (int i = 0; i < 1000; ++i)
        {
            auto diff = goal - a.center;
            if (diff.length() < radius)
                return;
            // A temporary obstruction can keep us off a junction centre.
            // Relax the intermediate waypoint only, never the final door.
            if (stuck > 8 && diff.length() < 1.f && radius > .4f)
                return;
            // Give the walker enough time to get around a bus or van
            // before trying the other side of a stopped queue.
            float angle = stuck > 8 ? (stuck % 220 < 115 ? 77.f : -77.f) : 0;
            a.yaw = diff.yaw() + angle;
            tick(.1f, 1, 0, true);
            float remaining = (goal - a.center).length();
            if (remaining < best - .01f)
            {
                best = remaining;
                stuck = 0;
            }
            else if (++stuck > 230)
            {
                note("stuck walking to " + to_string(goal.X / Units) + "," + to_string(goal.Y / Units));
                throw std::runtime_error("walk");
            }
        }
        throw std::runtime_error("walk timeout");
    }

    void walkTo(V2 destination)
    {
        auto& c = g.city;
        auto r = c.path(c.closest(a.center * (1 / Units)), c.closest(destination * (1 / Units)));
        for (int node : r.nodes)
            street(c.nodes[node] * Units, .43f);
        street(destination, .29f);
        for (int i = 0; i < 5; ++i)
            tick();
        note("walked");
    }

    void pin(const string& name)
    {
        key(10);
        for (char ch : name)
            g.event({1440, 900, 6, ch});
        click("Pin destination");
    }

    void afternoon()
    {
        pin("hatirjheel");
        assert(g.menus.waypointName == "Hatirjheel");
        walkTo(g.menus.waypoint);
        key(4);
        waitUntil(735, .2f);
        key(2);
        pin("rampura");
        assert(g.menus.waypointName == "Rampura");
        const auto rampura = g.menus.waypoint;
        key(17);
        click("Messages");
        click("Acquaintances");
        click(g.population.people[guest].name);
        click("Dinner plans");
        auto venue = g.menus.directory.at(0);
        click(venue.title);
        assert(g.player.dinner.guest == guest);
        note("booked " + venue.title);
        key(5);
        bool ride = false;
        for (auto& c : g.actions.menu.actions)
            if (c.label == "Rampura")
                ride = true;
        assert(ride == (g.sim.weather.rain < .1f));
        if (ride)
        {
            choose(Verb::Quote, a.dest);
            auto fare = choose(Verb::Ride);
            paidFare = fare.price;
            note("fare " + to_string(fare.price));
            for (int n = 0; n < 1500 && (a.inVehicle() || a.transfer); ++n)
                tick(.25f);
            assert(a.onFoot());
            note("arrival");
        }
        else
        {
            key(7);
            walkTo(rampura);
        }
        walkTo(venue.point - forward(g.city.sites[venue.id].yaw) * .25f);
        enter(venue);
        int arrival = g.player.dinner.player;
        assert(arrival >= g.sim.clock - 1 && arrival <= g.sim.clock);
        note("at restaurant");
        table();
        choose(Verb::WaitDinner);
        assert(g.sim.clock == g.player.dinner.arrival);
        tick();
        key(6);
        int cash = h.budget.funds;
        const auto& menu = g.actions.menu.actions;
        auto dish = std::find_if(menu.begin(), menu.end(), [&](const Choice& c)
                                 { return c.verb == Verb::Eat && g.city.catalog[c.index].category == "meal"; });
        assert(dish != menu.end());
        auto meal = choose(Verb::Eat, dish->index);
        auto bill = choose(Verb::Treat);
        auto& receipt = g.player.receipt;
        assert(receipt.player == arrival && receipt.guest == guest && receipt.meal == meal.index);
        assert(receipt.paid == 2 * meal.price && bill.price == cash - h.budget.funds);
        assert(a.room.table == -1 && a.room.serving == meal.index);
        note("dinner " + meal.label + " for two, Tk " + to_string(bill.price) + ", guest arrival " +
             to_string(receipt.arrival % 1440));
        click("Exit to street");
    }

    void home()
    {
        auto& c = g.city;
        Prompt market;
        float distance = 1e9f;
        for (int i = 0; i < int(c.sites.size()); ++i)
        {
            const auto& site = c.sites[i];
            if (site.model > 20 || (site.point - h.profile.entrance).length() > distance)
                continue;
            for (int j = 0; j < int(c.stores[site.model].size()); ++j)
            {
                const auto& shop = c.shopAt(i, j);
                if (shop.name != "NATUN BAZAAR")
                    continue;
                distance = (site.point - h.profile.entrance).length();
                market = {Target::Store, i, j, c.shopDoor(i, j), distance, shop.name};
            }
        }
        assert(market.id >= 0);
        walkTo(market.point - forward(c.sites[market.id].yaw) * .25f);
        enter(market);
        move({0, -.28f});
        key(6);
        for (auto id : {"rice", "broiler"})
        {
            auto& stock = c.shopAt(market.id, market.sign).stock;
            auto item = std::find_if(stock.begin(), stock.end(), [&](int k) { return c.catalog[k].id == id; });
            assert(item != stock.end());
            int cash = h.budget.funds;
            auto purchase = choose(Verb::Pack, *item);
            assert(h.bag.back() == *item && cash - h.budget.funds == purchase.price);
        }
        key(7);
        click("Exit to street");
        note("groceries");
        street(h.profile.entrance, .2f);
        tick();
        use("Enter home gate");
        assert(a.inside);
        flat(0, 5.7f);
        flat(.15f, 4.7f);
        use("Open apartment door");
        flat(.15f, 2.3f);
        flat(-3, 2.3f);
        use("Cook at stove");
        auto shopping = h.bag;
        choose(Verb::StoreFood);
        assert(h.pantry == shopping && h.bag.empty());
        key(7);
        flat(.72f, 2.3f);
        flat(.72f, 0);
        flat(2.2f, 0);
        flat(2.2f, 2);
        note("home");
        int cash = h.budget.funds;
        int bills = h.bills();
        waitUntil(1380, .25f);
        use("Sleep in bed");
        key(17);
        click("Careers");
        click("Practice design");
        auto& member = h.family[h.selected];
        assert(member.queue.size() == 2 && member.queue.front().kind == Sleep);
        for (int i = 0; i < 420; ++i)
            tick(.25f);
        assert(member.current() && member.current()->kind == Learn && member.energy > 99);
        note("awake");
        assert(h.budget.funds == cash - bills);
    }

    void reload(const string& data, const string& file)
    {
        assert(g.sim.clock / 1440 == parkingTime / 1440 + 1);
        assert(g.sim.clock % 1440 == 360 && a.inside && !a.home.hall());
        assert((g.player.sedan.pos - parked).length() < .001f);
        assert(h.budget.funds == 2500 - 20 - paidFare - g.player.receipt.paid - 385 - 908);
        g.saves.saveFile = file;
        assert(g.save());
        Game next;
        next.start(data, file);
        auto& player = next.household;
        assert(player.solo() && player.selected == h.selected && next.sim.clock == g.sim.clock);
        assert(next.avatar.inside && !next.avatar.home.hall() && player.profile.district == h.profile.district);
        assert((player.profile.entrance - h.profile.entrance).length() < .001f);
        auto plan = player.family[player.selected].current();
        assert(player.looks[player.selected].dye == 5 && plan && plan->kind == Learn);
        assert(player.pantry == h.pantry && player.pantry.size() == 2 && player.bag.empty());
        assert(player.budget.funds == h.budget.funds);
        assert((next.player.sedan.pos - parked).length() < .001f && !next.avatar.driving);
        auto key = std::make_pair(h.selected, guest);
        const auto& contact = next.player.met.at(key);
        assert(contact.exchanged == g.player.met.at(key).exchanged && contact.dinners == 1);
        assert(contact.affinity == g.player.met.at(key).affinity);
        const auto& before = g.player.receipt;
        const auto& after = next.player.receipt;
        assert(after.guest == guest && after.meal == before.meal && after.paid == before.paid);
        assert(after.player == before.player && after.arrival == before.arrival && after.site == before.site);
        note("reload passed");
    }

    void decline(const string& data)
    {
        g.start(data);
        g.menus.setup.begin(g);
        click("Woman");
        h.profile.name = "Farah";
        for (int i : g.menus.setup.districts)
            if (g.city.places[i].name == "Adabar")
                h.profile.district = i;
        g.menus.setup.finish(g);
        assert(h.selected == 0 && g.city.places[g.city.home].name == "Adabar");
        morning();
        tea();
        key(4);
        waitUntil(670, .2f);
        assert(invited);
        key(2);
        key(17);
        click("Messages");
        click("Acquaintances");
        click(g.population.people[guest].name);
        click("Dinner plans");
        click("Not tonight");
        assert(g.player.dinner.guest < 0);
        street(h.profile.entrance, .18f);
        tick();
        use("Enter home gate");
        assert(a.inside);
        key(4);
        waitUntil(1240, .1f);
        key(17);
        click("Messages");
        click("Acquaintances");
        click(g.population.people[guest].name);
        const auto& contact = g.player.met.at({h.selected, guest});
        assert(!contact.dinners && contact.exchanged >= 0 && g.player.dinner.guest < 0);
        assert(g.population.people[guest].activity != Visiting);
        note("declined dinner in Adabar");
    }

    void run(const string& data, const string& file, int day)
    {
        g.start(data);
        // Pick a monsoon date before character creation. Invalidate the
        // default morning commutes just as StreetReplay::begin does.
        if (day)
        {
            g.sim.clock += day * 1440;
            g.sim.weather = weatherAt(g.sim.clock);
            for (auto& person : g.population.people)
            {
                person.journey = {};
                person.commute = {};
            }
            g.transport.hired.clear();
        }
        g.menus.setup.begin(g);
        g.menus.setup.finish(g);
        if (day)
        {
            g.transport.commuteMinute(true);
            g.population.updatePeople();
        }
        morning();
        tea();
        board();
        assert(day ? g.sim.weather.rain > .9f : g.sim.weather.rain == 0);
        int departure = g.sim.clock;
        drive();
        std::cout << "G35 road tiles prepared " << warmed << ", on demand " << demand
                  << ", most in one driving tick " << burst << std::endl;
        assert(warmed > 0 && demand == 0 && burst == 1);
        note("drive minutes " + to_string(parkingTime - departure));
        afternoon();
        home();
        reload(data, file);
    }
};

int main(int argc, char** argv)
{
    assert(argc == 3);
    Day{}.decline(argv[1]);
    for (int day : {0, 58})
        Day{}.run(argv[1], argv[2], day);
}
