#pragma once
#include "Home.h"
#include "Culture.h"
#include <unordered_set>

namespace Dhaka
{
struct SimulationClock
{
    int clock = 480, speed = 1;
    float fraction = 0;
    Weather weather{};
    bool culture = false;
    CityDay today() const { return culture ? CityDay::forDay(clock / 1440) : CityDay{}; }
    bool openNow() const { return today().open(clock % 1440); }
    string service() const { return today().service(clock % 1440); }
};

struct Feedback
{
    string news = "A new morning by the Buriganga";
    vector<Audio> cues{};
    void sound(string name, int channel = 0, bool loop = false);
};

struct Transport;
struct Player
{
    int dest = 0, tracked = -1, bus = -1;
    bool inside = false, planning = false, walking = false;
    V2 center{};
    float heading = 0, yaw = 0, zoom = .56f, homeZoom = 2.65f, homeYaw = -12;
    float armLength = 100, shoulderOffset = 0, shoulderTight = 0;
    float indoorArm = 100, indoorSide = 0;
    HomeWalk home;
    VisitRoom room;
    Clip gesture = Clip::Idle;
    float gestureUntil = 0, gestureYaw = 0;
    int riding = -1;
    int ride = 0, seat = 0; // shared street vehicle and one-based seat
    bool driving = false, previewing = false;
    V2 streetPosition{};
    // During a map or follow preview, center belongs to the camera.
    V2 location() const { return previewing ? streetPosition : center; }
    void beginPreview()
    {
        if (!previewing)
            streetPosition = center;
        previewing = true;
    }
    void endPreview()
    {
        if (previewing)
            center = streetPosition;
        previewing = false;
    }
    Route hire{};
    float travelled = 0, hireSpeed = 0;
    bool inVehicle() const { return driving || !hire.nodes.empty(); }
    V2 velocity{}, interactionPoint{};
    bool counterReach = false;
    Transfer transfer;
    int shoulder = 0;
    bool onFoot() const { return !ride && !inVehicle() && !transfer && !inside && !room && !planning && zoom < 2 && tracked < 0 && bus < 0; }
    void startTransfer(Transfer::Phase phase, V2 vehicle, V2 dir, int destination = -1);
    V2 footStep(V2 direction, const Request& input);
    void moveOutside(const Transport& transport, V2 direction, const Request& input, Member* member);
    void walkRoom(const Request& input);
};

// The first row of IDs in each district holds the named residents. Later
// rows reuse their routines with staggered clocks, without copying paths.
struct DistrictPopulation
{
    int first = 0, count = 0;
    vector<int> profiles{};
    // Consecutive timetable rows from a home district, sampled locally
    // near home or one of the two trip destinations.
    struct Group
    {
        int home, local, start, step;
    };
    vector<Group> groups{};
    int slots = 0, stride = 1;
    std::pair<int, int> personAt(int slot) const;
};
struct Footfall
{
    int start = 0, count = 0;
};

// One lunch supplier per district. The low spot is sampled on the
// carriageway, in the same units and weather as the traffic simulation.
struct SupplyRoute
{
    static constexpr int Noon = 720, Detour = 960;
    Prompt kitchen{}, tea{}, clubTea{};
    int meal = -1, drink = -1, street = -1;
    bool serves(const Prompt& p) const { return kitchen.id == p.id && kitchen.sign == p.sign; }
};

// Guide stops share storefront inventories with players and residents.
struct LocalStop
{
    int district;
    bool tea;
};

// Only the physical shop has fittings. Map queries still use the district
// and kind alone, and keep the original door as their navigation target.
struct Storefront : LocalStop
{
    V2 handoff{}, seller{}, buyer{};
    float width = 0, rail = 0;
    bool staffed = false;
    // Leave space above a tall customer on raised paving at low lintels.
    float lanternHeight() const { return std::clamp(rail - .46f, 0.f, .131f); }
};
inline float streetActorScale(int seed) { return .195f * (.931f + .009f * (weatherSeed(seed) % 16)); }

struct StreetProfile
{
    const char* style;
    int cloth, trim, lunch, afternoonTea, supper;
    int canopy;
    int stripes;
    // Cumulative percentages for rain tree, mango, mast (then krishnachura)
    // and feather palm, fan palm (then coconut).
    std::array<int, 5> planting;
    std::array<int, 6> pavement;
};
const StreetProfile& streetProfile(const Place& place);
constexpr int FirstCanopy = 945, ServingLantern = 953, ReverseLamp = 954, FoodBox = 955;

inline float handoffBeat(float seconds, int site) { return std::fmod(seconds + site % 11, 7.f); }

struct Neighbourhood
{
    std::array<int, 5> planting;
    std::array<int, 6> trades;
    int specialty, preferredTree, edge, kiosks;
    float spacing;
    DistrictKit kit;
    int coverage, finish;
    // Keep a dominant finish across the district, with a second dye on
    // one bay in four. Neither camera distance nor time changes the pick.
    int fitting(unsigned seed) const
    {
        return int(seed % 100) < coverage ? int(kit) + (finish ^ int((seed >> 12) % 4 == 0)) : 0;
    }
    int trade(unsigned seed) const { return seed % 4 ? trades[(seed / 4) % trades.size()] : specialty; }
};

struct LocalPick
{
    int item, count;
    bool busy;
};

struct SupplyDay
{
    int arrival = SupplyRoute::Noon, diverted = 0, lastBuyer = -1;
    bool late(int t) const { return t >= SupplyRoute::Noon && t < arrival; }
};

// Shared geography, route queries and assets. Block pointers refer to nodes in this city.
struct City
{
    City() = default;
    City(const City&) = delete;
    City& operator=(const City&) = delete;
    int home = 0, nextRoad = 1000;
    // Mesh IDs and draw stamps belong to the same shared tile cache.
    vector<Block*> cachedRoads{};
    uint64_t roadFrame = 0;
    vector<V2> nodes{};
    vector<int> edges{};
    vector<string> roads{};
    vector<vector<int>> graph{};
    vector<float> junctionWidth{};
    vector<Street> streets{};
    vector<Route> viaducts{};
    void fitSkyline();
    vector<vector<int>> arms{}; // street indices parallel to graph neighbours
    vector<Place> places{};
    vector<Item> catalog{};
    std::array<vector<Store>, 21> stores;
    Friend contacts[10];
    float dx = 0, dy = 0, sx = 1, sy = 1;
    int cols = 0, rows = 0;
    vector<int> density{};
    vector<Site> sites{};
    struct StreetBase { V2 offset, half; };
    std::array<StreetBase, 4> streetBases{}; // normalised trunk and lamp bases for models 17, 18 and 20
    vector<uint8_t> siteDetail{};
    std::unordered_set<int> transformers{}; // span sites with a rack on the positive end
    vector<int8_t> treeKind{}; // -1 keeps the planted base mesh
    vector<BuildingPlan> buildings{};
    std::unordered_map<int, int> shopHouses{}; // site to market ground floor
    std::unordered_map<int, int> apartmentGates{}; // site to oriented ground-floor mesh
    vector<SupplyRoute> suppliers{};
    vector<Prompt> guideTea{};
    std::unordered_map<int, vector<Storefront>> localStops{};
    const Prompt& guideDoor(LocalStop stop) const
    {
        return stop.tea ? guideTea[stop.district] : suppliers[stop.district].kitchen;
    }
    string areaName(V2 point) const;
    void mapSuppliers();
    vector<Neighbourhood> neighbourhoods{};
    void dressStreets(const std::map<string, int>& signs);
    vector<uint8_t> water{};
    std::map<std::pair<int, int>, Block> blocks{};
    std::map<int, Mesh> meshes{};
    std::map<int, Image> images{};
    std::array<V3, 256 * 16 * 4> bones{};
    vector<V2> signalAxis{};
    vector<int> districtByStreet{};
    int censusPopulation = 0, fringePopulation = 0;
    vector<DistrictPopulation> districts{};
    vector<Footfall> footfall{};

