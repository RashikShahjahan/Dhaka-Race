#include "Banasree.h"
#include "CastTraits.h"
#include "Pavement.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace Dhaka;
using Group = StreetGroup;

static void checkSchedule(Game& g, int index)
{
    const auto& group = g.scene.streetGroups[index];
    auto active = [&](int minute)
    {
        g.sim.clock = minute;
        return g.scene.groupActive(group);
    };
    g.sim.weather = {};
    assert(!active(1439));
    switch (group.kind)
    {
    case Group::Pupils:
    {
        const auto& pupil = g.population.people[group.source];
        assert(pupil.primary.category == "School");
        assert((g.city.nodes[pupil.primary.nodes.back()] * Units - group.centre).length() < 6);
        int bell = pupil.first.end() - pupil.first.travel;
        assert(!active(434) && active(435) && !active(510));
        assert(active(bell) && !active(bell + 25));
        assert(!active(5 * 1440 + 450) && !active(38 * 1440 + 450));
        break;
    }
    case Group::Office:
        assert(!active(509) && active(510) && !active(585) && active(990) && !active(1080));
        assert(!active(6 * 1440 + 535) && !active(38 * 1440 + 535));
        break;
    case Group::Guard:
        assert(active(360) && active(1319) && !active(1320));
        break;
    case Group::Adda:
    {
        assert(g.city.localStops.count(group.source) && !active(5 * 1440 + 765));
        assert(active(480) && !active(800));
        auto stock = g.shops.sold;
        for (const auto& stop : g.city.localStops.at(group.source))
        {
            if (!stop.tea)
                continue;
            const auto& door = g.city.guideDoor(stop);
            for (int item : g.city.shopAt(door.id, door.sign).stock)
                g.shops.sold[{door.id, door.sign, item}] = 5;
        }
        assert(!active(480));
        g.shops.sold = std::move(stock);
        break;
    }
    case Group::Cricket:
        assert(g.city.streets[group.source].width <= .49f && !g.city.streets[group.source].parkingSide);
        assert(!active(900) && active(5 * 1440 + 900) && active(960) && !active(1140));
        g.sim.weather.puddles = .5f;
        assert(!active(960));
        g.sim.weather = weatherAt(67210);
        assert(!active(970));
        break;
    case Group::Stroll:
        assert(!active(900) && active(1090) && !active(1300));
        g.sim.weather = weatherAt(71650);
        assert(!active(1090));
        break;
    }
}

