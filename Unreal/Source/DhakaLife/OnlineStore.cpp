#include "OnlineStore.h"
#include <cstdlib>
#include <sstream>
#include <charconv>
#include <stdexcept>

#if __has_include(<libpq-fe.h>) && __has_include(<dlfcn.h>)
#include <dlfcn.h>
#include <libpq-fe.h>
#define DHAKA_POSTGRES 1
#else
#define DHAKA_POSTGRES 0
#endif

namespace Dhaka
{
namespace
{
using Rows = vector<vector<string>>;

bool validRequest(const string& request)
{
    return request.size() == 32 && request.find_first_not_of("0123456789abcdef") == string::npos;
}

int itemIndex(const City& city, const string& key)
{
    for (size_t i = 0; i < city.catalog.size(); ++i)
        if (city.catalog[i].id == key)
            return int(i);
    throw std::runtime_error("Unknown online inventory item");
}
} // namespace

// Resolve libpq only for a durable server. No game or editor launch requires
// a PostgreSQL installation, a database connection or stored credentials.
struct OnlineStore::Database
{
#if DHAKA_POSTGRES
    static void* library()
    {
        const char* path = std::getenv("DHAKA_LIBPQ");
#if defined(__linux__)
        constexpr auto defaultLibrary = "libpq.so.5";
#else
        constexpr auto defaultLibrary = "libpq.5.dylib";
#endif
        void* handle = dlopen(path ? path : defaultLibrary, RTLD_NOW | RTLD_LOCAL);
        if (!handle)
            throw std::runtime_error("Cannot load PostgreSQL client. Set DHAKA_LIBPQ");
        return handle;
    }
    std::unique_ptr<void, decltype(&dlclose)> lib{library(), dlclose};
    template <typename T> T symbol(const char* name)
    {
        auto fn = reinterpret_cast<T>(dlsym(lib.get(), name));
        if (!fn)
            throw std::runtime_error("Missing libpq function");
        return fn;
    }
    decltype(&PQconnectdb) connect = symbol<decltype(&PQconnectdb)>("PQconnectdb");
    decltype(&PQfinish) finish = symbol<decltype(&PQfinish)>("PQfinish");
    decltype(&PQstatus) status = symbol<decltype(&PQstatus)>("PQstatus");
    decltype(&PQexecParams) exec = symbol<decltype(&PQexecParams)>("PQexecParams");
    decltype(&PQresultStatus) result = symbol<decltype(&PQresultStatus)>("PQresultStatus");
    decltype(&PQclear) clear = symbol<decltype(&PQclear)>("PQclear");
    decltype(&PQntuples) tuples = symbol<decltype(&PQntuples)>("PQntuples");
    decltype(&PQnfields) fields = symbol<decltype(&PQnfields)>("PQnfields");
    decltype(&PQgetvalue) value = symbol<decltype(&PQgetvalue)>("PQgetvalue");
    std::unique_ptr<PGconn, decltype(&PQfinish)> connection{nullptr, finish};

    Database()
    {
        if (!std::getenv("PGDATABASE"))
            throw std::runtime_error("Set PGDATABASE for durable mode");
        connection.reset(connect("connect_timeout=5 application_name=dhaka options='-c statement_timeout=5000 -c synchronous_commit=on'"));
        if (!connection || status(connection.get()) != CONNECTION_OK)
            throw std::runtime_error("Cannot connect to PostgreSQL");
    }

