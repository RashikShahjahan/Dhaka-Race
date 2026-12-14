#include "Life.h"
#include <cstdio>
#include <fstream>
#include <iomanip>

namespace Dhaka
{
void Game::start(const string& data, const string& savePath, bool apartmentMode)
{
    loadData(data);
    buildUmbrellas();
    family[1].food = 74;
    family[1].social = 66;
    family[1].joy = 55;
    saveFile = savePath;
    explore(home);
    if (saveFile.empty() || !restore())
    {
        auto lives = initialLives();
        for (size_t i = 0; i < lives.size(); ++i)
            people[i].life = std::move(lives[i]);
        news = "A new morning by the Buriganga";
    }
    inside = apartmentMode;
    if (pending() >= 0)
        inside = true;
    if (inside)
        room = {};
    planDay();
    weather = weatherAt(clock);
    updatePeople();
    if (pending() >= 0)
        open(Panel::Encounter);
    if (music)
        sound("music", 1, true);
}
void Game::sound(string name, int channel, bool loop)
{
    cues.push_back({channel, channel == 1 ? .11f : .75f, loop, name});
}
void Member::clamp()
{
    for (auto* v : {&food, &energy, &clean, &social, &joy})
        *v = std::clamp(*v, 0.f, 100.f);
}
int Game::available() const
{
    int free = funds;
    for (const auto& r : family)
        for (const auto& p : r.queue)
            free -= p.cost;
    return free;
}
void Game::post(Account account, int amount)
{
    funds += amount;
    statements.front().amounts[size_t(account)] += amount;
    if (amount > 0 && overdue)
        settleBills();
}
void Game::settleBills()
{
    int payment = std::min(overdue, available());
    if (payment > 0)
    {
        overdue -= payment;
        funds -= payment;
        statements.front().amounts[size_t(Account::Bills)] -= payment;
    }
}
int Game::pending()
{
    for (int i = 0; i < 2; ++i)
        if (auto p = family[i].current(); p && p->pending)
            return i;
    return -1;
}
bool Game::waiting(int i)
{
    auto a = family[i].current(), b = family[1 - i].current();
    return a && b && a->station() != 6 && a->station() == b->station() &&
           (b->elapsed > 0 || (a->elapsed == 0 && i == 1));
}
Plan Game::make(Task kind, int target) const
{
    constexpr int durations[] = {35, 75, 420, 25, 50, 40, Economy::CommissionMinutes, 80, 35, 60, 30, 60, 35, 30};
    Plan p{kind, durations[kind], 0, target};
    if (kind == Tea)
    {
        const auto& item = catalog.at(target);
        p.cost = item.price + Economy::DeliveryFee;
        if (item.category == "drink")
            p.duration = 15;
    }
    if (kind == Trip || kind == Meal)
    {
        string key = "egg-rice";
        if (kind == Trip)
        {
            const auto& place = places.at(target);
            key = place.pastime == "Picnic" ? "paratha" : "milk-tea";
            p.duration +=
                int(std::ceil((places[home].point - place.point).length() * .006f * place.congestion(clock)));
        }
        for (auto& item : catalog)
            if (item.id == key)
                p.cost = item.price * (kind == Meal ? 2 : 1);
    }
    return p;
}
bool Game::add(int i, Plan p)
{
    auto& a = family[i];
    auto& b = family[1 - i];
    if (p.kind == Tea && (size_t(p.target) >= catalog.size() || !catalog[p.target].edible()))
        news = "Choose food or a drink for delivery";
    else if (b.current() && b.current()->shared())
        news = "Already spending time together";
    else if (p.shared() && ((a.current() && !a.current()->automatic) || (b.current() && !b.current()->automatic)))
        news = "Finish both routines first";
    else if (a.queue.size() >= 4)
        news = "The routine is full";
    else if (available() < p.cost)
        news = "Not enough unreserved money";
    else
    {
        if (a.current() && a.current()->automatic)
            a.queue.clear();
        if (p.shared())
            b.queue.clear();
        a.queue.push_back(p);
        news = "Added to plans";
        return true;
    }
    return false;
}
void Game::cancel(int i, int j)
{
    auto& q = family[i].queue;
    if (q.at(j).met)
        post(Account::Travel, -q[j].cost);
    q.erase(q.begin() + j);
    settleBills();
}
void Game::answer(bool chat)
{
    int i = pending();
    if (i < 0)
        return;
    auto& r = family[i];
    auto p = r.current();
    p->pending = false;
    int k = places[p->target].contact;
    if (chat)
    {
        r.social += 20;
        r.clamp();
    }
    else
        ++r.craft;
    r.friends[k] = std::min(100, r.friends[k] + (chat ? 25 : 12));
    news = contacts[k].name + "   " + to_string(r.friends[k]) + "/100 friendship";
    sound("", 2);
    open(pending() < 0 ? Panel::None : Panel::Encounter);
}
void Game::eat(int i, int product)
{
    auto& r = family[i];
    const auto& cat = catalog.at(product).category;
    r.food += cat == "drink" ? 9 : cat == "meal" ? 75 : 32;
    r.joy += 10;
    if (cat == "drink")
        r.energy += 18;
    r.clamp();
}

void Game::finish(int i, Plan p)
{
    auto& r = family[i];
    if (p.cost)
        post(p.kind == Trip ? Account::Travel : Account::Food, -p.cost);
    news = i ? "Rafi finished a plan" : "Maya finished a plan";
    switch (p.kind)
    {
    case Cook:
        r.food += 50 + std::min(25, 4 * r.cooking++);
        break;
    case Tea:
        eat(i, p.target);
        break;
    case Sleep:
        r.energy = 100;
        break;
    case Nap:
        r.energy += 33;
        break;
    case Shower:
        r.clean = 100;
        r.joy += 5;
        break;
    case Read:
        r.joy += 33;
        ++r.craft;
        break;
    case Music:
        r.joy += 50;
        break;
    case Learn:
        r.craft += 2;
        r.joy += 12;
        break;
    case Work:
    {
        int pay = r.pay() / (r.food < 12 || r.energy < 12 ? 2 : 1);
        post(Account::Work, pay);
        ++r.craft;
        r.joy -= 12;
        news = "Commission paid   +Tk " + to_string(pay);
        break;
    }
    case Chat:
    case Meal:
        for (auto& person : family)
        {
            person.social += 42;
            person.joy += 15;
            if (p.kind == Meal)
                person.food += 70;
            person.clamp();
        }
        bond = std::min(100, bond + (p.kind == Meal ? 15 : 9));
        news = "Household bond   " + to_string(bond) + "/100";
        break;
    case Call:
        r.social += 38;
        if (p.target >= 0)
        {
            r.friends[p.target] = std::min(100, r.friends[p.target] + 10);
            r.joy += 12;
        }
        break;
    case Garden:
        r.joy += 35;
        r.energy += 12;
        break;
    case Trip:
    {
        ++visits;
        r.joy += 45;
        r.social += 32;
        const auto& place = places[p.target];
        if (place.pastime == "Picnic" || place.pastime == "Tea with friends")
            r.food += 30;
        else
            r.craft += 2;
        news = "Back from " + place.name;
        break;
    }
    }
    if (upgrades & (1 << p.station()))
        r.joy += 12;
    sound(p.kind == Tea ? "sip" : p.kind == Cook ? "bite" : "chime");
}
void Game::minute(bool moveBuses, int onShift)
{
    if (pending() >= 0)
        return;
    if (moveBuses && !buses.empty())
        advanceTraffic(60, false);
    ++clock;
    weather = weatherAt(clock);
    if (clock % 1440 == 0)
    {
        finishResidentDay();
        sold.clear();
        overdue += Economy::DailyBills;
        settleBills();
        // Midnight closes the day that incurred the bills.
        std::move_backward(statements.begin(), statements.end() - 1, statements.end());
        statements.front() = {};
        bond = std::max(0, bond - 2);
        news = overdue ? "Bills due   Tk " + to_string(overdue) : "Daily bills paid   -Tk " + to_string(Economy::DailyBills);
        planDay();
    }
    for (int i = 0; i < 2; ++i)
    {
        auto& r = family[i];
        auto p = r.current(), other = family[1 - i].current();
        bool asleep = p && (p->kind == Sleep || p->kind == Nap) && !waiting(i);
        r.food -= asleep ? .032f : .1f;
        r.energy -= asleep ? 0 : .069f;
        r.clean -= .068f;
        r.social -= .048f;
        r.joy -= .052f;
        if (!p && i != onShift && autonomy && (!other || !other->shared()) && clock % 15 == 0)
        {
            constexpr Task leisure[] = {Read, Call, Garden};
            int hour = clock / 60 % 24;
            bool needsWork = hour >= 7 && hour < 19 && available() < 2 * Economy::DailyBills &&
                             std::none_of(family[1 - i].queue.begin(), family[1 - i].queue.end(),
                                          [](const Plan& plan) { return plan.kind == Work; });
            Task task = r.energy < 24                              ? Sleep
                        : r.food < 34                              ? Cook
                        : needsWork                                ? Work
                        : r.clean < 35                             ? Shower
                        : r.social < 36                            ? Call
                        : r.joy < 40                               ? Music
                        : clock % 240 == (i ? 15 : 135)            ? leisure[(clock / 240 + 1 - i) % 3]
                                                                   : Tea;
            if (task != Tea)
            {
                auto plan = make(task);
                plan.automatic = true;
                r.queue.push_back(plan);
            }
        }
        else if (p && !waiting(i))
        {
            ++p->elapsed;
            if (p->kind == Trip && p->elapsed > 5 && !p->met)
            {
                p->met = p->pending = true;
                selected = i;
                room = {};
                inside = true;
                open(Panel::Encounter);
            }
            else if (p->elapsed >= p->duration)
            {
                finish(i, *p);
                r.queue.erase(r.queue.begin());
            }
        }
        r.clamp();
    }
}
bool Game::launch()
{
    if (preview.nodes.empty() || preview.length() < 300 || buses.size() >= 6)
        return false;
    for (const auto& service : buses)
    {
        const auto& stops = service.route.nodes;
        if (std::minmax(stops.front(), stops.back()) == std::minmax(preview.nodes.front(), preview.nodes.back()))
        {
            news = "These stops already have a service";
            return false;
        }
    }
    int fee = launchFee();
    if (fee > available())
    {
        news = "Not enough unreserved money";
        return false;
    }
    post(Account::Routes, -fee);
    int riders = demand(preview.nodes.front());
    line = int(buses.size());
    buses.push_back({std::move(preview), 0, 1, riders});
    preview = {};
    planning = false;
    firstStop = -1;
    news = "Service launched";
    sound("chime");
    return true;
}
void Game::arrive(Bus& service)
{
    // The operator takes fuel and crew costs from fares first. Carry fractional
    // taka so frequent short hops cannot profit from rounding up each arrival.
    service.milliTaka += Economy::payoutMilliTaka(service.route.length(), service.riders);
    int pay = service.milliTaka / 1000;
    service.milliTaka %= 1000;
    service.earnings += pay;
    post(Account::Bus, pay);
    ++service.trips;
    service.sign = -service.sign;
    service.riders = demand(service.sign > 0 ? service.route.nodes.front() : service.route.nodes.back());
    service.driver = {};
    service.driver.dwell = 6;
}

// Stable, field-by-field save format. Never persist pointers, padding or cached paths.
bool Game::save() const
{
    if (saveFile.empty())
        return false;
    string tmp = saveFile + ".tmp";
    std::ofstream out(tmp);
    out << std::setprecision(9);
    auto put = [&](auto... fields)
    {
        ((out << fields << ' '), ...);
        out << '\n';
    };
    V2 position = riding >= 0 ? nearestSidewalk(center) : center;
    if (transfer.phase == Transfer::EnterRickshaw)
        position = places[transfer.destination].spawn;
    put("DhakaNative6", clock, funds, bond, selected, palette, upgrades, visits, autonomy, music, position.X,
        position.Y, yaw);
    for (auto& r : family)
    {
        put(r.food, r.energy, r.clean, r.social, r.joy, r.craft, r.cooking, r.queue.size());
        for (auto score : r.friends)
            put(score);
        for (auto& p : r.queue)
            put(int(p.kind), p.duration, p.cost, p.target, p.elapsed, p.automatic, p.met, p.pending);
    }
    put(buses.size());
    for (auto& b : buses)
        put(b.route.nodes.front(), b.route.nodes.back(), b.distance, b.sign, b.riders, b.earnings, b.trips);
    put(savings, bag.size());
    for (int item : bag)
        put(catalog[item].id);
    for (int item : outfit)
        put(item < 0 ? "-" : catalog[item].id);
    put(met.size());
    for (const auto& [key, m] : met)
        put(key.first, key.second, m.wave, m.first, m.last, m.days, m.affinity, m.giftDay,
            m.gift < 0 ? "-" : catalog[m.gift].id);
    // World rebakes can reorder the site vector. Save the building footprint
    // and the specific sign, never a runtime index into the scenery.
    auto address = [&](int id, int sign)
    {
        const auto& site = sites[id];
        put(site.point.X, site.point.Y, site.model, sign);
    };
    put(bool(room));
    if (room)
    {
        address(room.site, room.sign);
        put(room.pos.X, room.pos.Y, room.zoom, room.angle, room.table);
    }
    put(sold.size());
    for (const auto& [key, count] : sold)
    {
        address(key[0], key[1]);
        put(catalog[key[2]].id, count);
    }
    put(customers.size());
    for (const auto& [key, c] : customers)
    {
        address(key[1], key[2]);
        put(key[0], c.first, c.last, c.days, catalog[c.product].id, c.regularFrom, c.teaDay);
    }
    put(people.size());
    for (const auto& p : people)
    {
        const auto& l = p.life;
        put(l.wallet, l.happiness, l.stress, l.reputation, l.progress, l.chatDay, l.chatPartner,
            l.orderDay, l.inventory.size());
        for (int k : l.inventory)
            put(catalog[k].id);
    }
    put(overdue);
    for (const auto& day : statements)
    {
        for (int amount : day.amounts)
            out << amount << ' ';
        out << '\n';
    }
    for (const auto& service : buses)
        put(service.milliTaka);
    for (auto& look : looks)
        put(look.design, look.dye, look.hair);
    put("END");
    out.close();
    return out.good() && std::rename(tmp.c_str(), saveFile.c_str()) == 0;
}
bool Game::restore()
{
    std::ifstream in(saveFile);
    string version;
    int t, money, relation, who, style, flags, trips, count;
    bool automatic, audio;
    V2 pos;
    float angle;
    if (!(in >> version >> t >> money >> relation >> who >> style >> flags >> trips >> automatic >> audio >>
          pos.X >> pos.Y >> angle) ||
        (version != "DhakaNative1" && version != "DhakaNative2" && version != "DhakaNative3" &&
         version != "DhakaNative4" && version != "DhakaNative5" && version != "DhakaNative6") ||
        t < 0 || t > 100000000 || money < 0 || money > 1000000000 || relation < 0 || relation > 100 ||
        who < 0 || who > 1 || style < 0 || style > 2 || (flags & ~27) || trips < 0 ||
        !(pos.length() < 4000) || !std::isfinite(angle))
        return false;
    Member residents[2];
    int remaining = money;
    for (auto& r : residents)
    {
        if (!(in >> r.food >> r.energy >> r.clean >> r.social >> r.joy >> r.craft >> r.cooking >> count) ||
            count < 0 || count > 4 || r.craft < 0 || r.craft > 1000000 || r.cooking < 0 || r.cooking > 1000000)
            return false;
        for (float v : {r.food, r.energy, r.clean, r.social, r.joy})
            if (!(v >= 0 && v <= 100))
                return false;
        for (auto& score : r.friends)
            if (!(in >> score) || score < 0 || score > 100)
                return false;
        for (int j = 0; j < count; ++j)
        {
            Plan p{};
            int k;
            if (!(in >> k >> p.duration >> p.cost >> p.target >> p.elapsed >> p.automatic >> p.met >> p.pending) ||
                k < 0 || k > Tea || p.cost < 0 || p.cost > remaining || p.duration <= 0 || p.duration > 100000 ||
                p.elapsed < 0 || p.elapsed >= p.duration || (k == Tea && size_t(p.target) >= catalog.size()) ||
                (k == Trip && size_t(p.target) >= places.size()) ||
                (k == Call && (p.target < -1 || p.target >= 10)) || (p.pending && (k != Trip || !p.met || j != 0)))
                return false;
            remaining -= p.cost;
            p.kind = Task(k);
            // Old menus offered the entire catalog as food. Release those reservations.
            if (p.kind == Tea && !catalog[p.target].edible())
                continue;
            r.queue.push_back(p);
        }
    }
    if (!(in >> count) || count < 0 || count > 6)
        return false;
    vector<Bus> lines(count);
    for (auto& b : lines)
    {
        int a, z;
        if (!(in >> a >> z >> b.distance >> b.sign >> b.riders >> b.earnings >> b.trips) ||
            (b.sign != 1 && b.sign != -1) || b.riders < 0 || b.riders > 36 || b.earnings < 0 || b.trips < 0)
            return false;
        b.route = path(a, z);
        if (b.route.nodes.empty() || !(b.distance >= 0 && b.distance <= b.route.length()))
            return false;
    }
    int bank = 0, colours[2] = {-1, -1};
    vector<int> items;
    auto readItem = [&](int& item, bool optional = false)
    {
        string id;
        if (!(in >> id))
            return false;
        if (optional && id == "-")
            return true;
        auto it = std::find_if(catalog.begin(), catalog.end(), [&](const Item& p) { return p.id == id; });
        if (it == catalog.end())
            return false;
        item = int(it - catalog.begin());
        return true;
    };
    decltype(met) meetings;
    decltype(customers) regulars;
    auto lives = initialLives();
    int today = t / 1440;
    auto validDays = [today](int first, int last, int days)
    {
        return first >= 0 && first <= last && last <= today && days > 0 && days <= last - first + 1 &&
               (days == 1) == (first == last);
    };
    if (version != "DhakaNative1")
    {
        if (!(in >> bank >> count) || bank < 0 || bank > 1000000000 || count < 0 || count > Capacity)
            return false;
        items.resize(count);
        for (auto& item : items)
            if (!readItem(item, false))
                return false;
        for (auto& item : colours)
            if (!readItem(item, true) || (item >= 0 && catalog[item].category != "apparel"))
                return false;
        if (!(in >> count) || count < 0 || size_t(count) > people.size() * 2)
            return false;
        for (int i = 0; i < count; ++i)
        {
            int member, id;
            Memory m;
            if (!(in >> member >> id) || member < 0 || member > 1 || size_t(id) >= people.size())
                return false;
            if (version == "DhakaNative6")
            {
                if (!(in >> m.wave >> m.first >> m.last >> m.days >> m.affinity >> m.giftDay) ||
                    !readItem(m.gift, true) || m.wave < -1 || m.wave > today || m.affinity < 0 || m.affinity > 100 ||
                    m.giftDay < -1 || m.giftDay > today || (m.gift < 0) != (m.giftDay < 0) ||
                    (m.gift >= 0 && (!catalog[m.gift].edible() || m.giftDay < m.first)) ||
                    (!m.days && (m.first != -1 || m.last != -1 || m.wave < 0 || m.affinity || m.gift >= 0)))
                    return false;
            }
            else
            {
                if (!(in >> m.last))
                    return false;
                m.first = m.last;
                m.days = 1;
                m.affinity = 10;
            }
            if ((m.days && !validDays(m.first, m.last, m.days)) || !meetings.emplace(std::make_pair(member, id), m).second)
                return false;
        }
    }
    VisitRoom visit;
    decltype(sold) sales;
    if (version >= "DhakaNative3")
    {
        auto address = [&](int& id, int& sign)
        {
            V2 p;
            int model;
            if (!(in >> p.X >> p.Y >> model >> sign) || !(p.length() < 4000) || model <= 0 ||
                size_t(model) >= stores.size() || size_t(sign) >= stores[model].size())
                return false;
            auto block = blocks.find({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
            if (block != blocks.end())
                for (int j : block->second.sites)
                    if (sites[j].model == model && (sites[j].point - p).length() < .0001f)
                    {
                        id = j;
                        break;
                    }
            // If a district edit removed the store, fall back to the street.
            return true;
        };
        bool visiting;
        if (!(in >> visiting))
            return false;
        if (visiting)
        {
            if (!address(visit.site, visit.sign) || !(in >> visit.pos.X >> visit.pos.Y >> visit.zoom >> visit.angle >> visit.table) ||
                !(std::abs(visit.pos.X) <= 4.46f && visit.pos.Y >= -.94f && visit.pos.Y <= 3.68f &&
                  visit.table >= -1 && visit.table <= 1 && visit.zoom >= 1.7f && visit.zoom <= 4.2f && std::abs(visit.angle) <= 22))
                return false;
        }
        if (!(in >> count) || count < 0 || count > 100000)
            return false;
        for (int i = 0; i < count; ++i)
        {
            int id = -1, sign, amount;
            string key;
            if (!address(id, sign) || !(in >> key >> amount) || amount < 1 || amount > 5)
                return false;
            if (id < 0)
                continue;
            for (int product : shopAt(id, sign).stock)
                if (catalog[product].id == key)
                    sales[{id, sign, product}] = amount;
        }
        if (version == "DhakaNative6")
        {
            if (!(in >> count) || count < 0 || size_t(count) > sites.size() * 32)
                return false;
            for (int i = 0; i < count; ++i)
            {
                int id = -1, sign, member;
                Customer c;
                if (!address(id, sign) || !(in >> member >> c.first >> c.last >> c.days) ||
                    !readItem(c.product) || !(in >> c.regularFrom >> c.teaDay) ||
                    member < 0 || member > 1 || !validDays(c.first, c.last, c.days) ||
                    (c.days < 3 ? c.regularFrom != -1 : c.regularFrom < c.first + 3 || c.regularFrom > c.last + 1) ||
                    (c.teaDay != -1 && (!c.regular(c.teaDay) || c.teaDay > today || c.teaDay % 7 != 5)))
                    return false;
                if (id >= 0 && !regulars.emplace(std::array{member, id, sign}, c).second)
                    return false;
            }
            if (!(in >> count) || size_t(count) != lives.size())
                return false;
            for (auto& l : lives)
            {
                if (!(in >> l.wallet >> l.happiness >> l.stress >> l.reputation >> l.progress >>
                      l.chatDay >> l.chatPartner >> l.orderDay >> count) ||
                    l.wallet < 0 || l.wallet > 1000000 || l.happiness < 0 || l.happiness > 100 ||
                    l.stress < 0 || l.stress > 100 || l.reputation < 0 || l.reputation > 100 ||
                    l.progress < 0 || l.progress > l.target() || l.chatDay < -1 || l.chatDay > today ||
                    (l.chatDay < 0 ? l.chatPartner != -1 : size_t(l.chatPartner) >= lives.size() ||
                     &lives[l.chatPartner] == &l) || l.orderDay < -1 || l.orderDay > today ||
                    count < 0 || count > ResidentLife::Capacity)
                    return false;
                l.inventory.resize(count);
                for (auto& k : l.inventory)
                    if (!readItem(k) || !catalog[k].edible())
                        return false;
            }
        }
    }
    int unpaid = 0;
    decltype(statements) history{};
    if (version >= "DhakaNative4")
    {
        if (!(in >> unpaid) || unpaid < 0 || unpaid > (t / 1440) * Economy::DailyBills)
            return false;
        for (auto& day : history)
            for (size_t i = 0; i < day.amounts.size(); ++i)
            {
                int& amount = day.amounts[i];
                if (!(in >> amount) || amount < -100000000 || amount > 100000000 ||
                    (i <= size_t(Account::Bus) ? amount < 0 : amount > 0))
                    return false;
            }
        for (auto& service : lines)
            if (!(in >> service.milliTaka) || service.milliTaka < 0 || service.milliTaka >= 1000)
                return false;
    }
    Look styles[2]{};
    if (version >= "DhakaNative5")
        for (auto& look : styles)
            if (!(in >> look.design >> look.dye >> look.hair) || look.design < 0 || look.design >= 28 ||
                look.dye < 0 || look.dye >= 6 || look.hair < 0 || look.hair >= 4)
                return false;
    if (!(in >> version) || version != "END")
        return false;
    looks[0] = styles[0];
    looks[1] = styles[1];
    velocity = {};
    transfer = {};
    overdue = unpaid;
    statements = history;
    room = visit;
    sold = std::move(sales);
    savings = bank;
    bag = std::move(items);
    outfit[0] = colours[0];
    outfit[1] = colours[1];
    met = std::move(meetings);
    customers = std::move(regulars);
    for (size_t i = 0; i < lives.size(); ++i)
        people[i].life = std::move(lives[i]);
    riding = bus = -1;
    nearby.clear();
    traffic.clear();
    refreshIn = fraction = 0;
    clock = t;
    weather = weatherAt(clock);
    funds = money;
    bond = relation;
    selected = who;
    palette = style;
    upgrades = flags;
    visits = trips;
    autonomy = automatic;
    music = audio;
    center = pos;
    yaw = angle;
    buses = std::move(lines);
    family[0] = std::move(residents[0]);
    family[1] = std::move(residents[1]);
    news = "Welcome back";
    return true;
}
} // namespace Dhaka
