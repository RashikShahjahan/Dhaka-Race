// The durable Road 5 franchise is separate from the public M5 tea batch.
// All commands and scheduled events run under the dedicated world's lock.
namespace
{
string stallTime(int minute)
{
    return "D" + to_string(minute / 1440 + 1) + " " + to_string(minute % 1440 / 60) +
           (minute % 60 < 10 ? ":0" : ":") + to_string(minute % 60);
}
} // namespace

OnlineStore::Stall OnlineStore::stallState()
{
    auto rows = db->query(
        "SELECT t.owner,t.invitee,s.shift,s.employee,s.name,t.through_day,t.cash,t.stock,t.price,"
        "coalesce(t.delivery,-1),coalesce(t.expiry,-1),coalesce(s.resident,-1),coalesce(s.started,0),"
        "coalesce(s.until_minute,0),coalesce(s.attended,0) FROM dhaka.stalls t "
        "LEFT JOIN dhaka.stall_shifts s ON s.world=t.world AND s.ended IS NULL WHERE t.world=$1", {world});
    if (rows.empty())
        return {};
    const auto& r = rows.front();
    return {r[0], r[1], r[2], r[3], r[4], std::stoi(r[5]), std::stoi(r[6]), std::stoi(r[7]),
            std::stoi(r[8]), std::stoi(r[9]), std::stoi(r[10]), std::stoi(r[11]), std::stoi(r[12]),
            std::stoi(r[13]), std::stoi(r[14])};
}

bool OnlineStore::atStall(const string& id) const
{
    return players.contains(id) && !room(id) && !player(id).avatar.ride &&
           (player(id).origin() - city.shops.counter().point).length() <= Market::Reach;
}

// The counter, immutable journal, player wallet and inventory share one commit.
// Callers publish resident and player state only after the commit succeeds.
void OnlineStore::stallEntry(int minute, const string& kind, int delta, int cups, const string& who,
                             int resident, const string& name, const string& shift)
{
    int wallet = who.empty() ? 0 : -delta;
    if (wallet)
    {
        if (players.contains(who))
            changeWallet(who, wallet);
        else if (wallet < 0 || db->query("UPDATE dhaka.characters SET funds=funds+$3 "
                 "WHERE world=$1 AND character_id=$2 RETURNING funds", {world, who, to_string(wallet)}).empty())
            throw std::runtime_error("Missing employee during payroll");
    }
    db->query("UPDATE dhaka.stalls SET cash=cash+$2,stock=stock+$3 WHERE world=$1",
              {world, to_string(delta), to_string(cups)});
    db->query("INSERT INTO dhaka.stall_entries(world,minute,kind,delta,cups,character_id,wallet,resident,name,shift) "
              "VALUES ($1,$2,$3,$4,$5,nullif($6,'')::uuid,$7,nullif($8::integer,-1),$9,nullif($10,'')::bigint)",
              {world, to_string(minute), kind, to_string(delta), to_string(cups), who, to_string(wallet),
               to_string(resident), name, shift});
}

void OnlineStore::stallInterval(const Stall& stall, int minute, bool crowd)
{
    if (stall.shift.empty() || minute < stall.started || minute >= stall.until ||
        (!stall.employee.empty() && !atStall(stall.employee)))
        return;
    if (crowd && !db->query("SELECT 1 FROM dhaka.stall_entries WHERE world=$1 AND minute=$2 AND kind='Crowd'",
                            {world, to_string(minute)}).empty())
        return;
    const auto& ids = city.city.districts.at(city.shops.teaDistrict).profiles;
    auto seed = weatherSeed(minute + int(crowd));
    int buyer = -1;
    if (stall.stock && (crowd || minute % 30 == 0))
    {
        for (size_t i = 0; i < ids.size(); ++i)
        {
            int candidate = ids[(seed + i) % ids.size()];
            const auto& person = city.population.people.at(candidate);
            if (candidate == stall.resident || person.age < 18 || city.population.reserved(candidate) ||
                person.life.wallet < stall.price || person.life.orderDay == minute / 1440)
                continue;
            buyer = candidate;
            break;
        }
    }
    if (crowd && buyer < 0)
        return;
    // Progress and the corresponding sale are indivisible. A crowd sale is
    // additional demand and never advances the regular shift schedule.
    db->query("BEGIN");
    saveClock();
    if (!crowd)
        db->query("UPDATE dhaka.stall_shifts SET attended=$2 WHERE shift=$1",
                  {stall.shift, to_string(minute - stall.started)});
    if (buyer >= 0)
        stallEntry(minute, crowd ? "Crowd" : "Sale", stall.price, -1, {}, buyer,
                   city.population.people.at(buyer).name, stall.shift);
    db->query("COMMIT");
    if (buyer >= 0)
    {
        auto& life = city.population.people.at(buyer).life;
        life.orderDay = minute / 1440;
        life.wallet -= stall.price;
    }
}