    void loadData(const string& path, vector<Citizen>& people);
    void distributePopulation(const vector<Citizen>& people);
    const Store& shopAt(int site, int sign) const { return stores[sites[site].model][sign]; }
    V2 shopDoor(int site, int sign) const;
    string keeper(int site, int sign) const;
    void buildUmbrellas();
    void prepareTraffic();
    Signal signalAt(int node, V2 approach, float time) const;
    int closest(V2 metres) const;
    int nearestDistrict(V2 origin) const;
    Gathering gathering(StreetEvent event, V2 origin) const;
    Gathering nearbyEvent(const SimulationClock& sim, V2 origin) const;
    struct Events
    {
        StreetEvent local{};
        Gathering festival{};
        Weather weather{};
    };
    Events events(const SimulationClock& sim) const;
    float crowdDelay(int street, const Events& events) const;
    Route path(int start, int goal, const Events& events, float& cost) const;
    Route path(int start, int goal) const
    {
        float cost;
        return path(start, goal, {}, cost);
    }
    void buildStreets();
    void roadMesh(Block& b);
    float streetHeight(V2 p, const Street** surface = nullptr) const;
    float waterDepth(V2 p, const Weather& weather) const;
    bool underAwning(V2 p) const;
    V2 followStreet(const Route& route, float distance, int sign, TravelWay way, V2& dir,
                    Crossing* crossing = nullptr) const;
    Vehicle parkedSedan(V2 entrance) const;
    V2 busPosition(const Bus& service, V2& dir) const;
};

struct Shops
{
    const City& city;
    // Only track sales, never allocate stock for every generated shop.
    std::map<std::array<int, 3>, int> sold{};
    vector<SupplyDay> supply{};
    // Only the durable server and its street views opt into hourly batches.
    int teaDistrict = -1;
    void enableRoadTea();
    const Prompt& counter() const { return city.guideTea.at(teaDistrict); }
    int teaItem() const { return city.suppliers.at(teaDistrict).drink; }
    std::array<int, 3> teaKey() const { return {counter().id, counter().sign, teaItem()}; }
    static constexpr int Cups = 5;
    int cups() const { return remainingStock(counter(), teaItem()); }
    bool atCounter(V2 p) const { return (counter().point - p).length() <= .60f; }
    void planSupply(const SimulationClock& sim);
    int remainingStock(const Prompt& target, int item) const;
    LocalPick localPick(LocalStop stop, const SimulationClock& sim) const;
    const Storefront* busyStop(int site, const SimulationClock& sim) const;
};

// Reservations are computed from the live queues, never stored a second time.
struct Budget
{
    const Member (&family)[2];
    int funds = 2500;
    int savings = 0;
    int overdue = 0;
    std::array<Statement, 7> statements{};
    void post(Account account, int amount);
    void settleBills();
    int available() const;
    void closeDay(int due);
    bool deposit(int amount);
    bool withdraw(int amount);
};

struct PlayerProfile
{
    string name = "Arif", country = "Canada", occupation = "Professional";
    int age = 30, district = -1, building = 0, apartment = 0;
    V2 entrance{};
    static constexpr const char* styles[] = {"Standard", "Furnished", "Premium"};
    bool active() const { return district >= 0; }
};

struct Delivery
{
    int site = -1, sign = -1, pay = 0;
    bool at(int id, int index) const { return site >= 0 && site == id && sign == index; }
};

struct TeaStall
{
    int site = -1, sign = -1, stock = 0, price = 20, sold = 0, receipts = 0, wages = 0;
    bool paid = false, kettle = false, staffed = false;
    bool at(int id, int index) const { return site >= 0 && site == id && sign == index; }
    bool ready() const { return paid && kettle && stock > 0; }
    int serviceInterval() const { return 10 * (price / 5 - 2); }
    bool renew(Budget& budget);
    bool supply(Budget& budget, int supplier);
};

struct Household
{
    PlayerProfile profile{};
    vector<SupplyDay>& supply;
    static constexpr int Tank = 120, ShowerLitres = 30;
    int water = Tank;
    int outageStart() const;
    bool blackout() const;
    bool pumpOn() const { return !blackout() || profile.building >= 1; }
    bool liftOn() const { return !blackout() || profile.building >= 2; }
    void utilityMinute();
    int rent = Economy::Housing, prepaid = 0;
    int rentOffer() const { return rent * 27 / 10; }
    int bills() const { return Economy::Pantry + (prepaid ? 0 : rent); }
    bool prepayRent();
    TeaStall stall{};
    Delivery parcel{};
    int deliveries = 0;
    std::array<SportRecord, 3> sports{};
    int courierLevel() const { return std::min(7, 1 + deliveries / 3); }
    bool solo() const { return profile.active(); }
    string playerName() const { return solo() ? profile.name : selected ? "Rafi" : "Maya"; }
    const City& city;
    const SimulationClock& sim;
    Feedback& notices;
    Member family[2]{};
    Budget budget{family};
    Household(const City& data, const SimulationClock& time, Feedback& output, Shops& shops)
        : supply(shops.supply), city(data), sim(time), notices(output) {}
    Household(const Household&) = delete;
    Household& operator=(const Household&) = delete;

