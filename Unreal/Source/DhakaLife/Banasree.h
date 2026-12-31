#pragma once
#include "Life.h"
#include "Road5.h"

namespace Dhaka
{
// Deterministic player inputs shared by the packaged capture and native test.
struct StreetReplay
{
    enum Leg { Apartment, Gate, Walk, Handoff, Counter, Leave, Corner, Dining, Board, Drive, Return, Done };
    Leg leg = Apartment;
    bool shoulders = false;
    bool showcase = false, leftHandoff = false;
    int fixedShoulder = 0; // G33 uses the playable view throughout, including the drive.
    bool showHud = false;
    bool gateWalk = false, passedNeighbour = false;
    int frame = 0, elapsed = 0;
    int restaurant = -1, paid = 0;
    float lastDistance = -65;
    const char* shot = nullptr;
    const char* name() const;
    void begin(Game& game, const string& condition);
    void input(Game& game, Request& request);
    void camera(Game& game) const;
};
}
