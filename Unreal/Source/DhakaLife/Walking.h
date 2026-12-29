#pragma once
#include "Housing.h"
#include "Market.h"
#include "Transit.h"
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
    int wave = 0, ride = 0, seat = 0;
    Clip clip() const { return walking ? Clip::Walk : wave ? Clip::Wave : Clip::Idle; }
};

// Only presentation data travels to the viewer. Routes, passenger lists,
// decisions and private histories stay on the server.
struct StreetPerson
{
    int id = 0, shop = -1;
    V2 pos{}, facing{}, bike{}, bikeDir{};
    JourneyStage leg = JourneyStage::None;
    Clip clip = Clip::Idle;
    Gesture gesture = Gesture::None;
    float progress = 0, distance = 0;
    bool umbrella = false;
};
struct StreetFrame
{
    vector<Vehicle> traffic{};
    vector<StreetPerson> people{};
    static StreetFrame around(const PlayerState& viewer);
};

// Bound both the backlog and the work per server tick. A lost packet can
// be recovered from the next batch. Silence brakes instead of coasting.
struct WalkSession
{
    PlayerState& player;
    int64_t acknowledged = 0;
    int wave = 0;
    std::deque<WalkInput> queue{};
    int64_t restUntil = 0;
    bool rest(int64_t tick);
    string greet(int id);
    bool submit(WalkInput input);
    void step(int64_t tick = 0);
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
    bool map = false, phone = false, wave = false, building = false;
    Housing::Report homes{};
    Transit::Report travel{};
    bool transportPanel = false;
    enum Page { Closed, ShopsPage, BankPage, TradePage, ReceiptsPage };
    Page page = Closed;
    int savings = 0, amount = 100, shop = 0, product = 0, partner = 0;
    int slot = -1, cash = 0;
    int64_t reviewed = 0;
    vector<int> bag{}, stock{};
    vector<string> receipts{};
    bool requestVoice = false, voiceOn = false, speaking = false;
    int speaker = 0;
    bool services = false;
    int scroll = 0;
    string draft{}, previous{};
    vector<string> replies{};
    void drawServices();
    Market::Trade trade{};
    void selectPartner(bool next = false);
    void drawMarket();
    void drawTransport();
    int unit = 0, selected = 1, invitee = 0, key = 0;
    bool gate = false;
    void selectGuest(bool nextPlayer = false, bool nextKey = false);
    void drawBuilding();
    int64_t lastStreet = -1, restUntil = 0;
    int funds = 0, teas = 0, cups = 0, energy = 0;
    string message{};
    float messageUntil = 0;
    bool resting() const { return restUntil > lastTick; }
    void notify(const string& text);
    int neighbour() const;
    void environment(int64_t tick, StreetFrame frame);

    void receive(int64_t tick, int64_t ack, const vector<Walker>& players, int room = 0);
    void update(const Request& input, const std::function<void(WalkInput)>& send);
    void draw(const Request& input);
};
} // namespace Dhaka
