#pragma once

#include "NativeWire.h"
#include "OnlineStore.h"
#include "StreetPacket.h"

namespace Dhaka::Wire
{
// Use the same field order and primitive widths as the Unreal memory archive.
struct EnvironmentWriter
{
    Writer bytes;
    bool IsLoading() const { return false; }
    void SetError() { throw Invalid{}; }
    template<class T> EnvironmentWriter& operator<<(T value)
    {
        bytes.put(value);
        return *this;
    }
};

inline void street(Writer& w, OnlineStore& store, CitySimulation& city, const std::string& id,
                   WalkSession& self, const std::vector<WalkSession*>& visible, int64_t tick)
{
    if (visible.empty() || visible.front() != &self || visible.size() > DhakaStreet::MaxVisible ||
        &self.player != &store.player(id))
        throw Invalid{};
    w.put(tick, self.acknowledged, uint16_t(visible.size()));
    for (auto* session : visible)
    {
        const auto p = session->snapshot();
        w.put(int32_t(p.id), p.name, p.position.X, p.position.Y, p.velocity.X, p.velocity.Y, p.heading,
              uint8_t(p.look.design), uint8_t(p.look.dye), uint8_t(p.look.hair), uint8_t(p.wave),
              p.walking, uint8_t(p.ride), uint8_t(p.seat));
    }

    // Recipient-only fields. The same socket never carries another player's
    // access keys, budget, storage, order, trade or private rest timer.
    const auto t = store.travel(id);
    w.put(t.platform.X, t.platform.Y, uint8_t(t.nearest), uint8_t(t.stop), uint8_t(t.car),
          uint8_t(t.cycle), uint8_t(t.bus), t.fare, t.hire, uint8_t(t.free), uint8_t(t.residents),
          t.seconds, t.driver, t.passenger, uint8_t(t.destination), t.remaining,
          t.mine, t.claimed, t.moving, t.arrived);
    const int room = store.room(id);
    const auto h = store.homes(id);
    if (h.keys.size() > Housing::MaxKeys)
        throw Invalid{};
    uint16_t access = 0;
    for (int i = 0; i < Housing::Flats; ++i)
        access |= h.access[i] << (3 * i);
    w.put(uint8_t(room), uint8_t(room ? store.decor(room) : 0), access, h.days, h.daily, h.due,
          uint8_t(h.pantry), uint8_t(h.keys.size()));
    for (const auto& key : h.keys)
        w.put(key.id, key.name, key.decorate);

    const auto& house = self.player.household;
    if (house.bag.size() > Household::Capacity)
        throw Invalid{};
    w.put(house.budget.funds, house.budget.savings, uint8_t(house.bag.size()));
    for (int item : house.bag)
        w.put(item);
    std::vector<uint8_t> stock;
    for (int shop : {0, 1})
        for (int item : Market::menu(city.shops, shop))
            stock.push_back(uint8_t(city.shops.remainingStock(Market::door(city.shops, shop), item)));
    const auto trade = store.offer(id);
    w.put(stock, trade.peer, trade.revision, trade.expires,
          trade.mine.item, trade.mine.cash, trade.mine.confirmed,
          trade.theirs.item, trade.theirs.cash, trade.theirs.confirmed,
          uint8_t(std::count(house.bag.begin(), house.bag.end(), city.shops.teaItem())),
          uint8_t(city.shops.cups()), store.voiceEnabled(id), uint8_t(house.family[0].energy), self.restUntil);

    EnvironmentWriter environment;
    if (!room)
    {
        auto frame = StreetFrame::around(self.player);
        DhakaStreet::Serialize(environment, frame);
    }
    if (environment.bytes.data.size() > DhakaStreet::MaxEnvironment)
        throw Invalid{};
    w.put(environment.bytes.data);
}
} // namespace Dhaka::Wire
