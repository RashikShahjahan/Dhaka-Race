#pragma once
#include "LifeTypes.h"

namespace Dhaka::Serving
{
// Metres on the standing rig. The inside fingers lie side by side under
// the flat foot of the saucer. Their pads sit 3 cm above the wrist pivot.
constexpr float Reach = .506f, Palm = .105f, Side = .044f, Thickness = .030f;
constexpr float Meet = .95f, Release = 1.26f;

inline float smooth(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

inline float visible(float beat)
{
    return smooth((beat - .30f) / .18f) * smooth((1.97f - beat) / .18f);
}

inline void pose(Animation& state, float beat, bool seller, float plane, float scale)
{
    // Turn the palm up before taking any weight. Bring the empty hand
    // in below the rim and withdraw it the same way after the exchange.
    const float start = seller ? 0.f : .32f, end = seller ? 1.65f : 1.97f;
    state.reach = smooth((beat - start) / .30f) * smooth((end + .30f - beat) / .30f);
    const float lift = start + .30f;
    const float approach = smooth((beat - lift) / (Meet - lift));
    const float withdraw = smooth((beat - Release) / (end - Release));
    const float away = 1 - approach + withdraw;
    const float wrist = (plane - state.origin.Y) / scale - Thickness;
    const float lower = seller ? withdraw : 1 - approach;
    state.hand = {Side + .105f * away, wrist - .08f * (away + lower), -Reach + .26f * away};
    // Lean a little further for a shorter partner or a change in paving.
    state.lean = (.11f + .17f * smooth((1.13f - wrist) / .13f)) * state.reach;
}
}
