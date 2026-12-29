#include "OnlineStore.h"
#include <cassert>
#include <cstdlib>
#include <iostream>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 3);
    const string phase = argv[2];
    CitySimulation city;
    ServerClock clock;
    OnlineStore store(city, clock, "events", argv[1]);
    const V2 tong = city.shops.counter().point;
    auto join = [&] {
        string token;
        std::cin >> token;
        auto id = store.login(token);
        assert(!id.empty());
        store.player(id).avatar.center = tong;
        return id;
    };
    auto a = join(), b = join();
    auto peer = to_string(store.player(b).actorId);
    auto play = [&](const string& id, const string& command, const string& expected) {
        string reply;
        for (const auto& line : store.services(id, "play " + command))
            reply += line + "\n";
        if (reply.find(expected) == string::npos)
        {
            std::cerr << command << " expected " << expected << ", got " << reply << std::endl;
            std::abort();
        }
        return reply;
    };
    auto invite = [&](const string& sport) {
        auto reply = play(a, sport + " " + peer, sport + " invited");
        return reply.substr(1, reply.find(' ') - 1);
    };
    auto start = [&](const string& sport) {
        auto key = invite(sport);
        play(b, "accept " + key, "live");
        return key;
    };
    auto turn = [&](const string& key, int round, int x, int y) {
        const string shot = "shot " + key + " " + to_string(round) + " ";
        play(a, shot + to_string(x), "Shot locked");
        play(a, shot + "3", "Shot locked");
        play(b, shot + to_string(y), key);
        play(b, shot + to_string(y), "Round closed");
    };
    if (phase == "rampura")
    {
        const auto point = city.city.suppliers.at(store.rampuraDistrict()).kitchen.point;
        store.services(a, "social add " + peer);
        store.services(b, "social add " + to_string(store.player(a).actorId));
        const auto friendLine = store.services(a, "social friends").front();
        assert(friendLine.starts_with("c") && friendLine.find("friend") != string::npos);
        const auto handle = friendLine.substr(0, friendLine.find(' '));
        store.player(a).avatar.center = point;
        auto invitation = play(a, "dinner " + handle + " rampura", "Rampura kitchen");
        const auto key = invitation.substr(1, invitation.find(' ') - 1);
        play(b, "accept " + key, "planned");
        play(b, "watch " + key, "Nadia arrived");
        store.player(a).avatar.center = tong;
        city.advance(1);
        clock.completed += ServerClock::TicksPerMinute;
        store.player(b).avatar.center = point;
        play(a, "watch " + key, "dinner planned");
        store.player(a).avatar.center = point;
        play(a, "watch " + key, "day dinner " + key);
        play(b, "watch " + key, "dinner met");
        store.player(a).avatar.center = store.player(b).avatar.center = tong;
        const auto late = start("carrom");
        for (int i = 0; i < 60; ++i)
        {
            city.advance(1);
            clock.completed += ServerClock::TicksPerMinute;
            store.advanceEvents();
        }
        play(b, "watch " + late, "carrom timeout");
        store.checkpoint();
        return 0;
    }
    if (phase != "matches")
    {
        string key;
        std::cin >> key;
        if (phase == "restart")
        {
            play(a, "watch " + key, "abandoned");
            play(b, "list", "cricket forfeit");
            play(b, "list", "cricket score");
            play(b, "list", "dinner planned");
            play(b, "list", "cup planned");
            play(b, "list", "festival planned");
        }
        else if (phase == "cup")
        {
            const auto e = city.sim.today().festival;
            assert(e.cricket && e.live(city.sim.clock % 1440));
            auto point = city.city.gathering(e, {}).centre;
            store.player(a).avatar.center = point + V2{400 * Units, 0};
            play(a, "watch " + key, "planned");
            store.player(a).avatar.center = store.player(b).avatar.center = point;
            store.advanceEvents();
            play(a, "watch " + key, "cup live");
            for (int n = 1; n <= 6; ++n)
                turn(key, n, 2, 2);
            play(a, "watch " + key, "Draw");
        }
        else
        {
            assert(phase == "dinner" || phase == "festival");
            if (phase == "festival")
            {
                const auto e = city.sim.today().festival;
                assert(!e.cricket && e.live(city.sim.clock % 1440));
                auto point = city.city.gathering(e, city.city.places[city.shops.teaDistrict].spawn).centre;
                store.player(a).avatar.center = store.player(b).avatar.center = point;
            }
            store.advanceEvents();
            play(a, "watch " + key, phase + " met");
        }
        store.advanceEvents();
        return 0;
    }

    play(a, "calendar", "Cricket tournament");
    play(a, "calendar", "Eid visits");
    play(a, "calendar", "19:00");
    play(a, "watch 9223372036854775808", "Check");
    play(a, "cricket " + to_string(store.player(a).actorId), "Cannot invite");
    const auto blocked = invite("carrom");
    store.services(a, "social block " + peer);
    play(b, "accept " + blocked, "No open invitation");
    play(a, "cricket " + peer, "Cannot invite");
    store.services(a, "social unblock " + peer);
    store.services(a, "work lease 500");
    store.services(a, "work hire");

    auto key = invite("cricket");
    play(b, "list", "#" + key + " cricket invited");
    play(a, "cricket " + peer, "Already invited");
    play(a, "accept " + key, "No open invitation");
    store.player(b).avatar.center = tong + V2{60 * Units, 0};
    play(b, "accept " + key, "Both players");
    store.player(b).avatar.center = tong;
    play(b, "accept " + key, "cricket live");
    play(b, "shot " + key + " 1 99", "Check");
    play(a, "shot " + key + " 1 3 trailing", "Check");
    auto other = invite("carrom");
    play(b, "accept " + other, "already has plans");
    play(a, "leave " + other, "withdrawn");
    turn(key, 1, 1, 2);
    auto c = join(); // Login only after the first ball.
    play(c, "list", "live cricket");
    play(c, "shot " + key + " 2 3", "Only participants");
    play(c, "leave " + key, "Only participants");
    play(c, "watch " + key, "Nadia 4 - 0 Karim");
    play(c, "watch " + key, "Round 2");
    store.player(c).avatar.center = store.travel(c).platform;
    assert(store.ride(c, Transit::Drive, Transit::Lake) == "Driver seat");
    assert(store.ride(c, Transit::Depart, Transit::Lake).starts_with("Driving"));
    const int minute = city.sim.clock;
    for (int n = 0; n < ServerClock::TicksPerMinute; ++n)
    {
        clock.update(ServerClock::Step, [&](float dt) { city.advance(dt); });
        store.advanceRides();
    }
    assert(city.sim.clock == minute + 1 && store.travel(c).moving);
    store.advanceBusiness();
    store.advanceEvents();
    play(c, "watch " + key, "Only participants");
    for (int n = 2; n <= 6; ++n)
        turn(key, n, 1, n % 2 ? 3 : 1);
    play(a, "watch " + key, "Nadia 12 - 0 Karim");
    play(b, "leave " + key, "Winner / Nadia");
    store.logout(c);
    assert(join() == c);
    play(c, "watch " + key, "Winner / Nadia");

    key = start("carrom");
    for (int n = 1; n <= 6; ++n)
        turn(key, n, 3, n % 2 ? 3 : 2);
    play(a, "watch " + key, "Nadia 0 - 3 Karim");
    key = start("badminton");
    for (int n = 1; n <= 3; ++n)
        turn(key, n, 1, n % 2 ? 3 : 1);
    play(a, "watch " + key, "Nadia 3 - 0 Karim");

    key = start("carrom");
    store.player(a).avatar.center = tong + V2{60 * Units, 0};
    store.advanceEvents();
    play(b, "watch " + key, "Winner / Karim");
    store.player(a).avatar.center = tong;

    key = start("cricket");
    turn(key, 1, 1, 2);
    store.logout(b);
    play(a, "watch " + key, "cricket forfeit");
    play(a, "watch " + key, "Winner / Nadia");
    assert(join() == b);
    peer = to_string(store.player(b).actorId);
    play(b, "shot " + key + " 2 3", "Round closed");
    for (string kind : {"dinner", "festival", "cup"})
    {
        key = invite(kind);
        play(b, "accept " + key, "planned");
        play(c, "watch " + key, "Only participants");
    }
    key = start("cricket");
    play(a, "shot " + key + " 1 1", "Shot locked");
    std::_Exit(0); // No logout hooks, one hidden choice, no final checkpoint.
}
