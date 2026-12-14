#pragma once
#include "Economy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace Dhaka
{
using std::string;
using std::to_string;
using std::vector;
constexpr float Units = .08f, Rad = .01745329252f;
constexpr float TerrainHeight = -.006f, PavingHeight = .012f;
inline constexpr std::array<int, 6> RenderScales{0, 50, 60, 75, 85, 100};
inline int renderPercent(int choice, float width, float height)
{
    if (choice)
        return choice;
    // Auto targets about 3.3 million scene pixels. The HUD always uses the full viewport.
    const float ratio = (2304.f * 1440.f) / std::max(1.f, width * height);
    return std::clamp(int(std::round(100.f * std::sqrt(ratio))), 50, 100);
}
struct Request
{
    int Width = 0, Height = 0, Kind = 0, Key = 0, Button = 0, Clicks = 0;
    float Dt = 0, X = 0, Y = 0, Dx = 0, Dy = 0, Horizontal = 0, Vertical = 0, Turn = 0;
    bool Jog = false, Sprint = false;
};
struct V2
{
    float X, Y;
    V2 operator+(V2 b) const { return {X + b.X, Y + b.Y}; }
    V2 operator-(V2 b) const { return {X - b.X, Y - b.Y}; }
    V2 operator*(float k) const { return {X * k, Y * k}; }
    float dot(V2 p) const { return X * p.X + Y * p.Y; }
    float length() const { return std::sqrt(dot(*this)); }
    V2 unit() const { return *this * (1 / std::max(.000001f, length())); }
    V2 side() const { return {-Y, X}; }
    float yaw() const { return std::atan2(X, -Y) / Rad; }
};
struct V3
{
    float X, Y, Z;
    V3 operator+(V3 b) const { return {X + b.X, Y + b.Y, Z + b.Z}; }
    V3 operator-(V3 b) const { return {X - b.X, Y - b.Y, Z - b.Z}; }
    V3 operator*(float k) const { return {X * k, Y * k, Z * k}; }
    float dot(V3 b) const { return X * b.X + Y * b.Y + Z * b.Z; }
    V2 flat() const { return {X, -Z}; }
};
inline V3 at(V2 p, float h = 0)
{
    return {p.X, h, -p.Y};
}
inline V2 forward(float a)
{
    return {std::sin(a * Rad), -std::cos(a * Rad)};
}
inline V2 ferryPosition(int i, float time)
{
    float t = std::fmod(time * .039f * (i % 2 ? -1 : 1) + i / 18.f + 60, 1.f);
    return V2{260 + 1100 * t, 10095 + 720 * t + 33 + i % 3 * 48} * Units;
}
enum class Season { PreMonsoon, Monsoon, PostMonsoon, Winter };
struct Weather
{
    Season season = Season::PreMonsoon;
    float rain = 0, wetness = 0, puddles = 0, cloud = 0, humidity = 0, haze = 0, fog = 0, storm = 0;
    float sunrise = 360, sunset = 1080, sunHeight = .9f, flash = 0;
    V2 wind{};
    int strike = -1;
    double thunderAt = -1;
    float trafficFactor() const;
    const char* conditions() const;
};
Weather weatherAt(double minutes);
uint32_t weatherSeed(int id);
struct Tint
{
    uint8_t R, G, B, A;
};
inline Tint rgb(int c, int a = 255)
{
    return {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c), uint8_t(a)};
}
struct Box
{
    float X, Y, W, H;
    bool contains(V2 p) const { return p.X >= X && p.X <= X + W && p.Y >= Y && p.Y <= Y + H; }
};
struct Camera
{
    V3 Position, Forward, Up;
    float Fov, Width;
    int Ortho;
    float Minute;
};
// The first eight clips correspond to the rows in Studio.gz.
enum class Clip { Idle, Walk, Sleep, Sit, Desk, Reach, Read, Talk, StandTalk, Pedal, Wave, CheckRoad, Browse, Order, Count };
enum class Role { Player, Family, Outing, Resident, Shop, Walker, Rider, Clerk, Customer, Preview };
using ActorKey = std::pair<Role, int>;
struct Draw
{
    int Id, Texture, Ground;
    V3 Origin, X, Y, Z;
    Tint Cloth{}, Trim{};
    ActorKey actorKey{};
    bool character = false;
};
struct Overlay
{
    Box Area;
    Tint Color;
    float Angle = 0, Radius = 0, Size = 0;
    int Centered = 0, Texture = 0;
    Box UV{0, 0, 1, 1};
    string caption{};
};
struct Audio
{
    int Channel;
    float Volume;
    bool Loop;
    string name;
};
struct Fixture
{
    enum Kind { Interior, Street, Shop };
    V3 position;
    float range;
    Kind kind = Interior;
};
struct Mesh
{
    vector<V3> verts, normals;
    vector<Tint> colors;
    vector<V2> uv, dye, roadSize;
    vector<int> tris;
    vector<std::array<uint16_t, 4>> weights;
    V3 size{}, pivot{};
};
struct Image
{
    int side = 0;
    vector<uint8_t> bytes;
};
struct Route
{
    string name, category;
    vector<int> nodes;
    vector<float> cumulative;
    float length() const { return cumulative.back(); }
    void measure(const vector<V2>& graph);
};
struct Place
{
    string name, kind, style, pastime;
    V2 point, spawn;
    int contact;
    float yaw, traffic[96];
    float congestion(int clock) const { return traffic[(clock / 1440 % 7 >= 5 ? 48 : 0) + clock % 1440 / 30]; }
};
struct Item
{
    string name, category, id;
    int price;
    bool edible() const
    {
        return category == "drink" || category == "meal" || category == "food" || category == "snack";
    }
};
struct Store
{
    string name, kind;
    float offset;
    vector<int> stock;
};
enum class Target { None, Store, Table, Exit, Resident, Walker, Rickshaw, Bus };
struct Prompt
{
    Target kind = Target::None;
    int id = -1, sign = -1;
    V2 point{};
    float score = 1e6f;
    string title;
};
enum class Verb { Eat, Pack, Use, Wear, Gift, Greet, Directions, Schedule, Ride, Board, Deposit, Withdraw,
                  Shift, Haircut, Rest, Profile, Share, AcceptTea };
