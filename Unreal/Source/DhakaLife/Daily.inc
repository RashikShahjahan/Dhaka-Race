// Dinner orders use the current street menu and the same stock as the rest of
// the city. Reserve the lunch-van dish for lunch and use a daily shelf here.
int OnlineStore::dinnerItem(int shop) const
{
    const auto& door = shop == 2 ? city.city.suppliers.at(rampuraDistrict()).kitchen : city.shops.counter();
    for (int item : city.city.shopAt(door.id, door.sign).stock)
    {
        const auto& product = city.city.catalog.at(item);
        if (product.category == (shop == 2 ? "meal" : "snack") && product.id != "egg-rice")
            return item;
    }
    throw std::runtime_error("Missing dinner menu");
}

void OnlineStore::replacePantry(int unit, const vector<int>& next)
{
    const auto& old = flats.at(unit - 1).pantry;
    auto rows = db->query("DELETE FROM dhaka.pantry WHERE world=$1 AND unit=$2 RETURNING slot,item",
                          {world, to_string(unit)});
    if (rows.size() != old.size())
        throw std::runtime_error("Unexpected pantry size");
    for (const auto& r : rows)
        if (city.city.catalog.at(old.at(std::stoi(r[0]))).id != r[1])
            throw std::runtime_error("Unexpected pantry contents");
    for (size_t slot = 0; slot < next.size(); ++slot)
        db->query("INSERT INTO dhaka.pantry(world,unit,slot,item) VALUES ($1,$2,$3,$4)",
                  {world, to_string(unit), to_string(slot), city.city.catalog.at(next[slot]).id});
}

// Finish the current transaction, including the bag removal or table bill.
// Reuse the household's dietary effects without exposing them before commit.
void OnlineStore::consumeFood(const string& id, int item, const string& event, const string& receipt)
{
    auto& h = player(id).household;
    auto& member = h.family[0];
    auto before = member;
    h.eat(0, item);
    if (!event.empty())
        member.social = std::min(100.f, member.social + 20);
    auto next = member;
    member = std::move(before);
    db->query("INSERT INTO dhaka.consumption(world,character_id,minute,item,event_id,receipt_id) "
              "VALUES ($1,$2,$3,$4,nullif($5,'')::bigint,nullif($6,'')::uuid)",
              {world, id, to_string(city.sim.clock), city.city.catalog.at(item).id, event, receipt});
    db->query("UPDATE dhaka.characters SET food=$3,energy=$4,joy=$5,social=$6 WHERE world=$1 AND character_id=$2",
              {world, id, to_string(next.food), to_string(next.energy), to_string(next.joy), to_string(next.social)});
    db->query("COMMIT");
    member = std::move(next);
}

vector<string> OnlineStore::dinner(const string& id, const string& event, const string& price)
{
    if (!phoneNumber(event) || !phoneNumber(price))
        return {"Use day dinner <booking number> <Tk per person>. Type day for prices."};
    auto rows = db->query(
        "SELECT host,guest,venue,state,starts,ends,r.price FROM dhaka.events e "
        "LEFT JOIN dhaka.consumption c ON c.world=e.world AND c.event_id=e.event_id AND c.character_id=$2 "
        "LEFT JOIN dhaka.receipts r ON r.receipt_id=c.receipt_id "
        "WHERE e.world=$1 AND e.event_id=$3 AND e.kind='dinner' AND $2 IN (e.host,e.guest)", {world, id, event});
    if (rows.empty())
        return {"No dinner booking."};
    const auto& r = rows.front();
    if (!r[6].empty())
        return {"Dinner already paid   /   Tk " + r[6]};
    const auto& peer = r[0] == id ? r[1] : r[0];
    int shop = r[2] == "Rampura kitchen" ? 2 : 0;
    const auto& door = shop == 2 ? city.city.suppliers.at(rampuraDistrict()).kitchen : city.shops.counter();
    auto seated = [&](const string& who) {
        return players.contains(who) && !room(who) && !player(who).avatar.ride &&
               (player(who).origin() - door.point).length() <= Market::Reach;
    };
    const int now = city.sim.clock;
    if (r[3] != "met" || now < std::stoi(r[4]) || now >= std::stoi(r[5]) ||
        !canContact(id, peer) || !seated(id) || !seated(peer))
        return {"Both players must meet at " + r[2] + " during your dinner hour."};
    int item = dinnerItem(shop);
    const auto& dish = city.city.catalog.at(item);
    auto& funds = player(id).household.budget;
    if (price != to_string(dish.price) || dish.price <= 0 || funds.available() < dish.price ||
        !city.sim.openNow() || !city.shops.remainingStock(door, item))
        return {"Check menu price, wallet, opening time and stock. Type day."};
    auto& sold = city.shops.sold[{door.id, door.sign, item}];
    db->query("BEGIN");
    saveClock();
    saveStock(shop, item, sold + 1);
    changeWallet(id, -dish.price);
    auto receipt = record(id, {}, Market::merchant(shop), -dish.price, item, batch(shop, item));
    consumeFood(id, item, event, receipt);
    ++sold;
    funds.funds -= dish.price;
    return {"Dinner served   /   " + dish.name + "   /   Paid Tk " + price};
}

