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
    if (!city.sim.openNow() || !shops.atCounter(players.at(id)->origin()) || !shops.cups())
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
} // namespace Dhaka
