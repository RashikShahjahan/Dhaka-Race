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
constexpr float TerrainHeight = -.006f, PavingHeight = .052f;
inline bool isAsphalt(float height) { return height > TerrainHeight && height < PavingHeight; }
inline constexpr std::array<int, 6> RenderScales{0, 50, 60, 75, 85, 100};
inline int renderPercent(int choice, float width, float height)
{
    if (choice)
        return choice;
    // Auto targets about 3.3 million scene pixels. The HUD always uses the full viewport.
    const float ratio = (2304.f * 1440.f) / std::max(1.f, width * height);
    return std::clamp(int(std::round(100.f * std::sqrt(ratio))), 50, 100);
}
using PlayerId = uint64_t; // Session-local. Zero means no player.
struct Request
{
    int Width = 0, Height = 0, Kind = 0, Key = 0, Button = 0;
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
    int rainPremium() const { return rain >= .75f ? 40 : rain >= .4f ? 25 : rain >= .12f ? 10 : 0; }
    int rideOptions() const { return storm > .55f ? 1 : rain >= .65f ? 2 : rain >= .3f ? 3 : 4; }
    int rickshawFare(float metres) const;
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
enum class Role { Player, Family, Outing, Resident, Shop, Walker, Rider, Clerk, Customer, Preview, StreetLife, Remote };
using ActorKey = std::pair<Role, int>;
struct Draw
{
    int Id, Texture, Ground;
    V3 Origin, X, Y, Z;
    Tint Cloth{}, Trim{};
    ActorKey actorKey{};
    bool character = false;
    uint8_t castAge = 0; // Render only. Zero keeps the authored silhouette.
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
struct AudioLevels
{
    int music = 100, dialogue = 100, city = 100, effects = 100;
    bool operator==(const AudioLevels&) const = default;
};
struct Audio
{
    enum { Action, Score, Neighbour, Thunder, Notification, Count };
    int Channel;
    float Volume;
    bool Loop;
    string name;
};
struct Fixture
{
    enum Kind { Interior, Street, Shop, Counter, Table, Window, Stair };
    V3 position;
    float range;
    Kind kind = Interior;
    int signAtlas = 0;
    float fade = 1;
    V2 wallNormal{};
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
    bool ingredient() const { return id == "rice" || id == "broiler"; }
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
enum class Target { None, Store, Table, Exit, Resident, Walker, Rickshaw, Bus, Home, Club };
struct Prompt
{
    Target kind = Target::None;
    int id = -1, sign = -1;
    V2 point{};
    float score = 1e6f;
    string title;
    V3 marker{}; // Optional point on the object, in interior metres.
    ActorKey speaker{};
    int speakerModel = -1;
};
enum class Verb { Eat, Pack, Use, Wear, Gift, Greet, Exchange, Talk, WaitDinner, Treat, Split, Directions, Schedule, Quote, Ride, Board, Deposit, Withdraw,
                  Shift, Haircut, Rest, Profile, Share, AcceptTea, Kitchen, StoreFood, Retrieve, Prepare, Serve, InspectItem, Discard, BackToBag,
                  DeliveryList, Collect, Deliver, LeaseStall, ManageStall, ServeTea, Hello, Well, Cricket, MatchResult, Rain, Goodbye, Interest, More };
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
    int patron = -2;
    int table = 0; // -1 or +1 while seated, 0 while standing
    int serving = -1; // Visual only. A later takeaway mustn't replace the plate.
    bool takeaway = false;
    explicit operator bool() const { return site >= 0; }
};
struct StreetMenu
{
    Prompt target;
    string detail, feedback;
    vector<Choice> actions;
    Route itinerary{};
};
struct Friend
{
    string name, line, reply, activity;
    int voice;
    string recording() const { return "Voices/story" + to_string(voice); }
};
// IDs and theme order shared with streetscape.py and Road.ush.
enum class Streetscape : uint8_t { Mixed, Old, Gulshan, Mirpur, Dhanmondi };
// Poly Haven wall fittings. IDs match facade_props in models.py.
constexpr int Condenser = 940, RustedCondenser = 941, WideShutter = 942, NarrowShutter = 943, ServiceDoor = 944;
constexpr int FirstVendor = 56, DesignCount = FirstVendor + 2;
constexpr int Frontage = 960, TeaCart = 980, ParkedBike = 981, Bricks = 982, Tank = 983, Extension = 984;
constexpr int Bicycle = 985, BenchPot = 986, FruitCart = 987, NoticeBin = 988, UtilityPole = 989, CableSpan = 990;
constexpr int DrainCovers = 552, GarageRamp = 553, Transformer = 554, SchoolBoard = 555;
constexpr int CourtyardPots = 556, ClothRack = 557, AvenueHedge = 558, LakeRail = 559;
// skyline.py uses the same order. Only the ground fixtures occupy a site.
constexpr float DeckHeight = 2.26f;
enum SkylineModel
{
    MetroDeck = 460, FlyoverDeck, ViaductPier, PierCap, MetroCab, MetroCoach,
    Footbridge, BridgeStairs, RailCrossing, RailGate, LakeArch, Minaret
};
inline bool skylineBase(int id) { return id == ViaductPier || id == BridgeStairs || id == RailGate || id == LakeArch; }
inline bool skylineModel(int id) { return id >= MetroDeck && id <= Minaret; }
// Wearables and lane cricket kit, in streetlife.py order.
enum StreetKitModel { Satchel = 472, Lanyard, GuardCap, TeaGlass, Stumps, CricketBat, TennisBall };
// Scenery attached to existing street furniture, in atmosphere.py order.
enum AtmosphereModel { Myna = 479, Tabby, TabbyHead, SleepingDog, Canna };
// Inset trade windows and paired counter displays in shopfronts.py.
constexpr int FirstShopWindow = 420, FirstCounter = 452, LastCounter = FirstCounter + 6;
inline bool tradeWindow(int id) { return id >= FirstShopWindow && id < FirstCounter; }
inline bool neighbourhoodProp(int id) { return id >= CourtyardPots && id <= LakeRail; }
inline bool pavementSurface(int id) { return id == DrainCovers || id == GarageRamp; }
// Paired facade finishes in streetscape.py. Drawn on a shell, never a site.
enum class DistrictKit { Garden = 611, Bazaar = 613, Avenue = 615, Workshop = 617, Lake = 619 };
inline bool districtFitting(int id) { return id >= 611 && id <= 620; }
constexpr int ServiceLines = 410, MeterBanks = 411;
namespace RoadEdges { enum Finish { Tiled = 412, Stair, Garden, Tea }; }
inline bool streetAddition(int id)
{
    return (id >= ServiceLines && id <= RoadEdges::Tea) || districtFitting(id) ||
           (id >= Satchel && id <= Canna) || skylineModel(id) || (id >= Frontage && id <= CableSpan) ||
           (id >= FirstShopWindow && id <= LastCounter) || neighbourhoodProp(id) || pavementSurface(id) || id == Transformer || id == SchoolBoard;
}

// Shared with buildings.py. The site and save-game records stay unchanged.
struct BuildingPlan
{
    static constexpr uint8_t Construction = 40, Weathered = 41, Planted = 42;
    Streetscape frontage;
    uint8_t course, crown, floors;
    bool minaret() const { return (crown & 64) != 0; }
    int setback() const { return (crown >> 4) & 3; }
    int roof() const { return 861 + (crown & 15); }
    int row(int level, int floor = 0) const
    {
        if (course == Construction || course == Weathered)
        {
            // Three storeys per pattern. Keep the original first row IDs.
            int variant = floor % 3;
            if (!variant) return (course == Construction ? 897 : 956) + level;
            return (course == Construction ? 580 : 586) + 3 * (variant - 1) + level;
        }
        constexpr int first[] = {721, 761, 821};
        // Pinned garden lots share the four Garden rows but have a fitted roof.
        return first[level] + (course >= Planted ? 20 + course - Planted : course);
    }
    int roofDetail(int level) const
    {
        if (course < Construction) return 0;
        return (course == Construction ? 592 : course == Weathered ? 594 : 596) + (level == 2);
    }
};
static_assert(sizeof(BuildingPlan) == 4);
constexpr int SetbackSlab = 881;
// entrances.py reserves four directions per entrance, then two balcony details.
constexpr int FirstGate = 484, BalconyCage = 496, BalconyCloth = 497;
constexpr int CounterShutter = 498;
namespace EasternHomes { constexpr int Flysheet = 499, Vent = 598; }
// Unused axle slots for non-vehicle models 23 and 24. IDs through 400 are place sockets.
namespace Northern { enum Module { Planter = 654, Barrier, VanBay }; }
namespace WorkingRiver { enum Module { Pontoon = 657, Hull }; }
// 652 and 653 occupy the unused axle pair for the overhead wire (model 22).
namespace Southeast { enum Module { Glass = 401, Shutters, Stand = 652, Shade }; }
namespace Lakeside { enum Module { Tower = 403, Court, Reflectors }; }
namespace Central { enum Module { Fence = 406, Fabrics, Loading, Repair }; }
namespace Western { enum Module { GardenWall = 698, CornerShop, OpenSlab }; }
namespace Northwest { constexpr int Screen = 459, ApronMesh = 599, Soffit = 648, StairRoof = 649; }
namespace HistoricCore { enum Module { Tray = 644, Rail, Bench, Rack }; }
// market.py uses four shop houses and two occupied gallery rows.
enum MarketModule { LaneShutter = 624, LaneFold, MarketApproach, MarketCorner, GalleryIron, GalleryWood };
constexpr int FirstMarketSign = 416; // original old_0..3 artwork and counter goods
constexpr int MarketCode = 13; // DHK6 frontage codes 1..12 belong to apartment gates
inline bool buildingModule(int id)
{
    return id == WorkingRiver::Pontoon || id == WorkingRiver::Hull ||
           (id >= Northern::Planter && id <= Northern::VanBay) ||
           id == Southeast::Glass || id == Southeast::Shutters || id == Southeast::Stand || id == Southeast::Shade ||
           (id >= Lakeside::Tower && id <= Lakeside::Reflectors) ||
           (id >= Central::Fence && id <= Central::Repair) ||
           (id >= Western::GardenWall && id <= Western::OpenSlab) ||
           id == Northwest::Screen || id == Northwest::ApronMesh || id == Northwest::Soffit || id == Northwest::StairRoof ||
           (id >= HistoricCore::Tray && id <= HistoricCore::Rack) ||
           id == EasternHomes::Vent || id == EasternHomes::Flysheet || (id >= LaneShutter && id <= GalleryWood) ||
           (id >= FirstGate && id <= CounterShutter) || (id >= 580 && id <= 597) || (id >= 721 && id <= 800) || (id >= 821 && id <= SetbackSlab) ||
           (id >= 897 && id <= 899) || (id >= 956 && id <= 958);
}

struct Site
{
    bool parkedCar() const { return model == 38 || model == 40 || model == 42; }
    bool solid() const { return model <= 16 || model == 19 || model == 21 || skylineBase(model) || parkedCar() ||
                                (model >= TeaCart && model <= NoticeBin) || neighbourhoodProp(model) || tradeWindow(model); }
    V2 point;
    float yaw, w, h, d;
    int model;
    uint32_t treeSeed() const
    {
        return weatherSeed(int(std::round(32 * point.X)) * 7919 + int(std::round(32 * point.Y)));
    }
    int shopSeed() const { return std::abs(int(std::round(point.X * 113 - point.Y * 153))); }
    bool awning() const { return model <= 7 || model == 19; }
    bool shelters(V2 p, V2 f) const
    {
        V2 delta = point - p;
        float out = delta.dot(f) - d * .5f;
        return awning() && out >= 0 && out <= .23f && std::abs(delta.dot(f.side())) <= .42f * w;
    }
    V2 shopSpot() const
    {
        V2 f = forward(yaw);
        return point + f.side() * (w * (shopSeed() % 2 ? -.28f : .25f)) - f * (d * .5f + .195f);
    }
};
// The baker reserves 701..720 and 801..820 for compact street meshes.
// Each entry starts a near / middle / far trio. Preserve the G6 mesh IDs.
enum TreeSpecies { MangoTree, Debdaru, Krishnachura, TalPalm, Coconut, Banyan, Mahogany, Bakul };
constexpr std::array TreeMeshes{882, 885, 888, 891, 894, 600, 603, 606};
constexpr int Verge = 609, FallenFlowers = 610;
inline bool groundCover(int id) { return id == Verge || id == FallenFlowers; }
inline bool treeVariant(int id)
{
    return (id >= TreeMeshes[MangoTree] && id < TreeMeshes[Coconut]+3) ||
           (id >= TreeMeshes[Banyan] && id < TreeMeshes[Bakul]+3);
}
inline int streetModel(int id)
{
    if (id >= FirstMarketSign && id < FirstMarketSign + 4)
        return 1 + id - FirstMarketSign;
    if (treeVariant(id))
        return id >= TreeMeshes[TalPalm] && id < TreeMeshes[Coconut]+3 ? 18 : 17;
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
    Streetscape style = Streetscape::Mixed;
    V2 start, end, along, widths[2];
    float length, width, slope[2], setback[2];
    bool divided;
    // Signed offsets to the inner lane across a continuous median.
    float oppositeLane[2]{};
    int carriagewayDirection() const
    {
        return oppositeLane[0] * oppositeLane[1] > 0 ? (oppositeLane[0] > 0 ? 1 : -1) : 0;
    }
    uint8_t basinSeed = 0;
    // Two consecutive sites share a bay on one side of the link.
    int8_t parkingSide = 0;
    int firstParked = -1;
    static constexpr float BayWidth = .26f;
    float parkingWidth(int direction) const { return parkingSide == -direction ? BayWidth : 0.f; }
    float waterDepth(V2 point, const Weather& weather) const; // centimetres
    V2 deliveryLane() const { return (start + end) * .5f + along.side() * (width * .72f); }
    bool flooded(const Weather& w) const { return waterDepth(deliveryLane(), w) >= 12; }
    V2 corner(int endIndex, int side, bool paving) const;
};
enum class TravelWay { Lane, Sidewalk };
struct SignalPost
{
    int node;
    V2 point, approach;
};
struct Overpass
{
    int model;
    V3 origin;
    float yaw, length;
};
struct Block
{
    vector<SignalPost> signals;
    vector<int> sites, edges, corridors, ownedEdges, ramps;
    vector<Overpass> spans;
    vector<Block*> roadOwners;
    // Dense blocks only. Each range preserves the source edge order.
    static constexpr int SurfaceSide = 4;
    std::array<int, SurfaceSide * SurfaceSide + 1> surfaceOffsets{};
    vector<int> surfaceEdges;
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
    int exchanged = -1, dinners = 0, games = 0;
    const char* relationship() const;
};
struct SportRecord
{
    int played = 0, won = 0;
};
struct Dinner
{
    int guest = -1, site = -1, sign = -1;
    int arrival = -1, player = -1, until = -1;
    int meal = -1, bill = 0, paid = 0;
    bool at(int id, int door) const { return guest >= 0 && site == id && sign == door; }
    bool seated(int now) const { return guest >= 0 && now >= arrival && now < until; }
};
struct Customer
{
    int first = -1, last = -1, days = 0, product = -1, regularFrom = -1, teaDay = -1;
    bool regular(int day) const { return regularFrom >= 0 && day >= regularFrom; }
    int price(int day, int base) const { return regular(day) ? std::max(1, (base * 9 + 5) / 10) : base; }
    bool invited(int clock) const
    {
        int day = clock / 1440;
        return regular(day) && day % 7 == 5 && teaDay != day && clock % 1440 <= 1295;
    }
};
enum class JourneyStage { None, Walk, Approach, Queue, OnBus, Bargain, Rickshaw, LastWalk, AtVenue };
enum class TravelMode { Foot, Bus, Rickshaw };
struct TripRecord
{
    TravelMode mode = TravelMode::Foot;
    int day = -1, minutes = 0, late = 0, fare = 0, wait = 0;
    int first = -1, last = -1; // service terminal nodes, stable across line edits
    bool missed = false;
};
struct Journey
{
    JourneyStage leg = JourneyStage::None;
    Visit visit{}; // absolute start, retained through midnight
    bool returning = false;
    int departed = 0, since = 0, duration = 0;
    int line = -1, board = -1, exit = -1, origin = -1;
    int quote = 0, offer = 0;
    float distance = 0, shift = 0;
    TripRecord result{};
    Route connection{}; // current walking link or alternative after a missed bus
    int goal() const { return returning ? visit.route->nodes.front() : visit.route->nodes.back(); }
    int due() const { return returning ? departed + visit.travel : visit.start + visit.travel; }
    const Route& path() const { return connection.nodes.empty() ? *visit.route : connection; }
    int direction() const { return returning && connection.nodes.empty() ? -1 : 1; }
    bool riding() const { return leg == JourneyStage::Rickshaw || leg == JourneyStage::OnBus; }
};
struct Citizen
{
    ResidentLife life;
    Journey journey{};
    std::array<TripRecord, 4> commute{}; // two destinations, two directions
    bool escortsChild = false, missedOuting = false;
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
    bool choosesTransport(const Visit& visit) const
    {
        return visit.route && visit.route->length() >= 1000 && companion < 0 &&
               (visit.route == &primary || (visit.route == &local && !escortsChild));
    }
    int journeyIndex() const { return (journey.visit.route == &local ? 2 : 0) + journey.returning; }
    float walkingPace() const
    {
        float ageFactor = age < 12 ? .83f : age < 23 ? 1.08f : age < 55 ? 1.f : age < 70 ? .88f : .74f;
        return ageFactor * (life.personality == Temperament::Outgoing ? 1.1f :
                            life.personality == Temperament::Reserved ? .93f : 1.f);
    }
    float expressiveness() const
    {
        float energy = age < 18 ? 1.15f : age >= 65 ? .78f : 1.f;
        return energy * (life.personality == Temperament::Reserved ? .55f :
                         life.personality == Temperament::Outgoing ? 1.1f : .9f);
    }
};
struct Crossing
{
    int street = -1;
    V2 centre{};
    float fromKerb = 0; // distance along the route in map metres
};
enum class Signal { Uncontrolled, Red, Amber, Green };
enum class Brake { None, Queue, Junction, Signal, Pedestrian, Stop, Weather, BlockedExit };
constexpr int CycleRiver = 622, CycleRiverDistant = 623;
constexpr int TrafficMotorcycle = 43;
constexpr int SedanLeftWheel = 696, SedanRightWheel = 697;
// The six bus bodies share one pair of axle meshes. Track is measured to
// the centre of the tread, including single wheels on bikes and CNGs.
inline int axleMesh(int model, int end)
{
    return 650 + 2 * ((model >= 30 && model <= 35 ? 30 : model) - 21) + end;
}
inline float halfTrack(const Mesh& axle) { return std::max(0.f, axle.size.X * .5f - .022f); }
struct Driver
{
    float velocity = 0, waiting = 0, dwell = 0, shift = 0;
    int junction = -1;
    std::pair<int, int> movement{}; // incoming and outgoing neighbours
    Brake brake = Brake::None;
    float aggression = -1, patience = 0; // stable per route, patience in simulated seconds
    float rolling = 0, conflict = 0, pickup = -1;
    int indicator = 0; // -1 left, +1 right
    bool braking = false;
    bool schoolRun = false;
    float acceleration = 0; // filtered longitudinal acceleration for suspension pitch (m/s²)
    float steering = 0; // front wheel angle in radians
    bool wantsHorn() const { return conflict > 0 && conflict >= patience; }
};
struct Vehicle
{
    int route = 0, model = 0, sign = 1;
    float distance = 0;
    V2 pos{}, dir{};
    Driver driver{};
    int riders = 0;
    bool bus() const { return model >= 30 && model <= 35; }
    static float scaleFor(int id) { return id == 21 ? .722f : id >= 30 && id <= 35 ? 1.f : .87f; }
    float scale() const { return scaleFor(model); }
};
enum class Behaviour { Walk, Check, Yield, Cross, Greet, Converse, Browse, Order, SeekShelter, Shelter, LeaveShelter };
struct ResidentState
{
    int departure = -1, partner = -1, shop = -1;
    PlayerId greeting = 0;
    int walkingWith = -1;
    float pace = 1.5f, separation = 0;
    Behaviour task = Behaviour::Walk;
    float elapsed = 0, progress = 0, until = 0, cooldown = 0, nextShopCheck = 0;
    V2 facing{};
    V2 shelter{}, pavement{};
    float shelterStart = 0, shelterTravel = 0;
    Crossing crossing{};
};
enum class Gesture { None, Phone, Wipe, Nod };
struct ResidentAction
{
    Clip clip;
    const char* label;
    Gesture gesture = Gesture::None;
    float progress = 0;
};
struct City;
struct StopLink
{
    int stop;
    float metres;
};
struct Bus
{
    static constexpr int Capacity = Economy::BusCapacity;
    Route route;
    float distance = 0;
    int sign = 1, riders = 0, earnings = 0, trips = 0;
    Driver driver{};
    int milliTaka = 0;
    vector<int> stops{}, waiting{}, passengers{};
    std::unordered_map<int, StopLink> catchment{};
    bool publicLine = false, express = false;
    PlayerId owner = 0;
    int receipts = 0;
    void indexStops(const City& city);
    double riderOffset = 0; // passenger-metres relative to carrying today's load from the terminal
};
// Signed cash flows. Bank transfers and reservations leave household wealth unchanged.
enum class Account { Work, Bus, Food, Shopping, Travel, Home, Routes, Bills, Stall, Count };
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
struct Exposure
{
    float wet = 0, mud = 0;
    void advance(float minutes, float rain, float depth, float walked, bool indoors);
};
struct Member
{
    Exposure clothes{};
    float food = 62, energy = 81, clean = 68, social = 53, joy = 74;
    int craft = 0, cooking = 0, friends[10]{};
    vector<Plan> queue;
    Plan* current() { return queue.empty() ? nullptr : &queue.front(); }
    const Plan* current() const { return queue.empty() ? nullptr : &queue.front(); }
    int level() const { return std::min(7, 1 + craft / 3); }
    int pay() const { return Economy::commission(level()); }
    void clamp();
};
enum class Panel
{
    None,
    Phone,
    Messages,
    Recreation,
    Events,
    Services,
    Match,
    Careers,
    SideJobs,
    Stall,
    Lease,
    Marketplace,
    Businesses,
    Dinner,
    Photo,
    Search,
    LocalGuide,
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
constexpr int GroceryBag = 909;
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
    // Position along the boarding path. Run it backwards on exit.
    float progress() const
    {
        float u = std::clamp(elapsed / 1.35f, 0.f, 1.f);
        return phase == EnterRickshaw || phase == EnterBus ? u : 1 - u;
    }
};
// World-space ankle projections. Height is sampled separately on the stage.
struct FootPlant
{
    V2 point{}, launch{};
    float yaw = 0, heading = 0, lift = 0, startLift = 0;
    bool airborne = false;
};
struct Footwork
{
    FootPlant feet[2]{};
    bool active = false, firstStep = false;
    int closing = -1;
    float progress = 0, pace = 0, drive = 0, bank = 0;
};
struct Acting
{
    float brow = 0, gesture = 0, shift = 0, lean = 0;
    bool paired = false;
};
struct Animation
{
    Footwork footing{};
    Acting acting{};
    Exposure clothes{};
    float activityTime = 0;
    Clip clip = Clip::Count;
    V3 target{}, origin{}, start{};
    float yaw = 0, phase = 0, elapsed = 0, duration = 0, recline = 0, startRecline = 0;
    float jog = 0, sprint = 0, pivot = 0, turnPhase = 0, step = 0, reach = 0;
    float walk = 0, stairs = 0;
    float blink = 0, smile = 0, speech = 0;
    float lean = 0, swing = 0, headYaw = 0, headPitch = 0, eyeSide = 0, eyeUp = 0;
    float sortingTime = 0;
    V2 counterOffset{};
    V3 hand{};
    Carry carry = Carry::None;
    bool wiping = false;
    bool bag = false;
    int hair = 0;
    bool visible = false;
};
} // namespace Dhaka