void OnlineStore::crowdSale(int minute)
{
    if (minute <= city.sim.clock)
        stallInterval(stallState(), minute, true);
}

void OnlineStore::settleShift(const Stall& stall, int minute, int attended)
{
    const int pay = stall.employee.empty() ? 60 : attended;
    db->query("BEGIN");
    saveClock();
    if (db->query("UPDATE dhaka.stall_shifts SET attended=$3,ended=$4 "
                  "WHERE world=$1 AND shift=$2 AND ended IS NULL RETURNING shift",
                  {world, stall.shift, to_string(attended), to_string(minute)}).empty())
        throw std::runtime_error("Shift already settled");
    stallEntry(minute, "Wages", -pay, 0, stall.employee, stall.resident, stall.worker, stall.shift);
    db->query("COMMIT");
    if (stall.resident >= 0)
        city.population.people.at(stall.resident).life.wallet += pay;
    else if (players.contains(stall.employee))
        player(stall.employee).household.budget.funds += pay;
}

void OnlineStore::advanceBusiness()
{
    const int now = city.sim.clock;
    auto stall = stallState();
    if (stall.holder.empty())
    {
        restoredStall = true;
        return;
    }
    // The server reconstructs transient residents each boot. Restore today's
    // stall activity before replaying outstanding shifts, even across midnight.
    if (!restoredStall)
    {
        int from = (stall.shift.empty() ? now : stall.started) / 1440 * 1440;
        for (const auto& r : db->query("SELECT resident,minute,delta,name FROM dhaka.stall_entries "
                                      "WHERE world=$1 AND resident IS NOT NULL AND minute>=$2 ORDER BY entry",
                                      {world, to_string(from)}))
        {
            auto& person = city.population.people.at(std::stoi(r[0]));
            if (person.name != r[3])
                throw std::runtime_error("Stall resident changed in bake");
            int delta = std::stoi(r[2]);
            person.life.wallet = std::max(0, person.life.wallet - delta);
            if (delta > 0)
                person.life.orderDay = std::stoi(r[1]) / 1440;
        }
        restoredStall = true;
    }
    // Handle due events chronologically. Catch-up is bounded by one prepaid
    // pack, one shift and the district's detour deadline, even after years away.
    for (;;)
    {
        bool local = stall.employee.empty();
        int last = stall.started + stall.attended;
        int next = stall.shift.empty() ? INT32_MAX :
                   std::min(stall.until, local ? (last / 30 + 1) * 30 : last + 1);
        if (stall.delivery >= 0 && stall.delivery <= now && stall.delivery <= next)
        {
            const int due = stall.delivery;
            int road = city.city.suppliers.at(city.shops.teaDistrict).street;
            bool flood = due % 1440 < SupplyRoute::Detour && road >= 0 &&
                         city.city.streets.at(road).flooded(weatherAt(due));
            db->query("BEGIN");
            saveClock();
            stallEntry(due, flood ? "Flood" : "Delivery", 0, flood ? 0 : 8);
            db->query("UPDATE dhaka.stalls SET delivery=nullif($2::integer,-1) WHERE world=$1",
                      {world, to_string(flood ? due + 30 : -1)});
            db->query("COMMIT");
        }
        else if (next <= now)
        {
            // No attendance credit during downtime, disconnection or a trip.
            if (!local && (!atStall(stall.employee) || next < now))
                settleShift(stall, last, stall.attended);
            else if (next == stall.until)
                settleShift(stall, next, next - stall.started);
            else
                stallInterval(stall, next, false);
        }
        else
            break;
        stall = stallState();
    }
}

