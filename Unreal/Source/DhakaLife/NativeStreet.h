#pragma once

#include "DhakaMode.h"
#include "NativeWire.h"
#include "StreetPacket.h"

namespace Dhaka::Wire
{
// The native connection delivers a whole street at once. Validate the envelope
// before dispatching either half to the existing Unreal presentation path.
inline void street(Reader& r, ADhakaController& owner)
{
    int64_t tick, acknowledged;
    uint16_t count;
    r.get(tick, acknowledged, count);
    if (tick < 0 || acknowledged < 0 || !count || count > DhakaStreet::MaxVisible)
        throw Invalid{};
    TArray<FDhakaWalker> visible;
    visible.Reserve(count);
    std::string name;
    for (int i = 0; i < count; ++i)
    {
        auto& p = visible.AddDefaulted_GetRef();
        r.get(p.Session, name, p.Position.X, p.Position.Y, p.Velocity.X, p.Velocity.Y, p.Heading,
              p.Design, p.Dye, p.Hair, p.Wave, p.Walking, p.Ride, p.Seat);
        if (p.Session <= 0 || name.empty() || name.size() > 120 || p.Design >= FirstVendor / 2 ||
            p.Dye > 5 || p.Hair > 3 || p.Ride > Transit::Express || p.Wave > 24 ||
            !std::isfinite(p.Position.X) || !std::isfinite(p.Position.Y) || !std::isfinite(p.Heading) ||
            !std::isfinite(p.Velocity.X) || !std::isfinite(p.Velocity.Y))
            throw Invalid{};
        p.Name = UTF8_TO_TCHAR(name.c_str());
    }

    FDhakaPocket p;
    r.get(p.Platform.X, p.Platform.Y, p.Nearest, p.Stop, p.Car, p.Cycle, p.Bus, p.Fare, p.Hire,
          p.FreeSeats, p.Residents, p.Seconds, p.Driver, p.Passenger, p.Destination, p.Remaining,
          p.Mine, p.Claimed, p.Moving, p.Arrived);
    uint8_t keys, bag;
    r.get(p.Room, p.Decor, p.AccessBits, p.Days, p.Daily, p.Due, p.Pantry, keys);
    if (keys > Housing::MaxKeys || p.Room > Housing::Flats || p.Pantry > 12 ||
        !std::isfinite(p.Platform.X) || !std::isfinite(p.Platform.Y))
        throw Invalid{};
    for (int i = 0; i < keys; ++i)
    {
        auto& key = p.Keys.AddDefaulted_GetRef();
        r.get(key.Number, name, key.Decorate);
        if (name.empty() || name.size() > 120)
            throw Invalid{};
        key.Name = UTF8_TO_TCHAR(name.c_str());
    }
    r.get(p.Funds, p.Savings, bag);
    if (bag > Household::Capacity)
        throw Invalid{};
    for (int i = 0; i < bag; ++i)
    {
        int32_t item;
        r.get(item);
        if (item < 0)
            throw Invalid{};
        p.Bag.Add(item);
    }
    std::vector<uint8_t> stock, environment;
    r.get(stock, p.Partner, p.Revision, p.Expires,
          p.Yours.Item, p.Yours.Cash, p.Yours.Confirmed,
          p.Theirs.Item, p.Theirs.Cash, p.Theirs.Confirmed,
          p.Teas, p.Cups, p.VoiceEnabled, p.Energy, p.RestUntil, environment);
    r.finish();
    if (stock.size() > 4096 || p.Teas > bag || p.Cups > Shops::Cups || p.Energy > 100 ||
        environment.size() > DhakaStreet::MaxEnvironment || bool(p.Room) != environment.empty() ||
        (!p.Room && environment.size() < 2 * sizeof(int32_t)))
        throw Invalid{};
    if (!stock.empty())
        p.Stock.Append(stock.data(), int32(stock.size()));
    owner.ClientStreet_Implementation(tick, acknowledged, visible, MoveTemp(p));
    if (!environment.empty())
    {
        // A single complete part, already reassembled by the stream transport.
        const int32 size = int32(environment.size());
        const TArray<uint8> bytes(environment.data(), size);
        owner.ClientEnvironment_Implementation(tick, 0, size, bytes);
    }
}
} // namespace Dhaka::Wire
