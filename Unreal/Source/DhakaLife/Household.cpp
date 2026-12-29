#include "Simulation.h"

namespace Dhaka
{
void Feedback::sound(string name, int channel, bool loop)
{
    if (name == "chime")
    {
        // Posting the transaction and closing the menu can both notify in one frame.
        if (std::any_of(cues.begin(), cues.end(), [](const Audio& a) { return a.Channel == Audio::Notification; }))
            return;
        channel = Audio::Notification;
    }
    float gain = channel == Audio::Score ? .11f : channel == Audio::Notification ? .75f * .56234f : .75f;
    cues.push_back({channel, gain, loop, std::move(name)});
}

void Member::clamp()
{
    for (auto* v : {&food, &energy, &clean, &social, &joy})
        *v = std::clamp(*v, 0.f, 100.f);
}
void Household::closeDay()
{
    int due = bills();
    budget.closeDay(due);
    if (prepaid)
        --prepaid;
    bond = std::max(0, bond - 2);
    notices.news = budget.overdue ? "Bills due   Tk " + to_string(budget.overdue)
                                  : "Daily bills paid   -Tk " + to_string(due);
    if (stall.site >= 0)
    {
        stall.sold = stall.receipts = stall.wages = 0;
        if (stall.paid)
        {
            stall.paid = false;
            if (!stall.renew(budget))
                notices.news = "Tea stall paused   /   Renew in Careers";
        }
    }
}

bool Household::buyUpgrade(int index)
{
    if (size_t(index) >= std::size(upgradesForSale))
        return false;
    const auto& item = upgradesForSale[index];
    if ((upgrades & item.bit) || budget.available() < item.price)
        return false;
    upgrades |= item.bit;
    budget.post(Account::Home, -item.price);
    notices.sound("chime");
    return true;
}

int Household::pending() const
{
    for (int i = 0; i < 2; ++i)
        if (auto p = family[i].current(); p && p->pending)
            return i;
    return -1;
}
bool Household::waiting(int i) const
{
    auto a = family[i].current(), b = family[1 - i].current();
    return a && b && a->station() != 6 && a->station() == b->station() &&
           (b->elapsed > 0 || (a->elapsed == 0 && i == 1));
}
bool Household::consumeRecipe(vector<int>& food, int recipe) const
{
    if (size_t(recipe) >= std::size(recipes))
        return false;
    auto remaining = food;
    for (auto id : {recipes[recipe].first, recipes[recipe].second})
    {
        auto it = std::find_if(remaining.begin(), remaining.end(), [&](int k) { return city.catalog[k].id == id; });
        if (it == remaining.end())
            return false;
        remaining.erase(it);
    }
    food.swap(remaining);
    return true;
}

int Household::availableIngredient(const string& id) const
{
    int count = std::count_if(pantry.begin(), pantry.end(), [&](int k) { return city.catalog[k].id == id; });
    for (const auto& p : family[selected].queue)
        if (p.kind == Cook && p.target >= 0)
        {
            const auto& recipe = recipes[p.target];
            count -= (id == recipe.first) + (id == recipe.second);
        }
    return count;
}

bool Household::canPrepare(int recipe) const
{
    return solo() && size_t(recipe) < std::size(recipes) &&
           availableIngredient(recipes[recipe].first) > 0 && availableIngredient(recipes[recipe].second) > 0;
}

Plan Household::make(Task kind, int target) const
{
    constexpr int durations[] = {35, 75, 420, 25, 50, 40, Economy::CommissionMinutes, 80, 35, 60, 30, 60, 35, 30};
    Plan p{kind, durations[kind], 0, target};
    if (kind == Cook && size_t(target) < std::size(recipes))
        p.duration = recipes[target].minutes;
    if (kind == Tea)
    {
        const auto& item = city.catalog.at(target);
        p.cost = item.price + Economy::DeliveryFee;
        if (item.category == "drink")
            p.duration = 15;
    }
    if (kind == Trip || kind == Meal)
    {
        string key = "egg-rice";
        if (kind == Trip)
        {
            const auto& place = city.places.at(target);
            key = place.pastime == "Picnic" ? "paratha" : "milk-tea";
            V2 origin = city.places[solo() ? profile.district : city.home].point;
            p.duration += int(std::ceil((origin - place.point).length() * .006f * place.congestion(sim.clock)));
        }
        for (auto& item : city.catalog)
            if (item.id == key)
                p.cost = item.price * (kind == Meal ? 2 : 1);
    }
    return p;
}
bool Household::add(int i, Plan p)
{
    if (solo() && (i != selected || p.shared()))
        return false;
    auto& a = family[i];
    auto& b = family[1 - i];
    if (solo() && p.kind == Shower && water < ShowerLitres)
        notices.news = "Tank low   /   Wait for the pump to refill it";
    else if (p.kind == Cook && p.target != -1 && !canPrepare(p.target))
        notices.news = "Put both ingredients in the pantry first";
    else if (p.kind == Tea && (size_t(p.target) >= city.catalog.size() || !city.catalog[p.target].edible()))
        notices.news = "Choose food or a drink for delivery";
    else if (b.current() && b.current()->shared())
        notices.news = "Already spending time together";
    else if (p.shared() && ((a.current() && !a.current()->automatic) || (b.current() && !b.current()->automatic)))
        notices.news = "Finish both routines first";
    else if (a.queue.size() >= 4)
        notices.news = "The routine is full";
    else if (budget.available() < p.cost)
        notices.news = "Not enough unreserved money";
    else
    {
        if (a.current() && a.current()->automatic)
            a.queue.clear();
        if (p.shared())
            b.queue.clear();
        a.queue.push_back(p);
        notices.news = "Added to plans";
        return true;
    }
    return false;
}
void Household::cancel(int i, int j)
{
    auto& q = family[i].queue;
    if (q.at(j).met)
        budget.post(Account::Travel, -q[j].cost);
    q.erase(q.begin() + j);
    budget.settleBills();
}
void Household::answer(bool chat)
{
    int i = pending();
    if (i < 0)
        return;
    auto& r = family[i];
    auto p = r.current();
    p->pending = false;
    int k = city.places[p->target].contact;
    if (chat)
    {
        r.social += 20;
        r.clamp();
    }
    else
        ++r.craft;
    r.friends[k] = std::min(100, r.friends[k] + (chat ? 25 : 12));
    notices.news = city.contacts[k].name + "   " + to_string(r.friends[k]) + "/100 friendship";
    notices.sound("", Audio::Neighbour);
}
void Household::eat(int i, int product)
{
    auto& r = family[i];
    const auto& cat = city.catalog.at(product).category;
    r.food += cat == "drink" ? 9 : cat == "meal" ? 75 : 32;
    r.joy += 10;
    if (cat == "drink")
        r.energy += 18;
    r.clamp();
}

void Household::finish(int i, Plan p)
{
    auto& r = family[i];
    if (p.cost)
        budget.post(p.kind == Trip ? Account::Travel : Account::Food, -p.cost);
    notices.news = solo() ? profile.name + " finished a plan" : i ? "Rafi finished a plan" : "Maya finished a plan";
    switch (p.kind)
    {
    case Cook:
        if (p.target >= 0)
        {
            if (!consumeRecipe(pantry, p.target))
            {
                notices.news = "Missing ingredients";
                break;
            }
            notices.news = string("Cooked and ate ") + recipes[p.target].name;
            r.joy += 15;
            r.food += 20;
        }
        r.food += 50 + std::min(25, 4 * r.cooking++);
        break;
    case Tea:
        eat(i, p.target);
        break;
    case Sleep:
        r.energy = 100;
        break;
    case Nap:
        r.energy += 33;
        break;
    case Shower:
        r.clothes = {};
        r.clean = 100;
        r.joy += 5;
        break;
    case Read:
        r.joy += 33;
        ++r.craft;
        break;
    case Music:
        r.joy += 50;
        break;
    case Learn:
        r.craft += 2;
        r.joy += 12;
        break;
    case Work:
    {
        int pay = r.pay() / (r.food < 12 || r.energy < 12 ? 2 : 1);
        budget.post(Account::Work, pay);
        ++r.craft;
        r.joy -= 12;
        notices.news = "Commission paid   +Tk " + to_string(pay);
        break;
    }
    case Chat:
    case Meal:
        for (auto& person : family)
        {
            person.social += 42;
            person.joy += 15;
            if (p.kind == Meal)
                person.food += 70;
            person.clamp();
        }
        bond = std::min(100, bond + (p.kind == Meal ? 15 : 9));
        notices.news = "Household bond   " + to_string(bond) + "/100";
        break;
    case Call:
        r.social += 38;
        if (p.target >= 0)
        {
            r.friends[p.target] = std::min(100, r.friends[p.target] + 10);
            r.joy += 12;
        }
        break;
    case Garden:
        r.joy += 35;
        r.energy += 12;
        break;
    case Trip:
    {
        ++visits;
        r.joy += 45;
        r.social += 32;
        const auto& place = city.places[p.target];
        if (place.pastime == "Picnic" || place.pastime == "Tea with friends")
            r.food += 30;
        else
            r.craft += 2;
        notices.news = "Back from " + place.name;
        break;
    }
    }
    if (upgrades & (1 << p.station()))
        r.joy += 12;
    notices.sound(p.kind == Tea ? "sip" : p.kind == Cook ? "bite" : "chime");
}
void Household::advance(int onShift)
{
    for (int i = 0; i < 2; ++i)
    {
        if (solo() && i != selected)
            continue;
        auto& r = family[i];
        auto p = r.current(), other = family[1 - i].current();
        bool asleep = p && (p->kind == Sleep || p->kind == Nap) && !waiting(i);
        r.food -= asleep ? .032f : .1f;
        r.energy -= asleep ? 0 : .069f;
        r.clean -= .068f;
        r.social -= .048f;
        r.joy -= .052f;
        if (!p && i != onShift && autonomy && (!other || !other->shared()) && sim.clock % 15 == 0)
        {
            constexpr Task leisure[] = {Read, Call, Garden};
            int hour = sim.clock / 60 % 24;
            bool needsWork = hour >= 7 && hour < 19 && budget.available() < 2 * bills() &&
                             std::none_of(family[1 - i].queue.begin(), family[1 - i].queue.end(),
                                          [](const Plan& plan) { return plan.kind == Work; });
            Task task = r.energy < 24                              ? Sleep
                        : r.food < 34                              ? Cook
                        : needsWork                                ? Work
                        : r.clean < 35                             ? Shower
                        : r.social < 36                            ? Call
                        : r.joy < 40                               ? Music
                        : sim.clock % 240 == (i ? 15 : 135)            ? leisure[(sim.clock / 240 + 1 - i) % 3]
                                                                   : Tea;
            if (task != Tea)
            {
                auto plan = make(task);
                plan.automatic = true;
                r.queue.push_back(plan);
            }
        }
        else if (p && !waiting(i))
        {
            // A queued shower may reach the front after neighbours have
            // used the reserve. Wait for water, then draw once, even on reload.
            if (solo() && p->kind == Shower && !p->elapsed)
            {
                if (water < ShowerLitres)
                {
                    r.clamp();
                    continue;
                }
                water -= ShowerLitres;
            }
            ++p->elapsed;
            if (p->kind == Trip && p->elapsed > 5 && !p->met)
            {
                p->met = p->pending = true;
                selected = i;
            }
            else if (p->elapsed >= p->duration)
            {
                finish(i, *p);
                r.queue.erase(r.queue.begin());
            }
        }
        r.clamp();
    }
}
} // namespace Dhaka
