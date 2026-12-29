#pragma once

#include "NativeWire.h"
#include "OnlineStore.h"
#include "RequestBudget.h"
#include "VoiceFrame.h"
#include "Walking.h"
#include "Street.h"
#include <map>
#include <optional>
#include <stdexcept>

namespace Dhaka::Wire
{
// Only login binds a character to a channel. No subsequent packet supplies
// the acting character, its position, the server clock or a target wallet.
struct Peer
{
    Channel channel;
    string id;
    std::optional<WalkSession> walker;
    RequestBudget actions{10}, movement{32}, speech{25};
};

struct World
{
    CitySimulation city;
    ServerClock clock;
    OnlineStore store;
    string instance;
    int joins = 0, leaves = 0;
    std::map<int, Peer> peers;

    explicit World(const string& archive) : store(city, clock, "dhaka", archive), refreshed(clock.completed)
    {
        checkAdmission();
    }

    void drop(int fd)
    {
        auto found = peers.find(fd);
        if (found == peers.end())
            return;
        string id = std::move(found->second.id);
        // WalkSession borrows the player that OnlineStore::logout destroys.
        peers.erase(found);
        if (!id.empty())
        {
            store.logout(id);
            ++leaves;
        }
    }

    bool receive(int fd, Reader& r, double now)
    {
        auto& peer = peers.at(fd);
        Type type;
        r.get(type);
        if (type == Type::Login)
        {
            string ticket;
            r.get(ticket);
            r.finish();
            if (!peer.id.empty() || !peer.actions.take(now))
                return false;
            return login(peer, ticket);
        }
        if (!active(peer))
            return false;
        const auto& id = peer.id;
        auto& session = *peer.walker;
        auto& out = peer.channel;
        auto notice = [&](const string& text) { out.send(Type::Notice, text); };
        // Decode and check the complete frame before performing any mutation.
        switch (type)
        {
        case Type::Walk:
        {
            int64_t seq;
            uint16_t two, previous, current;
            r.get(seq, two, previous, current);
            r.finish();
            if (seq > 0 && peer.movement.take(now))
            {
                session.submit({seq - 2, two});
                session.submit({seq - 1, previous});
                session.submit({seq, current});
            }
            break;
        }
        case Type::Voice:
        {
            vector<uint8_t> frame;
            r.get(frame);
            r.finish();
            if (frame.size() != Speech::Samples)
                return false;
            if (peer.speech.take(now) && store.voiceEnabled(id))
                for (auto& [other, listener] : peers)
                {
                    if (other == fd || !active(listener))
                        continue;
                    float gain = store.voiceGain(id, listener.id);
                    if (gain > 0)
                        listener.channel.send(Type::Voice, int32_t(session.player.actorId), gain, frame);
                }
            break;
        }
        case Type::Dress:
        {
            uint8_t design, dye, hair;
            r.get(design, dye, hair);
            r.finish();
            if (peer.actions.take(now))
                session.dress({design, dye, hair});
            break;
        }
        case Type::Rest:
            r.finish();
            if (peer.actions.take(now) && !session.rest(clock.completed))
                notice("Stand still to rest");
            break;
        case Type::Greet:
        {
            int32_t resident;
            r.get(resident);
            r.finish();
            if (peer.actions.take(now))
                notice(session.greet(resident));
            break;
        }
        case Type::Home:
        {
            uint8_t action, unit;
            int32_t target;
            r.get(action, unit, target);
            r.finish();
            if (action > Housing::Pay)
                return false;
            if (peer.actions.take(now) && !session.restUntil)
                notice(store.homeAction(id, Housing::Action(action), unit, target));
            break;
        }
        case Type::Ride:
        {
            uint8_t action, destination;
            int32_t quote;
            string request;
            r.get(action, destination, quote, request);
            r.finish();
            if (action > Transit::Board || !validGuid(request))
                return false;
            if (peer.actions.take(now) && !session.restUntil)
                notice(store.ride(id, Transit::Action(action), destination, quote, request));
            break;
        }
        case Type::Market:
        {
            uint8_t action;
            int32_t target, item, amount;
            int64_t revision;
            string request;
            r.get(action, target, item, amount, revision, request);
            r.finish();
            if (action > Market::Cancel || !validGuid(request))
                return false;
            if (!peer.actions.take(now) || session.restUntil)
                break;
            if (action == Market::Buy)
            {
                auto receipt = store.purchase(id, target, item, amount, request);
                notice(receipt.id.empty() ? "Check distance, hours, price, stock and bag space" :
                       "Packed " + receipt.item + "   /   Tk " + to_string(receipt.price));
            }
            else if (action == Market::Deposit || action == Market::Withdraw)
                notice(store.bank(id, action == Market::Deposit, amount, request));
            else
                notice(store.trade(id, Market::Action(action), revision, target, {target, item, amount}));
            break;
        }
        case Type::BuyTea:
        {
            string request;
            r.get(request);
            r.finish();
            if (!validGuid(request))
                return false;
            if (peer.actions.take(now))
            {
                auto receipt = store.buyTea(id, request);
                out.send(Type::TeaReceipt, request, receipt.id, receipt.item, int32_t(receipt.price),
                         int32_t(receipt.balance), receipt.tick);
            }
            break;
        }
        case Type::Phone:
        {
            string text;
            r.get(text);
            r.finish();
            if (text.size() > 192 || std::any_of(text.begin(), text.end(), [](unsigned char c) { return c < 32 || c > 126; }))
                return false;
            if (peer.actions.take(now))
            {
                if (session.restUntil && (text.starts_with("work") || text.starts_with("play") || text.starts_with("day")))
                    out.send(Type::Reply, vector<string>{"Finish resting first"});
                else
                    out.send(Type::Reply, store.services(id, text));
            }
            break;
        }
        default:
            return false;
        }
        return !out.closed;
    }

