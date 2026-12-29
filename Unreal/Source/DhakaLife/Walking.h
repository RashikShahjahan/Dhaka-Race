#pragma once
#include "ServerClock.h"
#include "Simulation.h"
#include <deque>

namespace Dhaka
{
// Input is an absolute travel direction (tenths of a degree, zero for
// standing), two pace bits and a wave. No position, camera or elapsed time.
struct WalkInput
{
    int64_t sequence = 0;
    uint16_t buttons = 0;
    static constexpr int Jog = 4096, Sprint = 8192, Wave = 16384;
    static WalkInput make(int64_t number, V2 direction, bool jog, bool sprint, bool wave);
    bool valid() const;
    void apply(Player& avatar, const Transport& transport, int& wave, Member* member = nullptr) const;
};

struct Walker
{
    int id = 0;
    string name{};
    Look look{};
    V2 position{}, velocity{};
    float heading = 0;
    bool walking = false;
    int wave = 0;
    Clip clip() const { return walking ? Clip::Walk : wave ? Clip::Wave : Clip::Idle; }
};

// Bound both the backlog and the work per server tick. A lost packet can
// be recovered from the next batch. Silence brakes instead of coasting.
struct WalkSession
{
    PlayerState& player;
    int64_t acknowledged = 0;
    int wave = 0;
    std::deque<WalkInput> queue{};
    bool submit(WalkInput input);
    void step();
    Walker snapshot() const;
    bool dress(Look look);
};

struct Game;
struct StreetClient
{
    Game& game;
    Player prediction{};
    int predictedWave = 0;
    int64_t lastTick = -1, sequence = 0, acknowledged = 0;
    double pending = 0;
    std::deque<WalkInput> history{};
    struct Remote
    {
        Walker target;
        V2 displayed;
        float remaining = 0;
    };
    std::map<int, Remote> nearby{};
    bool map = false, wave = false;

    void receive(int64_t tick, int64_t ack, const vector<Walker>& players);
    void update(const Request& input, const std::function<void(WalkInput)>& send);
    void draw(const Request& input);
};
} // namespace Dhaka
