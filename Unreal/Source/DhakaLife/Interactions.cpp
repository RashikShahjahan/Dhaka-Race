#include "Life.h"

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
void Game::offer(Target kind, int id, V2 point, int sign)
{
    if (!onFoot() || panel != Panel::None)
        return;
    V2 d = point - center;
    float distance = d.length();
    float ahead = d.dot(forward(yaw));
    if (distance > .65f || ahead < -.12f)
        return;
    float score = distance - .42f * ahead;
    if (score >= prompt.score)
        return;
    string title;
    switch (kind)
    {
    case Target::Store: title = stores[sites[id].model][sign].name; break;
    case Target::Resident: title = people[id].name; break;
    case Target::Walker: title = "Passerby"; break;
    case Target::Rickshaw: title = "Rickshaw"; break;
    case Target::Bus: title = "Bus line " + to_string(id + 1); break;
    default: return;
    }
    prompt = {kind, id, sign, point, score, title};
}

void Game::offerSite(int index)
{
    const auto& s = sites[index];
    if (s.model == 21)
    {
        offer(Target::Rickshaw, index, s.point);
        return;
    }
    if (s.model > 20 || stores[s.model].empty())
        return;
    V2 f = forward(s.yaw);
    V2 front = s.point - f * (.5f * s.d);
    float depth = (front - center).dot(f);
    if (depth < .01f || depth > .65f)
        return;
    const auto& mesh = meshes.at(s.model);
    for (int i = 0; i < int(stores[s.model].size()); ++i)
    {
        auto& shop = stores[s.model][i];
        float x = (shop.offset - mesh.pivot.X) * s.w / mesh.size.X;
        float reach = s.w * (stores[s.model].size() == 1 ? .42f : .19f);
        float hand = std::clamp((center - front).dot(f.side()), x - reach, x + reach);
        offer(Target::Store, index, front + f.side() * hand, i);
    }
}

