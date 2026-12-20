#include "HudCanvas.h"

namespace Dhaka
{
int GameUI::nearestClub() const
{
    const auto& a = game.avatar;
    V2 origin = a.inside ? game.household.profile.entrance : a.previewing ? a.streetPosition : a.center;
    int nearest = -1;
    float best = 1e30f;
    for (int i = 0; i < int(game.city.places.size()); ++i)
    {
        const auto& place = game.city.places[i];
        if (place.kind != "district")
            continue;
        V2 delta = place.spawn - origin;
        if (delta.dot(delta) < best)
        {
            best = delta.dot(delta);
            nearest = i;
        }
    }
    return nearest;
}

int GameUI::clubWait(int guest) const
{
    const auto& pop = game.population;
    auto it = pop.met.find({game.household.selected, guest});
    if (it == pop.met.end() || it->second.exchanged < 0 || guest == pop.dinner.guest)
        return -1;
    const auto& p = pop.people[guest];
    int travel = 5 + int((p.seat[0] - game.avatar.center).length() / Units / 250);
    // Find a gap for both journeys and the match within the next two hours.
    int now = game.sim.clock % 1440;
    for (int wait = travel; wait <= 120; wait += 5)
    {
        int leave = now + wait - travel, back = now + wait + Match::Minutes + travel;
        if (back >= 1440)
            break;
        if (leave < p.wake || (!p.nights && back > p.bed))
            continue;
        bool busy = false;
        for (auto v : {p.previous, p.first, p.second})
            busy |= v.route && leave < v.end() && back > v.start;
        if (!busy)
            return wait;
    }
    return -1;
}

void GameUI::joinMatch(int guest)
{
    auto& home = game.household;
    int club = nearestClub();
    if (panel != Panel::Recreation || !home.solo() || !game.avatar.onFoot() || club < 0 ||
        (game.city.places[club].spawn - game.avatar.center).length() > Match::Radius ||
        home.family[home.selected].current())
        return;
    int wait = guest < 0 ? 0 : clubWait(guest);
    if (wait < 0)
        return;
    // Commit the advertised time on joining, even when the player leaves early.
    for (int i = 0; i < wait + Match::Minutes; ++i)
    {
        game.updateExposure(1, i >= wait && match.sport == Match::Carrom);
        game.minute(true, home.selected);
    }
    game.population.updatePeople();
    game.population.nearby.clear();
    game.transport.traffic.clear();
    game.transport.refreshIn = 0;
    match.start(match.sport, guest, weatherSeed(game.sim.clock + guest + 1));
    open(Panel::Match);
}

void GameUI::updateMatch(float dt)
{
    if (match.phase == Match::Finished)
        return;
    match.advance(dt);
    if (match.phase != Match::Finished)
        return;
    auto& home = game.household;
    auto& record = home.sports[match.sport];
    ++record.played;
    record.won += match.score > match.rival;
    auto& member = home.family[home.selected];
    member.energy -= match.sport == Match::Carrom ? 1 : 5;
    member.joy += match.score > match.rival ? 18 : 12;
    member.social += match.guest < 0 ? 4 : 12;
    member.clamp();
    if (match.guest >= 0)
    {
        auto& memory = game.population.met.at({home.selected, match.guest});
        ++memory.games;
        memory.affinity = std::min(100, memory.affinity + 6);
        game.population.people[match.guest].life.feel(8, -6);
    }
    game.notices.sound("chime");
}

namespace
{
using namespace Ui;
constexpr int coral = 0xf45b48, white = 0xfffceb, jade = 0x227967;

void disc(Canvas c, V2 p, float r, int colour)
{
    c.rect({p.X - r, p.Y - r, 2 * r, 2 * r}, colour, 255, r);
}

void carromBoard(Canvas c, const Match& m)
{
    constexpr int wood = 0xf3cf94, frame = 0x672f27;
    c.rect({0, 0, 500, 500}, frame, 255, 26);
    c.rect({10, 10, 480, 480}, 0x904735, 255, 19);
    c.rect({20, 20, 460, 460}, ink, 255, 14);
    c.rect({26, 26, 448, 448}, wood);
    for (float r : {67.f, 64.f, 57.f, 55.f, 22.f, 19.f})
        disc(c, {250, 250}, r, r == 67 || r == 57 || r == 22 ? frame : wood);
    for (float angle : {0.f, 90.f, 180.f, 270.f})
    {
        V2 f = forward(angle), base = V2{250, 250} + f * 164;
        for (float n : {-1.f, 1.f})
        {
            V2 side = f.side() * n;
            V2 end = base + side * 150;
            c.line(base + f * (13 * n) + side * 150, base + f * (13 * n) - side * 150, 2, frame);
            disc(c, end, 14, frame);
            disc(c, end, 11, coral);
        }
        V2 diag = forward(angle + 45);
        c.line(V2{250, 250} + diag * 115, V2{250, 250} + diag * 248, 2, frame);
        disc(c, V2{250, 250} + diag * 115, 5, frame);
        disc(c, V2{250, 250} + (f + f.side()) * 222, 24, ink);
    }
    if (m.phase == Match::Ready)
    {
        // Preview the first contact only. Other coins and cushions can
        // change the indicated direction after impact.
        V2 start = m.pieces[0].pos, dir = (m.aim - start).unit();
        float distance = 700;
        V2 coin{};
        for (size_t i = 1; i < m.pieces.size(); ++i)
        {
            const auto& piece = m.pieces[i];
            V2 delta = piece.pos - start;
            float side = delta.dot(dir.side()), along = delta.dot(dir);
            if (piece.pocketed || along <= 0 || std::abs(side) >= 28)
                continue;
            float contact = along - std::sqrt(28 * 28 - side * side);
            if (contact < distance)
            {
                distance = contact;
                coin = piece.pos;
            }
        }
        auto guide = [&](V2 origin, V2 direction, float length, int colour)
        {
            for (float s = 20; s < length; s += 10)
            {
                V2 point = origin + direction * s;
                if (!Box{30, 30, 440, 440}.contains(point))
                    break;
                disc(c, point, 2.5f, colour);
            }
        };
        guide(start, dir, distance, teal);
        if (distance < 700)
            guide(coin, (coin - (start + dir * distance)).unit(), 140, frame);
    }
    for (int i = 0; i < int(m.pieces.size()); ++i)
    {
        auto& piece = m.pieces[i];
        if (piece.pocketed)
            continue;
        float r = i ? 12 : 16;
        int colour = !i ? teal : i == 1 ? coral : i % 2 ? white : ink;
        disc(c, piece.pos + V2{0, 2}, r, frame);
        disc(c, piece.pos, r, colour);
        disc(c, piece.pos, r - 4, i > 1 && i % 2 ? 0xc79152 : gold);
        disc(c, piece.pos, r - 6, colour);
    }
}

void court(Canvas c, const Match& m)
{
    bool cricket = m.sport == Match::Cricket;
    c.rect({0, 0, 500, 500}, jade, 255, 21);
    if (cricket)
    {
        // Stripes follow the boundary instead of covering the fielders.
        for (int i = 0; i < 160; ++i)
        {
            float y = (i - 79.5f) * 3;
            float half = std::sqrt(240 * 240 - y * y);
            c.rect({250 - half, 250 + y - 1.5f, 2 * half, 3}, i / 16 % 2 ? 0x439767 : 0x39895d, 255, 0);
        }
        for (int i = 0; i < 120; ++i)
            c.line(V2{250, 250} + forward(3.f * i) * 236, V2{250, 250} + forward(3.f * (i + 1)) * 236, 3, mint);
        for (V2 p : {V2{128, 93}, V2{365, 109}, V2{66, 165}, V2{438, 184},
                     V2{60, 296}, V2{431, 296}, V2{337, 61}, V2{156, 255}, V2{343, 228}})
        {
            c.rect({p.X - 15, p.Y - 5, 30, 12}, coral, 255, 6);
            disc(c, p, 10, ink);
            disc(c, p + V2{0, 3}, 6, coral);
        }
        c.rect({200, 54, 100, 402}, 0xccab74, 255, 4);
        for (float y : {102.f, 418.f})
        {
            c.rect({188, y, 124, 3}, white);
            for (float x : {239.f, 250.f, 261.f})
                c.rect({x, y - 22, 5, 23}, ink);
        }
    }
    else
    {
        c.rect({42, 24, 416, 452}, white);
        c.rect({46, 28, 408, 444}, 0x286d89, 255, 4);
        for (float x : {66.f, 431.f})
            c.rect({x, 26, 3, 448}, white);
        for (float y : {60.f, 184.f, 313.f, 436.f})
            c.rect({42, y, 414, 3}, white);
        for (float y : {26.f, 314.f})
            c.rect({249, y, 3, 160}, white);
        c.rect({33, 234, 434, 31}, ink, 178, 0);
        for (float x = 36; x < 466; x += 9)
            c.rect({x, 234, 1, 31}, mint, 130, 0);
        c.rect({33, 234, 434, 4}, white);
    }
    bool active = m.phase == Match::Incoming;
    bool hit = active && m.ball().Y >= 338;
    c.rect({64, 338, 372, 104}, ink, hit ? 200 : 134, 12);
    for (int i = 0; i < 3; ++i)
    {
        float x = Match::laneX(i);
        bool target = active && (!cricket || m.lane == i);
        c.rect({x - 55, 387, 110, hit && target ? 7.f : 4.f}, target ? gold : white);
        // Keep lane numbers outside the path of diagonal deliveries.
        float badge = x + (i == 2 || (i == 1 && active && m.from.X < x) ? 40 : -40);
        disc(c, {badge, 359}, 13, target ? gold : ink);
        c.label({badge - 15, 344, 30, 30}, to_string(i + 1), 18, target ? ink : white, true);
    }
    auto athlete = [&](float x, float y, int colour, float side)
    {
        V2 p{x, y};
        disc(c, p + V2{1, 5}, 18, ink);
        c.rect({x - 23, y - 9, 46, 21}, colour, 255, 10);
        disc(c, p, 13, ink);
        disc(c, p + V2{0, -4 * side}, 9, colour);
        V2 hand = p + V2{18, -8 * side}, tip = hand + V2{14, -25 * side};
        if (!cricket || side > 0)
            c.line(hand, tip, 5, ink);
        if (!cricket)
        {
            disc(c, tip, 12, white);
            disc(c, tip, 9, teal);
        }
        else if (side > 0)
            c.line(hand + V2{5, -9}, tip, 10, white);
    };
    athlete(m.opponent, 67, coral, -1);
    athlete(m.player, 431, gold, 1);
    if (active || m.phase == Match::Return)
    {
        V2 p = m.ball();
        disc(c, p + V2{3, 6}, 10, ink);
        if (!cricket)
        {
            V2 tail = (m.from - m.to).unit() * 23;
            c.line(p + tail - V2{7, 0}, p, 5, white);
            c.line(p + tail + V2{7, 0}, p, 5, white);
        }
        disc(c, p, 11, white);
        disc(c, p, 8, cricket ? 0xbf2936 : coral);
    }
}
} // namespace

void GameUI::drawMatch()
{
    using namespace Ui;
    const float w = game.scene.screen.X / ui, h = game.scene.screen.Y / ui;
    Canvas{*this}.rect({0, 0, w, h}, 0x04191f, 179, 0);
    Canvas field{*this, w / 2 - 455, h / 2 - 250};
    Canvas c{*this, field.x + 532, field.y};
    field.rect({-20, -20, 950, 540}, ink, 255, 28);
    const auto& m = match;
    bool cricket = m.sport == Match::Cricket, carrom = m.sport == Match::Carrom;
    if (carrom)
    {
        carromBoard(field, m);
        field.hit({26, 26, 448, 448}, [this, field]() { match.aimAt(game.press * (1 / ui) - V2{field.x, field.y}); });
    }
    else
        court(field, m);
    auto line = [&](float y, string text, int colour = mint, float size = 17)
    {
        c.label({0, y, 362, 30}, std::move(text), size, colour);
    };
    line(2, game.city.places[nearestClub()].name + "   /   Sports club", mint);
    c.label({0, 34, 364, 48}, Match::Names[m.sport], 36, white);
    for (int i = 0; i < 2; ++i)
    {
        float x = i * 185.f;
        c.rect({x, 96, 175, 89}, i ? 0x324d52 : teal, 255, 14);
        c.label({x + 10, 102, 155, 30}, !i ? "You" : m.guest < 0 ? "Local player" :
            game.population.people[m.guest].name, 17, white, true);
        c.label({x + 10, 131, 155, 48}, to_string(i ? m.rival : m.score), 34, i ? white : gold, true);
    }
    line(196, cricket ? to_string(6 - m.turns) + " balls left   /   " + to_string(2 - m.wickets) + " wickets left" :
         carrom ? "Round " + to_string(std::min(5, 1 + m.turns / 2)) + " of 5   /   Red is worth 2" :
         "First to 3   /   Rally " + to_string(m.rally), white, 20);
    if (m.phase == Match::Finished)
    {
        line(246, m.score > m.rival ? "You won!" : m.score == m.rival ? "Draw" : "You lost", gold, 26);
        line(294, m.guest >= 0 ? "Fun and social up   /   +6 affinity" : "Fun and social up");
        c.button({0, 372, 360, 53}, "Back to club", [this]() { open(Panel::Recreation); }, true);
    }
    else
    {
        if (carrom)
        {
            line(241, "Click the lower baseline to move.");
            line(270, "Click to aim. Brown dots predict the hit.");
            line(299, "Pocket any coin. Striker foul costs 1.");
            if (m.phase == Match::Ready)
            {
                for (int i = 0; i < 3; ++i)
                {
                    float power = .7f + i * .3f;
                    c.button({i * 123.f, 347, 114, 39}, i == 0 ? "Soft" : i == 1 ? "Medium" : "Hard",
                        [this, power]() { match.power = power; }, m.power == power);
                }
                c.button({0, 398, 360, 47}, "Strike   /   Space", [this]() { match.play(); }, true);
            }
            else
                line(367, m.phase == Match::Break ? m.feedback : m.turns % 2 ? "Opponent shooting" : "Your shot", gold, 22);
        }
        else
        {
            line(241, cricket ? "Score 12 runs to win the chase." : "Aim away from your opponent.");
            line(270, cricket ? "Swing as the ball crosses the gold line." : "Return as the shuttle crosses the line.");
            line(299, cricket ? "Press 1, 2 or 3 to match its lane." : "Press 1, 2 or 3 to aim your return.");
            if (m.phase == Match::Incoming)
                for (int i = 0; i < 3; ++i)
                    c.button({123.f * i, 390, 114, 50}, i == 0 ? "1   Left" : i == 1 ? "2   Centre" : "3   Right",
                        [this, i]() { match.swing(i); }, m.ball().Y >= 338);
            else
            {
                line(342, m.feedback, gold, 22);
                if (m.phase == Match::Ready)
                    c.button({0, 390, 360, 50}, cricket ? "Face ball   /   Space" : "Start rally   /   Space",
                        [this]() { match.play(); }, true);
            }
        }
    }
    c.button({0, 457, 360, 39}, "Leave   /   Esc", [this]() { open(Panel::None); });
}
} // namespace Dhaka
