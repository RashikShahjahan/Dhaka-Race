#pragma once
#include <algorithm>

namespace Dhaka
{
// Each controller has separate movement, voice and transaction allowances.
// Use elapsed server time so a burst cannot spend future simulation ticks.
struct RequestBudget
{
    double rate, credit, last = 0;
    explicit RequestBudget(double perSecond) : rate(perSecond), credit(rate) {}
    bool take(double now)
    {
        credit = std::min(rate, credit + rate * std::max(0., now - last));
        last = now;
        if (credit < 1)
            return false;
        --credit;
        return true;
    }
};
}
