#pragma once
#include "LifeTypes.h"

namespace Dhaka::Cast
{
// Render-only. A named diner and the same resident on the street have
// different roles but share a key number, age and original cast design.
struct Traits
{
    float silver, brow, beard, maturity;
    float jaw, frame, hairline, build;
    float lean;
    bool operator==(const Traits&) const = default;
};

inline Traits traits(int id, int age, int design)
{
    if (age < 18)
        return {};
    unsigned seed = weatherSeed(id);
    auto signedBand = [seed](int shift) { return float((seed >> shift) & 15) / 7.5f - 1; };
    float maturity = std::clamp((age - 36) / 36.f, 0.f, 1.f);
    float silver = std::clamp((age - 44 + 9 * signedBand(0)) / 28.f, 0.f, 1.f);
    // Preserve the full beards painted into Cast::head. The extra ink
    // varies between a soft jaw shadow, a moustache and a shorter beard.
    float beard = design % 2 && age >= 22 ? float((seed >> 4) % 5) : 0;
    return {silver, signedBand(8), beard, maturity,
            signedBand(12), signedBand(16), .62f * signedBand(20) + .63f * maturity,
            .115f * signedBand(24), .064f * signedBand(28)};
}

inline float stance(const Animation& motion, float lean)
{
    if (motion.clip != Clip::Idle && motion.clip != Clip::Walk && motion.clip != Clip::StandTalk)
        return 0;
    return lean * (1 - motion.reach) * (1 - motion.stairs) * (1 - motion.walk * .65f);
}
}