    void tick(double elapsed)
    {
        const auto previous = clock.completed;
        const int minute = city.sim.clock, cups = city.shops.cups();
        clock.update(elapsed, [&](float step) {
            for (auto& [fd, peer] : peers)
                if (active(peer))
                    peer.walker->step(clock.completed + 1);
            city.advance(step);
        });
        if (previous == clock.completed)
            return;
        store.advanceRides();
        store.expireTrades();
        if (minute != city.sim.clock)
        {
            store.advanceBusiness();
            store.advanceEvents();
        }
        if (minute != city.sim.clock || cups != city.shops.cups())
            store.checkpoint();
        if (clock.completed - refreshed >= ServerClock::Rate)
        {
            store.refreshRelease();
            checkAdmission();
            refreshed = clock.completed;
        }
        for (auto& [fd, peer] : peers)
        {
            if (!peer.walker || peer.channel.closed)
                continue;
            if (!active(peer))
            {
                peer.channel.closed = true;
                continue;
            }
            if (store.newReceipts(peer.id))
                peer.channel.send(Type::Receipts, store.history(peer.id));
            if (lastNotice != store.notice && !store.notice.empty())
                peer.channel.send(Type::Notice, store.notice);
            auto& self = *peer.walker;
            const int room = store.room(peer.id);
            vector<WalkSession*> visible{&self};
            for (auto& [other, candidate] : peers)
                if (other != fd && active(candidate) && store.room(candidate.id) == room &&
                    (self.player.origin() - candidate.walker->player.origin()).length() <= 16)
                    visible.push_back(&*candidate.walker);
            Writer w(Type::Street);
            street(w, store, city, peer.id, self, visible, clock.completed);
            peer.channel.send(w);
        }
        lastNotice = store.notice;
    }

  private:
    int64_t refreshed;
    string lastNotice;

    void checkAdmission() const
    {
        if (store.mode != "invited" && store.mode != "maintenance")
            throw std::runtime_error("Private server requires invited or maintenance mode");
    }

    bool active(const Peer& peer) const
    {
        return !peer.channel.closed && peer.walker && !store.removed(peer.id) && !store.revoked(peer.id);
    }

    static bool validGuid(const string& request)
    {
        return request.size() == 32 && request.find_first_not_of("0123456789abcdef") == string::npos &&
               request.find_first_not_of('0') != string::npos;
    }

    bool login(Peer& peer, const string& ticket)
    {
        if (store.mode != "invited")
            return false;
        // login refreshes admission rules, checks invitation and capacity,
        // and consumes a one-time ticket. Never publish a non-invited login.
        peer.id = store.login(ticket);
        checkAdmission();
        if (peer.id.empty())
            return false;
        auto& player = store.player(peer.id);
        auto& avatar = player.avatar;
        const auto& data = city.city;
        if (data.places.at(avatar.dest).name == "Banasree" || store.homes(peer.id).owned)
        {
            for (int slot = 0; slot < 8; ++slot)
            {
                avatar.center = Banasree::street(-53 + 5 * slot, -7);
                bool occupied = std::any_of(peers.begin(), peers.end(), [&](const auto& entry) {
                    const auto& other = entry.second;
                    return active(other) && other.walker->player.outdoors() &&
                           (other.walker->player.origin() - avatar.center).length() < .28f;
                });
                if (!occupied)
                    break;
            }
            avatar.yaw = Banasree::axis(-1).yaw();
        }
        avatar.heading = avatar.yaw;
        peer.walker.emplace(WalkSession{player});
        ++joins;
        const auto& h = player.household;
        vector<string> bag;
        for (int item : h.bag)
            bag.push_back(data.catalog.at(item).id);
        peer.channel.send(Type::Character, peer.id, h.profile.name, data.places.at(h.profile.district).name,
                          int32_t(h.looks[0].design), int32_t(h.budget.funds), bag);
        peer.channel.send(Type::JoinedCity, instance, clock.completed);
        return !peer.channel.closed;
    }
};
} // namespace Dhaka::Wire