vector<string> OnlineStore::daily(const string& id, const string& command)
{
    auto& actor = player(id);
    auto& h = actor.household;
    auto& person = h.family[0];
    const int unit = room(id);
    const bool home = unit && flats.at(unit - 1).owner == id;
    const auto& catalog = city.city.catalog;
    std::istringstream args(command);
    string verb, number, price, extra;
    args >> verb >> number >> price;
    if (args >> extra || (verb != "dinner" && !price.empty()))
        return {"Type day for help."};
    if (verb.empty() || verb == "help")
    {
        vector<string> lines{
            "Food " + to_string(int(person.food)) + "   /   Energy " + to_string(int(person.energy)) +
            "   /   Clean " + to_string(int(person.clean)) + "   /   Wallet Tk " + to_string(h.budget.funds),
            "day eat 1   Eat bag item 1   /   day breakfast 1   Eat at home",
            "In your flat use day store 1 or day take 1 to move a food item.",
            "day wash   Shower   /   day sleep   Sleep 7h   /   day stop   Cancel"};
        if (auto plan = person.current())
            lines.push_back(string(plan->kind == Sleep ? "Sleeping" : "Washing") + "   /   " +
                            to_string(plan->duration - plan->elapsed) + " min left. Leaving cancels.");
        auto list = [&](const string& where, const vector<int>& items) {
            if (items.empty())
                lines.push_back(where + " empty");
            for (size_t i = 0; i < items.size(); ++i)
                lines.push_back(where + " " + to_string(i + 1) + "   " + catalog.at(items[i]).name);
        };
        list("Bag", h.bag);
        if (home)
            list("Pantry", flats.at(unit - 1).pantry);
        lines.push_back("Meet 19:00-20:00. Each orders with day dinner <booking> <price>.");
        for (int shop : {0, 2})
        {
            const auto& door = shop == 2 ? city.city.suppliers.at(rampuraDistrict()).kitchen : city.shops.counter();
            int item = dinnerItem(shop);
            const auto& dish = catalog.at(item);
            const auto offset = door.point - (unit ? Housing::entrance() : actor.origin());
            constexpr const char* directions[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
            const auto bearing = directions[(int(std::round(offset.yaw() / 45)) + 8) % 8];
            lines.push_back(string(shop ? "Rampura" : "Road 5") + "   " + dish.name + " Tk " + to_string(dish.price) +
                            "   /   " + to_string(city.shops.remainingStock(door, item)) + " left   /   " +
                            to_string(int(offset.length() / Units)) + " m " + bearing + (unit ? " from gate" : ""));
        }
        lines.push_back("day meals   Recent meals and dinner bills");
        return lines;
    }
    if (verb == "meals")
    {
        vector<string> lines{"Your meals"};
        for (const auto& r : db->query(
            "SELECT c.minute,c.item,c.event_id,r.price FROM dhaka.consumption c "
            "LEFT JOIN dhaka.receipts r ON r.receipt_id=c.receipt_id "
            "WHERE c.character_id=$1 ORDER BY c.meal DESC LIMIT 8", {id}))
            lines.push_back(stallTime(std::stoi(r[0])) + "   " + r[1] +
                            (r[2].empty() ? "   From bag" : "   Dinner #" + r[2] + "   Tk " + r[3]));
        return lines;
    }
    if (verb == "stop" && person.current())
    {
        h.cancel(0, 0);
        return {"Routine cancelled."};
    }
    if (person.current())
        return {"Finish the current routine or use day stop."};
    if (verb == "dinner")
        return dinner(id, number, price);
    if (verb != "eat" && !home)
        return {"Use your own flat for this action."};
    if ((verb == "wash" || verb == "sleep") && number.empty())
    {
        auto plan = h.make(verb == "wash" ? Shower : Sleep);
        if (!h.add(0, plan))
            return {actor.notices.news};
        return {"Started   /   " + to_string(plan.duration) + " game min. Leaving or signing out cancels."};
    }
    bool take = verb == "take", eat = verb == "eat" || verb == "breakfast";
    if ((!take && !eat && verb != "store") || number.size() > 2 || !phoneNumber(number))
        return {"Choose an item number. Type day for help."};
    auto bag = h.bag;
    auto pantry = home ? flats.at(unit - 1).pantry : vector<int>{};
    auto& source = take ? pantry : bag;
    size_t slot = std::stoi(number) - 1;
    if (slot >= source.size() || !catalog.at(source[slot]).edible())
        return {"Choose a food or drink from the list."};
    int item = source[slot];
    source.erase(source.begin() + slot);
    if (!eat)
    {
        if (take ? bag.size() >= Household::Capacity : pantry.size() >= 12)
            return {take ? "Bag full" : "Pantry full"};
        (take ? bag : pantry).push_back(item);
    }
    db->query("BEGIN");
    saveClock();
    replaceBag(id, bag);
    if (eat)
        consumeFood(id, item);
    else
    {
        replacePantry(unit, pantry);
        db->query("COMMIT");
        flats.at(unit - 1).pantry.swap(pantry);
    }
    h.bag.swap(bag);
    return {string(eat ? "Consumed" : take ? "Packed" : "Stored") + "   /   " + catalog.at(item).name};
}