    Rows query(const char* sql, const vector<string>& args = {})
    {
        vector<const char*> values;
        for (const auto& arg : args)
            values.push_back(arg.c_str());
        std::unique_ptr<PGresult, decltype(&PQclear)> rows{
            exec(connection.get(), sql, int(values.size()), nullptr, values.data(), nullptr, nullptr, 0), clear};
        if (!rows || (result(rows.get()) != PGRES_COMMAND_OK && result(rows.get()) != PGRES_TUPLES_OK))
            throw std::runtime_error("Online transaction failed. Check the PostgreSQL log");
        Rows data(tuples(rows.get()));
        for (int i = 0; i < int(data.size()); ++i)
            for (int j = 0; j < fields(rows.get()); ++j)
                data[i].emplace_back(value(rows.get(), i, j));
        return data;
    }
#else
    Rows query(const char*, const vector<string>& = {})
    {
        throw std::runtime_error("Rebuild with libpq headers for durable mode");
    }
#endif
};

OnlineStore::OnlineStore(CitySimulation& simulation, ServerClock& time, const string& name, const string& data)
    : db(std::make_unique<Database>()), city(simulation), clock(time), world(name)
{
    // Never reconnect silently. The connection owns the world lock, and hence
    // the exclusive right to admit players and write checkpoints for this city.
    if (db->query("SELECT pg_try_advisory_lock(314159,hashtext($1))", {world})[0][0] != "t")
        throw std::runtime_error("World already running");
    auto rows = db->query("SELECT tick, greatest(0,floor(extract(epoch FROM clock_timestamp()-saved_at)*16))::bigint "
                          "FROM dhaka.worlds WHERE world=$1 AND format=1", {world});
    if (rows.empty())
        throw std::runtime_error("Unknown world or unsupported checkpoint version");
    const auto saved = std::stoll(rows[0][0]);
    const auto elapsed = std::stoll(rows[0][1]);
    constexpr int rate = ServerClock::TicksPerMinute;
    constexpr int64_t limit = 1000000000LL * rate;
    if (saved < 0 || saved > limit || elapsed > limit - saved)
        throw std::runtime_error("Invalid world checkpoint");
    clock.completed = saved + elapsed;
    const int target = 480 + int(clock.completed / rate);
    // Rebuild today's timetable from midnight. Older transient journeys and
    // per-day counters expire at rollover. No offline player participates.
    city.sim.clock = std::max(480, target / 1440 * 1440);
    city.completedDays = city.sim.clock / 1440;
    city.start(data);
    city.shops.enableRoadTea();
    loadHomes();
    loadFleet();
    loadCommunity();
    const int previous = 480 + int(saved / rate);
    // Reconstruct the timetable, then restore the actual shared inventory
    // before simulating any *new* unattended orders in this batch.
    while (city.sim.clock < previous)
        city.minute();
    auto batch = db->query("SELECT sold FROM dhaka.tea_batches WHERE world=$1 AND hour=$2",
                           {world, to_string(city.sim.clock / 60)});
    if (!batch.empty())
        city.shops.sold[city.shops.teaKey()] = std::stoi(batch.front()[0]);
    db->query("BEGIN");
    syncStock(true);
    while (city.sim.clock < target)
    {
        if (city.sim.clock % 60 == 59)
            saveBatch(Shops::Cups - city.shops.cups());
        city.minute();
    }
    city.advance(float(clock.completed % rate) / rate);
    saveBatch(Shops::Cups - city.shops.cups());
    syncStock(false);
    saveClock();
    db->query("COMMIT");
    advanceBusiness();
    advanceEvents();
    refreshRelease();
}

OnlineStore::~OnlineStore() = default;

string OnlineStore::login(const string& ticket)
{
    if (ticket.size() != 64 || ticket.find_first_not_of("0123456789abcdef") != string::npos)
        return {};
    auto rows = db->query(
        "DELETE FROM dhaka.tickets t USING dhaka.characters c, dhaka.places p "
        "WHERE t.digest=sha256(convert_to($1,'UTF8')) AND t.expires>clock_timestamp() "
        "AND t.character_id=c.character_id AND c.world=$2 AND c.format=1 AND p.place_id=c.home "
        "RETURNING c.character_id,c.name,p.kind,p.name,c.design,c.dye,c.hair,c.funds,c.overdue,"
        "c.food,c.energy,c.clean,c.social,c.joy,c.savings,c.generation", {ticket, world});
    if (rows.empty())
        return {};
    const auto& r = rows.front();
    const string& id = r[0];
    refreshRelease();
    if (players.contains(id) || suspended(id) || !admitted(id))
        return {};
    int home = -1;
    const auto& places = city.city.places;
    for (int i = 0; i < int(places.size()); ++i)
        if (places[i].kind == r[2] && places[i].name == r[3])
        {
            if (home != -1)
                return {};
            home = i;
        }
    if (home == -1 || places[home].kind != "district")
        return {};

    auto actor = std::make_unique<PlayerState>(city);
    actor->leasedHousing = true;
    auto& h = actor->household;
    h.profile.name = r[1];
    h.profile.district = actor->avatar.dest = home;
    h.profile.entrance = actor->avatar.center = places[home].spawn;
    actor->avatar.yaw = places[home].yaw;
    h.looks[0] = {std::stoi(r[4]), std::stoi(r[5]), std::stoi(r[6])};
    h.budget.funds = std::stoi(r[7]);
    h.budget.overdue = std::stoi(r[8]);
    h.budget.savings = std::stoi(r[14]);
    auto& m = h.family[0];
    m.food = std::stof(r[9]);
    m.energy = std::stof(r[10]);
    m.clean = std::stof(r[11]);
    m.social = std::stof(r[12]);
    m.joy = std::stof(r[13]);
    for (auto& item : db->query("SELECT item FROM dhaka.inventory WHERE character_id=$1 ORDER BY slot", {id}))
        h.bag.push_back(itemIndex(city.city, item[0]));
    pending.insert(id);
    generations[id] = r[15];
    players.emplace(id, std::move(actor));
    return id;
}

void OnlineStore::saveClock()
{
    if (db->query("UPDATE dhaka.worlds SET tick=$2,saved_at=clock_timestamp() "
                  "WHERE world=$1 AND format=1 AND tick<=$2 RETURNING tick", {world, to_string(clock.completed)}).empty())
        throw std::runtime_error("Stale world checkpoint");
}

void OnlineStore::save(const string& id, const PlayerState& actor)
{
    const auto& h = actor.household;
    const auto& m = h.family[0];
    const auto& look = h.looks[0];
    if (db->query("UPDATE dhaka.characters SET funds=$3,overdue=$4,food=$5,energy=$6,clean=$7,social=$8,joy=$9,"
                  "design=$10,dye=$11,hair=$12 WHERE character_id=$1 AND world=$2 AND format=1 RETURNING character_id",
                  {id, world, to_string(h.budget.funds), to_string(h.budget.overdue), to_string(m.food),
                   to_string(m.energy), to_string(m.clean), to_string(m.social), to_string(m.joy),
                   to_string(look.design), to_string(look.dye), to_string(look.hair)}).empty())
        throw std::runtime_error("Character missing during checkpoint");
}

void OnlineStore::saveBatch(int sold)
{
    // The world lock serializes both kinds of buyer. Never roll back a
    // previous debit when checkpointing a reconstructed street.
    if (db->query("INSERT INTO dhaka.tea_batches AS b(world,hour,sold) VALUES ($1,$2,$3) "
                  "ON CONFLICT(world,hour) DO UPDATE SET sold=excluded.sold "
                  "WHERE b.sold<=excluded.sold RETURNING sold",
                  {world, to_string(city.sim.clock / 60), to_string(sold)}).empty())
        throw std::runtime_error("Stale tea counter");
}

void OnlineStore::checkpoint()
{
    db->query("BEGIN");
    saveBatch(Shops::Cups - city.shops.cups());
    syncStock(false);
    for (auto& [id, actor] : players)
        save(id, *actor);
    saveClock();
    db->query("COMMIT");
}

void OnlineStore::logout(const string& id)
{
    leaveEvents(id);
    leaveCommunity(id);
    generations.erase(id);
    cancel(id);
    release(id);
    checkpoint();
    indoors.erase(id);
    pending.erase(id);
    players.erase(id);
}

int OnlineStore::batch(int shop, int item) const
{
    const int minute = city.sim.clock;
    // The Rampura dinner menu belongs to the Kitchen merchant. Its daily
    // batches must be distinct from both Banasree batches, even at the
    // 1,000,000,000-minute world limit (<1,390,000 Banasree batches).
    if (shop == 2)
        return 2000000 + minute / 1440;
    if (!shop && item == city.shops.teaItem())
        return minute / 60;
    // Other shelves reset at midnight. The district lunch van replaces
    // egg rice again on arrival, including a flood-delayed delivery.
    const int district = city.shops.teaDistrict;
    const bool lunch = shop && item == city.city.suppliers[district].meal;
    return minute / 1440 * 2 + int(lunch && minute % 1440 >= city.shops.supply.at(district).arrival);
}

void OnlineStore::saveStock(int shop, int item, int sold)
{
    if (!shop && item == city.shops.teaItem())
        return saveBatch(sold);
    if (db->query("INSERT INTO dhaka.shop_batches AS b(world,merchant,item,batch,sold) VALUES ($1,$2,$3,$4,$5) "
                  "ON CONFLICT(world,merchant,item,batch) DO UPDATE SET sold=excluded.sold "
                  "WHERE b.sold<=excluded.sold RETURNING sold",
                  {world, Market::merchant(shop), city.city.catalog[item].id, to_string(batch(shop, item)),
                   to_string(sold)}).empty())
        throw std::runtime_error("Stale shop stock");
}

void OnlineStore::syncStock(bool restore)
{
    auto& shops = city.shops;
    for (int shop : {0, 1, 2})
    {
        const auto& door = shop == 2 ? city.city.suppliers.at(rampuraDistrict()).kitchen : Market::door(shops, shop);
        const int dinnerDish = shop == 2 ? dinnerItem(2) : -1;
        for (int item : city.city.shopAt(door.id, door.sign).stock)
        {
            if ((!shop && item == shops.teaItem()) || (shop == 2 && item != dinnerDish))
                continue;
            const std::array<int, 3> key{door.id, door.sign, item};
            if (restore)
            {
                auto rows = db->query("SELECT sold FROM dhaka.shop_batches WHERE world=$1 AND merchant=$2 "
                                      "AND item=$3 AND batch=$4",
                                      {world, Market::merchant(shop), city.city.catalog[item].id, to_string(batch(shop, item))});
                if (!rows.empty())
                    shops.sold[key] = std::stoi(rows[0][0]);
            }
            else if (auto it = shops.sold.find(key); it != shops.sold.end())
                saveStock(shop, item, it->second);
        }
    }
}

// All exchange paths run on the world owner thread. Check both persisted
// balances before changing either. Publish the new in-memory state only
// after COMMIT. A database exception stops this world, as for checkpoints.
void OnlineStore::changeWallet(const string& id, int delta, int savingsDelta)
{
    const auto& budget = player(id).household.budget;
    if (db->query("UPDATE dhaka.characters SET funds=funds+$3,savings=savings+$4 "
                  "WHERE world=$1 AND character_id=$2 AND funds=$5 AND savings=$6 RETURNING funds",
                  {world, id, to_string(delta), to_string(savingsDelta), to_string(budget.funds),
                   to_string(budget.savings)}).empty())
        throw std::runtime_error("Wallet changed outside server");
}

string OnlineStore::record(const string& id, const string& request, const string& kind, int delta,
                           int item, int period, const string& peer, int given)
{
    if (peer.empty() && kind != "Deposit" && kind != "Withdrawal")
        db->query("INSERT INTO dhaka.tills AS t(world,merchant,balance) VALUES ($1,$2,$3) "
                  "ON CONFLICT(world,merchant) DO UPDATE SET balance=t.balance+excluded.balance",
                  {world, kind, to_string(-delta)});
    auto key = [&](int index) -> string { return index < 0 ? "" : city.city.catalog.at(index).id; };
    auto rows = db->query(
        "INSERT INTO dhaka.receipts(world,character_id,request_id,kind,delta,balance,savings,item,given_item,"
        "peer,peer_balance,tick,batch) SELECT c.world,c.character_id,coalesce(nullif($3,'')::uuid,gen_random_uuid()),"
        "$4,$5,c.funds,c.savings,nullif($6,''),nullif($7,''),p.character_id,p.funds,$9,nullif($10::integer,-1) "
        "FROM dhaka.characters c LEFT JOIN dhaka.characters p ON p.character_id=nullif($8,'')::uuid "
        "WHERE c.world=$1 AND c.character_id=$2 RETURNING receipt_id",
        {world, id, request, kind, to_string(delta), key(item), key(given), peer, to_string(clock.completed), to_string(period)});
    pending.insert(id);
    if (!peer.empty())
        pending.insert(peer);
    return rows.at(0).at(0);
}

vector<string> OnlineStore::history(const string& id)
{
    auto rows = db->query(
        "SELECT r.entry,r.kind,r.delta,r.balance,r.item,r.given_item,r.peer_balance,r.peer=$1,other.name,r.savings "
        "FROM dhaka.receipts r LEFT JOIN dhaka.characters other ON other.character_id="
        "CASE WHEN r.peer=$1 THEN r.character_id ELSE r.peer END "
        "WHERE r.character_id=$1 OR r.peer=$1 ORDER BY r.entry DESC LIMIT 6", {id});
    pending.erase(id);
    vector<string> result;
    for (const auto& r : rows)
    {
        bool reverse = r[7] == "t";
        int delta = std::stoi(r[2]) * (reverse ? -1 : 1);
        string summary = "#" + r[0] + "   " + r[1];
        if (!r[8].empty())
            summary += " with " + r[8];
        if (delta)
            summary += string(delta > 0 ? "   +Tk " : "   -Tk ") + to_string(std::abs(delta));
        summary += "    Wallet " + r[reverse ? 6 : 3];
        if (r[1] == "Deposit" || r[1] == "Withdrawal")
            summary += "    Bank " + r[9];
        const auto& received = r[reverse ? 5 : 4];
        const auto& given = r[reverse ? 4 : 5];
        if (!received.empty())
            summary += "   +" + received;
        if (!given.empty())
            summary += "   -" + given;
        result.push_back(summary);
    }
    return result;
}

OnlineStore::Receipt OnlineStore::buyTea(const string& id, const string& request)
{
    const int tea = city.shops.teaItem();
    return purchase(id, 0, tea, city.city.catalog[tea].price, request);
}

OnlineStore::Receipt OnlineStore::purchase(const string& id, int shop, int item, int quote, const string& request)
{
    if (!validRequest(request) || (shop != 0 && shop != 1))
        return {};
    auto& shops = city.shops;
    const auto& menu = Market::menu(shops, shop);
    if (std::find(menu.begin(), menu.end(), item) == menu.end())
        return {};
    const auto& product = city.city.catalog.at(item);
    auto prior = db->query("SELECT receipt_id,item,price,balance,tick,kind FROM dhaka.receipts "
                           "WHERE character_id=$1 AND request_id=$2", {id, request});
    if (!prior.empty())
    {
        const auto& r = prior.front();
        if (r[5] != Market::merchant(shop) || r[1] != product.id || std::stoi(r[2]) != quote)
            return {};
        return {r[0], r[1], quote, std::stoi(r[3]), std::stoll(r[4])};
    }
    auto& actor = player(id);
    auto& h = actor.household;
    const auto& door = Market::door(shops, shop);
    if (room(id) || actor.avatar.ride || !city.sim.openNow() || (actor.origin() - door.point).length() > Market::Reach ||
        !shops.remainingStock(door, item) || product.price <= 0 || product.price != quote ||
        h.budget.available() < quote || h.bag.size() >= Household::Capacity)
        return {};
    auto& sold = shops.sold[{door.id, door.sign, item}];
    db->query("BEGIN");
    saveClock();
    saveStock(shop, item, sold + 1);
    changeWallet(id, -quote);
    db->query("INSERT INTO dhaka.inventory(character_id,slot,item) VALUES ($1,$2,$3)",
              {id, to_string(h.bag.size()), product.id});
    auto receipt = record(id, request, Market::merchant(shop), -quote, item, batch(shop, item));
    db->query("COMMIT");
    ++sold;
    h.budget.funds -= quote;
    h.bag.push_back(item);
    return {receipt, product.id, quote, h.budget.funds, clock.completed};
}

string OnlineStore::bank(const string& id, bool deposit, int amount, const string& request)
{
    if (!validRequest(request) || amount <= 0)
        return "Invalid transfer";
    const string kind = deposit ? "Deposit" : "Withdrawal";
    const int delta = deposit ? -amount : amount;
    const string reply = kind + "   /   Tk " + to_string(amount);
    auto prior = db->query("SELECT kind,delta FROM dhaka.receipts WHERE character_id=$1 AND request_id=$2",
                           {id, request});
    if (!prior.empty())
        return prior[0][0] == kind && std::stoi(prior[0][1]) == delta ?
               reply : "Request already used";
    auto& budget = player(id).household.budget;
    if (amount > (deposit ? budget.available() : budget.savings) ||
        (deposit ? budget.savings : budget.funds) > INT32_MAX - amount)
        return "Check your balance";
    db->query("BEGIN");
    saveClock();
    changeWallet(id, delta, -delta);
    record(id, request, kind, delta);
    db->query("COMMIT");
    budget.funds += delta;
    budget.savings -= delta;
    return reply;
}

Housing::Access OnlineStore::Lease::access(const string& id) const
{
    if (owner.empty())
        return Housing::Vacant;
    if (owner == id)
        return Housing::Owner;
    auto key = guests.find(id);
    return key == guests.end() ? Housing::Locked : key->second.decorate ? Housing::Decorate : Housing::Visit;
}

// Rebuild the small building directory under the same world lock as the
// street. Never query the database from the per-frame replication loop.
void OnlineStore::loadHomes()
{
    flats = {};
    auto rows = db->query(
        "SELECT u.unit,u.door,l.owner,l.start_minute,l.daily,f.palette,f.rug,"
        "coalesce((SELECT max(through_day) FROM dhaka.rent_payments r WHERE r.world=$1 AND r.unit=u.unit),0) "
        "FROM dhaka.units u LEFT JOIN dhaka.leases l ON l.unit=u.unit AND l.world=$1 "
        "LEFT JOIN dhaka.furnishings f ON f.world=l.world AND f.unit=l.unit "
        "WHERE u.building='road5' ORDER BY u.unit", {world});
    if (rows.size() != flats.size())
        throw std::runtime_error("Missing Road 5 units");
    for (const auto& r : rows)
    {
        int unit = std::stoi(r[0]);
        auto& flat = flats.at(unit - 1);
        if (r[1] != Housing::door(unit))
            throw std::runtime_error("Unknown Road 5 address");
        if (r[2].empty())
            continue;
        flat.owner = r[2];
        flat.start = std::stoi(r[3]);
        flat.daily = std::stoi(r[4]);
        flat.palette = std::stoi(r[5]);
        flat.rug = r[6] == "t";
        flat.paidThrough = std::stoi(r[7]);
    }
    for (const auto& r : db->query("SELECT k.unit,k.guest,k.key_id,c.name,k.decorate FROM dhaka.guest_keys k "
                                   "JOIN dhaka.characters c ON c.character_id=k.guest WHERE k.world=$1", {world}))
        flats.at(std::stoi(r[0]) - 1).guests.emplace(r[1], Housing::Key{std::stoi(r[2]), r[3], r[4] == "t"});
    for (const auto& r : db->query("SELECT unit,item FROM dhaka.pantry WHERE world=$1 ORDER BY unit,slot", {world}))
        flats.at(std::stoi(r[0]) - 1).pantry.push_back(itemIndex(city.city, r[1]));
}

Housing::Report OnlineStore::homes(const string& id) const
{
    Housing::Report report;
    for (int i = 0; i < Housing::Flats; ++i)
    {
        const auto& flat = flats[i];
        report.access[i] = flat.access(id);
        if (report.access[i] != Housing::Owner)
            continue;
        report.owned = i + 1;
        report.daily = flat.daily;
        report.days = (city.sim.clock - flat.start) / 1440;
        // Bill completed 24-hour periods. Paying at the cap forgives
        // excess days, including time while the server was shut down.
        report.due = std::clamp(report.days - Housing::Grace - flat.paidThrough, 0, Housing::Cap) * flat.daily;
        report.pantry = int(flat.pantry.size());
        for (const auto& [guest, key] : flat.guests)
            report.keys.push_back(key);
    }
    return report;
}

int OnlineStore::room(const string& id) const
{
    auto it = indoors.find(id);
    return it == indoors.end() ? 0 : it->second;
}

int OnlineStore::decor(int unit) const
{
    const auto& flat = flats.at(unit - 1);
    return flat.palette + (flat.rug ? 4 : 0);
}

void OnlineStore::moveHome(const string& id, int unit)
{
    auto& avatar = player(id).avatar;
    avatar.inside = unit != 0;
    avatar.walking = false;
    avatar.velocity = {};
    if (unit)
    {
        avatar.home = {};
        if (flats.at(unit - 1).owner != id)
            avatar.home.pos = {1.02f, 0, -1.34f};
        indoors[id] = unit;
    }
    else
    {
        indoors.erase(id);
        auto& member = player(id).household.family[0];
        if (member.current() && (member.current()->kind == Sleep || member.current()->kind == Shower))
            member.queue.clear();
    }
}

string OnlineStore::homeAction(const string& id, Housing::Action action, int unit, int target)
{
    using namespace Housing;
    auto& actor = player(id);
    auto& house = actor.household;
    if (actor.avatar.ride)
        return "Leave the vehicle first";
    const int current = room(id);
    if (unit < 1 || unit > Flats || (current && current != unit))
        return "Choose a valid flat";
    const auto& flat = flats[unit - 1];
    const auto access = flat.access(id);
    const auto number = to_string(unit);
    if (action == Leave && current)
    {
        moveHome(id, 0);
        return "Back on Road 5";
    }
    if (action == Enter)
    {
        if (current || !atGate(actor.origin()) || access < Housing::Visit)
            return "Entry denied";
        moveHome(id, unit);
        return "Welcome to " + door(unit);
    }

    // Validate before beginning a write. A database failure terminates
    // this world and PostgreSQL rolls back the unfinished transaction.
    auto begin = [&] {
        db->query("BEGIN");
        saveClock();
    };
    string result;
    if (action == Claim)
    {
        if (current || !atGate(actor.origin()))
            return "Walk to the Road 5 gate";
        if (access != Vacant || homes(id).owned)
            return "Lease unavailable";
        begin();
        auto lease = db->query("INSERT INTO dhaka.leases(world,unit,owner,start_minute,daily) VALUES ($1,$2,$3,$4,$5) "
                               "ON CONFLICT DO NOTHING RETURNING unit",
                               {world, number, id, to_string(city.sim.clock), to_string(Daily)});
        if (lease.empty())
        {
            db->query("ROLLBACK");
            loadHomes();
            return "Lease unavailable";
        }
        db->query("INSERT INTO dhaka.furnishings(world,unit) VALUES ($1,$2)", {world, number});
        result = "Leased " + door(unit) + "   /   Two days free";
    }
    else if (action == Invite || action == AllowDecor)
    {
        if (access != Owner || current || !atGate(actor.origin()))
            return "Invite a neighbour at the gate";
        auto it = std::find_if(players.begin(), players.end(), [&](const auto& entry)
        {
            return target > 0 && entry.second->actorId == PlayerId(target);
        });
        if (it == players.end() || it->first == id || room(it->first) || !atGate(it->second->origin()))
            return "Guest must be at the gate";
        if (!canContact(id, it->first))
            return "Invitation unavailable";
        if (!flat.guests.contains(it->first) && flat.guests.size() >= MaxKeys)
            return "Revoke a key first";
        begin();
        db->query("INSERT INTO dhaka.guest_keys(world,unit,guest,decorate) VALUES ($1,$2,$3,$4) "
                  "ON CONFLICT(world,unit,guest) DO UPDATE SET decorate=excluded.decorate",
                  {world, number, it->first, action == AllowDecor ? "true" : "false"});
        result = "Key issued to " + it->second->household.profile.name;
    }
    else if (action == Revoke)
    {
        if (access != Owner)
            return "Owner only";
        begin();
        auto guest = db->query("DELETE FROM dhaka.guest_keys WHERE world=$1 AND unit=$2 AND key_id=$3 RETURNING guest",
                               {world, number, to_string(target)});
        db->query("COMMIT");
        loadHomes();
        if (guest.empty())
            return "Key unavailable";
        if (room(guest[0][0]) == unit)
            moveHome(guest[0][0], 0);
        return "Key revoked";
    }
    else if (action == Paint || action == Rug)
    {
        if (!current || access < Decorate)
            return "Decorating permission required";
        begin();
        db->query(action == Paint ?
                  "UPDATE dhaka.furnishings SET palette=(palette+1)%3 WHERE world=$1 AND unit=$2" :
                  "UPDATE dhaka.furnishings SET rug=NOT rug WHERE world=$1 AND unit=$2", {world, number});
        result = "Furnishings updated";
    }
    else if (action == StoreTea || action == TakeTea)
    {
        if (!current || access != Owner)
            return "Private pantry";
        bool store = action == StoreTea;
        const int tea = city.shops.teaItem();
        auto next = house.bag;
        auto found = std::find(next.begin(), next.end(), tea);
        auto stored = std::find(flat.pantry.begin(), flat.pantry.end(), tea);
        if (store ? found == next.end() : stored == flat.pantry.end())
            return "No milk tea to move";
        if (store ? flat.pantry.size() >= 12 : next.size() >= Household::Capacity)
            return store ? "Pantry full" : "Bag full";
        begin();
        if (store)
        {
            next.erase(found);
            db->query("INSERT INTO dhaka.pantry(world,unit,slot,item) VALUES ($1,$2,$3,'milk-tea')",
                      {world, number, to_string(flat.pantry.size())});
        }
        else
        {
            auto pantry = flat.pantry;
            pantry.erase(pantry.begin() + (stored - flat.pantry.begin()));
            replacePantry(unit, pantry);
            next.push_back(tea);
        }
        replaceBag(id, next);
        db->query("COMMIT");
        house.bag.swap(next);
        loadHomes();
        return store ? "Milk tea stored" : "Milk tea packed";
    }
    else if (action == Pay && access == Owner)
    {
        const auto bill = homes(id);
        if (!bill.due || bill.due != target)
            return "Check the current rent statement";
        if (house.budget.available() < bill.due)
            return "Insufficient funds";
        begin();
        changeWallet(id, -bill.due);
        auto receipt = record(id, {}, "Rent", -bill.due);
        db->query("INSERT INTO dhaka.rent_payments(world,unit,through_day,paid,tick,receipt_id) VALUES ($1,$2,$3,$4,$5,$6)",
                  {world, number, to_string(bill.days - Grace), to_string(bill.due), to_string(clock.completed), receipt});
        db->query("COMMIT");
        house.budget.funds -= bill.due;
        loadHomes();
        return "Rent paid   /   Tk " + to_string(bill.due);
    }
    else
        return "Action unavailable";
    db->query("COMMIT");
    loadHomes();
    return result;
}
} // namespace Dhaka

