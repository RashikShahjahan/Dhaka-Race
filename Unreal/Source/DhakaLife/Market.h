#pragma once
#include "Simulation.h"

namespace Dhaka::Market
{
enum Action : uint8_t { Buy, Deposit, Withdraw, Invite, Edit, Confirm, Cancel };
constexpr float Reach = 7.5f * Units;
constexpr int Seconds = 90;
inline const char* merchant(int shop) { return shop ? "Kitchen" : "Tong"; }
inline const Prompt& door(const Shops& shops, int shop)
{
    return shop ? shops.city.suppliers.at(shops.teaDistrict).kitchen : shops.counter();
}
inline const vector<int>& menu(const Shops& shops, int shop)
{
    const auto& p = door(shops, shop);
    return shops.city.shopAt(p.id, p.sign).stock;
}
struct Offer
{
    int slot = -1, item = -1, cash = 0;
    bool confirmed = false;
};
struct Trade
{
    int peer = 0;
    int64_t revision = 0, expires = 0;
    Offer mine{}, theirs{};
};
} // namespace Dhaka::Market
