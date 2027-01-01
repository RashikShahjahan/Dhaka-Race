#pragma once
#include "Walking.h"
#include "EasternHomes.h"
#include "HistoricCore.h"
#include "Northwest.h"
#include "Western.h"
#include "Central.h"
#include "Lakeside.h"
#include "Southeast.h"
#include "Northern.h"
#include "WorkingRiver.h"
#include "OuterEast.h"
#include "Monsoon.h"
#include "Match.h"
#include <memory>

namespace Dhaka
{
struct Game;

struct SaveStore
{
    string saveFile{};
    float autosave = 0;
    bool save(const Game& game) const;
    bool restore(Game& game) const;
};

struct Interactions
{
    Game& game;
    Prompt prompt{}, talk{};
    StreetMenu menu{};
    const Store& venue() const;
    void enterBuilding();
    void exitBuilding();
    void offer(Target kind, int id, V2 point, int sign = -1);
    void offerSite(int index);
    void interact();
    void converse(Prompt person);
    void openBag();
    void openKitchen(bool storage = false);
    void choose(int action);
    void leaveBus();
    void refreshBag();
    void listFares();
    void listDeliveries();
    void listBanking();
};

struct CharacterSetup
{
    enum Step { Off, Identity, Appearance, Address } step = Off;
    int field = -1;
    bool replace = false;
    string age = "30", money = "2500";
    vector<int> districts{};
    vector<vector<int>> homes{};
    void begin(Game& game);
    void type(Game& game, int key);
    void draw(Game& game);
    void finish(Game& game);
};

struct GameUI
{
    Game& game;
    CharacterSetup setup{};
    int focus = 0, page = 0;
    float ui = 1;
    string query{};
    vector<Overlay> labels{};
    vector<Hit> hits{};
    Panel panel = Panel::None;
    vector<Panel> phoneTrail{};
    string waypointName{}, lastNotice{};
    V2 waypoint{};
    float noticeTime = 0;
    struct MapTap
    {
        V2 pixel{};
        float remaining = 0;
        int resident = -1;
    } mapTap{};
    bool photoRequested = false;
    // Nearest frontage of each business type, refreshed on opening the directory.
    vector<Prompt> directory{};
    bool phoneVisible() const;
    void open(Panel next);
    void hud();
    void drawPhone();
    void attend(Gathering gathering);
    void minimap();
    void exploration();
    void findSpeakers();
    void listBusinesses();
    void drawStall(float x, float y);
    void listAcquaintances();
    Match match{};
    int nearestClub() const;
    int clubWait(int guest) const;
    void joinMatch(int guest);
    void drawMatch();
    void updateMatch(float dt);
};

struct Performance
{
    V2 lookAt{}; // relative to the actor
    int conversation = -1;
    bool replies = false, groceries = false;
    Gesture gesture = Gesture::None;
    float progress = 0;
    float servingPlane = 0; // world height of the shared saucer or parcel
};

struct PavementObstacle;
struct StreetGroup
{
    enum Kind { Pupils, Office, Guard, Adda, Cricket, Stroll, Waiting } kind;
    V2 centre, along;
    int source; // school commuter, street, building or tea counter
};

struct Scene
{
    static constexpr size_t crowdLimit = 112;
    static constexpr int outfits[] = {4, 5, 8, 9, 10, 11, 12, 15, 18, 21, 24, 25, 32, 29, 46, 49};
    City& city;
    const SimulationClock& sim;
    Player& avatar;
    const Household& household;
    const Population& population;
    const Transport& transport;
    const PlayerState& player;
    const GameUI& menus;
    Interactions& actions;
    float frameDt = 0, faceTime = 0, seconds = 0;
    V2 screen{}, right{};
    struct Walker
    {
        int street, id;
        uint32_t seed;
        Activity activity;
        int profile, friendIndex = -1;
    };
    vector<Walker> walkers{};
    vector<Dhaka::Walker> visitors{};
    std::map<int, StreetPerson> streetPeople{};
    int crowdMinute = -1, crowdX = 0, crowdY = 0;
    bool originalUtilities = false; // G39 capture comparison
    EasternHomes::Pass eastern{};
    HistoricCore::Pass historic{};
    Northwest::Pass northwest{};
    Western::Pass western{};
    Central::Pass central{};
    Lakeside::Pass lakeside{};
    Southeast::Pass southeast{};
    Northern::Pass northern{};
    WorkingRiver::Pass river{};
    OuterEast::Pass outer{};
    bool originalEdges = false; // G38 capture comparison
    void refreshWalkers();
    vector<StreetGroup> streetGroups{};
    std::map<std::pair<int, int>, vector<int>> groupsByBlock{};
    void fitStreetLife();
    vector<int> stopRoute{};
    vector<StreetGroup> stopGroups{};
    void fitStops();
    const StreetGroup& streetGroup(size_t index) const
    {
        return index < streetGroups.size() ? streetGroups[index] : stopGroups.at(index - streetGroups.size());
    }
    bool groupActive(const StreetGroup& group) const;
    void drawGroup(int index, vector<V2>& occupied, vector<PavementObstacle>& obstacles, size_t limit);
    std::map<ActorKey, Animation> animations{};
    float animationDt = 0;
    vector<Draw> draws{};
    vector<Fixture> lights{};
    vector<Monsoon::Runoff> runoff{};
    vector<Monsoon::Splash> splashes{};
    vector<int> release{};
    vector<Block*>& cachedRoads = city.cachedRoads;
    uint64_t roadFrame = 0;
    Camera camera{};
    // Presentation state only. Never feed the framed angles back into navigation.
    float counterView = 0, shoulderTuck = 0;
    V2 conversationAngles{};
    struct TravelBlend
    {
        enum Mode { Off, Walking, Boarding, Riding } mode = Off;
        struct Pose
        {
            V3 pivot{}, offset{};
            float yaw = 0, pitch = 0;
        } previous{}, start{};
        float elapsed = 0;
    } travelBlend{};
    void travelCamera(V3 pivot);
    void frameSpeaker();
    Motion movement[2] = {{{-.78f, 0, -1.79f}}, {{1.01f, 0, -1.34f}}};
    void drawRoom();
    void drawHall();
    vector<int> openedFlats{};
    void drawTransfer();
    void followCamera();
    float streetClearance(V3 anchor, V3 ray, bool vehicles = true) const;
    void clearOverhead(V3 anchor);
    void clearCrowd();
    void interiorCamera(int shell, V3 feet, float yaw, float zoom);
    void drawSignals();
    void drawVehicle(int model, V2 point, V2 dir, float scale, const Driver& driver, int riders,
                     bool roadsideStop = false, bool riverPanel = false);
    void drawBuilding(const Site& lot, BuildingPlan plan, int level, float pixels, bool fittings, int site = -1);
    void drawWallFittings(const Site& site, Draw shell, Streetscape style, unsigned seed, int stories = 2, int occupiedBays = 0);
    void drawNature(const Site& s, Draw support);
    void drawWorld();
    void street();
    void drawVisitors();
    void apartment();
    void moveFamily(float dt);
    void view(V3 target, float angle, float pitch, float size, bool ortho);
    V2 project(V3 p) const;
    V2 ground(V2 p) const;
    bool waterInView() const;
    Draw& draw(int id, V3 p, float angle = 0, V3 scale = {1, 1, 1});
    static int fabricColour(int dye);
    static void dyeColours(int dye, Tint& fabric, Tint& edge);
    void wardrobeColours(int member, Tint& fabric, Tint& trim) const;
    Draw& actor(ActorKey key, int model, V3 p, float angle, float scale, Clip clip, int who = -1,
                Performance performance = {});
    void expression(Animation& state, const Performance& performance, float energy, float time, float dt, float scale);
};

// A local view owns its input, UI, renderer and save policy. Standalone
// play also owns the clock. A borrowed simulation must outlive its views.
struct Game
{
  private:
    std::unique_ptr<CitySimulation> offline;