vector<string> OnlineStore::stallStatement(int day)
{
    auto summary = db->query(
        "SELECT coalesce(sum(delta) FILTER (WHERE kind IN ('Sale','Crowd','Takeaway')),0),"
        "coalesce(-sum(delta) FILTER (WHERE kind IN ('Order','Pack')),0),"
        "coalesce(-sum(delta) FILTER (WHERE kind='Lease'),0),coalesce(-sum(delta) FILTER (WHERE kind='Wages'),0),"
        "coalesce(sum(delta) FILTER (WHERE kind<>'Capital'),0),coalesce(sum(delta) FILTER (WHERE kind='Capital'),0),"
        "coalesce(sum(delta),0) FROM dhaka.stall_entries WHERE world=$1 AND minute BETWEEN $2 AND $3",
        {world, to_string(day * 1440), to_string(day * 1440 + 1439)});
    const auto& r = summary.front();
    vector<string> result{
        "Day " + to_string(day + 1) + "   /   Cash profit Tk " + r[4],
        "Sales " + r[0] + " - packs " + r[1] + " - lease " + r[2] + " - wages " + r[3],
        "Owner transfers " + r[5] + "   /   Till change " + r[6]};
    for (const auto& row : db->query(
        "SELECT name,started,ended,attended FROM dhaka.stall_shifts "
        "WHERE world=$1 AND started BETWEEN $2 AND $3 ORDER BY started DESC LIMIT 6",
        {world, to_string(day * 1440), to_string(day * 1440 + 1439)}))
    {
        auto start = std::stoi(row[1]);
        int end = row[2].empty() ? city.sim.clock : std::stoi(row[2]);
        result.push_back(stallTime(start) + "   " + row[0] + "   " +
                         to_string(row[2].empty() ? end - start : std::stoi(row[3])) +
                         (row[2].empty() ? " min on duty" : " min paid"));
    }
    result.push_back("Recent entries   /   Tk   /   cups");
    for (const auto& row : db->query(
        "SELECT minute,kind,delta,cups,name FROM dhaka.stall_entries "
        "WHERE world=$1 AND minute BETWEEN $2 AND $3 ORDER BY entry DESC LIMIT 24",
        {world, to_string(day * 1440), to_string(day * 1440 + 1439)}))
        result.push_back(stallTime(std::stoi(row[0])) + "   " + row[1] + "   " + row[2] + "   " + row[3] + "   " + row[4]);
    return result;
}

