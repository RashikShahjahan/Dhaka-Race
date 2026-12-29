#include "OnlineStore.h"
#include "RequestBudget.h"
#include "VoiceFrame.h"
#include "Walking.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 3);
    const string phase = argv[2];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "community", argv[1]);
    auto join = [&](bool denied = false) {
        string ticket;
        std::cin >> ticket;
        auto id = store.login(ticket);
        assert(id.empty() == denied);
        if (!denied)
            store.player(id).avatar.center = Housing::entrance();
        return id;
    };
    auto social = [&](const string& who, const string& text, const string& expected) {
        string response;
        for (auto& line : store.services(who, "social " + text))
            response += line + "\n";
        if (response.find(expected) == string::npos)
        {
            std::cerr << phase << "  " << text << " expected " << expected << ", got " << response << std::endl;
            std::abort();
        }
        return response;
    };
    if (phase == "initial")
    {
        for (int i = -32768; i <= 32767; ++i)
            assert(std::abs(i - Speech::decode(Speech::encode(int16_t(i)))) <= 650);
        RequestBudget voice(25);
        for (int i = 0; i < 25; ++i)
            assert(voice.take(5));
        assert(!voice.take(5) && !voice.take(5.01) && voice.take(5.05));

        const string a = join(), b = join(), watcher = join();
        auto number = [&](const string& id) { return to_string(store.player(id).actorId); };
        auto& host = store.player(a);
        auto& guest = store.player(b);
        social(a, "near", "Karim");
        social(a, "voice on", "voice on");
        assert(!store.voiceGain(a, b));
        social(b, "voice on", "voice on");
        social(watcher, "voice on", "voice on");
        assert(store.voiceGain(a, b) == 1 && !store.voiceGain(a, a));
        guest.avatar.center.X += 8 * Units;
        assert(std::abs(store.voiceGain(a, b) - .5f) < .001f);
        guest.avatar.center.X += 9 * Units;
        assert(!store.voiceGain(a, b));
        guest.avatar.center = Housing::entrance();
        store.homeAction(a, Housing::Claim, 1);
        assert(store.homeAction(b, Housing::Enter, 1) == "Entry denied");
        store.homeAction(a, Housing::Invite, 1, guest.actorId);
        store.homeAction(a, Housing::Enter, 1);
        assert(!store.voiceGain(a, watcher) && !store.voiceGain(a, b));
        store.homeAction(b, Housing::Enter, 1);
        assert(store.voiceGain(a, b) > 0 && !store.voiceGain(b, watcher));
        assert(social(watcher, "near", "social").find("Karim") == string::npos);
        social(watcher, "add " + number(b), "Use a number");
        store.homeAction(a, Housing::Leave, 1);
        store.homeAction(b, Housing::Leave, 1);
        social(a, "add " + number(b), "Added c1");
        social(a, "send c1 Hello", "Both players");
        social(b, "friends", "add to accept");
        social(b, "add c2", "Added c2");
        social(watcher, "send c1 Forged", "Use a number");
        social(a, "friends", "friend online");
        store.logout(b);
        assert(!store.voiceGain(a, b));
        social(a, "friends", "friend offline");
        social(a, "invite c1 Tea at five", "Queued 1");
        social(a, "send c1 Let's meet at the tong.", "Queued 2");
        assert(store.services(a, "play dinner c1").front().find("invited") != string::npos);
        social(a, "sent", "queued");
        social(a, "send c1 " + string(77, 'x'), "76");
        social(a, "inbox 9223372036854775808", "Use a number");
        social(a, "cases", "Unavailable");
        social(a, "suspend 1 test", "Unavailable");
        social(a, "send c1 hello\nreview 1", "Unavailable");
        // Typed services cannot set balances or replay a withdrawal.
        store.services(a, "cash 10000");
        store.services(a, "social funds 1000");
        assert(host.household.budget.funds == 2500);
        string request(32, '1');
        store.bank(a, true, 100, string(32, '2'));
        store.bank(a, false, 100, request);
        store.bank(a, false, 100, request);
        assert(host.household.budget.funds == 2500 && !host.household.budget.savings);
        WalkSession walk{host};
        assert(!walk.submit({1, 65535}));
    }
    else if (phase == "rejoin")
    {
        const auto b = join(), a = join(), reviewer = join();
        auto pending = store.services(b, "status");
        assert(std::any_of(pending.begin(), pending.end(), [](const string& line) {
            return line.find("Unread mail") != string::npos;
        }));
        assert(store.services(b, "play list").at(1).find("dinner invited") != string::npos);
        const auto delivery = social(b, "inbox", "Tea at five");
        assert(delivery.find("Let's meet at the tong.") != string::npos);
        assert(social(b, "inbox", "received") == delivery);
        social(a, "sent", "delivered");
        social(a, "accept 1", "unavailable");
        social(b, "accept 1", "accepted");
        social(b, "decline 1", "unavailable");
        social(a, "sent", "accepted");
        social(reviewer, "flag 2 guessed mail", "Use a number");
        social(b, "flag 2 unwanted", "Report 1");
        social(a, "invite c1 Surprise", "Queued 3");
        social(b, "mute c2", "Updated");
        assert(!store.canContact(a, b) && !store.canContact(b, a));
        social(a, "send c1 Hello", "unavailable");
        social(b, "unmute c2", "Updated");
        assert(store.canContact(a, b));
        assert(store.services(b, "play list").at(1).find("withdrawn") != string::npos);
        social(a, "invite c1 Second", "Queued 4");
        assert(store.trade(a, Market::Invite, 0, store.player(b).actorId) == "Trade opened");
        social(b, "block c2", "Updated");
        assert(!store.offer(a).peer && !store.offer(b).peer);
        social(b, "friends", "blocked");
        assert(social(b, "inbox", "received").find("Second") == string::npos);
        social(a, "sent", "cancelled");
        social(reviewer, "review 1", "Let's meet");
        social(reviewer, "silence 1 Spam", "denied");
        social(b, "appeal 1 invalid", "unavailable");
    }
    else if (phase == "block")
    {
        const auto a = join(), b = join(), mod = join();
        assert(!store.canContact(a, b) && !store.canContact(b, a));
        social(a, "voice on", "voice on");
        social(b, "voice on", "voice on");
        assert(!store.voiceGain(a, b));
        social(a, "invite c1 Try again", "unavailable");
        social(a, "add c1", "unavailable");
        social(b, "accept 4", "unavailable");
        int peer = store.player(b).actorId;
        assert(store.trade(a, Market::Invite, 0, peer) == "Invitation unavailable");
        assert(store.homeAction(a, Housing::Invite, 1, peer) == "Invitation unavailable");
        assert(store.services(a, "play cricket " + to_string(peer))[0] == "Cannot invite this player");
        social(b, "unblock c2", "Updated");
        social(a, "send c1 Hello", "Both players");
        assert(store.voiceGain(a, b) > 0);
        social(mod, "cases", "Case 1");
        social(mod, "silence 1 Spam", "Review");
        social(mod, "review 1", "unwanted");
        social(mod, "suspend 1 Spam", "denied");
        social(mod, "silence 1", "reason");
        social(mod, "silence 1 Spam", "Recorded");
        assert(!store.canContact(a, b) && !store.voiceGain(a, b));
        social(a, "status", "Spam");
        social(a, "appeal 1 Wrong player", "Appeal filed");
        social(mod, "remove 1 Immediate", "Review");
        social(mod, "review 1", "Wrong player");
        social(mod, "remove 1 Immediate", "Recorded");
        assert(store.removed(a));
        store.logout(a);
        assert(join() == a && !store.removed(a) && !store.canContact(a, b));
        social(a, "voice on", "muted");
    }
    else if (phase == "suspend" || phase == "rollback")
    {
        const auto a = join(), b = join(), admin = join();
        assert(!store.canContact(a, b));
        social(admin, "review 1", "Wrong player");
        if (phase == "rollback")
        {
            try
            {
                store.community(admin, "suspend 1 Fault");
                assert(false);
            }
            catch (const std::runtime_error&)
            {
                assert(!store.suspended(a));
            }
            return 0;
        }
        social(admin, "suspend 1 Reviewed", "Recorded");
        assert(store.suspended(a) && store.removed(a));
        store.logout(a);
        join(true);
        social(admin, "close 1 Done", "Recorded");
    }
    else
    {
        assert(phase == "reverse");
        join(true);
        const auto admin = join();
        social(admin, "cases", "appeal");
        social(admin, "review 1", "Please review");
        social(admin, "restore 1 Mistake", "Recorded");
        social(admin, "unsilence 1 Mistake", "Recorded");
        social(admin, "close 1 Resolved", "Recorded");
        const auto a = join(), b = join();
        assert(store.canContact(a, b));
        assert(!store.voiceGain(a, b));
        social(a, "status", "No active mute");
        social(a, "voice on", "voice on");
        social(b, "voice on", "voice on");
        assert(store.voiceGain(a, b) > 0);
        social(a, "voice off", "Voice off");
        assert(!store.voiceGain(a, b));
        social(a, "add c1", "Added");
        social(b, "add c2", "Added");
        for (int i = 0; i < 6; ++i)
            social(b, "send c2 Page " + to_string(i), "Queued");
        assert(social(a, "inbox", "Page 5").find("Page 0") == string::npos);
        social(b, "sent 6", "queued");
        social(a, "inbox 6", "Page 0");
        social(b, "sent 6", "delivered");
        social(a, "report c1 More details", "Report 2");
        social(admin, "review 2", "More details");
        social(admin, "restore 2 No sanction", "No change");
    }
    store.checkpoint();
    std::cout << "M10/M12 " << phase << " passed\n";
}
