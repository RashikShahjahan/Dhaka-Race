#pragma once
#include "Road5.h"

namespace Dhaka
{
namespace Housing
{
enum Action : uint8_t { Claim, Enter, Leave, Invite, AllowDecor, Revoke, Paint, Rug, StoreTea, TakeTea, Pay };
enum Access : uint8_t { Vacant, Locked, Visit, Decorate, Owner };
constexpr int Flats = 3, Grace = 2, Cap = 3, MaxKeys = 6, Daily = Economy::Housing;
inline string door(int unit) { return string("1") + char('A' + unit - 1); }
inline V2 entrance() { return Banasree::street(-53, -7); }
inline bool atGate(V2 position) { return (position - entrance()).length() <= Units * 8; }

struct Key
{
    int id;
    string name;
    bool decorate;
};

// Only the owner's statement, pantry count and guest list leave the server.
struct Report
{
    std::array<Access, Flats> access{};
    int owned = 0, daily = Daily, days = 0, due = 0, pantry = 0;
    vector<Key> keys{};
};
}
}
