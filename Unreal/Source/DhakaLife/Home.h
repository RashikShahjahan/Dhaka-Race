#pragma once
#include "LifeTypes.h"

namespace Dhaka
{
// Local metres. The street has its own scale and joins at the gate.
struct HomeWalk
{
    V3 pos{-.78f, 0, -1.79f};
    float facing = -33, lift = 0, destination = 0;
    bool door = false, gate = false;
    static constexpr float ground = -3, threshold = 3.8f, exit = 15;
    bool riding() const { return pos.X > 1.4f && pos.Z >= 8 && pos.Z <= 10; }
    bool moving() const { return lift != destination; }
    bool hall() const { return pos.Z > threshold; }
    bool clear(float x, float z) const
    {
        if (z < -3.25f || z > exit + .1f)
            return false;
        if (std::abs(z - threshold) < .35f && (!door || x < -.16f || x > .52f))
            return false;
        if (z < threshold)
            return std::abs(x) <= 4.25f && !furniture(x, z);
        if (z < 5)
            return x >= -.38f && x <= .74f;
        if (x < -.68f || x > 2.96f)
            return false;
        if (riding() && ((z < 8 && lift != 0) || (z > 10 && lift != ground)))
            return false;
        if (z < 8)
            return true;
        if (z < 13 && x > .7f && x < 1.5f)
            return false;
        if (x >= 1.5f && z <= 10)
            return !moving() && std::abs(pos.Y - lift) < .01f;
        return z < exit - .32f || (gate && std::abs(x) < .75f);
    }
    static bool furniture(float x, float z)
    {
        return (x < -1 && z > 2.5f) || (x > .85f && x < 1.72f && z > .9f) ||
               (x > 2.41f && z > .39f) || (x < -1.17f && z < -1.68f && z > -3.24f) ||
               (x > 1.85f && z < -2.86f) || (x > -1.7f && x < .59f && z > -.69f && z < 1.52f) ||
               (x > -1.13f && x < .05f && z > -1.27f && z < 2.1f);
    }
};
}
