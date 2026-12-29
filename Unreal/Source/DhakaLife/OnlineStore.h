#pragma once
#include "ServerClock.h"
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

  private:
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
