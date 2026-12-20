#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
// Positions use the same 500-unit square as the playing surface on the HUD.
struct Match
{
    enum Sport { Cricket, Carrom, Badminton } sport = Cricket;
    enum Phase { Ready, Incoming, Return, Break, Rolling, Finished } phase = Ready;
    static constexpr float Radius = 12 * Units;
    static constexpr int Minutes = 20;
    static constexpr const char* Names[] = {"Cricket", "Carrom", "Badminton"};
    int guest = -1, score = 0, rival = 0, turns = 0, wickets = 0, rally = 0;
    uint32_t seed = 0;
    string feedback{};
    float progress = 0, duration = 0, opponent = 250, player = 250;
    int lane = 1;
    V2 from{}, to{};
    static float laneX(int i) { return 120.f + i * 130; }
    V2 ball() const { return from + (to - from) * progress; }
    struct Piece
    {
        V2 pos{}, velocity{};
        bool pocketed = false;
    };
    // Striker first, followed by a red bonus coin and six ordinary coins.
    std::array<Piece, 8> pieces{};
    V2 aim{250, 250};
    float power = 1;
    int captured = 0;
    void start(Sport choice, int id, uint32_t randomSeed);
    void play();
    void swing(int target);
    void aimAt(V2 point);
    void advance(float dt);
private:
    void serve();
    void endTurn(string result);
    void placeStriker(float x);
    void computerShot();
    void slide(float dt);
};
} // namespace Dhaka
