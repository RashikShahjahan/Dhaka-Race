#include "OnlineStore.h"
#include <cstdlib>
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
        void* handle = dlopen(path ? path : "libpq.5.dylib", RTLD_NOW | RTLD_LOCAL);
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
    while (city.sim.clock < target)
    {
        if (city.sim.clock % 60 == 59)
            saveBatch(Shops::Cups - city.shops.cups());
        city.minute();
    }
    city.advance(float(clock.completed % rate) / rate);
    saveBatch(Shops::Cups - city.shops.cups());
    saveClock();
    db->query("COMMIT");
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
        "c.food,c.energy,c.clean,c.social,c.joy", {ticket, world});
    if (rows.empty())
        return {};
    const auto& r = rows.front();
    const string& id = r[0];
    if (players.contains(id))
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
    auto& m = h.family[0];
    m.food = std::stof(r[9]);
    m.energy = std::stof(r[10]);
    m.clean = std::stof(r[11]);
    m.social = std::stof(r[12]);
    m.joy = std::stof(r[13]);
    for (auto& item : db->query("SELECT item FROM dhaka.inventory WHERE character_id=$1 ORDER BY slot", {id}))
        h.bag.push_back(itemIndex(city.city, item[0]));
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
    for (auto& [id, actor] : players)
        save(id, *actor);
    saveClock();
    db->query("COMMIT");
}

void OnlineStore::logout(const string& id)
{
    checkpoint();
    indoors.erase(id);
    players.erase(id);
}

OnlineStore::Receipt OnlineStore::buyTea(const string& id, const string& request)
{
    auto& h = players.at(id)->household;
    if (request.size() != 32 || request.find_first_not_of("0123456789abcdef") != string::npos)
        return {};
    auto prior = db->query("SELECT receipt_id,item,price,balance,tick FROM dhaka.receipts "
                           "WHERE character_id=$1 AND request_id=$2", {id, request});
    if (!prior.empty())
    {
        const auto& r = prior.front();
        return {r[0], r[1], std::stoi(r[2]), std::stoi(r[3]), std::stoll(r[4])};
    }
    auto& shops = city.shops;
    if (room(id) || !city.sim.openNow() || !shops.atCounter(players.at(id)->origin()) || !shops.cups())
        return {};
    int index = shops.teaItem();
    const auto& tea = city.city.catalog[index];
    if (tea.price <= 0 || h.budget.available() < tea.price || h.bag.size() >= Household::Capacity)
        return {};
    int balance = h.budget.funds - tea.price;
    db->query("BEGIN");
    saveClock();
    saveBatch(Shops::Cups - shops.cups() + 1);
    if (db->query("UPDATE dhaka.characters SET funds=$3 WHERE character_id=$1 AND world=$2 AND funds=$4 "
                  "RETURNING funds", {id, world, to_string(balance), to_string(h.budget.funds)}).empty())
        throw std::runtime_error("Wallet changed outside the server");
    db->query("INSERT INTO dhaka.inventory(character_id,slot,item) VALUES ($1,$2,$3)",
              {id, to_string(h.bag.size()), tea.id});
    auto sale = db->query("INSERT INTO dhaka.receipts(character_id,request_id,item,price,balance,tick,tea_hour) "
                          "VALUES ($1,$2,$3,$4,$5,$6,$7) RETURNING receipt_id",
                          {id, request, tea.id, to_string(tea.price), to_string(balance), to_string(clock.completed),
                           to_string(city.sim.clock / 60)});
    db->query("COMMIT");
    ++shops.sold[shops.teaKey()];
    h.budget.funds = balance;
    h.bag.push_back(index);
    return {sale[0][0], tea.id, tea.price, balance, clock.completed};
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
        indoors.erase(id);
}

string OnlineStore::homeAction(const string& id, Housing::Action action, int unit, int target)
{
    using namespace Housing;
    auto& actor = player(id);
    auto& house = actor.household;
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
        const auto& source = store ? house.bag : flat.pantry;
        const auto& dest = store ? flat.pantry : house.bag;
        if (source.empty() || source.back() != city.shops.teaItem())
            return "No milk tea to move";
        if (dest.size() >= (store ? 12 : Household::Capacity))
            return store ? "Pantry full" : "Bag full";
        begin();
        auto moved = db->query(store ?
            "WITH moved AS (DELETE FROM dhaka.inventory WHERE character_id=$1 AND slot=$4 AND item='milk-tea' RETURNING item) "
            "INSERT INTO dhaka.pantry(world,unit,slot,item) SELECT $2,$3,$5,item FROM moved RETURNING item" :
            "WITH moved AS (DELETE FROM dhaka.pantry WHERE world=$2 AND unit=$3 AND slot=$4 AND item='milk-tea' RETURNING item) "
            "INSERT INTO dhaka.inventory(character_id,slot,item) SELECT $1,$5,item FROM moved RETURNING item",
            {id, world, number, to_string(source.size() - 1), to_string(dest.size())});
        if (moved.empty())
            throw std::runtime_error("Missing tea during transfer");
        db->query("COMMIT");
        if (store)
            house.bag.pop_back();
        else
            house.bag.push_back(city.shops.teaItem());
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
        if (db->query("UPDATE dhaka.characters SET funds=funds-$3 WHERE world=$1 AND character_id=$2 AND funds=$4 "
                      "RETURNING funds", {world, id, to_string(bill.due), to_string(house.budget.funds)}).empty())
            throw std::runtime_error("Wallet changed during rent payment");
        db->query("INSERT INTO dhaka.rent_payments(world,unit,through_day,paid,tick) VALUES ($1,$2,$3,$4,$5)",
                  {world, number, to_string(bill.days - Grace), to_string(bill.due), to_string(clock.completed)});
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