    struct Upgrade
    {
        const char* name;
        int price, bit;
    };
    static constexpr Upgrade upgradesForSale[] = {
        {"Pressure cooker", 620, 1}, {"Woven bedside rug", 890, 2},
        {"Indoor palms", 480, 8}, {"Second monitor", 1800, 16}};
    int bond = 32, selected = 0, palette = 0, upgrades = 0, visits = 0;
    bool autonomy = true;
    static constexpr int Capacity = 6;
    vector<int> bag{}, pantry{};
    // Recipe indices are saved as Cook plan targets. Append new entries.
    struct Recipe
    {
        const char *name, *ingredients, *first, *second;
        int minutes;
    };
    static constexpr Recipe recipes[] = {
        {"Morog polao", "Rice + chicken", "rice", "broiler", 45},
        {"Payesh", "Rice + milk", "rice", "milk", 30},
        {"Milk toast", "Toast + milk", "toast", "milk", 10}};
    bool consumeRecipe(vector<int>& food, int recipe) const;
    bool canPrepare(int recipe) const;
    int availableIngredient(const string& id) const;
    int outfit[2] = {-1, -1};
    Look looks[2]{};
    void eat(int member, int product);
    int pending() const;
    bool waiting(int i) const;
    Plan make(Task kind, int target = -1) const;
    bool add(int i, Plan p);
    void cancel(int i, int j);
    void answer(bool chat);
    void finish(int i, Plan p);
    void advance(int onShift);
    void closeDay();
    bool buyUpgrade(int index);
};

struct CitySimulation;
struct PlayerState;
using Players = std::map<PlayerId, PlayerState*>;
struct WalkCache;
struct Population
{
    const City& city;
    const SimulationClock& sim;
    const Players& players;
    Shops& shops;
    bool reserved(int resident) const;
    void supplyMinute();
    bool buyAt(int id, const Prompt& shop, int item);
    int totals[8]{};
    std::array<int, 8> fullTotals{};
    vector<Citizen> people{};
    int scheduleMinute = -1;
    vector<int> travellers{};
    std::map<int, ResidentState> nearby{};
    vector<ResidentLife> initialLives() const;
    void finishResidentDay();
    void converse(int id, int other);
    void orderSnack(int id, int site);
    string occupation(int id) const;
    void planDay();
    void updatePeople();
    Activity localActivity(int district, int localId) const;
    void updateResidents(const Transport& transport);
    ResidentAction residentAction(int id, PlayerId viewer) const;
    ResidentAction walkingAction(int profile, int seed) const;
    bool residentUmbrella(int id) const;
    const Route& corridorRoute(int index) const;
    void travelPosition(Citizen& person, float elapsed, bool returning, Crossing* crossing = nullptr) const;
    void journeyPosition(Citizen& p) const;
    string tripStatus(int id) const;
};

// Each range has independent camera-cell invalidation (walkers and vehicles).
struct CorridorCache
{
    int x = 0, y = 0, span = -1;
    vector<int> routes{};
};

struct TyreSpray
{
    V2 wheel, outward, backward;
    float floor, strength, reach;
    int seed;
};

struct Transport
{
    const City& city;
    const SimulationClock& sim;
    Population& population;
    const Players& players;
    bool nearPlayer(V2 point, float radius) const;
    int passengers(int line) const;
    vector<int> junctionOwner{};
    vector<uint8_t> activeDrivers{};
    vector<Bus> buses{};
    vector<Vehicle> shuttles{}; // durable world's sedan and hired cycle
    void scheduleExpress(Bus& bus, double seconds);
    void publicService(V2 entrance);
    void removeLine(int line);
    vector<Vehicle> traffic{};
    float refreshIn = 0;
    void promoteTraffic(PlayerState& actor, bool entering);
    const vector<int>& localRoutes(V2 centre, CorridorCache& cache, int span) const;
    void syncTraffic();
    void advanceTraffic(float duration, bool local = true);
    void trafficStep(float dt, float time, bool local);
    void arrive(Bus& service);
    void stopAt(Bus& service, int stop);
    void commuteMinute(bool initialise = false);
    void syncRiders();
    void moveRickshaws(float seconds, bool local = false);
    std::map<int, Vehicle> hired{}; // near-camera drivers keyed by passenger ID
    vector<int> cycles{};
    V2 walk(V2 start, V2 delta, WalkCache* cache = nullptr) const;
    V2 avoidPuddle(V2 feet, V2 dir, WalkCache* cache = nullptr) const;
    bool findShelter(V2 feet, V2& shelter, const vector<V2>& reserved = {}, WalkCache* cache = nullptr) const;
    V2 nearestSidewalk(V2 p) const;
};

// The city owns schedules, stock and transport. Its ordered roster borrows
// stable player objects only for their lifetime. A city can run with none.
struct CitySimulation
{
    City city;
    SimulationClock sim;
    Shops shops{city};
    uint64_t completedDays = 0; // Includes prior midnights when resuming a dedicated world.
  private:
    Players players{};

