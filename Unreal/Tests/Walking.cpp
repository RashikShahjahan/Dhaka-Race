#include "Banasree.h"
#include <cassert>
#include <iostream>

using namespace Dhaka;

int main(int argc, char** argv)
{
    assert(argc == 2);
    CitySimulation world;
    world.start(argv[1]);
    PlayerState a(world), b(world);
    WalkSession first{a}, second{b};
    a.avatar.center = Banasree::street(-53, -7);
    b.avatar.center = Banasree::street(-48, -7);
    a.household.profile.name = "Nadia";
    b.household.profile.name = "Karim";
    assert(first.dress({7, 3, 2}) && second.dress({10, 1, 3}));
    assert(!first.dress({28, 0, 0}) && !second.dress({0, -1, 0}) && !second.dress({0, 0, 4}));
    Game view(world);
    StreetClient client{view};
    Request input{1280, 800};
    input.Dt = ServerClock::Step;
    client.receive(1, 0, {first.snapshot(), second.snapshot()});
    client.update(input, [](auto) {});
    client.draw(input);
    auto remote = ActorKey{Role::Remote, int(b.actorId)};
    assert(view.scene.animations.at(remote).hair == 3 && view.household.looks[0].design == 7);
    assert(std::count_if(view.scene.draws.begin(), view.scene.draws.end(), [&](const Draw& d) {
        return d.character && d.actorKey == remote && d.Id == 70 && d.Cloth.A == 255;
    }) == 1);
    assert(!first.submit({0, 1}) && !first.submit({1, 65535}) && !first.submit({1, 4095}));
    V2 start = a.avatar.center;
    for (int i = 1; i <= 100; ++i)
        assert(first.submit(WalkInput::make(i, Banasree::axis(-1) * -7, true, true, false)));
    assert(!first.submit({100, 0}) && first.queue.size() == 4);
    first.step();
    assert(first.acknowledged == 97 && (a.avatar.center - start).length() < .01f);
    for (int i = 0; i < 20; ++i)
        first.step();
    assert(a.avatar.velocity.length() < .001f && first.acknowledged == 100 && !first.submit({99, 0}));
    auto late = first.snapshot();
    late.position = start + V2{.3f, 0};
    late.heading = 125;
    client.receive(2, 1, {late, second.snapshot()});
    assert((client.prediction.center - late.position).length() < .001f);
    client.map = true;
    input.Vertical = 1;
    view.avatar.yaw = 73;
    client.update(input, [](WalkInput command) { assert(!command.buttons); });
    client.draw(input);
    assert(view.avatar.yaw == 73 && (client.prediction.center - late.position).length() < .001f);
    client.map = false;
    client.update(input, [](WalkInput command) { assert(command.buttons); });
    V2 predicted = client.prediction.center;
    assert((predicted - late.position).length() > .001f);
    assert(second.submit({1, WalkInput::Wave}));
    second.step();
    auto guest = second.snapshot();
    guest.position.X += .1f;
    client.receive(4, 2, {late, guest});
    client.receive(3, 2, {late});
    assert(client.nearby.size() == 1 && (client.prediction.center - predicted).length() < .0001f);
    input.Dt = .03125f;
    client.update(input, [](auto) {});
    client.draw(input);
    assert(view.scene.animations.at(remote).clip == Clip::Wave);
    auto x = view.scene.visitors.at(0).position.X;
    assert(x > b.avatar.center.X && x < guest.position.X);
    client.receive(5, 3, {first.snapshot()});
    client.update(input, [](auto) {});
    client.draw(input);
    assert(!view.scene.animations.contains(remote));
    client.receive(6, 3, {first.snapshot(), guest, guest, first.snapshot()});
    assert(client.nearby.size() == 1);
    // The server checks the swept path against a parked sedan with no
    // renderer or collision information supplied by the walker.
    a.avatar.center = start;
    a.avatar.velocity = {};
    V2 axis = Banasree::axis(-1);
    b.sedan.model = 1;
    b.sedan.pos = start + axis * .85f;
    b.sedan.dir = axis;
    for (int i = 101; i < 150; ++i)
    {
        assert(first.submit(WalkInput::make(i, axis, false, true, false)));
        first.step();
        assert(a.avatar.velocity.length() <= 5.651f);
    }
    float distance = (a.avatar.center - start).dot(axis);
    assert(distance > .25f && distance < .4f);
    std::cout << "M4 passed input bounds, braking, collision, replay, smoothing, private map, clothing, wave and roster replacement\n";
}