struct Choice
{
    Verb verb;
    string label;
    int index = -1, price = 0, minutes = 0;
};
struct VisitRoom
{
    int site = -1, sign = -1;
    V2 pos{0, 2.35f};
    float zoom = 3.1f, angle = 0;
    int table = 0; // -1 or +1 while seated, 0 while standing
    explicit operator bool() const { return site >= 0; }
};
struct StreetMenu
{
    Prompt target;
    string detail, feedback;
    vector<Choice> actions;
};
struct Friend
{
    string name, line, activity;
    int voice;
};
struct Site
{
    V2 point;
    float yaw, w, h, d;
    int model;
    int shopSeed() const { return std::abs(int(std::round(point.X * 113 - point.Y * 153))); }
    V2 shopSpot() const
    {
        V2 f = forward(yaw);
        return point + f.side() * (w * (shopSeed() % 2 ? -.28f : .25f)) - f * (d * .5f + .195f);
    }
};
// The baker reserves 701..720 and 801..820 for compact street meshes.
inline int streetModel(int id)
{
    return (id >= 701 && id <= 720) || (id >= 801 && id <= 820) ? id % 100 : id;
}
inline uint8_t detailLevel(float pixels, uint8_t previous)
{
    // Different entry and exit thresholds avoid repeated switches while walking.
    if (pixels < (previous == 2 ? 155.f : 135.f))
        return 2;
    return pixels < (previous >= 1 ? 320.f : 280.f) ? 1 : 0;
}
inline float roadWidth(int flags)
{
    int level = flags & 7;
    return level >= 4 ? .95f : level >= 3 ? .73f : level == 2 ? .49f : .36f;
}
// End widths are left/right in stored edge order, in world units.
struct Street
{
    V2 start, end, along, widths[2];
    float length, width, slope[2], setback[2];
    bool divided;
    V2 corner(int endIndex, int side, bool paving) const;
};
enum class TravelWay { Lane, Sidewalk };
struct SignalPost
{
    int node;
    V2 point, approach;
};
struct Block
{
    vector<SignalPost> signals;
    vector<int> sites, edges, corridors, ownedEdges;
    vector<Block*> roadOwners;
    int road = 0;
    uint64_t lastDraw = 0;
};
enum Activity
{
    Home,
    Sleeping,
    School,
    Working,
    Shopping,
    Visiting,
    Travel,
    Eating
};
struct Visit
{
    const Route* route = nullptr;
    Activity purpose = Home;
    int start = 0, travel = 0, stay = 0;
    bool weatherDelay = false;
    int end() const { return start + 2 * travel + stay; }
    bool contains(int t) const { return route && t >= start && t < end(); }
};
enum class Temperament { Outgoing, Reserved, Generous };
enum class Ambition { Savings, Study, Visits, Errands };
struct ResidentLife
{
    // Identity and initial ties come from the stable population records.
    Temperament personality = Temperament::Outgoing;
    Ambition goal = Ambition::Errands;
    int favourite = -1, income = 0, relative = -1, friendId = -1;
    int wallet = 0, happiness = 60, stress = 25, reputation = 40, progress = 0;
    int chatDay = -1, chatPartner = -1, orderDay = -1;
    static constexpr int Capacity = 3;
    vector<int> inventory;
    int target() const { return goal == Ambition::Savings ? 2000 : 7; }
    bool tense() const { return stress >= 65 || happiness < 35; }
    void feel(int joy, int pressure, int esteem = 0);
};
struct Memory
{
    int wave = -1, first = -1, last = -1, days = 0, affinity = 0, giftDay = -1, gift = -1;
    const char* relationship() const;
};
struct Customer
{
    int first = -1, last = -1, days = 0, product = -1, regularFrom = -1, teaDay = -1;
    bool regular(int day) const { return regularFrom >= 0 && day >= regularFrom; }
    bool invited(int clock) const
    {
        int day = clock / 1440;
        return regular(day) && day % 7 == 5 && teaDay != day && clock % 1440 <= 1295;
    }
};
struct Citizen
{
    ResidentLife life;
    string name;
    int family, age, role, leisure, district, companion, design;
    Tint cloth, trim;
    V2 seat[3];
    Route primary, local;
    Visit first, second, previous, current;
    int bed = 0, wake = 0, dinner = 0;
    bool nights = false;
    bool cancelledByWeather = false;
    Activity activity = Home;
    V2 pos{}, dir{};
    int station() const { return !current.route ? 0 : current.route == &primary ? 1 : 2; }
};
struct Crossing
{
    int street = -1;
    V2 centre{};
    float fromKerb = 0; // distance along the route in map metres
};
enum class Signal { Uncontrolled, Red, Amber, Green };
enum class Brake { None, Queue, Junction, Signal, Pedestrian, Stop, Weather };
struct Driver
{
    float velocity = 0, waiting = 0, dwell = 0, shift = 0;
    int junction = -1;
    std::pair<int, int> movement{}; // incoming and outgoing neighbours
    Brake brake = Brake::None;
};
struct Vehicle
{
    int route = 0, model = 0, sign = 1;
    float distance = 0;
    V2 pos{}, dir{};
    Driver driver{};
    float scale() const { return model == 21 ? .722f : .87f; }
};
enum class Behaviour { Walk, Check, Yield, Cross, Greet, Converse, Browse, Order, SeekShelter, Shelter, LeaveShelter };
struct ResidentState
{
    int departure = -1, partner = -1, shop = -1;
    Behaviour task = Behaviour::Walk;
    float elapsed = 0, progress = 0, until = 0, cooldown = 0, nextShopCheck = 0;
    V2 facing{};
    V2 shelter{}, pavement{};
    float shelterStart = 0, shelterTravel = 0;
    Crossing crossing{};
};
struct ResidentAction
{
    Clip clip;
    const char* label;
};
struct Bus
{
    Route route;
    float distance = 0;
    int sign = 1, riders = 0, earnings = 0, trips = 0;
    Driver driver{};
    int milliTaka = 0;
};
// Signed cash flows. Bank transfers and reservations leave household wealth unchanged.
enum class Account { Work, Bus, Food, Shopping, Travel, Home, Routes, Bills, Count };
struct Statement
{
    std::array<int, size_t(Account::Count)> amounts{};
    int net() const
    {
        int total = 0;
        for (int amount : amounts)
            total += amount;
        return total;
    }
};
enum Task
{
    Cook,
    Nap,
    Sleep,
    Shower,
    Read,
    Music,
    Work,
    Learn,
    Chat,
    Meal,
    Call,
    Trip,
    Garden,
    Tea
};
struct Plan
{
    Task kind;
    int duration, cost = 0, target = -1, elapsed = 0;
    bool automatic = false, met = false, pending = false;
    bool shared() const { return kind == Chat || kind == Meal; }
    int station() const
    {
        constexpr int s[] = {0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 8, 6, 7, 0};
        return s[kind];
    }
};
struct Member
{
    float food = 62, energy = 81, clean = 68, social = 53, joy = 74;
    int craft = 0, cooking = 0, friends[10]{};
    vector<Plan> queue;
    Plan* current() { return queue.empty() ? nullptr : &queue.front(); }
    int level() const { return std::min(7, 1 + craft / 3); }
    int pay() const { return Economy::commission(level()); }
    void clamp();
};
enum class Panel
{
    None,
    Phone,
    Messages,
    Careers,
    Marketplace,
    Businesses,
    Photo,
    Search,
    Residents,
    Profile,
    Acquaintances,
    Day,
    Lines,
    Activities,
    Plans,
    Delivery,
    Decor,
    Contacts,
    Settings,
    Encounter,
    Interact,
    Bag,
    Wardrobe,
    Budget
};
struct Hit
{
    Box box;
    std::function<void()> click;
};
struct Motion
{
    V3 pos;
    int goal = -1;
    float angle = 0;
    vector<V3> path{};
};
enum class Carry { None, Phone, Umbrella };
struct Look
{
    int design = 0, dye = 0, hair = 0;
};
struct Transfer
{
    enum Phase { None, EnterBus, ExitBus, EnterRickshaw, ExitRickshaw } phase = None;
    V2 vehicle{}, dir{}, pavement{};
    float side = 1, elapsed = 0;
    int destination = -1;
    explicit operator bool() const { return phase != None; }
};
struct Animation
{
    float activityTime = 0;
    Clip clip = Clip::Count;
    V3 target{}, origin{}, start{};
    float yaw = 0, phase = 0, elapsed = 0, duration = 0, recline = 0, startRecline = 0;
    float jog = 0, sprint = 0, pivot = 0, turnPhase = 0, step = 0, reach = 0;
    float blink = 0, smile = 0, speech = 0;
    V3 hand{};
    Carry carry = Carry::None;
    bool bag = false;
    int hair = 0;
    bool visible = false;
};
struct Game
{
    vector<V2> nodes;
    vector<int> edges;
    vector<string> roads;
    vector<vector<int>> graph;
    vector<float> junctionWidth;
    vector<Street> streets;
    vector<vector<int>> arms; // street indices parallel to graph neighbours
    vector<Place> places;
    vector<Item> catalog;
    std::array<vector<Store>, 21> stores;
    VisitRoom room;
    // Only track sales, never allocate stock for every generated shop.
    std::map<std::array<int, 3>, int> sold;
    int remainingStock(const Prompt& target, int item) const;
    bool openNow() const { return clock % 1440 >= 375 && clock % 1440 <= 1310; }
    const Store& shopAt(int site, int sign) const { return stores[sites[site].model][sign]; }
    const Store& venue() const { return shopAt(room.site, room.sign); }
    void enterBuilding();
    void exitBuilding();
    void walkRoom(const Request& input);
    void drawRoom();
    Prompt prompt;
    StreetMenu menu;
    static constexpr int Capacity = 6;
    vector<int> bag;
    int savings = 0;
    int overdue = 0;
    std::array<Statement, 7> statements{};
    void post(Account account, int amount);
    void settleBills();
    int launchFee() const { return Economy::launchFee(preview.length()); }
    // Housemate + resident, or housemate + building + sign.
    std::map<std::pair<int, int>, Memory> met;
    std::map<std::array<int, 3>, Customer> customers;
    vector<ResidentLife> initialLives() const;
    void finishResidentDay();
    void converse(int id, int other);
    void orderSnack(int id, int site);
    string occupation(int id) const;
    string keeper(int site, int sign) const;
    string greetResident(int id, bool message = false);
    string shareFood(int id, int slot);
    int outfit[2] = {-1, -1};
    Clip gesture = Clip::Idle;
    float gestureUntil = 0, gestureYaw = 0;
    int riding = -1;
    Look looks[2]{};
    V2 velocity{}, interactionPoint{};
    bool counterReach = false;
    Transfer transfer;
    void startTransfer(Transfer::Phase phase, V2 vehicle, V2 dir, int destination = -1);
    void drawTransfer();
    void advanceTransfer(float dt);
    int shoulder = 0;
    float armLength = 100, shoulderOffset = 0, frameDt = 0, faceTime = 0;
    void followCamera();
    V2 footStep(V2 direction, const Request& input);
    bool phoneVisible() const;

