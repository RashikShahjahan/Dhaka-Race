#pragma once
#include "ServerClock.h"
#include "Housing.h"
#include "Transit.h"
#include "Market.h"
#include "Simulation.h"
#include <memory>
#include <set>

namespace Dhaka
{
// One database session per dedicated city. Only the authenticated controller
// holds its character ID. Network requests never supply an actor or set a price.
class OnlineStore
{
  public:
    struct Receipt
    {
        string id, item;
        int price, balance;
        int64_t tick;
    };

    OnlineStore(CitySimulation& city, ServerClock& clock, const string& world, const string& data);
    ~OnlineStore();
    string login(const string& ticket);
    PlayerState& player(const string& id) { return *players.at(id); }
    const PlayerState& player(const string& id) const { return *players.at(id); }
    void logout(const string& id);
    void checkpoint();
    Receipt buyTea(const string& id, const string& request);

    Receipt purchase(const string& id, int shop, int item, int quote, const string& request);
    string bank(const string& id, bool deposit, int amount, const string& request);
    string trade(const string& id, Market::Action action, int64_t revision, int target = 0,
                 Market::Offer offer = {});
    Market::Trade offer(const string& id) const;
    void expireTrades();
    bool newReceipts(const string& id) const { return pending.contains(id); }
    vector<string> history(const string& id);

    Transit::Report travel(const string& id) const;
    string ride(const string& id, Transit::Action action, int destination, int quote = 0, const string& request = {});
    void advanceRides();

    Housing::Report homes(const string& id) const;
    string homeAction(const string& id, Housing::Action action, int unit, int target = 0);
    int room(const string& id) const;
    int decor(int unit) const;

  private:
    struct Shuttle
    {
        int bay = 1;
        int64_t departure = -1;
        bool arrived = false;
        std::array<Vehicle, 2> parking{};
    };
    Shuttle car{}, cycle{};
    string owner{};
    int line = -1;
    std::array<V2, 2> platforms{};
    void loadFleet();
    void disembark(Player& avatar, int stop);
    void park(int vehicle, int stop);
    void release(const string& id);
    struct Lease
    {
        string owner{};
        int start = 0, daily = 0, paidThrough = 0, palette = 0;
        bool rug = false;
        std::map<string, Housing::Key> guests{};
        vector<int> pantry{};
        Housing::Access access(const string& id) const;
    };
    std::array<Lease, Housing::Flats> flats{};
    std::map<string, int> indoors{};
    void loadHomes();
    void moveHome(const string& id, int unit);
    struct Database;
    std::unique_ptr<Database> db;
    CitySimulation& city;
    ServerClock& clock;
    string world;
    std::map<string, std::unique_ptr<PlayerState>> players;
    void save(const string& id, const PlayerState& actor);
    void saveClock();
    void saveBatch(int sold);
    int batch(int shop, int item) const;
    void saveStock(int shop, int item, int sold);
    void syncStock(bool restore);
    void changeWallet(const string& id, int delta, int savingsDelta = 0);
    string record(const string& id, const string& request, const string& kind, int delta,
                  int item = -1, int batch = -1, const string& peer = {}, int given = -1);
    void replaceBag(const string& id, const vector<int>& next);
    struct Deal
    {
        string peer;
        int64_t revision, expires;
        Market::Offer terms{};
    };
    std::map<string, Deal> deals;
    std::set<string> pending;
    int64_t revision = 0;
    bool closeEnough(const string& id, const string& peer) const;
    void cancel(const string& id);
};
} // namespace Dhaka
