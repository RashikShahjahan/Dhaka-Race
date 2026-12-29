#include "Simulation.h"

namespace Dhaka
{
void ResidentLife::feel(int joy, int pressure, int esteem)
{
    happiness = std::clamp(happiness + joy, 0, 100);
    stress = std::clamp(stress + pressure, 0, 100);
    reputation = std::clamp(reputation + esteem, 0, 100);
}

const char* Memory::relationship() const
{
    if (affinity >= 70)
        return "Close friend";
    if (affinity >= 35)
        return "Friend";
    return days ? "Acquaintance" : wave >= 0 ? "Familiar face" : "Stranger";
}

vector<ResidentLife> Population::initialLives() const
{
    // Pick treats that the player can actually find on the street.
    vector<int> treats;
    for (const auto& model : city.stores)
        for (const auto& shop : model)
            for (int k : shop.stock)
                if (city.catalog[k].edible() && city.catalog[k].price <= 100 &&
                    std::find(treats.begin(), treats.end(), k) == treats.end())
                    treats.push_back(k);
    std::sort(treats.begin(), treats.end(), [&](int a, int b) { return city.catalog[a].id < city.catalog[b].id; });
    vector<ResidentLife> lives(people.size());
    std::map<int, vector<int>> households;
    std::map<std::pair<int, int>, vector<int>> peers;
    for (int id = 0; id < int(people.size()); ++id)
    {
        const auto& p = people[id];
        auto& life = lives[id];
        uint32_t seed = weatherSeed(id ^ 0x34de1);
        life.personality = Temperament(seed % 3);
        life.goal = p.role == 2 ? Ambition::Savings : p.role == 1 ? Ambition::Study
                    : p.leisure || p.companion >= 0 ? Ambition::Visits : Ambition::Errands;
        if (!treats.empty())
        {
            life.favourite = treats[(seed >> 4) % treats.size()];
            life.inventory.push_back(life.favourite);
        }
        life.income = p.role == 2 ? Economy::ShiftPay * (8 + int((seed >> 9) % 6)) : 0;
        life.wallet = 100 + (seed >> 13) % 180;
        if (life.goal == Ambition::Savings)
            life.progress = life.wallet;
        life.happiness = 45 + (seed >> 8) % 36;
        life.stress = 12 + (seed >> 16) % 40;
        life.reputation = 30 + (seed >> 24) % 31;
        households[p.family].push_back(id);
        peers[{p.district, p.age / 10}].push_back(id);
    }
    // A link to the next family member lets the player walk the whole household.
    for (const auto& [familyId, ids] : households)
        if (ids.size() > 1)
            for (size_t i = 0; i < ids.size(); ++i)
                lives[ids[i]].relative = ids[(i + 1) % ids.size()];
    for (const auto& [group, ids] : peers)
        for (size_t i = 0, half = ids.size() / 2; i < half; ++i)
        {
            int a = ids[i], b = ids[i + half];
            if (people[a].family != people[b].family)
            {
                lives[a].friendId = b;
                lives[b].friendId = a;
            }
        }
    return lives;
}

string Population::occupation(int id) const
{
    const auto& p = people[id];
    if (p.role == 2)
        return p.primary.category + (p.nights ? " night staff" : " staff");
    if (p.role == 1)
        return "Student";
    return p.age < 5 ? "Preschooler" : p.age >= 66 ? "Retired" : "Homemaker";
}

void Population::finishResidentDay()
{
    // Settle the outgoing timetable once, even for off-camera residents.
    // A night shift pays on its return day, never on both sides of midnight.
    int day = sim.clock / 1440 - 1;
    for (auto& p : people)
    {
        auto& life = p.life;
        bool worked = p.previous.purpose == Working || (p.first.purpose == Working && p.first.end() <= 1440);
        bool visited = p.second.purpose == Visiting;
        bool shopped = p.first.purpose == Shopping || p.second.purpose == Shopping;
        if (worked)
            life.wallet = std::min(1000000, life.wallet + life.income);
        else if (!life.income)
            life.wallet = std::min(500, life.wallet + 35); // household allowance
        life.feel((60 - life.happiness) / 6 + (visited ? 4 : 0) - (p.cancelledByWeather ? 5 : 0),
                  (30 - life.stress) / 5 + (worked ? 7 : -5) + (p.cancelledByWeather ? 6 : 0));
        if (!life.inventory.empty())
        {
            int item = life.inventory.front();
            life.inventory.erase(life.inventory.begin());
            life.feel(item == life.favourite ? 5 : 2, -3);
        }
        if (shopped && life.orderDay != day && life.favourite >= 0)
        {
            int cost = city.catalog[life.favourite].price;
            if (life.wallet >= cost)
            {
                life.wallet -= cost;
                life.inventory.push_back(life.favourite);
            }
            else
                life.feel(-3, 5);
        }
        if (life.progress >= life.target())
            continue;
        switch (life.goal)
        {
        case Ambition::Savings: life.progress = std::min(life.target(), life.wallet); break;
        case Ambition::Study: life.progress += p.first.purpose == School; break;
        case Ambition::Visits: life.progress += visited || (p.companion >= 0 && shopped); break;
        case Ambition::Errands: life.progress += shopped; break;
        }
        if (life.progress == life.target())
        {
            life.feel(18, -15, 12);
            for (int other : {life.relative, life.friendId})
                if (other >= 0)
                    people[other].life.feel(5, -3);
        }
    }
}

void Population::converse(int id, int other)
{
    int day = sim.clock / 1440;
    auto& a = people[id].life;
    auto& b = people[other].life;
    if (a.chatDay == day || b.chatDay == day)
        return;
    bool close = people[id].family == people[other].family || a.friendId == other;
    a.chatDay = b.chatDay = day;
    a.chatPartner = other;
    b.chatPartner = id;
    a.feel(close ? 8 : 4, close ? -9 : -4, 1);
    b.feel(close ? 8 : 4, close ? -9 : -4, 1);
}

void Population::orderSnack(int id, int site)
{
    auto& life = people[id].life;
    if (life.orderDay == sim.clock / 1440 || life.inventory.size() >= ResidentLife::Capacity)
        return;
    int choice = -1;
    Prompt counter{};
    counter.id = site;
    const auto& signs = city.stores[city.sites[site].model];
    for (int sign = 0; sign < int(signs.size()); ++sign)
    {
        Prompt shop{};
        shop.id = site;
        shop.sign = sign;
        for (int k : signs[sign].stock)
            if (city.catalog[k].edible() && city.catalog[k].price <= life.wallet &&
                (!sim.culture || shops.remainingStock(shop, k)) &&
                (choice < 0 || k == life.favourite ||
                 (choice != life.favourite && city.catalog[k].price < city.catalog[choice].price)))
            {
                choice = k;
                counter = shop;
            }
    }
    if (choice >= 0)
        buyAt(id, counter, choice);
}

string City::keeper(int site, int sign) const
{
    constexpr const char* names[] = {"Nasrin", "Jamal", "Laila", "Salim", "Ayesha", "Parvez",
                                     "Rubi", "Faisal", "Rehana", "Masud", "Shirin", "Anis"};
    return names[weatherSeed(sites[site].shopSeed() + 31 * sign) % std::size(names)];
}

string PlayerState::greetResident(int id, bool message)
{
    auto& p = world.population.people[id];
    auto& life = p.life;
    auto& memory = met[{household.selected, id}];
    int day = sim.clock / 1440;
    int daysApart = day - memory.last;
    if (memory.last == day)
        return "Already caught up today";
    int referral = -1;
    if (!memory.days)
    {
        memory.first = day;
        for (int other : {life.relative, life.friendId})
            if (auto it = met.find({household.selected, other}); it != met.end() && it->second.affinity >= 35)
            {
                referral = other;
                memory.affinity += 8;
                break;
            }
    }
    bool tense = life.tense();
    int gain = life.personality == Temperament::Outgoing ? 15 : life.personality == Temperament::Reserved ? 9 : 12;
    if (message)
    {
        gain = (gain + 1) / 2;
        auto& sender = household.family[household.selected];
        sender.social += 6;
        sender.clamp();
    }
    memory.affinity = std::min(100, memory.affinity + (tense ? gain / 2 : gain));
    ++memory.days;
    memory.last = day;
    life.feel(6, -5, 1);
    if (referral >= 0)
        return p.name + "   “" + world.population.people[referral].name + " told me about you!”";
    if (!message && memory.affinity >= 35 && !life.inventory.empty() && household.bag.size() < Household::Capacity &&
        (life.personality == Temperament::Generous || memory.affinity >= 70))
    {
        int item = life.inventory.back();
        life.inventory.pop_back();
        household.bag.push_back(item);
        life.feel(4, 0, 3);
        return p.name + " shared " + city.catalog[item].name + " with you";
    }
    if (tense)
        return p.name + "   “It’s been a long day. Thanks for checking in.”";
    if (memory.gift >= 0 && day - memory.giftDay <= 2)
        return p.name + "   “Thanks again for the " + city.catalog[memory.gift].name + "!”";
    if (message)
        return p.name + (life.progress == life.target() ? "   “I finally reached my goal!”"
                         : p.activity == Working ? "   “Busy shift today. See you after work!”"
                         : p.activity == School ? "   “Let’s talk after class!”"
                         : p.activity == Shopping ? "   “Just picking up a few things!”"
                         : "   “Glad you wrote. How’s your day?”");
    if (memory.days == 1 && life.favourite >= 0)
    {
        if (memory.wave >= 0 && memory.wave < day)
            return p.name + "   “I remember you waving! Nice to meet you properly.”";
        return p.name + "   “Nice to meet you! I love " + city.catalog[life.favourite].name + ".”";
    }
    if (memory.days > 1 && daysApart >= 7)
        return p.name + "   “It’s been a while! How have you been?”";
    return p.name + (memory.affinity >= 35 ? "   “There’s my friend!”" : "   “Good to see you again!”");
}

string PlayerState::shareFood(int id, int slot)
{
    auto& p = world.population.people[id];
    auto& memory = met.at({household.selected, id});
    int item = household.bag[slot];
    bool favourite = p.life.favourite == item;
    p.life.inventory.push_back(item);
    household.bag.erase(household.bag.begin() + slot);
    p.life.feel(favourite ? 15 : 7, -8);
    memory.giftDay = sim.clock / 1440;
    memory.gift = item;
    memory.affinity = std::min(100, memory.affinity + (favourite ? 20 : 8));
    return p.name + (favourite ? "   “You remembered my favourite!”" : "   “I’ll save it for later. Thank you!”");
}

int PlayerState::dinnerTime(int id, V2 destination) const
{
    if (world.population.reserved(id) && dinner.guest != id)
        return -1;
    const auto& p = world.population.people[id];
    int day = sim.clock / 1440 * 1440;
    // Allow time to get to the restaurant and back between scheduled visits.
    int travel = 5 + int((p.seat[0] - destination).length() / Units / 250);
    const auto calendar = sim.today();
    for (int start = std::max(1080, sim.clock - day + travel); start <= calendar.closes - 60; start += 5)
    {
        int leave = start - travel, back = start + 60 + travel;
        if (back >= 1440 || (p.nights ? leave < p.wake : back > p.bed))
            continue;
        if (!calendar.open(start) || (start < calendar.pause.start && start + 60 > calendar.pause.start) ||
            (sim.culture && calendar.reserved(p.family, leave, back)))
            continue;
        bool busy = false;
        for (auto v : {p.previous, p.first, p.second})
            busy |= v.route && leave < v.end() && back > v.start;
        if (!busy)
            return day + start;
    }
    return -1;
}

int PlayerState::customer(int site, int sign) const
{
    if (!household.solo())
        return -1;
    if (dinner.at(site, sign))
        return dinner.seated(sim.clock) ? dinner.guest : -1;
    if (avatar.room.patron != -2)
        return world.population.reserved(avatar.room.patron) ? -1 : avatar.room.patron;
    // Pick a local adult with a free evening. Keep the same table companion
    // through the conversation even when ordering tea advances the clock.
    const auto& building = city.sites[site];
    int node = city.closest(building.point * (1 / Units));
    if (node < 0 || city.arms[node].empty())
        return -1;
    int district = city.districtByStreet[city.arms[node].front()];
    if (size_t(district) >= city.districts.size())
        return -1;
    const auto& ids = city.districts[district].profiles;
    for (size_t j = 0; j < ids.size(); ++j)
    {
        int id = ids[(building.shopSeed() + j) % ids.size()];
        const auto& p = world.population.people[id];
        if (!world.population.reserved(id) && p.age >= 18 && (p.activity == Home || p.activity == Eating) &&
            dinnerTime(id, building.point) >= 0)
            return id;
    }
    return -1;
}

void PlayerState::socialMinute()
{
    for (auto& [key, memory] : met)
        if (key.first == household.selected && memory.exchanged >= 0 && memory.exchanged + 30 == sim.clock &&
            dinner.guest < 0)
        {
            int id = key.second;
            notices.news = world.population.people[id].name + (dinnerTime(id, avatar.location()) >= 0 ?
                "   “Dinner tonight?”   P / Messages / Acquaintances" : "   “Busy tonight. Let’s talk tomorrow.”");
            notices.sound("chime");
        }
    if (dinner.guest < 0)
        return;
    auto& guest = world.population.people[dinner.guest];
    if (sim.clock == dinner.arrival)
    {
        notices.news = guest.name + "   “I’m at the left table.”";
        notices.sound("chime");
    }
    if (sim.clock >= dinner.until)
    {
        if (dinner.meal < 0)
        {
            auto& m = met.at({household.selected, dinner.guest});
            m.affinity = std::max(0, m.affinity - 3);
            guest.life.feel(-3, 2);
            notices.news = guest.name + "   “Had to go. Maybe another day.”";
        }
        dinner = {};
    }
}
} // namespace Dhaka