void Game::interact()
{
    if (panel == Panel::Interact)
    {
        open(Panel::None);
        return;
    }
    if ((!onFoot() && !room) || panel != Panel::None || prompt.kind == Target::None)
        return;
    if (prompt.kind == Target::Exit)
    {
        exitBuilding();
        return;
    }
    if (!room && prompt.kind == Target::Store && sites[prompt.id].model != 19 && openNow())
    {
        enterBuilding();
        return;
    }
    open(Panel::Interact);
    menu = {prompt, {}, {}, {}};
    auto& t = menu.target;
    auto& actions = menu.actions;
    if (t.kind == Target::Resident || t.kind == Target::Walker)
    {
        if (t.kind == Target::Resident)
        {
            auto it = met.find({selected, t.id});
            auto& person = people[t.id];
            Memory m = it == met.end() ? Memory{} : it->second;
            menu.detail = string(m.relationship()) + "   /   " + places[person.district].name + "   /   " + residentAction(t.id).label;
            if (m.last != clock / 1440)
                actions.push_back({Verb::Greet, !m.days ? "Introduce yourself" : "Catch up"});
            else
                menu.detail += "   /   Spoke today";
            actions.push_back({Verb::Schedule, "See day schedule"});
            actions.push_back({Verb::Profile, "View profile"});
            if (m.days && m.giftDay != clock / 1440 && person.life.inventory.size() < ResidentLife::Capacity)
            {
                // Offer the favourite first, falling back to one other edible item.
                int slot = -1;
                for (int i = 0; i < int(bag.size()); ++i)
                    if (catalog[bag[i]].edible() && (slot < 0 || bag[i] == person.life.favourite))
                        slot = i;
                if (slot >= 0)
                    actions.push_back({Verb::Share, "Share " + catalog[bag[slot]].name +
                                      (bag[slot] == person.life.favourite ? "   /   Favourite" : ""), slot});
            }
        }
        else
            menu.detail = "Local directions";
        actions.push_back({Verb::Directions, "Ask about the nearest landmark"});
        return;
    }
    if (t.kind == Target::Bus)
    {
        auto& service = buses[t.id];
        int end = service.sign > 0 ? service.route.nodes.back() : service.route.nodes.front();
        auto nearest = std::min_element(places.begin(), places.end(), [&](const Place& a, const Place& b)
        {
            return (a.point - nodes[end]).length() < (b.point - nodes[end]).length();
        });
        menu.detail = "Near " + nearest->name + "   /   " + to_string(int(service.route.length())) + " m";
        actions.push_back({Verb::Board, "Ride to the next stop", -1,
                           Economy::busFare(service.route.length())});
        return;
    }
    if (t.kind == Target::Rickshaw)
        menu.detail = "Choose a destination";
    else
    {
        const auto& store = stores[sites[t.id].model][t.sign];
        const auto& kind = store.kind;
        if (!openNow())
        {
            menu.detail = "Closed   /   Open daily 06:15 – 21:50";
            return;
        }
        t.title = store.name;
        menu.detail = store.stock.empty() ? "Open until 21:50" : "Open until 21:50   /   Fresh stock daily";
        if (kind == "home")
        {
            menu.detail = "Residents’ lobby";
            actions.push_back({Verb::Rest, "Rest in the lobby", -1, 0, 15});
        }
        int day = clock / 1440;
        auto found = customers.find({selected, t.id, t.sign});
        Customer history = found == customers.end() ? Customer{} : found->second;
        bool regular = history.regular(day);
        if (!store.stock.empty())
        {
            string name = keeper(t.id, t.sign);
            if (!history.days)
                menu.detail = name + "   /   Shop on 3 days for 10% off future visits";
            else if (regular)
                menu.detail = name + "   “The usual? " + catalog[history.product].name + "?”   /   10% off";
            else if (history.regularFrom >= 0)
                menu.detail = name + "   “Come back tomorrow for 10% off!”";
            else
                menu.detail = name + "   “Welcome back!”   /   " + to_string(history.days) + " of 3 shopping days";
        }
        for (int k : store.stock)
        {
            const auto& item = catalog[k];
            int price = regular ? std::max(1, (item.price * 9 + 5) / 10) : item.price;
            if (item.edible())
                actions.push_back({Verb::Eat, item.name, k, price, item.category == "drink" ? 2 : 5});
            actions.push_back({Verb::Pack, item.name, k, price});
        }
        if (history.invited(clock))
            actions.push_back({Verb::AcceptTea, "Join " + keeper(t.id, t.sign) + " for Friday tea", -1, 0, 15});
        if (kind == "bank")
        {
            menu.detail = "Savings   /   Tk " + to_string(savings);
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

void Game::listBanking()
{
    auto& actions = menu.actions;
    for (int value : {100, 500})
    {
        actions.push_back({Verb::Deposit, "Deposit", -1, value});
        actions.push_back({Verb::Withdraw, "Withdraw Tk " + to_string(value), value});
    }
}

void Game::listFares()
{
    auto& actions = menu.actions;
    // Route only when opening the fare list, never in the per-frame scan.
    vector<std::pair<float, int>> destinations;
    for (int i = 0; i < int(places.size()); ++i)
        destinations.emplace_back((places[i].spawn - center).length(), i);
    std::sort(destinations.begin(), destinations.end());
    int start = closest(center * (1 / Units));
    for (auto [distance, i] : destinations)
    {
        if (distance < 150 * Units)
            continue;
        if (distance > 6000 * Units || actions.size() == 4)
            break;
        auto route = path(start, closest(places[i].spawn * (1 / Units)));
        if (route.nodes.empty() || route.length() > 8000)
            continue;
        actions.push_back({Verb::Ride, places[i].name, i, 20 + 5 * int(std::ceil(route.length() / 150)),
                           2 + int(std::ceil(route.length() * places[i].congestion(clock) / 180))});
    }
    if (actions.empty())
        menu.detail = "No nearby destinations connected by road";
}

void Game::openBag()
{
    open(Panel::Bag);
    menu = {};
    menu.target.title = "Household bag";
    refreshBag();
}

void Game::refreshBag()
{
    hits.clear();
    menu.actions.clear();
    menu.detail = bag.empty() ? "Buy food or gifts at a street shop" : "Choose an item to use";
    for (int i = 0; i < int(bag.size()); ++i)
    {
        auto& item = catalog[bag[i]];
        if (item.edible())
            menu.actions.push_back({Verb::Use, item.name, i});
        else if (item.category == "apparel")
            menu.actions.push_back({Verb::Wear, item.name, i});
        else
            menu.actions.push_back({Verb::Gift, item.name, i});
    }
}

void Game::leaveBus()
{
    V2 dir;
    V2 vehicle = busPosition(buses[bus], dir);
    center = nearestSidewalk(vehicle);
    if (panel == Panel::None && zoom < 10)
        startTransfer(Transfer::ExitBus, vehicle, dir);
    bus = riding = -1;
    zoom = .56f;
    news = "Stepped off the bus";
}

void Game::choose(int action)
{
    if ((panel != Panel::Interact && panel != Panel::Bag && panel != Panel::Budget && panel != Panel::Lines) ||
        size_t(action) >= menu.actions.size())
        return;
    const Choice c = menu.actions[action];
    const auto& t = menu.target;
    auto& member = family[selected];
    int k = c.index;
    auto& note = menu.feedback;
    const bool purchase = c.verb == Verb::Eat || c.verb == Verb::Pack;
    if (purchase && !remainingStock(t, k))
    {
        note = "Sold out. Come back tomorrow.";
        return;
    }
    if (c.price > available())
    {
        note = "Not enough unreserved money";
        return;
    }
    if (c.minutes)
        for (auto& person : family)
            for (auto& plan : person.queue)
                if (plan.kind == Trip && !plan.met)
                {
                    note = "Finish the planned outing first";
                    return;
                }

    string result;
    Clip clip = Clip::Order;
    switch (c.verb)
    {
    case Verb::Pack:
        if (bag.size() >= Capacity)
        {
            note = "Bag full. Use an item first.";
            return;
        }
        bag.push_back(k);
        result = "Packed " + c.label;
        break;
    case Verb::Eat:
        if (t.kind == Target::Table)
            room.table = t.point.X < 0 ? -1 : 1;
        eat(selected, k);
        result = "Enjoyed " + c.label;
        break;
    case Verb::Use:
    case Verb::Wear:
    case Verb::Gift:
    {
        const int bagItem = bag[k];
        if (c.verb == Verb::Wear)
        {
            outfit[selected] = bag[k];
            looks[selected].dye = 0;
            note = "Wearing " + c.label + " colours";
        }
        else if (c.verb == Verb::Use)
        {
            eat(selected, bagItem);
            note = "Enjoyed " + c.label;
        }
        else
        {
            bond = std::min(100, bond + 12);
            family[1 - selected].joy += 15;
            family[1 - selected].clamp();
            note = "Gift given   /   Bond " + to_string(bond);
        }
        bag.erase(bag.begin() + k);
        sound(c.verb == Verb::Use ? (catalog[bagItem].category == "drink" ? "sip" : "bite") : "chime");
        refreshBag();
        return;
    }
    case Verb::Profile:
        focus = t.id;
        open(Panel::Profile);
        return;
    case Verb::Share:
        result = shareFood(t.id, k);
        member.social += 5;
        break;
    case Verb::AcceptTea:
        customers.at({selected, t.id, t.sign}).teaDay = clock / 1440;
        member.social += 20;
        member.joy += 12;
        clip = Clip::StandTalk;
        result = "Shared Friday tea with " + keeper(t.id, t.sign);
        break;
    case Verb::Greet:
        // Respond without jumping a minute down the walker's route. Never
        // interrupt a crossing or an existing conversation.
        if (auto it = nearby.find(t.id); it != nearby.end() && it->second.task == Behaviour::Walk)
        {
            auto& mind = it->second;
            mind.task = Behaviour::Greet;
            mind.facing = (center - t.point).unit();
            mind.until = mind.elapsed + .22f;
            mind.cooldown = mind.until + 2.5f;
        }
        member.social += 12;
        clip = Clip::Wave;
        result = greetResident(t.id);
        break;
    case Verb::Directions:
    {
        const Place* best = nullptr;
        for (auto& p : places)
            if (p.kind == "landmark" && (!best || (p.point * Units - center).length() <
                                                   (best->point * Units - center).length()))
                best = &p;
        note = best ? bearings(*best, center) : "No landmark nearby";
        return;
    }
    case Verb::Schedule:
        focus = t.id;
        open(Panel::Day);
        return;
    case Verb::Ride:
        if (t.kind == Target::Rickshaw && sites[t.id].model == 21)
        {
            dest = k;
            startTransfer(Transfer::EnterRickshaw, sites[t.id].point, forward(sites[t.id].yaw), k);
        }
        else
            explore(k);
        result = "Arrived at " + c.label;
        clip = Clip::Idle;
        break;
    case Verb::Board:
        bus = t.id;
        riding = buses[bus].trips;
        {
            V2 dir;
            auto vehicle = busPosition(buses[bus], dir);
            startTransfer(Transfer::EnterBus, vehicle, dir);
        }
        result = "On board   /   Esc to get off";
        clip = Clip::Idle;
        break;
    case Verb::Deposit:
        funds -= c.price;
        savings += c.price;
        result = "Savings   Tk " + to_string(savings);
        break;
    case Verb::Withdraw:
        if (k > savings)
        {
            note = "Not enough savings";
            return;
        }
        savings -= k;
        funds += k;
        settleBills();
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
    if (purchase)
    {
        ++sold[{t.id, t.sign, k}];
        auto& history = customers[{selected, t.id, t.sign}];
        int day = clock / 1440;
        history.product = k;
        if (history.last != day)
        {
            if (!history.days)
                history.first = day;
            history.last = day;
            if (++history.days == 3)
            {
                history.regularFrom = day + 1;
                result = keeper(t.id, t.sign) + "   “You’re a regular! 10% off from tomorrow.”";
            }
        }
    }
    if (c.price && c.verb != Verb::Deposit)
    {
        Account account = purchase && catalog[k].edible()            ? Account::Food
                        : c.verb == Verb::Ride || c.verb == Verb::Board ? Account::Travel
                                                                        : Account::Shopping;
        post(account, -c.price);
    }
    member.clamp();
    if (panel == Panel::Budget)
    {
        note = result;
        sound("chime");
        return;
    }
    open(Panel::None);
    for (int i = 0; i < c.minutes; ++i)
    {
        minute(true, c.verb == Verb::Shift ? selected : -1);
        updatePeople();
    }
    if (c.verb == Verb::Shift)
        post(Account::Work, Economy::ShiftPay);
    if (c.minutes)
    {
        nearby.clear();
        traffic.clear();
        refreshIn = 0;
    }
    gesture = clip;
    gestureYaw = (t.point - (room ? room.pos : center)).yaw();
    interactionPoint = t.point;
    counterReach = room && t.kind == Target::Store && clip == Clip::Order;
    if (counterReach)
        interactionPoint = {room.pos.X, -1.35f};
    gestureUntil = transfer ? 0 : seconds + 1.45f;
    news = result + (c.price ? "   -Tk " + to_string(c.price) : "");
    sound(c.verb == Verb::Eat ? (catalog[k].category == "drink" ? "sip" : "bite") : "chime");
}
} // namespace Dhaka
