#pragma once
#include "LifeTypes.h"
#include <cmath>

namespace Dhaka
{
// Four combinations of left-hand bag and right-hand umbrella, for each
// of the two looping clips. Keep the stride tied to distance travelled.
namespace WalkerPoses
{
constexpr int Samples = 48;
constexpr int Count = 2 * 2 * 2 * Samples;

inline int index(bool walking, bool bag, bool umbrella, float cycle)
{
    const int variant = 4 * int(walking) + 2 * int(bag) + int(umbrella);
    const int sample = int((cycle - std::floor(cycle)) * Samples + .5f) % Samples;
    return variant * Samples + sample;
}

inline int select(Role role, const Animation& motion, float pixels, bool alreadyDistant)
{
    // Hysteresis keeps a walker near the boundary from switching every
    // frame. Preserve individual poses during gestures, turns and blends.
    const bool walk = motion.clip == Clip::Walk;
    if (role != Role::Walker || !(pixels > 0 && pixels < (alreadyDistant ? 112 : 96)) ||
        (!walk && motion.clip != Clip::Idle) || motion.walk != float(walk) ||
        motion.carry == Carry::Phone || motion.reach || motion.wiping || motion.speech ||
        motion.step || motion.stairs || std::abs(motion.pivot) > .05f)
        return -1;
    return index(walk, motion.bag, motion.carry == Carry::Umbrella,
                 walk ? motion.phase : motion.activityTime / 6.f);
}
} // namespace WalkerPoses

// The terrain atlas has bottom-up rows. Keep the grain tied to the original
// mask index, even though the upload is written in inverted row order.
inline void terrainRow(uint8_t* pixels, const uint8_t* mask, int side, int y)
{
    int i = (side - 1 - y) * side;
    for (int x = 0; x < side; ++x, ++i)
    {
        Tint c = rgb(mask[i] > 148 ? 0x389996 : mask[i] > 65 ? 0x699d63 : 0xd7c7af);
        int noise = int((uint32_t(i) * 2654435761u) >> 28) - 8;
        pixels[x*4] = c.R + noise;
        pixels[x*4+1] = c.G + noise;
        pixels[x*4+2] = c.B + noise;
        pixels[x*4+3] = 255;
    }
}

// Coalesce nearby changes but skip long runs of stationary instances.
// The caller handles any new or retired slots after patching the shared prefix.
template<class Same, class Patch>
void patchInstances(int count, Same same, Patch patch)
{
    int first = -1, last = -1;
    for (int i = 0; i < count; ++i)
    {
        if (same(i))
            continue;
        if (first >= 0 && i - last > 8)
        {
            patch(first, last - first + 1);
            first = -1;
        }
        if (first < 0)
            first = i;
        last = i;
    }
    if (first >= 0)
        patch(first, last - first + 1);
}

// Look one strip ahead of Scene::street, including road owners in
// adjacent blocks. Do no extra work until the next boundary is close.
inline Block* nextRoadTile(const std::map<std::pair<int, int>, Block>& blocks,
                           V2 position, V2 travel, float zoom)
{
    V2 next = position + travel.unit() * 4;
    auto cell = [](float p) { return int(std::floor(p / 16)); };
    int x = cell(position.X), y = cell(position.Y), a = cell(next.X), b = cell(next.Y);
    if (a == x && b == y)
        return nullptr;
    int span = int(std::ceil(std::min(42.f, 24 + zoom * 4) / 16));
    for (int i = a - span; i <= a + span; ++i)
        for (int j = b - span; j <= b + span; ++j)
        {
            if (std::abs(i - x) <= span && std::abs(j - y) <= span)
                continue;
            auto it = blocks.find({i, j});
            if (it != blocks.end())
                for (Block* tile : it->second.roadOwners)
                    if (!tile->road)
                        return tile;
        }
    return nullptr;
}

// Track missed 40 Hz frames across the whole street, including a change
// from driving to walking. A single cut or loading hitch is not a trend.
struct StreetLoad
{
    int pressure = 0, recovery = 120, probation = 0;
    bool busy = false;

    void sample(double seconds)
    {
        if (!(seconds > 0) || seconds > .5)
        {
            *this = {};
            return;
        }
        // Demand several misses before reducing passes. Once there, require
        // sustained spare time before putting the second view back. Otherwise
        // the improvement itself would keep toggling the expensive passes.
        if (busy)
        {
            if (seconds > .025)
                pressure = std::min(recovery, pressure + 16);
            else if (seconds <= .020 && --pressure == 0)
            {
                busy = false;
                probation = 180;
            }
            return;
        }
        if (probation)
            --probation;
        if (seconds > .025)
        {
            pressure += 4;
            if (pressure >= 16)
            {
                busy = true;
                // If restoring the mirror promptly overloads the street
                // again, wait longer before attempting the next recovery.
                recovery = probation ? std::min(480, recovery * 2) : 120;
                pressure = recovery;
            }
        }
        else if (pressure > 0)
            --pressure;
    }
};

// Presentation time governs how long a repeated image is visible. A simulation
// step can be longer (e.g. .1 s on foot), so also guard against clock jumps.
inline bool reuseStreetFrame(double frameSeconds, float simulationSeconds)
{
    return frameSeconds > 0 && frameSeconds <= 1. / 15 &&
           simulationSeconds >= 0 && simulationSeconds <= .101f;
}

inline bool deferWalkerPose(double frameSeconds, float simulationSeconds, float strideDelta,
                            float projectedHeight, bool busy = false)
{
    // At most one displayed frame. Keep the tighter stride limit for
    // larger silhouettes and refresh promptly after a long frame.
    const float limit = busy && projectedHeight < 112 && frameSeconds <= .04 ? .25f : .125f;
    return simulationSeconds > 0 && reuseStreetFrame(frameSeconds, simulationSeconds) &&
           projectedHeight < (busy ? 144 : 72) && std::abs(std::remainder(strideDelta, 1.f)) <= limit;
}
} // namespace Dhaka