namespace Dhaka
{
void OnlineStore::loadFleet()
{
    auto& network = city.transport;
    const auto& map = city.city;
    auto lake = std::find_if(map.places.begin(), map.places.end(), [](const Place& p)
                              { return p.kind == "district" && p.name == "Hatirjheel"; });
    if (lake == map.places.end())
        throw std::runtime_error("Missing Hatirjheel terminal");
    Route route = map.path(map.closest(Banasree::Junction), map.closest(lake->spawn * (1 / Units)));
    if (route.nodes.size() < 2 || route.length() < 300)
        throw std::runtime_error("Missing Road 5 transit route");
    line = int(network.buses.size());
    network.buses.push_back({std::move(route)});
    auto& bus = network.buses.back();
    bus.publicLine = bus.express = true;
    bus.indexStops(map);
    bus.trips = city.sim.clock / (Transit::LegSeconds / 60);
    bus.sign = bus.trips % 2 ? -1 : 1;
    network.scheduleExpress(bus, city.sim.clock * 60.);
    db->query("INSERT INTO dhaka.vehicles(world,vehicle) VALUES ($1,1),($1,2),($1,3) ON CONFLICT DO NOTHING", {world});
    auto fleet = db->query("SELECT owner,bay FROM dhaka.vehicles WHERE world=$1 ORDER BY vehicle", {world});
    owner = fleet.at(0)[0];
    car.bay = std::stoi(fleet.at(0)[1]);
    cycle.bay = std::stoi(fleet.at(1)[1]);
    for (int i : {0, 1})
    {
        V2 dir;
        float at = i ? bus.route.length() - 25 : 50;
        auto lane = map.followStreet(bus.route, at, i ? -1 : 1, TravelWay::Lane, dir);
        platforms[i] = i ? network.nearestSidewalk(lane) : Banasree::street(-50, -7);
        auto& sedan = car.parking[i];
        auto& bike = cycle.parking[i];
        sedan = map.parkedSedan(platforms[i] + dir * .64f);
        bike = map.parkedSedan(platforms[i] - dir * .64f);
        if (!sedan.model || !bike.model || (sedan.pos - bike.pos).length() < .8f ||
            map.streetHeight(platforms[i]) != PavingHeight)
            throw std::runtime_error("Missing safe transit bays");
        sedan.route = Transit::StreetBase + Transit::Sedan;
        bike.route = Transit::StreetBase + Transit::Cycle;
        bike.model = 21;
    }
    network.shuttles = {car.parking[car.bay - 1], cycle.parking[cycle.bay - 1]};
}

Transit::Report OnlineStore::travel(const string& id) const
{
    using namespace Transit;
    const auto& actor = player(id);
    const auto& a = actor.avatar;
    const auto& bus = city.transport.buses.at(line);
    Report r;
    r.nearest = (a.center - platforms[0]).length() < (a.center - platforms[1]).length() ? Road : Lake;
    r.platform = platforms[r.nearest - 1];
    if (!a.inside && !a.ride && (a.center - r.platform).length() <= Units * 10)
        r.stop = r.nearest;
    r.claimed = !owner.empty();
    r.mine = owner == id;
    r.moving = car.departure >= 0;
    r.arrived = car.arrived;
    r.car = car.arrived ? 3 - car.bay : r.moving ? 0 : car.bay;
    r.cycle = cycle.departure < 0 ? cycle.bay : 0;
    for (const auto& [key, other] : players)
        if (other->avatar.ride == Sedan)
            (other->avatar.seat == 1 ? r.driver : r.passenger) = int(other->actorId);
    r.free = Bus::Capacity - bus.riders - city.transport.passengers(line);
    r.residents = bus.riders;
    r.fare = Economy::busFare(bus.route.length());
    r.hire = city.sim.weather.rickshawFare(bus.route.length());
    int phase = (city.sim.clock % (LegSeconds / 60)) * 60 + int(city.sim.fraction * 60);
    int origin = bus.sign > 0 ? Road : Lake;
    r.bus = phase < TerminalSeconds ? origin : 0;
    r.seconds = (origin == r.nearest ? (r.bus ? TerminalSeconds : 2 * LegSeconds) : LegSeconds) - phase;
    if (a.ride == Express)
    {
        r.destination = 3 - origin;
        r.remaining = LegSeconds - phase;
    }
    else if (a.ride)
    {
        const auto& shuttle = a.ride == Sedan ? car : cycle;
        r.destination = 3 - shuttle.bay;
        const auto& body = city.transport.shuttles[a.ride - 1];
        r.remaining = int(std::ceil((bus.route.length() - body.distance) / (a.ride == Sedan ? 8 : 3)));
    }
    return r;
}

void OnlineStore::disembark(Player& avatar, int stop)
{
    // Separate arrivals along the pavement. Test the actual kerb, street
    // furniture and current traffic before accepting a free space.
    auto point = platforms.at(stop - 1);
    avatar.center = point;
    V2 axis = car.parking.at(stop - 1).dir;
    for (int slot : {0, 1, -1, 2, -2, 3, -3})
    {
        V2 candidate = point + axis * (.24f * slot);
        if (city.city.streetHeight(candidate) != PavingHeight ||
            (city.transport.walk(candidate, {}) - candidate).length() > .001f)
            continue;
        if (std::none_of(players.begin(), players.end(), [&](const auto& entry)
        {
            const auto& other = entry.second->avatar;
            return &other != &avatar && other.onFoot() && (other.center - candidate).length() < .22f;
        }))
        {
            avatar.center = candidate;
            break;
        }
    }
    avatar.bus = avatar.riding = -1;
    avatar.ride = avatar.seat = 0;
    avatar.velocity = {};
    avatar.walking = false;
}

void OnlineStore::park(int vehicle, int stop)
{
    auto& shuttle = vehicle == Transit::Sedan ? car : cycle;
    if (stop != shuttle.bay)
    {
        db->query("BEGIN");
        saveClock();
        if (db->query("UPDATE dhaka.vehicles SET bay=$3 WHERE world=$1 AND vehicle=$2 AND bay=$4 RETURNING bay",
                      {world, to_string(vehicle), to_string(stop), to_string(shuttle.bay)}).empty())
            throw std::runtime_error("Parking location changed outside server");
        db->query("COMMIT");
    }
    shuttle.bay = stop;
    shuttle.departure = -1;
    shuttle.arrived = false;
    city.transport.shuttles[vehicle - 1] = shuttle.parking.at(stop - 1);
    for (auto& [id, actor] : players)
        if (actor->avatar.ride == vehicle)
            disembark(actor->avatar, stop);
}

void OnlineStore::release(const string& id)
{
    auto& avatar = player(id).avatar;
    if (avatar.ride == Transit::Sedan)
    {
        if (avatar.seat == 1)
            park(Transit::Sedan, car.arrived ? 3 - car.bay : car.bay);
        else
            --city.transport.shuttles[0].riders;
    }
}

string OnlineStore::ride(const string& id, Transit::Action action, int destination, int quote, const string& request)
{
    using namespace Transit;
    auto& actor = player(id);
    auto& a = actor.avatar;
    const Report r = travel(id);
    if (a.inside || (destination != Road && destination != Lake))
        return "Choose a valid stop";
    if (action == Exit)
    {
        if (a.ride != Sedan || (r.moving && !r.arrived))
            return "Wait for a safe stop";
        release(id);
        disembark(a, r.car);
        return "Back on the pavement";
    }
    if (action == Depart || action == Park)
    {
        if (!r.mine || a.ride != Sedan || a.seat != 1 || destination != 3 - car.bay)
            return "Only the driver can do that";
        if (action == Park)
        {
            if (!r.arrived)
                return "Reach the bay first";
            park(Sedan, destination);
            return "Parked at " + name(destination);
        }
        if (r.moving)
            return "Already on the road";
        car.departure = clock.completed;
        return "Driving to " + name(destination);
    }
    if (a.ride || !r.stop || destination != 3 - r.stop)
        return "Board at the departure stop";
    auto take = [&](int vehicle, int seat)
    {
        a.ride = vehicle;
        a.seat = seat;
        a.walking = false;
        a.velocity = {};
        if (vehicle != Express)
        {
            auto& body = city.transport.shuttles[vehicle - 1];
            ++body.riders;
            a.center = body.pos;
            a.heading = body.dir.yaw();
        }
    };
    if (action == Drive || action == Join)
    {
        if (r.car != r.stop || r.moving)
            return "Sedan unavailable";
        if (action == Join)
        {
            if (!r.driver || r.passenger)
                return "No guest seat";
            take(Sedan, 2);
            return "Guest seat";
        }
        if (r.claimed && !r.mine)
            return "Owner only";
        if (!r.claimed)
        {
            if (db->query("UPDATE dhaka.vehicles SET owner=$2 WHERE world=$1 AND vehicle=1 AND owner IS NULL RETURNING owner",
                          {world, id}).empty())
                throw std::runtime_error("Unexpected sedan owner");
            owner = id;
        }
        take(Sedan, 1);
        return "Driver seat";
    }
    if ((action != Hire && action != Board) || !validRequest(request))
        return "Invalid fare request";
    bool hired = action == Hire;
    if (hired ? r.cycle != r.stop : r.bus != r.stop || r.free <= 0)
        return "No seat available";
    int price = hired ? r.hire : r.fare;
    auto& wallet = actor.household.budget;
    if (price != quote || wallet.available() < price)
        return "Check the fare and wallet";
    if (!db->query("SELECT 1 FROM dhaka.receipts WHERE character_id=$1 AND request_id=$2", {id, request}).empty())
        return "Fare already paid";
    int seat = 1;
    if (!hired)
    {
        // Residents fill the remaining capacity. Keep each player's
        // number stable even when another passenger signs out.
        std::array<bool, Bus::Capacity + 1> occupied{};
        for (const auto& [key, other] : players)
            if (other->avatar.ride == Express)
                occupied.at(other->avatar.seat) = true;
        while (occupied.at(seat))
            ++seat;
    }
    int balance = wallet.funds - price;
    db->query("BEGIN");
    saveClock();
    changeWallet(id, -price);
    auto receipt = record(id, request, hired ? "Rickshaw" : "Bus", -price);
    db->query("INSERT INTO dhaka.fares(world,character_id,request_id,vehicle,origin,price,balance,tick,receipt_id) "
              "VALUES ($1,$2,$3,$4,$5,$6,$7,$8,$9)", {world, id, request, to_string(hired ? Cycle : Express),
              to_string(r.stop), to_string(price), to_string(balance), to_string(clock.completed), receipt});
    db->query("COMMIT");
    wallet.funds = balance;
    take(hired ? Cycle : Express, seat);
    if (hired)
        cycle.departure = clock.completed;
    else
    {
        auto& bus = city.transport.buses[line];
        a.bus = line;
        a.riding = bus.trips;
        V2 dir;
        a.center = city.city.busPosition(bus, dir);
        a.heading = dir.yaw();
    }
    return "Paid Tk " + to_string(price) + " to " + name(destination);
}

void OnlineStore::advanceRides()
{
    using namespace Transit;
    const auto& bus = city.transport.buses.at(line);
    for (int vehicle : {Sedan, Cycle})
    {
        auto& shuttle = vehicle == Sedan ? car : cycle;
        if (shuttle.departure < 0 || shuttle.arrived)
            continue;
        auto& body = city.transport.shuttles[vehicle - 1];
        const float speed = vehicle == Sedan ? 8 : 3;
        float length = bus.route.length();
        body.distance = std::min(length, float(clock.completed - shuttle.departure) * speed * 60 / ServerClock::TicksPerMinute);
        body.sign = shuttle.bay == Road ? 1 : -1;
        float at = body.sign > 0 ? body.distance : length - body.distance;
        body.pos = city.city.followStreet(bus.route, along(length, at), body.sign, TravelWay::Lane, body.dir);
        body.driver.rolling = body.distance * Units;
        body.driver.velocity = speed;
        if (body.distance == length)
        {
            shuttle.arrived = true;
            body.driver.velocity = 0;
            if (vehicle == Cycle)
                park(vehicle, 3 - shuttle.bay);
        }
    }
    for (auto& [id, actor] : players)
    {
        auto& a = actor->avatar;
        if (a.ride == Express)
        {
            if (bus.trips != a.riding)
                disembark(a, bus.sign > 0 ? Road : Lake);
            else
            {
                V2 dir;
                a.center = city.city.busPosition(bus, dir);
                a.heading = dir.yaw();
            }
        }
        else if (a.ride)
        {
            const auto& body = city.transport.shuttles[a.ride - 1];
            a.center = body.pos;
            a.heading = body.dir.yaw();
        }
    }
}
}

