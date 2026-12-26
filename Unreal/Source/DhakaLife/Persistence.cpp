#include "Life.h"
#include <cstdio>
#include <fstream>
#include <iomanip>

namespace Dhaka
{
// Stable, field-by-field save format. Never persist pointers, padding or cached paths.
bool SaveStore::save(const Game& game) const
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
    V2 position = (game.avatar.riding >= 0 || game.avatar.inVehicle()) ? game.transport.nearestSidewalk(game.avatar.center) : game.avatar.center;
    if (game.avatar.previewing)
        position = game.avatar.streetPosition;
    if (!game.avatar.inVehicle() && game.avatar.transfer.phase == Transfer::EnterRickshaw)
        position = game.city.places[game.avatar.transfer.destination].spawn;
    put("DhakaNative9", game.sim.clock, game.household.budget.funds, game.household.bond, game.household.selected,
        game.household.palette, game.household.upgrades, game.household.visits, game.household.autonomy, game.music,
        position.X, position.Y, game.avatar.yaw);
    for (auto& r : game.household.family)
    {
        put(r.food, r.energy, r.clean, r.social, r.joy, r.craft, r.cooking, r.queue.size());
        for (auto score : r.friends)
            put(score);
        for (auto& p : r.queue)
            put(int(p.kind), p.duration, p.cost, p.target, p.elapsed, p.automatic, p.met, p.pending);
    }
    put(game.transport.buses.size());
    for (auto& b : game.transport.buses)
        put(b.route.nodes.front(), b.route.nodes.back(), b.distance, b.sign, b.riders, b.earnings, b.trips);
    put(game.household.budget.savings, game.household.bag.size());
    for (int item : game.household.bag)
        put(game.city.catalog[item].id);
    for (int item : game.household.outfit)
        put(item < 0 ? "-" : game.city.catalog[item].id);
    put(game.population.met.size());
    for (const auto& [key, m] : game.population.met)
        put(key.first, key.second, m.wave, m.first, m.last, m.days, m.affinity, m.giftDay,
            m.gift < 0 ? "-" : game.city.catalog[m.gift].id);
    // World rebakes can reorder the site vector. Save the building footprint
    // and the specific sign, never a runtime index into the scenery.
    auto address = [&](int id, int sign)
    {
        const auto& site = game.city.sites[id];
        put(site.point.X, site.point.Y, site.model, sign);
    };
    put(bool(game.avatar.room));
    if (game.avatar.room)
    {
        address(game.avatar.room.site, game.avatar.room.sign);
        put(game.avatar.room.pos.X, game.avatar.room.pos.Y, game.avatar.room.zoom, game.avatar.room.angle,
            game.avatar.room.table);
    }
    put(game.shops.sold.size());
    for (const auto& [key, count] : game.shops.sold)
    {
        address(key[0], key[1]);
        put(game.city.catalog[key[2]].id, count);
    }
    put(game.shops.customers.size());
    for (const auto& [key, c] : game.shops.customers)
    {
        address(key[1], key[2]);
        put(key[0], c.first, c.last, c.days, game.city.catalog[c.product].id, c.regularFrom, c.teaDay);
    }
    put(game.population.people.size());
    for (const auto& p : game.population.people)
    {
        const auto& l = p.life;
        put(l.wallet, l.happiness, l.stress, l.reputation, l.progress, l.chatDay, l.chatPartner,
            l.orderDay, l.inventory.size());
        for (int k : l.inventory)
            put(game.city.catalog[k].id);
    }
    put(game.household.budget.overdue);
    for (const auto& day : game.household.budget.statements)
    {
        // The original statement has eight columns. Solo additions follow SOCIAL1.
        for (size_t i = 0; i < size_t(Account::Stall); ++i)
            out << day.amounts[i] << ' ';
        out << '\n';
    }
    for (const auto& service : game.transport.buses)
        put(service.milliTaka, service.riderOffset, service.driver.pickup);
    for (auto& look : game.household.looks)
        put(look.design, look.dye, look.hair);
    for (const auto& member : game.household.family)
        put(member.clothes.wet, member.clothes.mud);
    put(game.sim.fraction);
    for (const auto& b : game.transport.buses)
        put(b.receipts, b.driver.dwell, b.driver.velocity);
    auto record = [&](const TripRecord& r)
    {
        put(int(r.mode), r.day, r.minutes, r.late, r.fare, r.wait, r.first, r.last, r.missed);
    };
    for (const auto& p : game.population.people)
    {
        out << p.missedOuting << ' ';
        for (auto& r : p.commute)
        {
            if (r.day < 0)
                out << "-1 ";
            else
                record(r);
        }
        const auto& j = p.journey;
        if (j.leg == JourneyStage::None)
        {
            put(0);
            continue;
        }
        put(int(j.leg), j.visit.route == &p.local, int(j.visit.purpose), j.visit.start, j.visit.travel, j.visit.stay, j.visit.weatherDelay,
            j.returning, j.departed, j.since, j.duration, j.line, j.board, j.exit, j.origin, j.quote, j.offer, j.distance);
        record(j.result);
    }
    const auto& profile = game.household.profile;
    if (profile.active())
        put("PLAYER1", std::quoted(profile.name), std::quoted(profile.country), std::quoted(profile.occupation),
            profile.age, profile.district, profile.building, profile.apartment, profile.entrance.X,
            profile.entrance.Y, game.avatar.inside);
    if (profile.active() && game.transport.sedan.model)
    {
        const auto& car = game.transport.sedan;
        int line = -1;
        for (int i = 0; i < int(game.transport.buses.size()); ++i)
            if (game.transport.buses[i].publicLine)
                line = i;
        put("TRANSPORT1", car.pos.X, car.pos.Y, car.dir.yaw(), line);
    }
    if (profile.active() && !game.household.pantry.empty())
    {
        put("PANTRY1", game.household.pantry.size());
        for (int item : game.household.pantry)
            put(game.city.catalog[item].id);
    }
    if (profile.active())
    {
        int contacts = 0;
        for (const auto& entry : game.population.met)
            contacts += entry.second.exchanged >= 0;
        put("SOCIAL1", contacts);
        for (const auto& [key, m] : game.population.met)
            if (m.exchanged >= 0)
                put(key.second, m.exchanged, m.dinners);
        for (const auto& d : {game.population.dinner, game.population.receipt})
        {
            put(d.guest);
            if (d.guest >= 0)
            {
                address(d.site, d.sign);
                put(d.arrival, d.player, d.until, d.meal < 0 ? "-" : game.city.catalog[d.meal].id, d.bill, d.paid);
            }
        }
        const auto& h = game.household;
        const auto& stall = h.stall;
        put("WORK1", h.rent, h.prepaid, h.deliveries, h.parcel.pay);
        if (h.parcel.pay)
            address(h.parcel.site, h.parcel.sign);
        put(stall.site >= 0);
        if (stall.site >= 0)
        {
            address(stall.site, stall.sign);
            put(stall.stock, stall.price, stall.sold, stall.receipts, stall.wages,
                stall.paid, stall.kettle, stall.staffed);
        }
        for (const auto& day : h.budget.statements)
            put(day.amounts[size_t(Account::Stall)]);
        put("SPORTS1");
        for (const auto& stats : h.sports)
            put(stats.played, stats.won);
        int partners = 0;
        for (const auto& entry : game.population.met)
            partners += entry.second.games > 0;
        put(partners);
        for (const auto& [key, memory] : game.population.met)
            if (memory.games)
                put(key.second, memory.games);
        int affected = int(std::count_if(h.supply.begin(), h.supply.end(),
                                         [](const SupplyDay& d) { return d.diverted > 0; }));
        put("SERVICES1", h.water, affected);
        for (int i = 0; i < int(h.supply.size()); ++i)
            if (h.supply[i].diverted)
                put(i, h.supply[i].diverted, h.supply[i].lastBuyer);
    }
    // The last shop purchase can be a takeaway or from an earlier visit.
    const auto& room = game.avatar.room;
    if (room && room.table && room.serving >= 0)
        put("SERVING1", game.city.catalog[room.serving].id);
    put("END");
    out.close();
    return out.good() && std::rename(tmp.c_str(), saveFile.c_str()) == 0;
}