  public:
    const Players& roster() const { return players; }
    Population population{city, sim, players, shops};
    Transport transport{city, sim, population, players};
    void start(const string& data);
    void startDay();
    void minute(bool moveBuses = true, PlayerId worker = 0, int onShift = -1);
    void advance(float minutes, const std::function<bool()>& interrupt = {});
    CitySimulation() = default;
    CitySimulation(const CitySimulation&) = delete;
    CitySimulation& operator=(const CitySimulation&) = delete;

  private:
    friend struct PlayerState;
    PlayerId nextId = 1;
};

// Each action is bound to this actor. Targets (a resident, bag slot,
// vehicle or street direction) are passed by the caller.
#ifdef DHAKALIFE_API
struct DHAKALIFE_API PlayerState
#else
struct PlayerState
#endif
{
    CitySimulation& world;
    const PlayerId actorId;
    const City& city;
    const SimulationClock& sim;
    Feedback notices;
    Player avatar;
    Household household;
    const bool offlineView;
    bool leasedHousing = false; // Durable characters use the online rent statement.
    explicit PlayerState(CitySimulation& world, bool offline = false);
    ~PlayerState();
    PlayerState(const PlayerState&) = delete;
    PlayerState& operator=(const PlayerState&) = delete;

    // Offline follow cameras can request another street. In a shared city
    // the player's physical location stays active during camera previews.
    V2 origin() const { return offlineView ? avatar.center : avatar.location(); }
    bool outdoors() const { return !avatar.inside && !avatar.room && (!offlineView || avatar.zoom < 10); }
    bool pedestrian() const { return avatar.onFoot() || (!offlineView && avatar.previewing); }
    Delivery expiredParcel{};
    bool gesturing = false;
    void minute(int onShift);
    void updateExposure(float minutes, bool riding = false);
    void move(V2 direction, const Request& input);
    bool wear(int slot);
    std::map<std::array<int, 3>, Customer> customers{};
    bool recordPurchase(int member, const Prompt& target, int item, int day);
    std::map<std::pair<int, int>, Memory> met{};
    Dinner dinner{}, receipt{};
    int dinnerTime(int id, V2 destination) const;
    int customer(int site, int sign) const;
    void socialMinute();
    int teaBuyer() const;
    int teaInterval() const;
    bool sellTea(int id, bool employee);
    void businessMinute();
    string greetResident(int id, bool message = false);
    string shareFood(int id, int slot);
    CorridorCache driverRoutes{};
    int line = 0, firstStop = -1;
    bool launch();
    void retire();
    Vehicle sedan{};
    void initTransport(V2 entrance);
    void drive(const Request& input);
    bool besideCar() const { return sedan.model && avatar.onFoot() && (avatar.center - sedan.pos).length() < .85f; }
    int ownedLines() const
    {
        const auto& buses = world.transport.buses;
        return int(std::count_if(buses.begin(), buses.end(), [this](const Bus& b) { return b.owner == actorId; }));
    }
    vector<TyreSpray> spray{};
    float updateSpray();
    V2 trafficOrigin{};
    Route preview{};
    int launchFee() const { return Economy::launchFee(preview.length()); }
};

} // namespace Dhaka
