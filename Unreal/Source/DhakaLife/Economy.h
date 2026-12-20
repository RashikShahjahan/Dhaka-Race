#pragma once
#include <algorithm>
#include <cmath>

// Offline Dhaka data and conversions. See Unreal/Economy.md for sources,
// observation dates and the distinction between prices and gameplay estimates.
namespace Dhaka::Economy
{
constexpr int WorkMinutes = 26 * 8 * 60;
constexpr int CommissionMinutes = 150, ShiftMinutes = 60;
constexpr int prorate(int monthly, int minutes)
{
    return (monthly * minutes + WorkMinutes / 2) / WorkMinutes;
}
constexpr int ShiftPay = prorate((10000 + 12000) / 2, ShiftMinutes);
constexpr int commission(int level)
{
    return prorate(25000 + (level - 1) * 5000 / 6, CommissionMinutes);
}

// Anker Dhaka City budget. Retain the apartment, scale food from four to two.
constexpr double DailyFactor = (48022.0 / 25990) * 12 / 365;
constexpr int Housing = int(11000 * DailyFactor + .5);
constexpr int Pantry = int(7916 * DailyFactor * 2 / 4 + .5);
constexpr int DailyBills = Housing + Pantry;
constexpr int DeliveryFee = 15;

// Solo gameplay prices, in taka. Housing includes utilities.
constexpr int rent(int apartment) { return Housing + 100 * apartment; }
constexpr int StallRent = 60, Kettle = 280, CommissionPerCup = 4;
constexpr int StockLimit = 60;
struct Supplier { const char* name; int cups, cost; };
constexpr Supplier Suppliers[] = {{"Grocer", 10, 100}, {"Wholesale", 30, 240}};

constexpr double BusPerKm = 2.70, BusMinimum = 10;
constexpr int DieselPerLitre = 135;
constexpr double KmPerLitre = 4, ServiceKmh = 15, HouseholdShare = .20;
constexpr int CrewDaily = 2 * 800;
constexpr double FuelPerKm = DieselPerLitre / KmPerLitre;
constexpr double CrewPerKm = CrewDaily / (8 * ServiceKmh);
inline int busFare(float metres)
{
    return int(std::round(std::max(BusMinimum, metres * BusPerKm / 1000)));
}
inline int launchFee(float metres)
{
    return CrewDaily + int(std::ceil(2 * metres * FuelPerKm / 1000));
}
constexpr int BusCapacity = 36;
inline int payoutMilliTaka(int receipts, double passengerMetres)
{
    // The operator covers empty seats. Each ticket bears its seat's share
    // of running costs for exactly the distance that passenger rode.
    double costs = (FuelPerKm + CrewPerKm) * passengerMetres / BusCapacity;
    return int(std::round(std::max(0., receipts * 1000. - costs) * HouseholdShare));
}
} // namespace Dhaka::Economy
