#pragma once
#include "ServerClock.h"
#include "Housing.h"
#include "Simulation.h"
#include <memory>

namespace Dhaka
{
// One database session per dedicated city. Only the authenticated controller
// holds its character ID. Network requests never supply an actor or a price.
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

    Housing::Report homes(const string& id) const;
    string homeAction(const string& id, Housing::Action action, int unit, int target = 0);
    int room(const string& id) const;
    int decor(int unit) const;

  private:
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
};
} // namespace Dhaka