static void checkMotion(Game& g, int index)
{
    auto& s = g.scene;
    const auto& group = s.streetGroups[index];
    g.avatar.center = group.centre + group.along.side() * 1.3f;
    g.sim.weather = {};
    int prop[] = {Satchel, Lanyard, GuardCap, TeaGlass, CricketBat, 0};
    int count = group.kind == Group::Guard ? 1 : 2;
    float high = 0, low = 1, distance = 0;
    V2 start{};
    V3 lastBall{};
    float lift = 0;
    float turn = 0;
    s.animationDt = .05f;
    for (int frame = 0; frame <= 520; ++frame)
    {
        s.seconds = frame * .05f;
        s.draws.clear();
        vector<V2> occupied;
        vector<PavementObstacle> obstacles;
        s.drawGroup(index, occupied, obstacles, count);
        assert(int(occupied.size()) == count);
        if (count == 2)
            assert((occupied[0] - occupied[1]).length() > .20f);
        if (!frame)
            start = occupied[0];
        distance = std::max(distance, (occupied[0] - start).length());
        int bodies = 0, props = 0;
        for (const auto& d : s.draws)
        {
            if (d.Id == TennisBall)
            {
                if (frame)
                {
                    V3 change = d.Origin - lastBall;
                    assert(change.dot(change) < .12f * .12f);
                }
                lastBall = d.Origin;
                high = std::max(d.Origin.Y, high);
                low = std::min(d.Origin.Y, low);
            }
            if (d.Id == CricketBat)
                turn = std::max(turn, std::abs(d.Y.flat().dot(group.along)));
            props += d.Id == prop[group.kind];
            if (!d.character)
                continue;
            assert(d.actorKey == ActorKey(Role::StreetLife, 2 * index + bodies));
            assert(g.city.streetHeight(d.Origin.flat()) == PavingHeight);
            assert(d.Cloth.A && d.Trim.A);
            bool youth = group.kind == Group::Pupils || group.kind == Group::Cricket;
            assert(youth ? d.castAge == 0 : d.castAge >= 21 && d.castAge <= 72);
            if (group.kind == Group::Pupils)
                assert(d.Y.Y < .17f && d.Cloth.R == s.draws.front().Cloth.R);
            if (group.kind == Group::Adda)
            {
                const auto& motion = s.animations.at(d.actorKey);
                assert(motion.reach == 1);
                if (motion.hand.Y > 1.05f)
                    assert(motion.speech == 0);
                lift = std::max(lift, motion.hand.Y);
            }
            ++bodies;
        }
        int expected = group.kind == Group::Stroll ? 0 : group.kind == Group::Cricket ? 1 : count;
        assert(bodies == count && props == expected);
        s.draws.clear();
        s.drawGroup(index, occupied, obstacles, 112);
        assert(s.draws.empty()); // A second group cannot occupy the same space.
    }
    if (group.kind == Group::Cricket)
    {
        assert(high > .43f && low > PavingHeight && low < .07f && turn > .14f);
        // Sample the exact instant of impact. Match the renderer's
        // six-centimetre wrist offset and the middle of the blade.
        s.seconds = 5.69f - (weatherSeed(group.source) % 67) % 4;
        vector<V2> occupied;
        vector<PavementObstacle> obstacles;
        s.drawGroup(index, occupied, obstacles, 2);
        const auto& hand = s.animations.at({Role::StreetLife, 2 * index + 1}).hand;
        auto found =
            std::find_if(s.draws.begin(), s.draws.end(), [](const Draw& d) { return d.Id == CricketBat; });
        assert(found != s.draws.end());
        const auto& bat = *found;
        float scale = bat.X.flat().length();
        V3 grip = bat.Origin + bat.X * hand.X + at(group.along * (hand.Z - .06f), hand.Y) * scale;
        V3 miss = grip - bat.Y * .52f - s.draws.back().Origin;
        assert(s.draws.back().Id == TennisBall && miss.dot(miss) < .000001f);
        // A pedestrian in the middle of the strip takes priority.
        s.draws.clear();
        occupied.clear();
        obstacles = {{group.centre, group.along, .08f, .08f}};
        s.drawGroup(index, occupied, obstacles, 2);
        assert(s.draws.empty());
    }
    if (group.kind == Group::Adda)
        assert(lift > 1.32f);
    if (group.kind == Group::Guard)
    {
        g.avatar.center = group.centre + group.along * .8f;
        vector<V2> occupied;
        vector<PavementObstacle> obstacles;
        s.drawGroup(index, occupied, obstacles, 1);
        assert(s.animations.at({Role::StreetLife, 2 * index}).clip == Clip::Wave);
    }
    if (group.kind == Group::Pupils || group.kind == Group::Office || group.kind == Group::Stroll)
        assert(distance > .8f);
    if (group.kind == Group::Pupils || group.kind == Group::Office)
    {
        g.sim.weather.rain = 1;
        vector<V2> occupied;
        vector<PavementObstacle> obstacles;
        s.drawGroup(index, occupied, obstacles, 2);
        assert(std::count_if(s.draws.begin(), s.draws.end(),
                             [](const Draw& d) { return d.Id >= 903 && d.Id <= 906; }) == 2);
    }
}

