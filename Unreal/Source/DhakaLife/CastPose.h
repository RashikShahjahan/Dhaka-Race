#pragma once
#include "LifeTypes.h"

namespace Dhaka::Cast
{
// Projected standing height in pixels. Fade before the 96/112 pixel
// shared-walk thresholds, including when approaching from the far side.
inline float detail(float pixels, bool player)
{
    float t = std::clamp((pixels - 112.f) / 112.f, 0.f, 1.f);
    return player ? 1.f : t * t * (3 - 2 * t);
}

struct Expression
{
    float leftBrow, rightBrow, squint, jaw;
};

inline Expression expression(float smile, float speech, float glance, float blink)
{
    const float happy = std::max(smile, 0.f);
    const float lift = .4f * smile + .38f * speech;
    const float tilt = .28f * speech + .74f * glance * (1 - blink);
    return {lift - tilt, lift + tilt, happy * (1 - blink), .56f * happy + .78f * speech};
}

struct Fingers
{
    // Positive thumb values oppose the fingers around a handle. Negative
    // values rotate it toward the screen side of a phone (radians).
    float index, middle, ring, little, thumb, spread;

    Fingers operator*(float amount) const
    {
        return {index * amount, middle * amount, ring * amount, little * amount,
                thumb * amount, spread * amount};
    }
};

// Each pose is in wrist space. Open palms remain at the authored pads
// for the serving plane and the forehead. The arm IK owns the blend.
inline Fingers fingers(int side, Carry carry, float grip, bool open, bool wave, float time)
{
    if (open)
        return {};
    if (!side)
        return Fingers{.79f, .95f, 1, .91f, .88f, 0} * grip;
    if (carry == Carry::Phone)
        return Fingers{.5f, .68f, .74f, .87f, -.385f, .16f} * grip;
    if (carry == Carry::Umbrella)
        return Fingers{.85f, .98f, 1, .94f, 1, 0} * grip;
    if (wave)
    {
        float t = .5f + .5f * std::sin(time * 12);
        return {.03f, .05f * t, .11f * t, .18f * t, .09f, .73f + .27f * t};
    }
    return Fingers{.54f, .73f, .79f, .85f, .68f, 0} * grip;
}
}
