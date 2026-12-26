#pragma once
#include "Life.h"
#include "Palette.h"
#include "InterfaceArt.h"

namespace Dhaka::Ui
{
inline constexpr const char* names[] = {"Maya", "Rafi"};
inline constexpr const char* activities[] = {"At home",  "Sleeping", "School",     "Working",
                            "Shopping", "Visiting", "Travelling", "Eating"};
inline constexpr const char* tasks[] = {"Make dal and rice",    "Power nap",       "Sleep",
                       "Take a shower",        "Read a novel",    "Listen to music",
                       "Design commission",    "Practice design", "Chat together",
                       "Share egg fried rice", "Call a friend",   "Outing",
                       "Tend the garden",      "Delivery"};
inline string busStatus(const Bus& service, bool aboard = false)
{
    const auto& driver = service.driver;
    if (driver.dwell > 0)
        return "Boarding passengers";
    string rate = to_string(int(std::round(driver.velocity * 3.6f))) + " km/h";
    switch (driver.brake)
    {
    case Brake::BlockedExit: return rate + "   /   Exit blocked";
    case Brake::Queue: return rate + "   /   In traffic";
    case Brake::Signal: return rate + "   /   Traffic light";
    case Brake::Junction: return rate + "   /   Giving way";
    case Brake::Pedestrian: return rate + "   /   Crossing";
    case Brake::Stop: return rate + "   /   Arriving";
    case Brake::Weather: return rate + "   /   Weather delay";
    default:
        int count = service.riders + int(aboard);
        return rate + "   /   " + to_string(count) + (count == 1 ? " rider" : " riders");
    }
}
inline string timeOf(int m)
{
    m = (m + 1440) % 1440;
    return to_string(m / 60) + (m % 60 < 10 ? ":0" : ":") + to_string(m % 60);
}
constexpr int ink = Palette::Ink, teal = Palette::Bottle, mint = Palette::Mint;
constexpr int paper = Palette::Cream, gold = Palette::Mango;

inline constexpr const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
inline constexpr const char* needs[] = {"Food", "Energy", "Clean", "Social", "Fun"};

struct Canvas
{
    GameUI& game;
    float x = 0, y = 0;
    Box scaled(Box b) const
    {
        float u = game.ui;
        return {(b.X + x) * u, (b.Y + y) * u, b.W * u, b.H * u};
    }
    void rect(Box b, int color, int alpha = 255, float radius = 12) const
    {
        game.labels.push_back({scaled(b), rgb(color, alpha), 0, radius * game.ui});
    }
    void label(Box b, string text, float size = 18, int color = ink, bool mid = false) const
    {
        game.labels.push_back({scaled(b), rgb(color), 0, 0, size * game.ui, int(mid), 0, {}, std::move(text)});
    }
    void image(Box b, int texture, Box uv = {0, 0, 1, 1}) const
    {
        game.labels.push_back({scaled(b), rgb(0xffffff), 0, 0, 0, 0, texture, uv});
    }
    void line(V2 a, V2 b, float width, int color) const
    {
        V2 d = b - a;
        float length = d.length();
        if (length < .01f)
            return;
        Box area{(a.X + b.X - length) * .5f, (a.Y + b.Y - width) * .5f, length, width};
        game.labels.push_back({scaled(area), rgb(color), std::atan2(d.Y, d.X) / Rad});
    }
    void hit(Box b, std::function<void()> fn) const
    {
        game.hits.push_back({scaled(b), std::move(fn)});
    }
    void icon(float left, float top, float size, Icon art) const
    {
        int i = int(art);
        image({left, top, size, size}, InterfaceAtlas, {(i % 6) / 6.f, 1 - (i / 6 + 1) / 7.f, 1.f / 6, 1.f / 7});
    }
    void bangla(float right, float top, Icon art) const
    {
        int i = int(art);
        image({right - 112, top, 112, 28}, InterfaceAtlas, {(i % 3) / 3.f, (5 - i / 3) / 14.f, 1.f / 3, 1.f / 14});
    }
    void sheet(Box b) const
    {
        rect({b.X - 3, b.Y + 5, b.W + 6, b.H + 4}, ink, 95, 28);
        rect(b, 0xfffdf6, 255, 26);
        rect({b.X + 4, b.Y + 4, b.W - 8, b.H - 8}, paper, 255, 22);
    }
    void heading(Box b, string text, Icon art, float size = 25) const
    {
        icon(b.X, b.Y, b.H, art);
        label({b.X + b.H + 8, b.Y, b.W - b.H - 8, b.H}, std::move(text), size);
    }
    void pin(V2 tip, float size) const
    {
        icon(tip.X - size * .5f, tip.Y - size * .94f, size, Icon::Pin);
    }
    void button(Box b, string text, std::function<void()> fn, bool hot = false, float inset = 0) const
    {
        const float radius = std::min(15.f, b.H * .38f);
        rect(b, hot ? Palette::Chai : 0x87b9aa, 255, radius);
        rect({b.X + 1, b.Y + 1, b.W - 2, b.H - 4}, hot ? gold : 0xf7fffa, 255, radius - 1);
        hit(b, std::move(fn));
        label({b.X + 6 + inset, b.Y, b.W - 12 - inset, b.H - 2}, std::move(text), 17, hot ? ink : teal, true);
    }
    void iconButton(Box b, Icon art, string text, std::function<void()> fn, bool hot = false) const
    {
        button(b, std::move(text), std::move(fn), hot, b.H - 5);
        icon(b.X + 7, b.Y + 4, b.H - 10, art);
    }
};
} // namespace Dhaka::Ui