  public:
    CitySimulation& world;
    City& city = world.city;
    SimulationClock& sim = world.sim;
    Shops& shops = world.shops;
    Population& population = world.population;
    Transport& transport = world.transport;
    PlayerState player{world, bool(offline)};
    Feedback& notices = player.notices;
    Player& avatar = player.avatar;
    Household& household = player.household;
    Interactions actions{*this};
    GameUI menus{*this};
    Scene scene{city, sim, avatar, household, population, transport, player, menus, actions};
    SaveStore saves;
    V2 press{};
    bool quit = false, drag = false, music = true;
    int renderScale = 0;
    bool performanceMode = false;
    bool ambience = true;
    AudioLevels levels;

    bool save() const { return offline && (menus.setup.step != CharacterSetup::Off || saves.save(*this)); }
    bool restore() { return offline && saves.restore(*this); }
    void clearParcel();
    void syncNotices();
    void skipMinutes(int minutes, int workingMember, int shelteredFrom);
    void answer(bool chat);
    void start(const string& data, const string& save = "", bool apartment = false, bool createPlayer = true);
#ifdef DHAKALIFE_API
    DHAKALIFE_API
#endif
    void loadData(const string& data);
    void updateExposure(float minutes, bool riding = false);
    void minute(bool moveBuses = true, int onShift = -1);
    void event(const Request& input);
    void tick(const Request& input);
    void navigate(const Request& input);
    void advanceTransfer(float dt);
    void cityView();
    void resetView();
    void explore(int place);
    void mapClick(V2 p, bool twice);
    void toggleHome();
    void walkHome(const Request& input);
    Prompt homePrompt() const;
    void useHome();
    Game() : offline(std::make_unique<CitySimulation>()), world(*offline) {}
    explicit Game(CitySimulation& shared);
    bool standalone() const { return bool(offline); }
    void setSpeed(int speed) { if (offline) sim.speed = speed; }
    void present(float dt);
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

} // namespace Dhaka
