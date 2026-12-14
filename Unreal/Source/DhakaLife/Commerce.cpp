#include "Simulation.h"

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

void Budget::closeDay()
{
    overdue += Economy::DailyBills;
    settleBills();
    // Midnight closes the day that incurred the bills.
    std::move_backward(statements.begin(), statements.end() - 1, statements.end());
    statements.front() = {};
}

int Shops::remainingStock(const Prompt& target, int item) const
{
    auto it = sold.find({target.id, target.sign, item});
    const auto& category = city.catalog[item].category;
    int capacity = category == "apparel" || category == "gifts" || category == "flowers" ? 2 : 5;
    return std::max(0, capacity - (it == sold.end() ? 0 : it->second));
}

bool Shops::recordPurchase(int member, const Prompt& target, int item, int day)
{
    ++sold[{target.id, target.sign, item}];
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
