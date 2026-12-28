#include "HudCanvas.h"
#include "Dialogue.h"

namespace Dhaka
{
namespace
{
string bearings(const Place& place, V2 from)
{
    constexpr const char* compass[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    V2 delta = place.point - from * (1 / Units);
    return place.name + "   /   " + to_string(int(delta.length())) + " m " +
           compass[(int(std::round(delta.yaw() / 45)) + 8) % 8];
}
} // namespace

// The street renderer nominates only visible objects. Prefer the one the
// camera faces, with enough peripheral reach to walk alongside a counter.
void Interactions::offer(Target kind, int id, V2 point, int sign)
{
    if (!game.avatar.onFoot() || game.menus.panel != Panel::None)
        return;
    V2 d = point - game.avatar.center;
    float distance = d.length();
    float ahead = d.dot(forward(game.avatar.yaw));
    if (distance > .65f || ahead < -.12f)
        return;
    // A passerby should never hide a nearby shop, vehicle or named resident.
    float score = distance - .42f * ahead + (kind == Target::Walker ? 1.f : 0.f);
    if (score >= prompt.score)
        return;
    string title;
    switch (kind)
    {
    case Target::Store: title = game.city.stores[game.city.sites[id].model][sign].name; break;
    case Target::Resident: title = game.population.people[id].name; break;
    case Target::Walker: title = "Passerby"; break;
    case Target::Rickshaw: title = "Rickshaw"; break;
    case Target::Bus: title = game.transport.buses[id].publicLine ? "Public bus" : "Bus line " + to_string(id + 1); break;
    default: return;
    }
    prompt = {kind, id, sign, point, score, title};
}

void Interactions::offerSite(int index)
{
    const auto& s = game.city.sites[index];
    if (s.model == 21)
    {
        offer(Target::Rickshaw, index, s.point);
        return;
    }
    if (s.model > 20 || game.city.stores[s.model].empty())
        return;
    V2 f = forward(s.yaw);
    V2 front = s.point - f * (.5f * s.d);
    float depth = (front - game.avatar.center).dot(f);
    if (depth < .01f || depth > .65f)
        return;
    const auto& mesh = game.city.meshes.at(s.model);
    for (int i = 0; i < int(game.city.stores[s.model].size()); ++i)
    {
        auto& shop = game.city.stores[s.model][i];
        float x = (shop.offset - mesh.pivot.X) * s.w / mesh.size.X;
        float reach = s.w * (game.city.stores[s.model].size() == 1 ? .42f : .19f);
        float hand = std::clamp((game.avatar.center - front).dot(f.side()), x - reach, x + reach);
        offer(Target::Store, index, front + f.side() * hand, i);
    }
}

void Interactions::converse(Prompt speaker)
{
    game.menus.open(Panel::Interact);
    menu = {std::move(speaker), {}, {}, {}};
    auto& t = menu.target;
    auto& actions = menu.actions;
    if (t.kind == Target::Resident)
    {
        auto it = game.population.met.find({game.household.selected, t.id});
        auto& person = game.population.people[t.id];
        Memory m = it == game.population.met.end() ? Memory{} : it->second;
        menu.detail = string(m.relationship()) + "   /   " + game.city.places[person.district].name + "   /   " +
                      game.population.residentAction(t.id).label;
        if (m.last != game.sim.clock / 1440)
            actions.push_back({Verb::Greet, !m.days ? "Introduce yourself" : "Catch up"});
        else
            menu.detail += "   /   Spoke today";
        if (game.household.solo() && m.days && m.exchanged < 0)
            actions.push_back({Verb::Exchange, "Exchange numbers"});
        actions.push_back({Verb::Schedule, "See day schedule"});
        actions.push_back({Verb::Profile, "View profile"});
        if (m.days && m.giftDay != game.sim.clock / 1440 && person.life.inventory.size() < ResidentLife::Capacity)
        {
            // Offer the favourite first, falling back to one other edible item.
            int slot = -1;
            for (int i = 0; i < int(game.household.bag.size()); ++i)
                if (game.city.catalog[game.household.bag[i]].edible() &&
                    (slot < 0 || game.household.bag[i] == person.life.favourite))
                    slot = i;
            if (slot >= 0)
                actions.push_back({Verb::Share, "Share " + game.city.catalog[game.household.bag[slot]].name +
                                  (game.household.bag[slot] == person.life.favourite ? "   /   Favourite" : ""), slot});
        }
    }
    else
        menu.detail = "Conversation";
    if (actions.empty() || actions.front().verb != Verb::Greet)
        actions.insert(actions.begin(), {Verb::Hello, "Say hello"});
    const auto& voice = Dialogue::cast[Dialogue::speaker(game, t)];
    actions.push_back({Verb::Interest, voice.question});
    actions.push_back({Verb::Cricket, voice.cricket});
    if (game.sim.weather.rain > .12f)
        actions.push_back({Verb::Rain, "What about this rain?"});
    actions.push_back({Verb::Directions, "Ask about the nearest landmark"});
    actions.push_back({Verb::Goodbye, "Say goodbye"});
}

void Interactions::interact()
{
    if (game.menus.panel == Panel::Interact)
    {
        game.menus.open(Panel::None);
        return;
    }
    if (prompt.kind == Target::Home && game.menus.panel == Panel::None)
    {
        game.useHome();
        return;
    }
    if ((!game.avatar.onFoot() && !game.avatar.room) || game.menus.panel != Panel::None || prompt.kind == Target::None)
        return;
    if (prompt.kind == Target::Club)
    {
        game.menus.open(Panel::Recreation);
        return;
    }
    if (prompt.kind == Target::Exit)
    {
        exitBuilding();
        return;
    }
    if (!game.avatar.room && prompt.kind == Target::Store && game.city.sites[prompt.id].model != 19 && game.sim.openNow())
    {
        enterBuilding();
        return;
    }
    if (prompt.kind == Target::Resident || prompt.kind == Target::Walker)
    {
        auto person = prompt;
        person.speaker = {person.kind == Target::Resident ? Role::Resident : Role::Walker, person.id};
        if (person.kind == Target::Walker)
            for (const auto& draw : game.scene.draws)
                if (draw.character && draw.actorKey == person.speaker)
                    person.speakerModel = draw.Id - 50;
        converse(person);
        return;
    }
    game.menus.open(Panel::Interact);
    menu = {prompt, {}, {}, {}};
    auto& t = menu.target;
    auto& actions = menu.actions;
    if (t.kind == Target::Bus)
    {
        auto& service = game.transport.buses[t.id];
        if (service.riders >= Bus::Capacity)
        {
            menu.detail = "Full bus   /   Wait for the next service";
            return;
        }
        int end = service.sign > 0 ? service.route.nodes.back() : service.route.nodes.front();
        auto nearest = std::min_element(game.city.places.begin(), game.city.places.end(), [&](const Place& a, const Place& b)
        {
            return (a.point - game.city.nodes[end]).length() < (b.point - game.city.nodes[end]).length();
        });
        float remaining = service.sign > 0 ? service.route.length() - service.distance : service.distance;
        menu.detail = "Near " + nearest->name + "   /   " + to_string(int(remaining)) + " m";
        int stops = 0;
        for (int i : service.stops)
            if ((service.route.cumulative[i] - service.distance) * service.sign > .001f)
                ++stops;
        float seconds = remaining / (4 * game.sim.weather.trafficFactor()) + service.driver.dwell;
        if (service.publicLine)
            seconds += 32 * std::max(0, stops - 1);
        int eta = int(std::ceil(seconds / 60));
        if (game.household.solo())
        {
            for (int i = 0; i < int(service.route.nodes.size()); ++i)
                if ((service.route.cumulative[i] - service.distance) * service.sign >= -.001f)
                    menu.itinerary.nodes.push_back(service.route.nodes[i]);
            if (service.sign < 0)
                std::reverse(menu.itinerary.nodes.begin(), menu.itinerary.nodes.end());
            if (!menu.itinerary.nodes.empty())
                menu.itinerary.measure(game.city.nodes);
        }
        actions.push_back({Verb::Board, "Ride to terminal   /   ~" + to_string(eta) + " min", -1, Economy::busFare(remaining)});
        return;
    }
    if (t.kind == Target::Rickshaw)
        menu.detail = "Choose a destination";
    else
    {
        const auto& store = game.city.stores[game.city.sites[t.id].model][t.sign];
        const auto& kind = store.kind;
        if (!game.sim.openNow())
        {
            menu.detail = game.sim.service();
            return;
        }
        t.title = store.name;
        menu.detail = game.sim.service() + (store.stock.empty() ? "" : "   /   Fresh stock daily");
        if (kind == "home")
        {
            menu.detail = "Residents’ lobby";
            actions.push_back({Verb::Rest, "Rest in the lobby", -1, 0, 15});
        }
        int day = game.sim.clock / 1440;
        auto found = game.shops.customers.find({game.household.selected, t.id, t.sign});
        Customer history = found == game.shops.customers.end() ? Customer{} : found->second;
        bool regular = history.regular(day);
        if (!store.stock.empty())
        {
            string name = game.city.keeper(t.id, t.sign);
            if (!history.days)
                menu.detail = name + "   /   Shop on 3 days for 10% off future visits";
            else if (regular)
                menu.detail = name + "   “The usual? " + game.city.catalog[history.product].name + "?”   /   10% off";
            else if (history.regularFrom >= 0)
                menu.detail = name + "   “Come back tomorrow for 10% off!”";
            else
                menu.detail = name + "   “Welcome back!”   /   " + to_string(history.days) + " of 3 shopping days";
        }
        if (t.kind == Target::Table && t.point.X < 0 && game.household.solo())
        {
            auto& plan = game.population.dinner;
            int id = game.population.customer(t.id, t.sign);
            if (id >= 0)
                actions.push_back({Verb::Talk, "Talk to " + game.population.people[id].name, id});
            if (plan.at(t.id, t.sign) && game.sim.clock < plan.arrival)
                actions.push_back({Verb::WaitDinner, "Wait for dinner", -1, 0, plan.arrival - game.sim.clock});
        }
        if (game.household.solo() && game.avatar.room && t.kind == Target::Store && t.point.Y < 0)
        {
            auto& h = game.household;
            auto& stall = h.stall;
            if (h.parcel.at(t.id, t.sign))
                actions.push_back({Verb::Deliver, "Hand over parcel   +Tk " + to_string(h.parcel.pay)});
            if (kind == "tea")
            {
                if (h.parcel.site < 0)
                    actions.push_back({Verb::DeliveryList, "Pick up a delivery"});
                if (stall.site < 0)
                {
                    menu.feedback = "To start selling   /   Kettle Tk " + to_string(Economy::Kettle) +
                                    " plus supplies from Tk " + to_string(Economy::Suppliers[0].cost);
                    actions.push_back({Verb::LeaseStall, "Rent tea stall   /   Renews at midnight", -1, Economy::StallRent});
                }
                if (stall.at(t.id, t.sign))
                {
                    actions.push_back({Verb::ManageStall, "Manage tea stall   /   " + to_string(stall.stock) + " cups"});
                    int buyer = game.population.teaBuyer();
                    if (stall.ready() && buyer < 0)
                        menu.detail = "No local orders right now   /   Try again later";
                    if (buyer >= 0)
                        actions.push_back({Verb::ServeTea, "Serve " + game.population.people[buyer].name +
                                           "   +Tk " + to_string(stall.price), buyer, 0, 5});
                }
            }
        }
        for (int k : store.stock)
        {
            const auto& item = game.city.catalog[k];
            int price = history.price(day, item.price);
            bool meal = game.household.solo() && item.category == "meal";
            if (meal && t.kind == Target::Store && !history.days)
                menu.detail = game.city.keeper(t.id, t.sign) + "   /   Order at a table to dine in";
            if (item.edible() && (!meal || t.kind == Target::Table))
                actions.push_back({Verb::Eat, item.name, k, price, meal ? 20 : item.category == "drink" ? 2 : 5});
            actions.push_back({Verb::Pack, item.name, k, price, meal ? 10 : 0});
        }
        if ((kind == "hotel" || kind == "tea") && game.household.solo())
        {
            for (size_t d = 0; d < game.household.supply.size(); ++d)
            {
                if (!game.city.suppliers[d].serves(t))
                    continue;
                int now = game.sim.clock % 1440;
                const auto& supply = game.household.supply[d];
                if (supply.late(now))
                    menu.detail = "Flooded road   /   Egg fried rice due at " + Ui::timeOf(supply.arrival);
                else if (now < SupplyRoute::Noon)
                    menu.detail = "Egg fried rice   /   Delivery due at noon";
                break;
            }
        }
        if (history.invited(game.sim.clock))
            actions.push_back({Verb::AcceptTea, "Join " + game.city.keeper(t.id, t.sign) + " for Friday tea", -1, 0, 15});
        if (kind == "bank")
        {
            menu.detail = "Savings   /   Tk " + to_string(game.household.budget.savings);
            listBanking();
        }
        if (kind == "work")
            actions.push_back({Verb::Shift, "Help pack orders   +Tk " + to_string(Economy::ShiftPay),
                               -1, 0, Economy::ShiftMinutes});
        if (kind == "salon")
            actions.push_back({Verb::Haircut, "Wash and trim", -1, 80, 15});
        if (kind != "transit")
            return;
    }

    listFares();
}

static int courierPay(const Household& h, const Prompt& destination)
{
    return 50 + std::min(200, int(destination.score / Units / 5)) + 10 * (h.courierLevel() - 1);
}

void Interactions::listDeliveries()
{
    game.menus.listBusinesses();
    game.menus.hits.clear();
    menu.actions.clear();
    menu.detail = "Choose a parcel   /   Hand over at counter by " + Ui::timeOf(game.sim.today().closes);
    const auto& shops = game.menus.directory;
    for (int i = 0; i < int(shops.size()) && menu.actions.size() < 3; ++i)
    {
        const auto& p = shops[i];
        const auto& kind = game.city.shopAt(p.id, p.sign).kind;
        if (p.id == menu.target.id || game.city.sites[p.id].model == 19 ||
            (kind != "hotel" && kind != "market" && kind != "store"))
            continue;
        menu.actions.push_back({Verb::Collect, p.title + "   /   " + to_string(int(p.score / Units)) +
                                " m   /   +Tk " + to_string(courierPay(game.household, p)), i});
    }
    if (menu.actions.empty())
        menu.detail = "No deliveries available";
    else
        menu.feedback = "Sealed parcel   /   No bag space needed";
}

void Interactions::listBanking()
{
    auto& actions = menu.actions;
    for (int value : {100, 500})
    {
        actions.push_back({Verb::Deposit, "Deposit", -1, value});
        actions.push_back({Verb::Withdraw, "Withdraw Tk " + to_string(value), value});
    }
}

void Interactions::listFares()
{
    auto& actions = menu.actions;
    const auto& weather = game.sim.weather;
    if (game.city.waterDepth(game.avatar.center, weather) >= 12)
    {
        menu.detail = "Pickup flooded. Try higher ground.";
        return;
    }
    if (weather.rainPremium())
        menu.detail = "Rain +" + to_string(weather.rainPremium()) + "%" +
                      (weather.rideOptions() < 4 ? "   /   Fewer rides" : "");
    // Route only when opening the fare list, never in the per-frame scan.
    vector<std::pair<float, int>> destinations;
    for (int i = 0; i < int(game.city.places.size()); ++i)
        destinations.emplace_back((game.city.places[i].spawn - game.avatar.center).length(), i);
    std::sort(destinations.begin(), destinations.end());
    int start = game.city.closest(game.avatar.center * (1 / Units));
    const auto active = game.city.events(game.sim);
    // Keep a pinned festival in the short list even when closer places
    // would fill every offer. Normal distance and flood checks still apply.
    if (active.festival.place >= 0 && !game.menus.waypointName.empty() &&
        (game.menus.waypoint - active.festival.centre).length() < .001f)
    {
        auto pin = std::find_if(destinations.begin(), destinations.end(),
                                [&](auto d) { return d.second == active.festival.place; });
        if (pin != destinations.end() && pin->first <= 6000 * Units)
            std::rotate(destinations.begin(), pin, pin + 1);
    }
    bool delayed = false;
    for (auto [distance, i] : destinations)
    {
        if (distance < 150 * Units)
            continue;
        if (distance > 6000 * Units || int(actions.size()) >= weather.rideOptions())
            break;
        float cost = 0;
        auto route = game.city.path(start, game.city.closest(game.city.places[i].spawn * (1 / Units)), active, cost);
        if (route.nodes.empty() || route.length() > 8000)
            continue;
        if (game.city.waterDepth(game.city.places[i].spawn, weather) >= 12)
            continue;
        int pickup = 2 + (4 - weather.rideOptions());
        float minutes = cost * game.city.places[i].congestion(game.sim.clock) / 180;
        delayed |= cost > route.length() + 1;
        actions.push_back({game.household.solo() ? Verb::Quote : Verb::Ride, game.city.places[i].name, i, weather.rickshawFare(route.length()),
                           pickup + int(std::ceil(minutes / weather.trafficFactor()))});
    }
    if (actions.empty())
        menu.detail = "No nearby destinations connected by road";
    else if (delayed)
    {
        if (!menu.detail.empty())
            menu.detail += "   /   ";
        if (active.local.end || active.festival.place >= 0)
            menu.detail += "Crowds";
        if (active.weather.puddles > 0)
            menu.detail += (active.local.end || active.festival.place >= 0) ? " + flooding" : "Flooding";
    }
}

void Interactions::openKitchen(bool storage)
{
    auto& h = game.household;
    if (!h.solo() || !game.avatar.inside || game.avatar.home.hall())
        return;
    game.menus.open(Panel::Interact);
    menu = {};
    menu.target.title = "Kitchen   /   Pantry " + to_string(h.pantry.size()) + "/" + to_string(Household::Capacity);
    menu.detail = storage ? "Take food back to your bag" : "Buy rice, chicken and milk at a bazaar or store";
    if (storage)
    {
        menu.actions.push_back({Verb::Kitchen, "Back to recipes", 0});
        for (int i = 0; i < int(h.pantry.size()); ++i)
        {
            const auto& item = game.city.catalog[h.pantry[i]];
            menu.actions.push_back({Verb::Retrieve, "Take   /   " + item.name, i});
        }
        return;
    }
    menu.actions.push_back({Verb::StoreFood, "Put away food from bag"});
    menu.actions.push_back({Verb::Kitchen, "View pantry", 1});
    for (int i = 0; i < int(std::size(h.recipes)); ++i)
    {
        const auto& recipe = h.recipes[i];
        string missing;
        for (string id : {recipe.first, recipe.second})
            if (h.availableIngredient(id) == 0)
            {
                if (!missing.empty())
                    missing += " + ";
                missing += id == "broiler" ? "chicken" : id;
            }
        string label = string(recipe.name) + "   /   " +
                       (missing.empty() ? "Ready   " + string(recipe.ingredients) : "Need " + missing);
        menu.actions.push_back({Verb::Prepare, label, i, 0, recipe.minutes});
    }
    menu.actions.push_back({Verb::Prepare, "Basic meal   /   Daily staples", -1, 0, h.make(Cook).duration});
}

void Interactions::openBag()
{
    game.menus.open(Panel::Bag);
    menu = {};
    menu.target.title = game.household.solo() ? "My bag" : "Household bag";
    refreshBag();
}

void Interactions::refreshBag()
{
    game.menus.hits.clear();
    menu.actions.clear();
    menu.detail = game.household.bag.empty() ? "Buy food or gifts at a street shop" : "Choose an item to use";
    for (int i = 0; i < int(game.household.bag.size()); ++i)
    {
        auto& item = game.city.catalog[game.household.bag[i]];
        if (item.edible())
            menu.actions.push_back({Verb::Use, item.name, i});
        else if (item.category == "apparel")
            menu.actions.push_back({Verb::Wear, item.name, i});
        else if (game.household.solo())
            menu.actions.push_back({Verb::InspectItem, item.name + "   /   Options", i});
        else
            menu.actions.push_back({Verb::Gift, item.name, i});
    }
}

void Interactions::leaveBus()
{
    V2 dir;
    V2 vehicle = game.city.busPosition(game.transport.buses[game.avatar.bus], dir);
    game.avatar.center = game.transport.nearestSidewalk(vehicle);
    if (game.menus.panel == Panel::None && game.avatar.zoom < 10)
        game.avatar.startTransfer(Transfer::ExitBus, vehicle, dir);
    game.avatar.bus = game.avatar.riding = -1;
    game.avatar.zoom = .56f;
    game.notices.news = "Stepped off the bus";
}

void Interactions::choose(int action)
{
    if ((game.menus.panel != Panel::Interact && game.menus.panel != Panel::Bag && game.menus.panel != Panel::Budget &&
         game.menus.panel != Panel::Lines) ||
        size_t(action) >= menu.actions.size())
        return;
    const Choice c = menu.actions[action];
    const auto& t = menu.target;
    auto& member = game.household.family[game.household.selected];
    int k = c.index;
    auto& note = menu.feedback;
    auto& plan = game.population.dinner;
    bool shared = c.verb == Verb::Treat || c.verb == Verb::Split;
    const bool purchase = shared || c.verb == Verb::Eat || c.verb == Verb::Pack || c.verb == Verb::Serve;
    if (purchase && !game.sim.openNow())
    {
        note = game.sim.service();
        return;
    }
    if (purchase && !game.shops.remainingStock(t, k))
    {
        note = "Sold out. Try another dish or shop.";
        return;
    }
    if (shared && game.shops.remainingStock(t, k) < 2)
    {
        note = "Only one portion left. Pick another dish.";
        return;
    }
    if (c.verb == Verb::Quote)
    {
        float cost = 0;
        menu.itinerary = game.city.path(game.city.closest(game.avatar.center * (1 / Units)),
                                        game.city.closest(game.city.places[k].spawn * (1 / Units)),
                                        game.city.events(game.sim), cost);
        if (menu.itinerary.nodes.empty())
            return;
        int offer = c.price - std::max(1, c.price / (game.sim.weather.rainPremium() ? 10 : 6));
        menu.detail = c.label + "   /   Driver asks Tk " + to_string(c.price);
        if (cost > menu.itinerary.length() + 1)
            menu.detail += "   /   Crowds";
        menu.actions = {{Verb::Ride, "Accept fare", k, c.price, c.minutes},
                        {Verb::Ride, "Bargain", k, offer, c.minutes + 2}};
        menu.feedback.clear();
        game.menus.hits.clear();
        return;
    }
    if (c.price > game.household.budget.available())
    {
        note = "Not enough unreserved money";
        return;
    }
    if (c.minutes)
        for (auto& person : game.household.family)
            for (auto& trip : person.queue)
                if (trip.kind == Trip && !trip.met)
                {
                    note = "Finish the planned outing first";
                    return;
                }

    string result;
    Clip clip = Clip::Order;
    switch (c.verb)
    {
    case Verb::DeliveryList:
        listDeliveries();
        return;
    case Verb::Collect:
    {
        const auto& p = game.menus.directory.at(k);
        game.household.parcel = {p.id, p.sign, courierPay(game.household, p)};
        game.menus.waypoint = p.point;
        game.menus.waypointName = p.title;
        result = "Parcel collected   /   " + p.title + " counter by " + Ui::timeOf(game.sim.today().closes);
        break;
    }
    case Verb::Deliver:
    {
        auto& h = game.household;
        if (!h.parcel.at(t.id, t.sign) || !game.sim.openNow())
            return;
        result = "Delivered   +Tk " + to_string(h.parcel.pay);
        h.budget.post(Account::Work, h.parcel.pay);
        game.clearParcel();
        int level = h.courierLevel();
        ++h.deliveries;
        if (h.courierLevel() > level)
            result += "   /   Courier level " + to_string(h.courierLevel());
        break;
    }
    case Verb::LeaseStall:
    {
        TeaStall stall{t.id, t.sign};
        if (game.household.stall.site >= 0 || !stall.renew(game.household.budget))
            return;
        game.household.stall = stall;
        game.notices.sound("chime");
        game.menus.open(Panel::Stall);
        return;
    }
    case Verb::ManageStall:
        game.menus.open(Panel::Stall);
        return;
    case Verb::ServeTea:
        if (member.current())
        {
            note = "Finish your plans before serving";
            return;
        }
        if (!game.population.sellTea(k, false))
        {
            note = "No order available";
            return;
        }
        result = "Served " + game.population.people[k].name + "   +Tk " + to_string(game.household.stall.price);
        break;
    case Verb::Talk:
        converse({Target::Resident, k, -1, t.point, 0, game.population.people[k].name, {}, {Role::Customer, k}});
        return;
    case Verb::Hello:
    case Verb::Well:
    case Verb::Interest:
    case Verb::More:
    case Verb::Cricket:
    case Verb::MatchResult:
    case Verb::Rain:
    case Verb::Goodbye:
        Dialogue::reply(game, menu, action);
        return;
    case Verb::Exchange:
        game.population.met.at({game.household.selected, t.id}).exchanged = game.sim.clock;
        result = "Number saved   /   P → Messages → Acquaintances";
        clip = Clip::Wave;
        break;
    case Verb::WaitDinner:
        result = game.population.people[plan.guest].name + " joined you at the left table";
        game.avatar.room.table = -1;
        clip = Clip::Sit;
        break;
    case Verb::InspectItem:
    {
        const auto& item = game.city.catalog[game.household.bag.at(k)];
        game.menus.hits.clear();
        menu.detail = item.name;
        menu.actions = {{Verb::BackToBag, "Back to bag"}};
        if (item.ingredient() && game.avatar.inside && !game.avatar.home.hall())
            menu.actions.push_back({Verb::Kitchen, "Open kitchen", 0});
        menu.actions.push_back({Verb::Discard, "Discard one   /   No refund", k});
        note = item.ingredient() ? "Store ingredients at your apartment stove" : "Keep in bag or discard";
        return;
    }
    case Verb::BackToBag:
        openBag();
        return;
    case Verb::Discard:
        game.household.bag.erase(game.household.bag.begin() + k);
        openBag();
        note = "Removed one item";
        return;
    case Verb::Kitchen:
        openKitchen(k == 1);
        return;
    case Verb::StoreFood:
    {
        auto& h = game.household;
        int moved = 0;
        for (auto it = h.bag.begin(); it != h.bag.end() && h.pantry.size() < Household::Capacity;)
        {
            const auto& item = game.city.catalog[*it];
            if (item.edible() || item.ingredient())
            {
                h.pantry.push_back(*it);
                it = h.bag.erase(it);
                ++moved;
            }
            else
                ++it;
        }
        openKitchen();
        note = moved ? "Stored " + to_string(moved) + " items" :
               h.pantry.size() == Household::Capacity ? "Pantry full" : "No food in bag";
        return;
    }
    case Verb::Retrieve:
    {
        auto& h = game.household;
        int item = h.pantry.at(k);
        if (h.bag.size() >= Household::Capacity)
            note = "Bag full";
        else if (!h.availableIngredient(game.city.catalog[item].id))
            note = "Reserved for cooking";
        else
        {
            h.bag.push_back(item);
            h.pantry.erase(h.pantry.begin() + k);
            openKitchen(true);
        }
        return;
    }
    case Verb::Prepare:
        if (game.household.add(game.household.selected, game.household.make(Cook, k)))
            game.menus.open(Panel::None);
        else
            note = game.notices.news;
        return;
    case Verb::Pack:
        if (game.household.bag.size() >= Household::Capacity)
        {
            note = "Bag full. Use an item first.";
            return;
        }
        game.household.bag.push_back(k);
        result = "Packed " + game.city.catalog[k].name;
        break;
    case Verb::Eat:
        if (game.household.solo() && game.city.catalog[k].category == "meal")
        {
            menu.detail = c.label + "   /   Tk " + to_string(c.price);
            menu.actions = {{Verb::Serve, "Dine here", k, c.price, c.minutes},
                            {Verb::Pack, "Take away", k, c.price, 10}};
            menu.feedback = "Includes 10 min to prepare your order";
            if (t.point.X < 0 && plan.at(t.id, t.sign) && plan.seated(game.sim.clock) && plan.meal < 0)
            {
                auto& guest = game.population.people[plan.guest];
                menu.detail = c.label + " × 2   /   Tk " + to_string(2 * c.price);
                menu.actions.push_back({Verb::Treat, "Pay for both   Tk " + to_string(2 * c.price), k, 2 * c.price, 20});
                if (guest.life.wallet >= c.price)
                    menu.actions.push_back({Verb::Split, "Split   Tk " + to_string(c.price) + " each", k, c.price, 20});
                menu.actions[0].label = "Dine alone   Tk " + to_string(c.price);
                menu.actions[1].label += "   Tk " + to_string(c.price);
                menu.feedback = guest.name + (guest.life.wallet < c.price ? " can’t afford a split" : " is ready to order");
            }
            game.menus.hits.clear();
            return;
        }
        [[fallthrough]];
    case Verb::Treat:
    case Verb::Split:
    case Verb::Serve:
        if (t.kind == Target::Table)
        {
            game.avatar.room.table = t.point.X < 0 ? -1 : 1;
            game.avatar.room.serving = k;
        }
        game.household.eat(game.household.selected, k);
        if (shared)
        {
            auto& guest = game.population.people[plan.guest];
            auto& m = game.population.met.at({game.household.selected, plan.guest});
            plan.meal = k;
            plan.paid = c.price;
            plan.bill = c.verb == Verb::Split ? 2 * c.price : c.price;
            plan.until = game.sim.clock + 25;
            game.population.receipt = plan;
            guest.life.wallet -= plan.bill - plan.paid;
            guest.life.feel(12, -8);
            member.social += 30;
            member.joy += 12;
            ++m.dinners;
            m.affinity = std::min(100, m.affinity + 25);
            game.shops.recordPurchase(game.household.selected, t, k, game.sim.clock / 1440);
            result = "Shared " + game.city.catalog[k].name + " with " + guest.name;
            break;
        }
        result = (c.verb == Verb::Serve ? "Served at table   /   " : "Enjoyed ") + game.city.catalog[k].name;
        break;
    case Verb::Use:
    case Verb::Wear:
    case Verb::Gift:
    {
        const int bagItem = game.household.bag[k];
        if (c.verb == Verb::Wear)
        {
            game.household.outfit[game.household.selected] = game.household.bag[k];
            game.household.looks[game.household.selected].dye = 0;
            note = "Wearing " + c.label + " colours";
        }
        else if (c.verb == Verb::Use)
        {
            game.household.eat(game.household.selected, bagItem);
            note = "Enjoyed " + c.label;
        }
        else
        {
            game.household.bond = std::min(100, game.household.bond + 12);
            game.household.family[1 - game.household.selected].joy += 15;
            game.household.family[1 - game.household.selected].clamp();
            note = "Gift given   /   Bond " + to_string(game.household.bond);
        }
        game.household.bag.erase(game.household.bag.begin() + k);
        game.notices.sound(c.verb == Verb::Use ? (game.city.catalog[bagItem].category == "drink" ? "sip" : "bite")
                                               : "chime");
        refreshBag();
        return;
    }
    case Verb::Profile:
        game.menus.focus = t.id;
        game.menus.open(Panel::Profile);
        return;
    case Verb::Share:
        result = game.population.shareFood(t.id, k);
        member.social += 5;
        break;
    case Verb::AcceptTea:
        game.shops.customers.at({game.household.selected, t.id, t.sign}).teaDay = game.sim.clock / 1440;
        member.social += 20;
        member.joy += 12;
        clip = Clip::StandTalk;
        result = "Shared Friday tea with " + game.city.keeper(t.id, t.sign);
        break;
    case Verb::Greet:
    {
        // Respond without jumping a minute down the walker's route. Never
        // interrupt a crossing or an existing conversation.
        if (auto it = game.population.nearby.find(t.id);
            it != game.population.nearby.end() && it->second.task == Behaviour::Walk && it->second.walkingWith < 0)
        {
            auto& mind = it->second;
            mind.task = Behaviour::Greet;
            mind.facing = (game.avatar.center - t.point).unit();
            mind.until = mind.elapsed + .22f;
            mind.cooldown = mind.until + 2.5f;
        }
        member.social += 12;
        member.clamp();
        const auto it = game.population.met.find({game.household.selected, t.id});
        bool returning = it != game.population.met.end() && it->second.days;
        result = game.population.greetResident(t.id);
        // Refresh relationship actions in place while the speaker is still here.
        converse(t);
        menu.detail = result;
        Dialogue::reply(game, menu, 0, returning);
        return;
    }
    case Verb::Directions:
    {
        const Place* best = nullptr;
        for (auto& p : game.city.places)
            if (p.kind == "landmark" && (!best || (p.point * Units - game.avatar.center).length() <
                                                   (best->point * Units - game.avatar.center).length()))
                best = &p;
        note = best ? bearings(*best, game.avatar.center) : "No landmark nearby";
        return;
    }
    case Verb::Schedule:
        game.menus.focus = t.id;
        game.menus.open(Panel::Day);
        return;
    case Verb::Quote: return;
    case Verb::Ride:
        if (game.household.solo())
        {
            auto& a = game.avatar;
            auto route = std::move(menu.itinerary);
            if (route.nodes.empty())
                return;
            a.dest = k;
            a.travelled = 0;
            a.hireSpeed = route.length() / (60 * c.minutes);
            a.hire = std::move(route);
            if (t.kind == Target::Rickshaw)
                a.startTransfer(Transfer::EnterRickshaw, game.city.sites[t.id].point,
                                forward(game.city.sites[t.id].yaw), k);
            result = "Rickshaw to " + game.city.places[k].name;
            clip = Clip::Idle;
            break;
        }
        if (t.kind == Target::Rickshaw && game.city.sites[t.id].model == 21)
        {
            game.avatar.dest = k;
            game.avatar.startTransfer(Transfer::EnterRickshaw, game.city.sites[t.id].point,
                                      forward(game.city.sites[t.id].yaw), k);
        }
        else
            game.explore(k);
        result = "Arrived at " + c.label;
        clip = Clip::Idle;
        break;
    case Verb::Board:
        game.avatar.bus = t.id;
        game.avatar.zoom = 1.85f;
        game.avatar.riding = game.transport.buses[game.avatar.bus].trips;
        {
            V2 dir;
            auto vehicle = game.city.busPosition(game.transport.buses[game.avatar.bus], dir);
            game.avatar.startTransfer(Transfer::EnterBus, vehicle, dir);
        }
        result = "On board   /   Esc to get off";
        clip = Clip::Idle;
        break;
    case Verb::Deposit:
        if (!game.household.budget.deposit(c.price))
        {
            note = "Not enough unreserved money";
            return;
        }
        result = "Savings   Tk " + to_string(game.household.budget.savings);
        break;
    case Verb::Withdraw:
        if (!game.household.budget.withdraw(k))
        {
            note = "Not enough savings";
            return;
        }
        result = "Withdrew Tk " + to_string(k);
        break;
    case Verb::Shift:
        if (member.current() || member.energy < 25)
        {
            note = "Finish your plans and have at least 25 energy";
            return;
        }
        member.energy -= 18;
        result = "Shift complete   +Tk " + to_string(Economy::ShiftPay);
        break;
    case Verb::Rest:
        member.energy += 12;
        result = "Rested in the lobby";
        clip = Clip::Idle;
        break;
    case Verb::Haircut:
        member.clean = 100;
        member.joy += 15;
        result = "Fresh trim   /   Clean and happy";
        break;
    }
    if (purchase && game.shops.recordPurchase(game.household.selected, t, k, game.sim.clock / 1440))
        result = game.city.keeper(t.id, t.sign) + "   “You’re a regular! 10% off from tomorrow.”";
    if (c.price && c.verb != Verb::Deposit)
    {
        const bool food = purchase && (game.city.catalog[k].edible() || game.city.catalog[k].ingredient());
        Account account = food ? Account::Food :
                          c.verb == Verb::Ride || c.verb == Verb::Board ? Account::Travel : Account::Shopping;
        game.household.budget.post(account, -c.price);
    }
    member.clamp();
    // Keep the grocery list open so a recipe can be bought in one visit.
    bool groceries = false;
    if (game.household.solo() && c.verb == Verb::Pack && !c.minutes)
        for (int item : game.city.shopAt(t.id, t.sign).stock)
            groceries |= game.city.catalog[item].ingredient();
    if (game.menus.panel == Panel::Budget || groceries)
    {
        note = result;
        game.notices.sound("chime");
        return;
    }
    game.menus.open(Panel::None);
    int elapsed = game.avatar.hire.nodes.empty() ? c.minutes : 0;
    for (int i = 0; i < elapsed; ++i)
    {
        game.updateExposure(1, c.verb == Verb::Ride);
        game.minute(true, c.verb == Verb::Shift ? game.household.selected : -1);
        game.population.updatePeople();
    }
    if (c.verb == Verb::Shift)
        game.household.budget.post(Account::Work, Economy::ShiftPay);
    if (elapsed)
    {
        game.population.nearby.clear();
        game.transport.traffic.clear();
        game.transport.refreshIn = 0;
    }
    game.avatar.gesture = clip;
    game.avatar.gestureYaw = (t.point - (game.avatar.room ? game.avatar.room.pos : game.avatar.center)).yaw();
    game.avatar.interactionPoint = t.point;
    game.avatar.counterReach = game.avatar.room && t.kind == Target::Store && clip == Clip::Order;
    game.avatar.room.takeaway = game.avatar.counterReach && c.verb == Verb::Pack && c.minutes > 0;
    if (game.avatar.counterReach)
        game.avatar.interactionPoint = {game.avatar.room.pos.X, -1.35f};
    game.avatar.gestureUntil = game.avatar.transfer ? 0 : game.scene.seconds + 1.45f;
    game.notices.news = result + (c.price ? "   -Tk " + to_string(c.price) : "");
    game.notices.sound((shared || c.verb == Verb::Eat || c.verb == Verb::Serve) ? (game.city.catalog[k].category == "drink" ? "sip" : "bite") : "chime");
}
} // namespace Dhaka