namespace Dhaka
{
// Validate the entire old bag before compacting its six slots. A failed
// comparison aborts the exchange, including the other player's writes.
void OnlineStore::replaceBag(const string& id, const vector<int>& next)
{
    const auto& old = player(id).household.bag;
    auto rows = db->query("DELETE FROM dhaka.inventory WHERE character_id=$1 RETURNING slot,item", {id});
    if (rows.size() != old.size())
        throw std::runtime_error("Unexpected bag size");
    for (const auto& r : rows)
        if (city.city.catalog.at(old.at(std::stoi(r[0]))).id != r[1])
            throw std::runtime_error("Unexpected bag contents");
    for (size_t slot = 0; slot < next.size(); ++slot)
        db->query("INSERT INTO dhaka.inventory(character_id,slot,item) VALUES ($1,$2,$3)",
                  {id, to_string(slot), city.city.catalog.at(next[slot]).id});
}

bool OnlineStore::closeEnough(const string& id, const string& peer) const
{
    const auto& a = player(id);
    const auto& b = player(peer);
    return !room(id) && !room(peer) && !a.avatar.ride && !b.avatar.ride &&
           (a.origin() - b.origin()).length() <= Market::Reach;
}

void OnlineStore::cancel(const string& id)
{
    if (auto it = deals.find(id); it != deals.end())
    {
        deals.erase(it->second.peer);
        deals.erase(it);
    }
}

void OnlineStore::expireTrades()
{
    vector<string> expired;
    for (const auto& [id, deal] : deals)
        if (id < deal.peer && (clock.completed >= deal.expires || !closeEnough(id, deal.peer)))
            expired.push_back(id);
    for (const auto& id : expired)
        cancel(id);
}

Market::Trade OnlineStore::offer(const string& id) const
{
    auto it = deals.find(id);
    if (it == deals.end())
        return {};
    const auto& d = it->second;
    return {int(player(d.peer).actorId), d.revision, d.expires, d.terms, deals.at(d.peer).terms};
}

string OnlineStore::trade(const string& id, Market::Action action, int64_t version, int target, Market::Offer terms)
{
    using namespace Market;
    expireTrades();
    if (action == Invite)
    {
        auto it = std::find_if(players.begin(), players.end(), [&](const auto& pair)
        {
            return target > 0 && pair.second->actorId == PlayerId(target);
        });
        if (it == players.end() || it->first == id || !closeEnough(id, it->first))
            return "Meet on the same pavement";
        const auto& peer = it->first;
        if (!canContact(id, peer))
            return "Invitation unavailable";
        if (deals.contains(id) || deals.contains(peer))
            return "Already trading";
        const auto expires = clock.completed + Seconds * ServerClock::Rate;
        deals.emplace(id, Deal{peer, ++revision, expires});
        deals.emplace(peer, Deal{id, revision, expires});
        return "Trade opened";
    }
    if (!deals.contains(id))
        return "Trade closed";
    auto& mine = deals.at(id);
    if (mine.revision != version)
        return "Offer changed   /   Review both sides";
    if (action == Cancel)
    {
        cancel(id);
        return "Trade cancelled";
    }
    const string peer = mine.peer;
    auto& theirs = deals.at(peer);
    auto& a = player(id).household;
    auto& b = player(peer).household;
    auto valid = [](const Household& h, const Offer& o)
    {
        return o.cash >= 0 && o.cash <= h.budget.available() &&
               ((o.slot == -1 && o.item == -1) ||
                (size_t(o.slot) < h.bag.size() && h.bag[o.slot] == o.item));
    };
    if (action == Edit)
    {
        if (!valid(a, terms))
            return "Check your bag and wallet";
        if (terms.cash && theirs.terms.cash)
            return "Only one side adds cash";
        terms.confirmed = false;
        mine.terms = terms;
        theirs.terms.confirmed = false;
        mine.revision = theirs.revision = ++revision;
        return "Offer updated   /   Both must confirm";
    }
    if (action != Confirm)
        return "Invalid action";
    const auto& x = mine.terms;
    const auto& y = theirs.terms;
    if (x.item < 0 && y.item < 0 && !x.cash && !y.cash)
        return "Add an item or cash";
    const int delta = y.cash - x.cash;
    if (!valid(a, x) || !valid(b, y) || int64_t(a.budget.funds) + delta > INT32_MAX ||
        int64_t(b.budget.funds) - delta > INT32_MAX)
    {
        cancel(id);
        return "Bag or wallet changed   /   Trade cancelled";
    }
    auto swapItems = [](vector<int> bag, const Offer& out, const Offer& in)
    {
        if (out.slot >= 0)
            bag.erase(bag.begin() + out.slot);
        if (in.item >= 0)
            bag.push_back(in.item);
        return bag;
    };
    auto left = swapItems(a.bag, x, y), right = swapItems(b.bag, y, x);
    if (left.size() > Household::Capacity || right.size() > Household::Capacity)
        return "Bag full   /   Change the offer";
    if (!y.confirmed)
    {
        mine.terms.confirmed = true;
        return "Confirmed   /   Waiting for partner";
    }
    db->query("BEGIN");
    saveClock();
    changeWallet(id, delta);
    changeWallet(peer, -delta);
    replaceBag(id, left);
    replaceBag(peer, right);
    record(id, {}, "Trade", delta, y.item, -1, peer, x.item);
    db->query("COMMIT");
    a.budget.funds += delta;
    b.budget.funds -= delta;
    a.bag.swap(left);
    b.bag.swap(right);
    cancel(id);
    return "Trade complete";
}

// Each feature shares the private database connection and the world's
// transaction boundary. Keep libpq and its runtime loader local to this unit.
#include "Business.inc"
#include "Community.inc"
#include "Events.inc"
#include "Daily.inc"
#include "Release.inc"
} // namespace Dhaka
