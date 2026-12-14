#pragma once
#include "../DhakaLife/Life.h"

namespace Dhaka
{
namespace
{
struct Joint
{
    V3 x, y, z, offset;
    V3 rotate(V3 v) const { return x * v.X + y * v.Y + z * v.Z; }
    V3 point(V3 v) const { return rotate(v) + offset; }
};
using Pose = std::array<Joint, 16>;
// Studio mesh bind positions in metres. Characters face -Z and the Y axis is up.
constexpr V3 bind[] = {{0, .925f, 0},     {0, 1.04f, 0},     {0, 1.48f, 0},     {0, 1.614f, -.107f},
                       {-.187f, 1.394f, 0}, {.187f, 1.394f, 0}, {-.187f, 1.082f, .013f}, {.187f, 1.082f, .013f},
                       {-.187f, .824f, -.014f}, {.187f, .824f, -.014f}, {-.093f, .925f, 0}, {.093f, .925f, 0},
                       {-.093f, .51f, -.013f}, {.093f, .51f, -.013f}, {-.093f, .089f, 0}, {.093f, .089f, 0}};
constexpr int parent[] = {-1, 0, 1, 2, 1, 1, 4, 5, 6, 7, 0, 0, 10, 11, 12, 13};
constexpr float tau = 360 * Rad;

float wrap(float t) { return t - std::floor(t); }
float ease(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
V3 unit(V3 v) { return v * (1 / std::sqrt(std::max(.000001f, v.dot(v)))); }
V3 cross(V3 a, V3 b)
{
    return {a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X};
}
void pitch(Joint& j, float angle)
{
    float c = std::cos(angle), s = std::sin(angle);
    V3 y = j.y * c + j.z * s;
    j.z = j.z * c - j.y * s;
    j.y = y;
}
void turn(Joint& j, float angle)
{
    float c = std::cos(angle), s = std::sin(angle);
    V3 x = j.x * c - j.z * s;
    j.z = j.z * c + j.x * s;
    j.x = x;
}

// Solve the thigh and shin in the sagittal plane. The small angles at rest
// account for the forward bend already present in the bind pose.
void leg(Pose& pose, int side, float forward, float drop, float toe, float lateral = 0)
{
    constexpr float upper = .415204f, lower = .421201f;
    float sway = std::atan2(lateral, drop);
    drop = std::hypot(drop, lateral);
    float d = std::clamp(std::hypot(forward, drop), .05f, upper + lower - .0001f);
    float line = std::atan2(forward, drop);
    auto bend = [&](float a, float b)
    {
        return std::acos(std::clamp((a * a + d * d - b * b) / (2 * a * d), -1.f, 1.f));
    };
    for (int i : {10, 12, 14})
    {
        float a = i == 14 ? 0.f : sway;
        pose[i + side] = {{std::cos(a), std::sin(a), 0}, {-std::sin(a), std::cos(a), 0}, {0, 0, 1}, {}};
    }
    pitch(pose[10 + side], line + bend(upper, lower) - .0313f);
    pitch(pose[12 + side], line - bend(lower, upper) + .0309f);
    pitch(pose[14 + side], toe);
    turn(pose[14 + side], (side ? -5 : 5) * Rad);
}

constexpr float stride = 1.32f;
void gait(Pose& pose, V3& hips, float phase)
{
    float wave = std::sin(tau * phase);
    hips = {-.016f * std::cos(tau * phase), .914f - .071f * wave * wave, 0};
    for (int i = 0; i < 2; ++i)
    {
        // Constant backward speed on contact. Match that velocity at both
        // ends of the returning foot's arc so the ankle never snaps back.
        float t = wrap(phase + .25f + .5f * i);
        float swing = std::max(0.f, 2 * t - 1);
        float lift = std::sin(180 * Rad * swing);
        float reach = stride * (.25f - t + ease(swing));
        float height = .089f + .115f * lift * lift;
        // Counter both the side-to-side weight shift and the hip's yaw.
        V3 socket = hips + pose[0].rotate(bind[10 + i] - bind[0]);
        leg(pose, i, reach + socket.Z, socket.Y - height, -.24f * lift * lift, bind[10 + i].X - socket.X);
    }
}

Pose sample(const Game& game, Clip clip, float phase, float time)
{
    Clip base = clip == Clip::Pedal ? Clip::Reach : clip >= Clip::StandTalk ? Clip::Idle : clip;
    float frame = 32 * (clip == Clip::Walk ? phase : wrap(time / tau));
    const V3* a = game.city.bones.data() + int(base) * 32 * 64;
    const V3* b = a + ((int(frame) + 1) % 32) * 64;
    a += int(frame) * 64;
    Pose out;
    for (auto& j : out)
    {
        auto next = [&]() { return mix(*a++, *b++, wrap(frame)); };
        j = {next(), next(), next(), next()};
    }
    V3 hips = out[0].point(bind[0]);
    float breath = std::sin(1.68f * time);
    if (clip == Clip::Walk)
        gait(out, hips, phase);
    else if (clip == Clip::Pedal)
    {
        hips.Y = .625f;
        for (int i = 0; i < 2; ++i)
        {
            float crank = tau * (phase + .5f * i);
            leg(out, i, .19f + .142f * std::sin(crank), .54f + .142f * std::cos(crank), -.12f * std::sin(crank));
        }
    }
    else if (base == Clip::Idle)
    {
        hips.Y -= .008f;
        for (int i = 0; i < 2; ++i)
            leg(out, i, i ? -.045f : .075f, hips.Y - .089f, 0, -hips.X);
    }

    pitch(out[1], .013f * breath);
    if (clip != Clip::Sleep)
    {
        float gaze = clip == Clip::Idle ? .19f : .055f;
        turn(out[2], gaze * std::sin(.91f * time) + .04f * std::sin(2.17f * time));
        pitch(out[2], .026f * breath);
    }
    if (clip == Clip::Talk || clip == Clip::StandTalk)
    {
        pitch(out[2], .08f * std::sin(4.3f * time));
        if (clip == Clip::StandTalk)
            for (int i = 0; i < 2; ++i)
            {
                float gesture = ease((std::sin(1.78f * time + i * 3.14f) - .08f) * 1.3f);
                pitch(out[4 + i], .38f * gesture);
                pitch(out[6 + i], 1.33f * gesture);
                pitch(out[8 + i], (1.55f + .2f * breath) * gesture);
            }
    }
    if (clip == Clip::Read)
    {
        // Follow the lines across the page and lift both forearms together.
        float scan = wrap(time * .44f);
        turn(out[2], .09f * (2 * ease(scan / .85f) - 2 * ease((scan - .85f) / .15f) - 1));
        pitch(out[2], -.19f + .035f * std::sin(2.4f * time));
        for (int i : {6, 7, 8, 9})
            pitch(out[i], .095f * breath);
    }

    // Component-space rotations, in seconds of the six-second activity loop.
    // Keep the feet planted and let the head lead the shoulders.
    const float t = phase * 6;
    auto pulse = [&](float start, float peak, float release, float end)
    {
        return ease((t - start) / (peak - start)) * (1 - ease((t - release) / (end - release)));
    };
    if (clip == Clip::Wave)
    {
        float lift = pulse(0, .39f, 1.1f, 1.58f);
        float sweep = std::sin((t - .39f) * 15) * pulse(.29f, .47f, 1.04f, 1.24f);
        pitch(out[5], .99f * lift);
        turn(out[5], -.58f * lift);
        pitch(out[7], 2.71f * lift);
        pitch(out[9], 2.95f * lift);
        for (int i : {7, 9})
        {
            float angle = (.13f + (i == 7 ? .23f : .41f) * sweep) * lift;
            auto& arm = out[i];
            V3 x = arm.x * std::cos(angle) + arm.y * std::sin(angle);
            arm.y = arm.y * std::cos(angle) - arm.x * std::sin(angle);
            arm.x = x;
        }
        pitch(out[2], -.13f * pulse(.12f, .31f, .34f, .57f));
    }
    else if (clip == Clip::CheckRoad)
    {
        float scan = pulse(0, .17f, .24f, .45f) - pulse(.25f, .49f, .64f, .91f)
                   + .76f * (pulse(1.5f, 1.85f, 2.2f, 2.6f) - pulse(3, 3.4f, 3.85f, 4.3f));
        turn(out[2], .94f * scan);
        turn(out[1], .21f * scan);
    }
    else if (clip == Clip::Browse)
    {
        float lean = pulse(0, .64f, 1.78f, 2.42f) + .7f * pulse(3, 3.8f, 4.7f, 5.6f);
        pitch(out[1], -.12f * lean);
        pitch(out[2], -.35f * lean);
        turn(out[2], .36f * lean * std::sin(3.35f * t));
    }
    else if (clip == Clip::Order)
    {
        float reach = pulse(.06f, .56f, 1.26f, 1.96f) + .84f * pulse(3, 3.46f, 4, 4.65f);
        pitch(out[5], .69f * reach);
        pitch(out[7], (1.6f + .16f * std::sin(8 * t)) * reach);
        pitch(out[9], 1.79f * reach);
        turn(out[7], .18f * reach);
        pitch(out[2], -.19f * pulse(.54f, .79f, .86f, 1.12f));
    }

    // Restore joint hierarchy after interpolating Studio samples.
    for (int i = 0; i < 16; ++i)
    {
        auto& j = out[i];
        if (i == 3)
        {
            j = out[2];
            float blink = ease(std::abs(std::remainder(time, 3.71f)) / .095f);
            j.y = j.y * (clip == Clip::Sleep ? .035f : .035f + .965f * blink);
        }
        else
        {
            j.x = unit(j.x);
            j.z = unit(cross(j.x, j.y));
            j.y = cross(j.z, j.x);
        }
        V3 anchor = i ? out[parent[i]].point(bind[i]) : hips;
        j.offset = anchor - j.rotate(bind[i]);
    }
    return out;
}
}
}