    void offer(Target kind, int id, V2 point, int sign = -1);
    void offerSite(int index);
    void interact();
    void openBag();
    void choose(int action);
    void leaveBus();
    void refreshBag();
    void eat(int member, int product);
    bool onFoot() const { return !transfer && !inside && !room && !planning && zoom < 2 && tracked < 0 && bus < 0; }
    Friend contacts[10];
    float dx, dy, sx, sy;
    int cols, rows;
    vector<int> density;
    vector<Citizen> people;
    int scheduleMinute = -1;
    vector<int> travellers;
    // Each range has independent camera-cell invalidation (walkers and vehicles).
    struct CorridorCache
    {
        int x = 0, y = 0, span = -1;
        vector<int> routes;
    };
    CorridorCache walkerRoutes, driverRoutes;
    vector<uint8_t> activeDrivers;
    const vector<int>& localRoutes(CorridorCache& cache, int span) const;
    std::map<int, ResidentState> nearby;
    vector<Site> sites;
    vector<uint8_t> siteDetail;
    vector<uint8_t> water;
    std::map<std::pair<int, int>, Block> blocks;
    std::map<int, Mesh> meshes;
    std::map<int, Image> images;
    std::array<V3, 256 * 16 * 4> bones{};
    std::map<ActorKey, Animation> animations;
    float animationDt = 0;
    vector<Draw> draws;
    vector<Overlay> labels;
    vector<Audio> cues;
    vector<Fixture> lights;
    vector<int> release;
    vector<Block*> cachedRoads;
    uint64_t roadFrame = 0;
    vector<Hit> hits;
    Camera camera{};
    Weather weather{};
    Member family[2];
    Motion movement[2] = {{{-.78f, 0, -1.79f}}, {{1.01f, 0, -1.34f}}};
    vector<Bus> buses;
    vector<Vehicle> traffic;
    vector<V2> signalAxis;
    vector<int> districtByStreet, junctionOwner;
    V2 trafficOrigin{};
    float refreshIn = 0;
    Route preview;
    string saveFile, news = "A new morning by the Buriganga", query;
    int clock = 480, funds = 2500, bond = 32, selected = 0, palette = 0, upgrades = 0, visits = 0;
    int home = 0, dest = 0, tracked = -1, bus = -1, focus = 0, line = 0, firstStop = -1, page = 0, speed = 1;
    int totals[8]{}, nextRoad = 1000;
    int renderScale = 0;
    bool performanceMode = false;
    bool ambience = true;
    bool autonomy = true, inside = false, planning = false, quit = false, drag = false, music = true,
         walking = false;
    Panel panel = Panel::None;
    vector<Panel> phoneTrail;
    string waypointName, lastNotice;
    V2 waypoint{};
    float noticeTime = 0;
    bool photoRequested = false;
    // Nearest frontage of each business type, refreshed on opening the directory.
    vector<Prompt> directory;
    V2 center{}, press{}, screen{}, right{};
    float heading = 0, yaw = 0, zoom = .56f, homeZoom = 2.65f, homeYaw = -12, seconds = 0, fraction = 0,
          autosave = 0, ui = 1;
    void start(const string& data, const string& save = "", bool apartment = false);
#ifdef DHAKALIFE_API
    DHAKALIFE_API
#endif
    void loadData(const string& data);
    void planDay();
    void updatePeople();
    void updateResidents();
    ResidentAction residentAction(int id) const;
    bool residentUmbrella(int id) const;
    void buildUmbrellas();
    const Route& corridorRoute(int index) const;
    void prepareTraffic();
    void syncTraffic();
    void advanceTraffic(float duration, bool local = true);
    void trafficStep(float dt, float time, bool local);
    Signal signalAt(int node, V2 approach, float time) const;
    void drawSignals();
    void arrive(Bus& service);
    void travelPosition(Citizen& person, float elapsed, bool returning, Crossing* crossing = nullptr) const;
    int closest(V2 metres) const;
    Route path(int start, int goal) const;
    int demand(int node) const;
    int available() const;
    int pending();
    bool waiting(int i);
    Plan make(Task kind, int target = -1) const;
    bool add(int i, Plan p);
    void cancel(int i, int j);
    void answer(bool chat);
    void finish(int i, Plan p);
    void minute(bool moveBuses = true, int onShift = -1);
    bool launch();
    bool save() const;
    bool restore();
    void event(const Request& input);
    void tick(const Request& input);
    V2 walk(V2 start, V2 delta) const;
    void navigate(const Request& input);
    void drawWorld();
    void street();
    void apartment();
    void moveFamily(float dt);
    void buildStreets();
    void roadMesh(Block& b);
    float streetHeight(V2 p) const;
    V2 nearestSidewalk(V2 p) const;
    V2 followStreet(const Route& route, float distance, int sign, TravelWay way, V2& dir,
                    Crossing* crossing = nullptr) const;
    V2 busPosition(const Bus& service, V2& dir) const;
    void view(V3 target, float angle, float pitch, float size, bool ortho);
    V2 project(V3 p) const;
    V2 ground(V2 p) const;
    bool waterInView() const;
    Draw& draw(int id, V3 p, float angle = 0, V3 scale = {1, 1, 1});
    Draw& actor(ActorKey key, int model, V3 p, float angle, float scale, Clip clip, int who = -1);
    void hud();
    void drawPhone();
    void minimap();
    void exploration();
    void listBusinesses();
    void listAcquaintances();
    void listFares();
    void listBanking();
    void cityView();
    void resetView();
    void open(Panel next);
    void explore(int place);
    void mapClick(V2 p, bool twice);
    void sound(string name, int channel = 0, bool loop = false);
    void toggleHome();
    Game() = default;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};
} // namespace Dhaka