vector<string> OnlineStore::business(const string& id, const string& command)
{
    std::istringstream input(command);
    string verb, amount, extra;
    input >> verb >> amount;
    int n = 0;
    if (input >> extra || amount.size() > 9 || amount.find_first_not_of("0123456789") != string::npos)
        return {"Check the amount. Type work for help."};
    if (!amount.empty())
        n = std::stoi(amount);
    auto stall = stallState();
    const int now = city.sim.clock, day = now / 1440;
    auto& h = player(id).household;
    const bool mine = id == stall.holder;
    const bool invited = id == stall.invitee && now < stall.expiry && canContact(id, stall.holder);
    auto begin = [&] { db->query("BEGIN"); saveClock(); };
    if (stall.holder.empty())
    {
        if (verb != "lease" || n != 500)
            return {"Road 5   /   Stand by the tong to lease the second counter.",
                    "Tk 500 upfront = Tk 80 rent + 12 cups for Tk 120 + Tk 300 in the till.",
                    "Today plus one grace day. Prepay Tk 80 to reopen. No debt or auto-debit.",
                    "work lease 500     Accept and open     /     work     Show options"};
        if (!atStall(id) || h.budget.available() < n)
            return {"Bring Tk 500 to the Road 5 tong."};
        begin();
        db->query("INSERT INTO dhaka.stalls(world,owner,through_day) VALUES ($1,$2,$3)",
                  {world, id, to_string(day + 1)});
        stallEntry(now, "Capital", n, 0, id);
        stallEntry(now, "Lease", -80, 0);
        stallEntry(now, "Pack", -120, 12);
        db->query("COMMIT");
        h.budget.funds -= n;
        return {"Leased   /   12 cups and Tk 300 in the till. Type work to manage."};
    }
    if (verb.empty() || verb == "help")
    {
        vector<string> lines{
            "Road 5 tong   /   Tk " + to_string(stall.price) + " a cup   /   Stock " + to_string(stall.stock),
            stall.throughDay < day ? "Closed for renewal" :
            stall.shift.empty() ? "No employee on duty. Owner can sell in person, 08:00-22:00." :
            "Staffed until " + stallTime(stall.until),
            "work buy " + to_string(stall.price) + "   Buy tea at this price   /   work pay   My payslips"};
        if (invited)
            lines.push_back("work accept   60 min at tong, Tk 1/min. Leave early for pro rata pay.");
        if (mine)
        {
            lines.push_back("Till Tk " + to_string(stall.cash) + "   /   Reserved " + to_string(stall.reserved()) +
                            "   /   Lease through day " + to_string(stall.throughDay + 1));
            lines.push_back("work price 25   Set Tk 10-40   /   work till 300   Set till from wallet");
            lines.push_back("work hire   Resident for 6h, Tk 60   /   work hire 2   Offer player #2");
            lines.push_back("Player earns Tk 1/min for up to 60 min. Offer lasts 15 min.");
            lines.push_back(stall.delivery < 0 ? "work order   8 cups for Tk 64 at next noon, floods may delay" :
                            "Van due " + stallTime(stall.delivery) + "   /   Floods may delay delivery");
            lines.push_back("work renew 80   Reopen after expiry   /   work statement   Today's books");
            lines.push_back("work statement 1   See day 1. Packs expensed when ordered.");
            if (!stall.shift.empty())
                lines.push_back("On duty   /   " + stall.worker);
        }
        return lines;
    }
    if (verb == "pay" && amount.empty())
    {
        vector<string> lines{"Last shifts   /   minutes   /   wages"};
        for (const auto& r : db->query(
            "SELECT started,attended,e.wallet FROM dhaka.stall_shifts s "
            "LEFT JOIN dhaka.stall_entries e ON e.shift=s.shift AND e.kind='Wages' "
            "WHERE s.world=$1 AND employee=$2 ORDER BY s.shift DESC LIMIT 6", {world, id}))
            lines.push_back(stallTime(std::stoi(r[0])) + "   " + r[1] + " min   " +
                            (r[2].empty() ? "On duty" : "Tk " + r[2]));
        return lines;
    }
    if (mine && verb == "statement")
    {
        if (!amount.empty() && (n < 1 || n > day + 1))
            return {"Choose a day from 1 to " + to_string(day + 1)};
        return stallStatement(amount.empty() ? day : n - 1);
    }
    if (mine && verb == "till" && !amount.empty())
    {
        int delta = n - stall.cash;
        if (n < stall.reserved() || n > 1000000 || delta > h.budget.available() ||
            (delta < 0 && h.budget.funds > INT32_MAX + delta))
            return {"Check wallet, wage reserve and Tk 1,000,000 till limit."};
        if (delta)
        {
            begin();
            stallEntry(now, "Capital", delta, 0, id);
            db->query("COMMIT");
            h.budget.funds -= delta;
        }
        return {"Till Tk " + to_string(n) + "   /   Wallet Tk " + to_string(h.budget.funds)};
    }
    if (stall.throughDay < day)
    {
        if (!mine || verb != "renew" || n != 80 || stall.cash < 80)
            return {"Closed. Owner can use work renew 80 with Tk 80 in the till."};
        begin();
        db->query("UPDATE dhaka.stalls SET through_day=$2 WHERE world=$1", {world, to_string(day + 1)});
        stallEntry(now, "Lease", -80, 0);
        db->query("COMMIT");
        return {"Renewed for today plus one grace day."};
    }
    if (verb == "buy")
    {
        if (mine || !atStall(id) || !stall.stock || n != stall.price || h.budget.available() < n ||
            h.bag.size() >= Household::Capacity || now % 1440 < 480 || now % 1440 >= 1320 ||
            (stall.shift.empty() ? !atStall(stall.holder) :
             !stall.employee.empty() && !atStall(stall.employee)))
            return {"Check location, staff, price, stock, hours, bag and wallet. No owner purchases."};
        int item = city.shops.teaItem();
        begin();
        stallEntry(now, "Takeaway", n, -1, id, -1, h.profile.name, stall.shift);
        db->query("INSERT INTO dhaka.inventory(character_id,slot,item) VALUES ($1,$2,$3)",
                  {id, to_string(h.bag.size()), city.city.catalog.at(item).id});
        db->query("COMMIT");
        h.budget.funds -= n;
        h.bag.push_back(item);
        return {"Milk tea   /   Paid Tk " + to_string(n) + "   /   Wallet Tk " + to_string(h.budget.funds)};
    }
    if (verb == "accept" && invited && amount.empty())
    {
        if (!atStall(id))
            return {"Stand at the Road 5 tong to start."};
    }
    else if (!mine)
        return {"Only the leaseholder can manage this counter."};
    if (verb == "price" && n >= 10 && n <= 40)
    {
        db->query("UPDATE dhaka.stalls SET price=$2 WHERE world=$1", {world, to_string(n)});
        return {"Milk tea   /   Tk " + to_string(n)};
    }
    if (verb == "order" && amount.empty())
    {
        if (stall.delivery >= 0 || stall.cash - stall.reserved() < 64 || stall.stock > 24)
            return {"Check van, shelf space and Tk 64 above wage reserve."};
        int due = day * 1440 + SupplyRoute::Noon + (now % 1440 >= SupplyRoute::Noon ? 1440 : 0);
        begin();
        db->query("UPDATE dhaka.stalls SET delivery=$2 WHERE world=$1", {world, to_string(due)});
        stallEntry(now, "Order", -64, 0);
        db->query("COMMIT");
        return {"Ordered 8 cups   /   Tk 64   /   Due " + stallTime(due)};
    }
    if (verb != "hire" && !(verb == "accept" && invited && amount.empty()))
        return {"Type work for available commands and prices."};
    if (!stall.shift.empty() || stall.cash < 60)
        return {"Need a free shift and Tk 60 in the till."};
    bool resident = verb == "hire" && amount.empty();
    int duration = resident ? 360 : 60;
    if (now % 1440 < 480 || now % 1440 + duration > 1320)
        return {"Fit the whole shift between 08:00 and 22:00."};
    if (!amount.empty())
    {
        auto peer = contact(id, amount);
        if (!canContact(id, peer))
            return {"Player unavailable. Use nearby for a session number."};
        db->query("UPDATE dhaka.stalls SET invitee=$2,expiry=$3 WHERE world=$1",
                  {world, peer, to_string(now + 15)});
        return {"Offer sent. Ask the player to type work at the tong within 15 min."};
    }
    int worker = -1;
    if (resident)
    {
        for (int candidate : city.city.districts.at(city.shops.teaDistrict).profiles)
            if (city.population.people.at(candidate).age >= 18 && !city.population.reserved(candidate))
            {
                worker = candidate;
                break;
            }
        if (worker < 0)
            return {"No resident available."};
    }
    string name = resident ? city.population.people.at(worker).name : h.profile.name;
    begin();
    db->query("INSERT INTO dhaka.stall_shifts(world,employee,resident,name,started,until_minute) "
              "VALUES ($1,nullif($2,'')::uuid,nullif($3::integer,-1),$4,$5,$6)",
              {world, resident ? "" : id, to_string(worker), name, to_string(now), to_string(now + duration)});
    db->query("UPDATE dhaka.stalls SET invitee=NULL,expiry=NULL WHERE world=$1", {world});
    db->query("COMMIT");
    return {"On duty   /   " + name + "   /   Until " + stallTime(now + duration)};
}
