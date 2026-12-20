#include "Match.h"

namespace Dhaka
{
void Match::start(Sport choice, int id, uint32_t randomSeed)
{
    *this = {};
    sport = choice;
    guest = id;
    seed = randomSeed;
    if (sport == Cricket)
        rival = 11; // Last over of a chase
    if (sport == Carrom)
    {
        placeStriker(250);
        pieces[1].pos = aim;
        for (int i = 0; i < 6; ++i)
            pieces[i + 2].pos = aim + forward(60.f * i) * 25;
    }
}

void Match::serve()
{
    seed = seed * 1664525u + 1013904223u;
    lane = (seed >> 16) % 3;
    progress = 0;
    phase = Incoming;
    from = {opponent, 75};
    to = {laneX(lane), 442};
    duration = (sport == Cricket ? 1.55f : std::max(.84f, 1.45f - rally * .09f)) + (seed % 5) * .09f;
    feedback.clear();
}

void Match::endTurn(string result)
{
    ++turns;
    feedback = std::move(result);
    progress = 0;
    phase = Break;
    duration = 1.25f;
}

void Match::swing(int target)
{
    if (phase != Incoming)
        return;
    V2 contact = ball();
    float error = std::abs(contact.Y - 390);
    bool miss = error > 52 || (sport == Cricket && target != lane);
    if (miss)
    {
        if (sport == Cricket)
            ++wickets;
        else
            ++rival;
        endTurn(error > 52 ? "Too early" : "Wrong lane");
        return;
    }
    player = laneX(lane);
    from = contact;
    progress = 0;
    phase = Return;
    if (sport == Cricket)
    {
        int runs = error < 11 ? 6 : error < 26 ? 4 : error < 40 ? 2 : 1;
        score += runs;
        feedback = runs == 6 ? "Six!" : runs == 4 ? "Four!" : to_string(runs) + (runs == 1 ? " run" : " runs");
        to = {laneX(target) + (target - 1) * 85, 320.f - 46 * runs};
        duration = .55f;
    }
    else
    {
        ++rally;
        to = {laneX(target), 75};
        // A well-timed smash gives the other player less time to cover the court.
        duration = .48f + .011f * error;
        feedback = error < 17 ? "Smash" : "Clear";
    }
}

void Match::play()
{
    if (phase != Ready)
        return;
    if (sport != Carrom)
    {
        serve();
        return;
    }
    pieces[0].velocity = (aim - pieces[0].pos).unit() * (940 * power);
    captured = 0;
    progress = 0;
    phase = Rolling;
    feedback.clear();
}

void Match::placeStriker(float x)
{
    float y = turns % 2 ? 86 : 414;
    x = std::clamp(x, 100.f, 400.f);
    // Find the nearest free spot on the baseline after a rebound.
    for (float offset = 0; offset <= 300; offset += 2)
        for (float side : {-1.f, 1.f})
        {
            V2 point{x + offset * side, y};
            if (point.X >= 100 && point.X <= 400 &&
                std::none_of(pieces.begin() + 1, pieces.end(), [point](const Piece& p)
                { return !p.pocketed && (p.pos - point).length() < 29; }))
            {
                pieces[0] = {point};
                return;
            }
        }
}

void Match::aimAt(V2 point)
{
    if (phase != Ready || sport != Carrom)
        return;
    if (std::abs(point.Y - 414) < 22)
        placeStriker(point.X);
    else
        aim = point;
}

void Match::computerShot()
{
    // Aim at the striker centre needed for a direct pot. Prefer a straight
    // approach from the far baseline, allowing for a little aiming error.
    float best = -10;
    V2 goal{};
    float start = 250;
    for (size_t i = 1; i < pieces.size(); ++i)
        if (!pieces[i].pocketed)
            for (float x : {26.f, 474.f})
                for (float y : {26.f, 474.f})
                {
                    V2 coin = pieces[i].pos;
                    V2 normal = (V2{x, y} - coin).unit();
                    V2 contact = coin - normal * 28;
                    float base = std::clamp(contact.X - (contact.Y - 86) * normal.X /
                        (std::abs(normal.Y) < .01f ? .01f : normal.Y), 100.f, 400.f);
                    V2 path = contact - V2{base, 86};
                    float value = path.unit().dot(normal) - path.length() / 3000;
                    if (value > best)
                    {
                        best = value;
                        start = base;
                        goal = contact;
                    }
                }
    placeStriker(start);
    seed = seed * 1664525u + 1013904223u;
    aim = goal + V2{float(int(seed >> 28) - 7), 0};
    power = .91f;
    phase = Ready;
    play();
}

void Match::slide(float dt)
{
    // Short steps keep the fastest striker from tunnelling through a coin.
    for (int i = 0; i < int(pieces.size()); ++i)
    {
        auto& a = pieces[i];
        if (a.pocketed)
            continue;
        float speed = a.velocity.length();
        a.pos = a.pos + a.velocity * dt;
        a.velocity = a.velocity.unit() * std::max(0.f, speed - 380 * dt);
        V2 corner{a.pos.X < 250 ? 26.f : 474.f, a.pos.Y < 250 ? 26.f : 474.f};
        if ((a.pos - corner).length() < 24)
        {
            a.pocketed = true;
            if (i)
                captured += i == 1 ? 2 : 1;
            continue;
        }
        float radius = i ? 12 : 16;
        auto cushion = [radius](float& pos, float& v)
        {
            float limit = std::clamp(pos, 26 + radius, 474 - radius);
            if ((pos - limit) * v > 0)
                v *= -.77f;
            pos = limit;
        };
        cushion(a.pos.X, a.velocity.X);
        cushion(a.pos.Y, a.velocity.Y);
        for (int j = 0; j < i; ++j)
        {
            auto& b = pieces[j];
            V2 d = a.pos - b.pos;
            float overlap = radius + (j ? 12 : 16) - d.length();
            if (b.pocketed || overlap <= 0)
                continue;
            V2 n = d.unit();
            a.pos = a.pos + n * (overlap * .5f);
            b.pos = b.pos - n * (overlap * .5f);
            float impulse = std::max(0.f, (b.velocity - a.velocity).dot(n)) * .94f;
            a.velocity = a.velocity + n * impulse;
            b.velocity = b.velocity - n * impulse;
        }
    }
    for (const auto& p : pieces)
        if (!p.pocketed && p.velocity.length() > .01f)
            return;
    auto& total = turns % 2 ? rival : score;
    bool foul = pieces[0].pocketed;
    int points = captured - int(foul);
    total = std::max(0, total + points);
    endTurn(string(turns % 2 ? "Opponent" : "You") + (foul ? "   /   Striker foul" : "") +
            (points > 0 ? "   +" : "   ") + to_string(points));
}

void Match::advance(float dt)
{
    if (phase == Rolling)
    {
        // Carry fractional steps across frames. Rounding each frame separately
        // changes the break and even which coins fall at different refresh rates.
        progress += dt * 240;
        while (progress >= 1 && phase == Rolling)
        {
            progress -= 1;
            slide(1.f / 240);
        }
        return;
    }
    if (phase == Ready || phase == Finished)
        return;
    float elapsed = std::min(dt, (1 - progress) * duration);
    progress = std::min(1.f, progress + dt / duration);
    if (phase == Return && sport == Badminton)
        opponent += std::clamp(to.X - opponent, -260 * elapsed, 260 * elapsed);
    if (progress < 1)
        return;
    if (phase == Incoming)
    {
        if (sport == Cricket)
            ++wickets;
        else
            ++rival;
        endTurn(sport == Cricket ? "Bowled!" : "Shuttle down");
    }
    else if (phase == Return)
    {
        if (sport == Cricket)
            endTurn(feedback);
        else if (std::abs(to.X - opponent) > 38)
        {
            ++score;
            endTurn("Winner!");
        }
        else
            serve();
    }
    else if ((sport == Cricket && (turns == 6 || wickets == 2 || score > rival)) ||
             (sport == Badminton && std::max(score, rival) >= 3) ||
             (sport == Carrom && (turns == 10 || std::all_of(pieces.begin() + 1, pieces.end(),
                 [](const Piece& p) { return p.pocketed; }))))
        phase = Finished;
    else if (sport == Carrom && turns % 2)
        computerShot();
    else
    {
        phase = Ready;
        if (sport == Carrom)
        {
            placeStriker(250);
            aim = {250, 250};
            power = 1;
        }
        player = opponent = 250;
        rally = 0;
    }
}
} // namespace Dhaka