bool SaveStore::restore(Game& game) const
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
         version != "DhakaNative4" && version != "DhakaNative5" && version != "DhakaNative6" &&
         version != "DhakaNative7" && version != "DhakaNative8" && version != "DhakaNative9") ||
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
                p.elapsed < 0 || p.elapsed >= p.duration || (k == Tea && size_t(p.target) >= game.city.catalog.size()) ||
                (k == Trip && size_t(p.target) >= game.city.places.size()) ||
                (k == Call && (p.target < -1 || p.target >= 10)) || (p.pending && (k != Trip || !p.met || j != 0)))
                return false;
            remaining -= p.cost;
            p.kind = Task(k);
            // Old menus offered the entire catalog as food. Release those reservations.
            if (p.kind == Tea && !game.city.catalog[p.target].edible())
                continue;
            r.queue.push_back(p);
        }
    }
    if (!(in >> count) || count < 0 || count > 7)
        return false;
    vector<Bus> lines(count);
    for (auto& b : lines)
    {
        int a, z;
        if (!(in >> a >> z >> b.distance >> b.sign >> b.riders >> b.earnings >> b.trips) ||
            (b.sign != 1 && b.sign != -1) || b.riders < 0 || b.riders > 36 || b.earnings < 0 || b.trips < 0)
            return false;
        b.route = game.city.path(a, z);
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
        auto it =
            std::find_if(game.city.catalog.begin(), game.city.catalog.end(), [&](const Item& p) { return p.id == id; });
        if (it == game.city.catalog.end())
            return false;
        item = int(it - game.city.catalog.begin());
        return true;
    };
    decltype(game.population.met) meetings;
    decltype(game.shops.customers) regulars;
    auto lives = game.population.initialLives();
    int today = t / 1440;
    auto validDays = [today](int first, int last, int days)
    {
        return first >= 0 && first <= last && last <= today && days > 0 && days <= last - first + 1 &&
               (days == 1) == (first == last);
    };
    if (version != "DhakaNative1")
    {
        if (!(in >> bank >> count) || bank < 0 || bank > 1000000000 || count < 0 || count > Household::Capacity)
            return false;
        items.resize(count);
        for (auto& item : items)
            if (!readItem(item, false))
                return false;
        for (auto& item : colours)
            if (!readItem(item, true) || (item >= 0 && game.city.catalog[item].category != "apparel"))
                return false;
        if (!(in >> count) || count < 0 || size_t(count) > game.population.people.size() * 2)
            return false;
        for (int i = 0; i < count; ++i)
        {
            int member, id;
            Memory m;
            if (!(in >> member >> id) || member < 0 || member > 1 || size_t(id) >= game.population.people.size())
                return false;
            if (version >= "DhakaNative6")
            {
                if (!(in >> m.wave >> m.first >> m.last >> m.days >> m.affinity >> m.giftDay) ||
                    !readItem(m.gift, true) || m.wave < -1 || m.wave > today || m.affinity < 0 || m.affinity > 100 ||
                    m.giftDay < -1 || m.giftDay > today || (m.gift < 0) != (m.giftDay < 0) ||
                    (m.gift >= 0 && (!game.city.catalog[m.gift].edible() || m.giftDay < m.first)) ||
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
    decltype(game.shops.sold) sales;
    auto address = [&](int& id, int& sign)
    {
        V2 p;
        int model;
        if (!(in >> p.X >> p.Y >> model >> sign) || !(p.length() < 4000) || model <= 0 ||
            size_t(model) >= game.city.stores.size() || size_t(sign) >= game.city.stores[model].size())
            return false;
        auto block = game.city.blocks.find({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
        if (block != game.city.blocks.end())
            for (int j : block->second.sites)
                if (game.city.sites[j].model == model && (game.city.sites[j].point - p).length() < .0001f)
                {
                    id = j;
                    break;
                }
        // If a district edit removed the store, fall back to the street.
        return true;
    };
    if (version >= "DhakaNative3")
    {
        bool visiting;
        if (!(in >> visiting))
            return false;
        if (visiting)
        {
            if (!address(visit.site, visit.sign) ||
                !(in >> visit.pos.X >> visit.pos.Y >> visit.zoom >> visit.angle >> visit.table) ||
                !(std::abs(visit.pos.X) <= 4.46f && visit.pos.Y >= -.94f && visit.pos.Y <= 3.68f && visit.table >= -1 &&
                  visit.table <= 1 && visit.zoom >= 1.7f && visit.zoom <= 4.2f && std::abs(visit.angle) <= 22))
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
            for (int product : game.city.shopAt(id, sign).stock)
                if (game.city.catalog[product].id == key)
                    sales[{id, sign, product}] = amount;
        }
        if (version >= "DhakaNative6")
        {
            if (!(in >> count) || count < 0 || size_t(count) > game.city.sites.size() * 32)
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
                    if (!readItem(k) || !game.city.catalog[k].edible())
                        return false;
            }
        }
    }
    int unpaid = 0;
    decltype(game.household.budget.statements) history{};
    if (version >= "DhakaNative4")
    {
        if (!(in >> unpaid) || unpaid < 0 || unpaid > (t / 1440) * (Economy::rent(2) + Economy::Pantry))
            return false;
        for (auto& day : history)
            for (size_t i = 0; i < size_t(Account::Stall); ++i)
            {
                int& amount = day.amounts[i];
                if (!(in >> amount) || amount < -100000000 || amount > 100000000 ||
                    (i <= size_t(Account::Bus) ? amount < 0 : amount > 0))
                    return false;
            }
        for (auto& service : lines)
        {
            if (!(in >> service.milliTaka) || service.milliTaka < 0 || service.milliTaka >= 1000)
                return false;
            if (version >= "DhakaNative7")
            {
                float& pickup = service.driver.pickup;
                if (!(in >> service.riderOffset >> pickup))
                    return false;
                float done = service.sign > 0 ? service.distance : service.route.length() - service.distance;
                double carried = service.riderOffset + double(done) * service.riders;
                if (!(carried >= -.1 && carried <= 36 * double(done) + .1) ||
                    !(pickup == -1 || (pickup >= 0 && pickup <= service.route.length() &&
                                       (pickup - service.distance) * service.sign >= 0)))
                    return false;
            }
        }
    }
    Look styles[2]{};
    if (version >= "DhakaNative5")
        for (auto& look : styles)
            if (!(in >> look.design >> look.dye >> look.hair) || look.design < 0 || look.design >= 28 ||
                look.dye < 0 || look.dye >= 6 || look.hair < 0 || look.hair >= 4)
                return false;
    if (version >= "DhakaNative8")
        for (auto& r : residents)
            if (!(in >> r.clothes.wet >> r.clothes.mud) ||
                !(r.clothes.wet >= 0 && r.clothes.wet <= 1 && r.clothes.mud >= 0 && r.clothes.mud <= 1))
                return false;
    // Build and validate both sides of every rider/line link before
    // replacing any live state. Legacy aggregate loads have no identities.
    bool savedJourneys = version >= "DhakaNative9";
    float fraction = 0;
    vector<Journey> journeys(lives.size());
    vector<std::array<TripRecord, 4>> records(lives.size());
    vector<uint8_t> missed(lives.size());
    vector<int> cycles;
    for (auto& b : lines)
    {
        b.indexStops(game.city);
        b.driver.pickup = -1; // recompute the next stop from the restored distance
        if (!savedJourneys)
        {
            b.riders = 0;
            b.riderOffset = 0;
        }
    }
    if (savedJourneys)
    {
        if (!(in >> fraction) || !(fraction >= 0 && fraction < 1))
            return false;
        for (auto& b : lines)
            if (!(in >> b.receipts >> b.driver.dwell >> b.driver.velocity) ||
                b.receipts < 0 || b.receipts > 1000000 || !(b.driver.dwell >= 0 && b.driver.dwell <= 90) ||
                !(b.driver.velocity >= 0 && b.driver.velocity <= 10))
                return false;
        auto validNode = [&](int node) { return size_t(node) < game.city.nodes.size(); };
        auto readRecord = [&](TripRecord& r, bool active)
        {
            int mode;
            if (!(in >> mode))
                return false;
            if (!active && mode == -1)
                return true;
            if (mode < 0 || mode > int(TravelMode::Rickshaw) ||
                !(in >> r.day >> r.minutes >> r.late >> r.fare >> r.wait >> r.first >> r.last >> r.missed) ||
                r.day < -1 || r.day > today || r.minutes < 0 || r.minutes > 100000000 ||
                r.late < 0 || r.late > 100000000 || r.fare < 0 || r.fare > 1000000 || r.wait < 0 || r.wait > 1440 ||
                !((r.first == -1 && r.last == -1) || (validNode(r.first) && validNode(r.last))))
                return false;
            r.mode = TravelMode(mode);
            return true;
        };
        for (int id = 0; id < int(lives.size()); ++id)
        {
            bool cancelled;
            if (!(in >> cancelled))
                return false;
            missed[id] = cancelled;
            for (auto& r : records[id])
                if (!readRecord(r, false))
                    return false;
            int stage, purpose;
            if (!(in >> stage) || stage < 0 || stage > int(JourneyStage::AtVenue))
                return false;
            if (!stage)
                continue;
            auto& j = journeys[id];
            auto& v = j.visit;
            j.leg = JourneyStage(stage);
            bool local;
            if (!(in >> local))
                return false;
            auto& p = game.population.people[id];
            v.route = local ? &p.local : &p.primary;
            if (!(in >> purpose >> v.start >> v.travel >> v.stay >> v.weatherDelay >> j.returning >>
                  j.departed >> j.since >> j.duration >> j.line >> j.board >> j.exit >> j.origin >>
                  j.quote >> j.offer >> j.distance) || !readRecord(j.result, true) ||
                purpose < School || purpose > Visiting || v.start < -1440 || v.start > t ||
                v.travel < 1 || v.travel > 1440 || v.stay < 0 || v.stay > 1440 ||
                j.departed < 0 || j.departed > t || j.since < j.departed || j.since > t ||
                j.duration < 0 || j.duration > 1440 || (!j.duration && j.leg != JourneyStage::AtVenue) ||
                j.offer < 0 || j.offer > 1000000 || j.quote < 0 || j.quote > 1000000 ||
                v.route->nodes.size() < 2 || (j.origin != -1 && !validNode(j.origin)))
                return false;
            v.purpose = Activity(purpose);
            int target = j.goal();
            if (j.leg == JourneyStage::OnBus || j.leg == JourneyStage::Queue || j.leg == JourneyStage::Approach)
            {
                if (size_t(j.line) >= lines.size())
                    return false;
                auto& b = lines[j.line];
                if (!std::binary_search(b.stops.begin(), b.stops.end(), j.board) ||
                    !std::binary_search(b.stops.begin(), b.stops.end(), j.exit) || j.board == j.exit ||
                    j.result.first != b.route.nodes.front() || j.result.last != b.route.nodes.back())
                    return false;
                if (j.leg == JourneyStage::OnBus)
                {
                    float a = b.route.cumulative[j.board], z = b.route.cumulative[j.exit];
                    if ((b.distance - a) * b.sign < 0 || (z - b.distance) * b.sign < 0 ||
                        j.result.fare != Economy::busFare(std::abs(z - a)))
                        return false;
                    b.passengers.push_back(id);
                }
                else
                {
                    if (!validNode(j.origin))
                        return false;
                    target = b.route.nodes[j.board];
                    if (j.leg == JourneyStage::Queue)
                        b.waiting.push_back(id);
                }
            }
            else if (j.line != -1)
                return false;
            if (j.origin >= 0)
            {
                if (j.origin == target)
                {
                    j.connection.nodes = {target};
                    j.connection.measure(game.city.nodes);
                }
                else
                {
                    j.connection = game.city.path(j.origin, target);
                    if (j.connection.nodes.empty())
                        return false;
                }
            }
            if (j.leg == JourneyStage::Rickshaw)
            {
                if (j.path().nodes.size() < 2 || !(j.distance >= 0 && j.distance <= j.path().length()))
                    return false;
                cycles.push_back(id);
            }
        }
        for (auto& b : lines)
        {
            int paid = 0;
            for (int id : b.passengers)
                paid += journeys[id].result.fare;
            if (b.riders != int(b.passengers.size()) || paid > b.receipts)
                return false;
            std::stable_sort(b.waiting.begin(), b.waiting.end(), [&](int a, int z)
                             { return journeys[a].since < journeys[z].since; });
        }
    }
    PlayerProfile profile;
    bool inside = false;
    if (!(in >> version))
        return false;
    if (version == "PLAYER1")
    {
        if (!(in >> std::quoted(profile.name) >> std::quoted(profile.country) >> std::quoted(profile.occupation)
              >> profile.age >> profile.district >> profile.building >> profile.apartment >> profile.entrance.X
              >> profile.entrance.Y >> inside >> version) ||
            profile.name.empty() || profile.country.empty() || profile.occupation.empty() ||
            profile.name.size() > 30 || profile.country.size() > 30 || profile.occupation.size() > 30 ||
            profile.age < 18 || profile.age > 99 || size_t(profile.district) >= game.city.places.size() ||
            game.city.places[profile.district].kind != "district" || profile.building < 0 || profile.building >= 3 ||
            profile.apartment < 0 || profile.apartment > 2 || !(profile.entrance.length() < 4000) ||
            !residents[1 - who].queue.empty())
            return false;
    }
    Vehicle car{};
    int publicIndex = -1;
    if (profile.active() && version == "TRANSPORT1")
    {
        float yaw;
        if (!(in >> car.pos.X >> car.pos.Y >> yaw >> publicIndex >> version) ||
            !(car.pos.length() < 4000) || !(std::abs(yaw) <= 180.01f) ||
            publicIndex < -1 || publicIndex >= int(lines.size()))
            return false;
        if (isAsphalt(game.city.streetHeight(car.pos)))
        {
            car.model = 38;
            car.dir = forward(yaw);
        }
        if (publicIndex >= 0)
            lines[publicIndex].publicLine = true;
    }
    if (lines.size() > 6 && publicIndex < 0)
        return false;
    vector<int> pantry;
    if (profile.active() && version == "PANTRY1")
    {
        if (!(in >> count) || count < 0 || count > Household::Capacity)
            return false;
        pantry.resize(count);
        for (int& k : pantry)
            if (!readItem(k) || !(game.city.catalog[k].edible() || game.city.catalog[k].ingredient()))
                return false;
        if (!(in >> version))
            return false;
    }
    Dinner dinner, receipt;
    if (profile.active() && version == "SOCIAL1")
    {
        if (!(in >> count) || count < 0 || size_t(count) > meetings.size())
            return false;
        for (int i = 0; i < count; ++i)
        {
            int id, exchanged, dinners;
            if (!(in >> id >> exchanged >> dinners) || exchanged < 0 || exchanged > t || dinners < 0 || dinners > t)
                return false;
            auto it = meetings.find({who, id});
            if (it == meetings.end() || !it->second.days || it->second.exchanged >= 0)
                return false;
            it->second.exchanged = exchanged;
            it->second.dinners = dinners;
        }
        for (Dinner* d : {&dinner, &receipt})
        {
            if (!(in >> d->guest))
                return false;
            if (d->guest == -1)
                continue;
            auto it = meetings.find({who, d->guest});
            if (it == meetings.end() || it->second.exchanged < 0 || !address(d->site, d->sign) ||
                !(in >> d->arrival >> d->player >> d->until) || !readItem(d->meal, true) ||
                !(in >> d->bill >> d->paid) || d->arrival < 0 || d->arrival > t + 1440 ||
                d->player < -1 || d->player > t || d->until <= d->arrival || d->until > d->arrival + 85 ||
                (d == &dinner && d->until <= t))
                return false;
            if (d->meal >= 0)
            {
                if (game.city.catalog[d->meal].category != "meal" || d->arrival > t || d->player < 0 ||
                    d->paid <= 0 || d->bill < d->paid || !it->second.dinners)
                    return false;
            }
            else if (d == &receipt || d->bill || d->paid)
                return false;
            if (d->site < 0)
                *d = {};
        }
        if (!(in >> version))
            return false;
    }
    int rent = Economy::Housing, prepaid = 0, deliveries = 0;
    Delivery parcel;
    TeaStall stall;
    if (profile.active() && version == "WORK1")
    {
        if (!(in >> rent >> prepaid >> deliveries >> parcel.pay) ||
            (rent != Economy::Housing && rent != Economy::rent(profile.apartment)) ||
            prepaid < 0 || prepaid > 3 || deliveries < 0 || deliveries > 100000000)
            return false;
        if (parcel.pay)
        {
            if (parcel.pay < 50 || parcel.pay > 310 || !address(parcel.site, parcel.sign) ||
                t % 1440 < std::min(375, CityDay::forDay(today).opens) || t % 1440 > CityDay::forDay(today).closes)
                return false;
            if (parcel.site < 0)
                parcel = {};
            else
            {
                const auto& kind = game.city.shopAt(parcel.site, parcel.sign).kind;
                if (kind != "hotel" && kind != "market" && kind != "store")
                    return false;
            }
        }
        bool leased;
        if (!(in >> leased))
            return false;
        if (leased)
        {
            if (!address(stall.site, stall.sign) ||
                !(in >> stall.stock >> stall.price >> stall.sold >> stall.receipts >> stall.wages >>
                  stall.paid >> stall.kettle >> stall.staffed) ||
                stall.stock < 0 || stall.stock > Economy::StockLimit ||
                (stall.price != 15 && stall.price != 20 && stall.price != 25) ||
                stall.sold < 0 || size_t(stall.sold) > game.population.people.size() ||
                stall.receipts < stall.sold * 15 || stall.receipts > stall.sold * 25 ||
                stall.wages < 0 || stall.wages > stall.sold * Economy::CommissionPerCup ||
                (!stall.kettle && (stall.stock || stall.sold || stall.staffed)))
                return false;
            if (stall.site < 0)
                stall = {};
            else if (game.city.shopAt(stall.site, stall.sign).kind != "tea")
                return false;
        }
        for (auto& day : history)
        {
            int& value = day.amounts[size_t(Account::Stall)];
            if (!(in >> value) || value < -100000000 || value > 100000000)
                return false;
        }
        if (!(in >> version))
            return false;
    }
    std::array<SportRecord, 3> sports{};
    if (profile.active() && version == "SPORTS1")
    {
        int total = 0;
        for (auto& record : sports)
        {
            if (!(in >> record.played >> record.won) || record.played < 0 || record.played > t / Match::Minutes ||
                record.won < 0 || record.won > record.played)
                return false;
            total += record.played;
        }
        if (total > t / Match::Minutes || !(in >> count) || count < 0 || size_t(count) > meetings.size())
            return false;
        for (int i = 0; i < count; ++i)
        {
            int id, games;
            if (!(in >> id >> games) || games <= 0 || games > total)
                return false;
            auto it = meetings.find({who, id});
            if (it == meetings.end() || it->second.exchanged < 0 || it->second.games)
                return false;
            it->second.games = games;
            total -= games;
        }
        if (!(in >> version))
            return false;
    }
    int water = Household::Tank;
    std::map<int, SupplyDay> diversions;
    if (profile.active() && version == "SERVICES1")
    {
        if (!(in >> water >> count) || water < 0 || water > Household::Tank ||
            count < 0 || size_t(count) > game.city.suppliers.size())
            return false;
        for (int i = 0; i < count; ++i)
        {
            int district;
            SupplyDay day;
            if (!(in >> district >> day.diverted >> day.lastBuyer) ||
                size_t(district) >= game.city.suppliers.size() || day.diverted < 1 || day.diverted > 5 ||
                size_t(day.lastBuyer) >= lives.size() || game.population.people[day.lastBuyer].district != district ||
                !diversions.emplace(district, day).second)
                return false;
        }
        if (!(in >> version))
            return false;
    }
    if (version == "SERVING1")
    {
        if (!visit.table || !readItem(visit.serving) || !game.city.catalog[visit.serving].edible() || !(in >> version))
            return false;
    }
    else if (visit && visit.table == -1 && dinner.at(visit.site, visit.sign))
        visit.serving = dinner.meal; // A shared dinner in an older save.
    if (unpaid > (t / 1440) * (rent + Economy::Pantry))
        return false;
    // Check all reservations before committing any of the loaded state.
    auto freeItems = pantry;
    for (const auto& resident : residents)
        for (const auto& plan : resident.queue)
            if (plan.kind == Cook && plan.target != -1)
            {
                if (!profile.active() || plan.automatic || !game.household.consumeRecipe(freeItems, plan.target))
                    return false;
            }
    if (version != "END")
        return false;
    game.household.profile = profile;
    game.household.rent = rent;
    game.household.prepaid = prepaid;
    game.household.deliveries = deliveries;
    game.household.parcel = parcel;
    game.household.stall = stall;
    game.household.sports = sports;
    if (profile.active())
    {
        game.city.home = game.avatar.dest = profile.district;
        game.avatar.inside = inside;
    }
    game.household.looks[0] = styles[0];
    game.household.looks[1] = styles[1];
    game.avatar.velocity = {};
    game.avatar.transfer = {};
    game.household.budget.overdue = unpaid;
    game.household.budget.statements = history;
    game.avatar.room = visit;
    game.shops.sold = std::move(sales);
    game.household.budget.savings = bank;
    game.household.pantry = std::move(pantry);
    game.household.bag = std::move(items);
    game.household.outfit[0] = colours[0];
    game.household.outfit[1] = colours[1];
    game.population.dinner = dinner;
    game.population.receipt = receipt;
    game.population.met = std::move(meetings);
    game.shops.customers = std::move(regulars);
    for (size_t i = 0; i < lives.size(); ++i)
    {
        auto& p = game.population.people[i];
        p.life = std::move(lives[i]);
        p.journey = std::move(journeys[i]);
        p.commute = records[i];
    }
    game.avatar.riding = game.avatar.bus = -1;
    game.population.nearby.clear();
    game.transport.traffic.clear();
    game.transport.hired.clear();
    game.transport.refreshIn = game.sim.fraction = 0;
    game.sim.clock = t;
    game.sim.culture = profile.active();
    game.sim.weather = weatherAt(game.sim.clock);
    game.household.budget.funds = money;
    game.household.bond = relation;
    game.household.selected = who;
    game.household.palette = style;
    game.household.upgrades = flags;
    game.household.visits = trips;
    game.household.autonomy = automatic;
    game.music = audio;
    game.avatar.center = pos;
    game.avatar.yaw = angle;
    game.transport.buses = std::move(lines);
    game.avatar.previewing = false;
    game.avatar.driving = false;
    game.avatar.hire = {};
    game.avatar.transfer = {};
    game.transport.sedan = car;
    if (profile.active())
        game.transport.initTransport(profile.entrance);
    game.household.family[0] = std::move(residents[0]);
    game.household.family[1] = std::move(residents[1]);
    game.sim.fraction = fraction;
    game.population.planDay();
    game.household.water = water;
    for (auto& [district, day] : diversions)
    {
        auto& restored = game.household.supply[district];
        restored.diverted = day.diverted;
        restored.lastBuyer = day.lastBuyer;
    }
    for (size_t i = 0; i < missed.size(); ++i)
        if (missed[i])
        {
            game.population.people[i].missedOuting = true;
            game.population.people[i].second = {};
        }
    game.transport.line = 0;
    game.transport.cycles = std::move(cycles);
    if (savedJourneys)
        game.transport.syncRiders();
    else
        game.transport.commuteMinute(true);
    game.population.updatePeople();
    game.notices.news = "Welcome back";
    return true;
}
} // namespace Dhaka
