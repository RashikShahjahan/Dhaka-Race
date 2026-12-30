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

// Track missed 40 Hz frames across the whole street, including a change
// from driving to walking. A single cut or loading hitch is not a trend.
struct StreetLoad
{
    int pressure = 0;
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
                pressure = pressure < 104 ? pressure + 16 : 120;
            else if (seconds <= .020 && --pressure == 0)
                busy = false;
        }
        else if (seconds > .025)
        {
            pressure += 4;
            if (pressure >= 16)
            {
                busy = true;
                pressure = 120;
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
