#pragma once
#include "Life.h"
#include "Palette.h"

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
    void button(Box b, string text, std::function<void()> fn, bool hot = false) const
    {
        rect(b, hot ? gold : teal);
        hit(b, std::move(fn));
        label({b.X + 6, b.Y, b.W - 12, b.H}, std::move(text), 17, hot ? ink : paper, true);
    }
};
} // namespace Dhaka::Ui