static void checkComposition(Game& g)
{
    auto& s = g.scene;
    std::set<int> colours[6], spacing[6];
    int pairs = 0;
    for (int i = 0; i < int(s.streetGroups.size()); ++i)
    {
        const auto& group = s.streetGroups[i];
        auto kind = group.kind;
        if (kind == Group::Guard || kind == Group::Cricket)
            continue;
        ++pairs;
        g.avatar.center = group.centre + group.along.side() * 1.3f;
        const bool tea = kind == Group::Adda;
        const float speed = kind == Group::Pupils ? .24f : kind == Group::Office ? .32f : .18f;
        const float leg = 2.f / speed;
        int fabric = 0;
        for (bool rain : {false, true})
            for (int frame = 0; frame <= 40; ++frame)
            {
                g.sim.weather.rain = rain ? 1 : 0;
                // Sample a complete outward leg, turn, return and second turn.
                float t = frame * (leg + .9f) / 20;
                s.seconds = 8 * (leg + .9f) - weatherSeed(group.source) % 67 + t;
                s.draws.clear();
                vector<V2> occupied;
                vector<PavementObstacle> obstacles;
                s.drawGroup(i, occupied, obstacles, 2);
                assert(occupied.size() == 2 && obstacles.size() == 2);
                const auto& first = s.draws.front();
                int dye = first.Cloth.R << 16 | first.Cloth.G << 8 | first.Cloth.B;
                if (!fabric)
                    fabric = dye;
                assert(dye == fabric);
                colours[kind].insert(dye);
                V2 gap = occupied[1] - occupied[0];
                spacing[kind].insert(int(1000 * std::abs(gap.dot(tea ? group.along : group.along.side())) + .5f));
                assert(gap.length() > .20f);
                V2 mid = (occupied[0] + occupied[1]) * .5f;
                float progress = std::min(1.f, (frame % 20) * (leg + .9f) / (20 * leg));
                float along = (frame / 20 == 1 ? -1 : 1) * (2 * progress - 1);
                assert((mid - group.centre - group.along * (tea ? 0.f : along)).length() < .001f);
                for (auto p : occupied)
                {
                    assert(g.city.streetHeight(p) == PavingHeight);
                    V2 delta = p - group.centre;
                    assert(std::abs(delta.dot(group.along)) + .086f <= (tea ? .265f : 1.325f) + .0001f);
                    assert(std::abs(delta.dot(group.along.side())) + .086f < (tea ? .1f : .23f));
                    if (tea)
                        for (const auto& stop : g.city.localStops.at(group.source))
                            if (stop.tea)
                                assert((p - stop.handoff).length() > .49f);
                }
            }
    }
    for (auto kind : {Group::Pupils, Group::Office, Group::Adda, Group::Stroll})
        assert(colours[kind].size() >= 4 && spacing[kind].size() >= 6);
    std::cout << "G32 checked " << pairs << " pairs in dry and wet conditions" << std::endl;
}

static void checkCadence(Game& g)
{
    auto& s = g.scene;
    s.animationDt = .05f;
    std::set<int> strides, shifts;
    for (int i = 0; i < 12; ++i)
    {
        ActorKey key{Role::Walker, i};
        s.animations.erase(key);
        auto sample = [&](float x, Clip clip)
        {
            s.draws.clear();
            s.actor(key, 4, at({x, 0}), -90, .195f, clip);
            return s.animations.at(key).phase;
        };
        float start = sample(0, Clip::Walk);
        float change = std::remainder(sample(.015f, Clip::Walk) - start, 1.f);
        assert(change > .05f && change < .065f);
        strides.insert(int(change * 10000));
        // Follow each foot through several contacts at the same path speed.
        // A different stride length must not slide the supporting shoe.
        int plants[2]{};
        for (int frame = 2; frame <= 60; ++frame)
        {
            const auto previous = s.animations.at(key).footing;
            sample(frame * .015f, Clip::Walk);
            const auto& track = s.animations.at(key).footing;
            assert(track.active);
            for (int side : {0, 1})
                if (!previous.feet[side].airborne && !track.feet[side].airborne)
                {
                    assert((track.feet[side].point - previous.feet[side].point).length() == 0);
                    ++plants[side];
                }
        }
        assert(plants[0] > 20 && plants[1] > 20);
        for (int frame = 0; frame < 140; ++frame)
        {
            s.seconds = frame * .05f;
            sample(.9f, Clip::Idle);
            const auto& state = s.animations.at(key);
            if (std::abs(state.acting.shift) > .5f)
                shifts.insert(state.acting.shift > 0);
            assert(!state.reach && !state.speech);
        }
    }
    assert(strides.size() >= 8 && shifts.size() == 2);
}

