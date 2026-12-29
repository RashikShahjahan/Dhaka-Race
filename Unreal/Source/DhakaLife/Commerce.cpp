#include "Simulation.h"
#include <stdexcept>

namespace Dhaka
{
int Budget::available() const
{
    int free = funds;
    for (const auto& r : family)
        for (const auto& p : r.queue)
            free -= p.cost;
    return free;
}
void Budget::post(Account account, int amount)
{
    funds += amount;
    statements.front().amounts[size_t(account)] += amount;
    if (amount > 0 && overdue)
        settleBills();
}
void Budget::settleBills()
{
    int payment = std::min(overdue, available());
    if (payment > 0)
    {
        overdue -= payment;
        funds -= payment;
        statements.front().amounts[size_t(Account::Bills)] -= payment;
    }
}

bool Budget::deposit(int amount)
{
    if (amount <= 0 || amount > available())
        return false;
    funds -= amount;
    savings += amount;
    return true;
}

bool Budget::withdraw(int amount)
{
    if (amount <= 0 || amount > savings)
        return false;
    savings -= amount;
    funds += amount;
    settleBills();
    return true;
}

void Budget::closeDay(int due)
{
    overdue += due;
    settleBills();
    // Midnight closes the day that incurred the bills.
    std::move_backward(statements.begin(), statements.end() - 1, statements.end());
    statements.front() = {};
}

bool Household::prepayRent()
{
    if (!solo() || prepaid || budget.available() < rentOffer())
        return false;
    budget.post(Account::Bills, -rentOffer());
    prepaid = 3;
    return true;
}

bool TeaStall::renew(Budget& budget)
{
    if (site < 0 || paid || budget.available() < Economy::StallRent)
        return false;
    budget.post(Account::Stall, -Economy::StallRent);
    paid = true;
    return true;
}

bool TeaStall::supply(Budget& budget, int supplier)
{
    if (!paid || !kettle || size_t(supplier) >= std::size(Economy::Suppliers))
        return false;
    auto pack = Economy::Suppliers[supplier];
    if (stock + pack.cups > Economy::StockLimit || budget.available() < pack.cost)
        return false;
    budget.post(Account::Stall, -pack.cost);
    stock += pack.cups;
    return true;
}

V2 City::shopDoor(int site, int sign) const
{
    const auto& s = sites[site];
    const auto& mesh = meshes.at(s.model);
    V2 f = forward(s.yaw);
    float offset = (shopAt(site, sign).offset - mesh.pivot.X) * s.w / mesh.size.X;
    return s.point - f * (.5f * s.d + .18f) + f.side() * offset;
}

// Takeaway customers come from the neighbourhood's named profiles. The
// current ten-minute window fixes demand while the player compares prices.
int PlayerState::teaBuyer() const
{
    const auto& stall = household.stall;
    if (!stall.ready() || !sim.openNow())
        return -1;
    const auto& site = city.sites[stall.site];
    int node = city.closest(site.point * (1 / Units));
    if (node < 0 || city.arms[node].empty())
        return -1;
    int district = city.districtByStreet[city.arms[node].front()];
    if (size_t(district) >= city.districts.size())
        return -1;
    const auto& ids = city.districts[district].profiles;
    auto seed = weatherSeed(site.shopSeed() + sim.clock / 10);
    for (size_t i = 0; i < ids.size(); ++i)
    {
        int id = ids[(seed + i) % ids.size()];
        const auto& person = world.population.people[id];
        const auto& life = person.life;
        if (person.age >= 18 && !world.population.reserved(id) && life.wallet >= stall.price &&
            life.orderDay != sim.clock / 1440 && life.inventory.size() < ResidentLife::Capacity)
            return id;
    }
    return -1;
}

bool PlayerState::sellTea(int id, bool employee)
{
    auto& stall = household.stall;
    int buyer = teaBuyer();
    if (buyer < 0 || (employee ? !stall.staffed : buyer != id))
        return false;
    auto item = std::find_if(city.catalog.begin(), city.catalog.end(), [](const Item& k) { return k.id == "milk-tea"; });
    if (item == city.catalog.end())
        return false;
    auto& life = world.population.people[buyer].life;
    life.wallet -= stall.price;
    life.inventory.push_back(int(item - city.catalog.begin()));
    life.orderDay = sim.clock / 1440;
    life.feel(3, -2);
    --stall.stock;
    ++stall.sold;
    stall.receipts += stall.price;
    int wage = employee ? Economy::CommissionPerCup : 0;
    stall.wages += wage;
    household.budget.post(Account::Stall, stall.price - wage);
    if (!stall.stock)
        household.notices.news = "Tea sold out   /   Restock in Careers";
    return true;
}

int PlayerState::teaInterval() const
{
    const auto& stall = household.stall;
    auto festival = sim.today().festival;
    bool busy = stall.site >= 0 && festival.cricket && festival.live(sim.clock % 1440) &&
                city.gathering(festival, {}).contains(city.sites[stall.site].point);
    return stall.serviceInterval() / (busy ? 2 : 1);
}

void PlayerState::businessMinute()
{
    const auto& stall = household.stall;
    if (stall.staffed && stall.ready() && sim.openNow() && sim.clock % teaInterval() == 0)
        sellTea(-1, true);
}

void Shops::enableRoadTea()
{
    for (int i = 0; i < int(city.places.size()); ++i)
        if (city.places[i].kind == "district" && city.places[i].name == "Banasree")
        {
            teaDistrict = i;
            if (counter().id >= 0 && teaItem() >= 0 && city.catalog.at(teaItem()).id == "milk-tea")
                return;
        }
    throw std::runtime_error("Missing Banasree tea counter");
}

int Shops::remainingStock(const Prompt& target, int item) const
{
    auto it = sold.find({target.id, target.sign, item});
    const auto& category = city.catalog[item].category;
    int capacity = category == "apparel" || category == "gifts" || category == "flowers" ? 2 : Cups;
    return std::max(0, capacity - (it == sold.end() ? 0 : it->second));
}

bool PlayerState::recordPurchase(int member, const Prompt& target, int item, int day)
{
    ++world.shops.sold[{target.id, target.sign, item}];
    auto& history = customers[{member, target.id, target.sign}];
    history.product = item;
    if (history.last == day)
        return false;
    if (!history.days)
        history.first = day;
    history.last = day;
    if (++history.days != 3)
        return false;
    history.regularFrom = day + 1;
    return true;
}
} // namespace Dhaka