static void checkNeighbours(Game& g)
{
    auto& s = g.scene;
    std::set<int> beards;
    std::set<float> jaws, frames, brows, builds, hairlines, stances;
    int adults = 0;
    for (int id = 0; id < int(g.population.people.size()); ++id)
    {
        const auto& person = g.population.people[id];
        auto profile = Cast::traits(id, person.age, person.design);
        if (person.age < 18)
        {
            assert(profile == Cast::Traits{});
            continue;
        }
        ++adults;
        assert(profile.silver >= 0 && profile.silver <= 1);
        assert(person.age > 35 || !profile.silver);
        assert(person.design % 2 || !profile.beard);
        assert(std::abs(profile.build) <= .115f && std::abs(profile.lean) <= .064f);
        beards.insert(int(profile.beard));
        jaws.insert(profile.jaw);
        frames.insert(profile.frame);
        brows.insert(profile.brow);
        builds.insert(profile.build);
        hairlines.insert(profile.hairline);
        stances.insert(profile.lean);
        if (id >= 150)
            continue;
        for (auto role : {Role::Resident, Role::Customer})
        {
            s.draws.clear();
            const auto& d = s.actor({role, id}, person.design, {}, 0, 1,
                                    role == Role::Resident ? Clip::Idle : Clip::Sit, id);
            assert(d.Id == 50 + person.design && d.castAge == person.age);
            assert(Cast::traits(d.actorKey.second, d.castAge, d.Id - 50) == profile);
            auto same = [](Tint a, Tint b) { return a.R == b.R && a.G == b.G && a.B == b.B && a.A == b.A; };
            assert(same(d.Cloth, person.cloth) && same(d.Trim, person.trim));
        }
    }
    assert(beards.size() == 5 && jaws.size() == 16 && frames.size() == 16 && brows.size() == 16);
    assert(builds.size() == 16 && stances.size() == 16 && hairlines.size() > 16);
    assert(!s.actor({Role::Player, 0}, 0, {}, 0, 1, Clip::Idle).castAge);
    Animation motion;
    for (auto clip : {Clip::Sit, Clip::Desk, Clip::Read, Clip::Talk, Clip::Pedal, Clip::Sleep})
    {
        motion.clip = clip;
        assert(!Cast::stance(motion, 1));
    }
    motion.clip = Clip::StandTalk;
    motion.reach = 1;
    assert(!Cast::stance(motion, 1));
    std::cout << "Checked " << adults << " adult profiles and matched street and diner designs and dyes\n";
}

int main(int argc, char** argv)
{
    assert(argc >= 2);
    Game g;
    g.start(argv[1], "", false, false);
    StreetReplay replay;
    replay.begin(g, "day");
    g.explore(g.city.home);
    auto& s = g.scene;
    int counts[6]{}, visible[6]{};
    int hour[] = {460, 535, 680, 1010, 970, 1090};
    for (int i = 0; i < int(s.streetGroups.size()); ++i)
    {
        const auto& group = s.streetGroups[i];
        checkSchedule(g, i);
        int kind = group.kind;
        ++counts[kind];
        if (visible[kind] >= 5)
            continue;
        g.sim.clock = hour[kind];
        g.sim.weather = weatherAt(g.sim.clock);
        if (!s.groupActive(group))
            continue;
        g.avatar.yaw = group.along.yaw() + 90;
        g.avatar.center = group.centre - forward(g.avatar.yaw) * 1.65f;
        g.tick({1440, 900});
        if (s.animations.count({Role::StreetLife, 2 * i}))
        {
            ++visible[kind];
            checkMotion(g, i);
        }
    }
    for (int kind = 0; kind < 6; ++kind)
    {
        std::cout << "Street group " << kind << " fitted " << counts[kind] << " exercised " << visible[kind]
                  << std::endl;
        assert(counts[kind] >= 50 && visible[kind] == 5);
    }
    checkComposition(g);
    checkCadence(g);
    checkNeighbours(g);
}
