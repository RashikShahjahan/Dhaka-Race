#include "Banasree.h"
#include <cstdio>

using namespace Dhaka;

static unsigned colour(Tint t)
{
    return (unsigned(t.R) << 24) | (t.G << 16) | (t.B << 8) | t.A;
}

// Stream the original identity, clothing and animation fields in draw order.
// Use exact hexadecimal floats and exclude the new render-only parameters
// so this driver also runs against the G39 source.
int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    Game game;
    game.start(argv[1]);
    game.performanceMode = string(argv[2]) == "M4";
    StreetReplay replay;
    replay.shoulders = true;
    replay.begin(game, argv[3]);
    Request request{1440, 900};
    while (!game.quit)
    {
        replay.input(game, request);
        game.tick(request);
        replay.camera(game);
        if (game.quit)
            break;
        std::printf("Step %d %d\n", replay.frame, game.sim.clock);
        for (const auto& d : game.scene.draws)
        {
            if (!d.character)
                continue;
            const auto& a = game.scene.animations.at(d.actorKey);
            std::printf("%d %d %d %08x %08x %d %d %d %d %a %a %a %a %a %a %a\n",
                        int(d.actorKey.first), d.actorKey.second, d.Id, colour(d.Cloth), colour(d.Trim),
                        a.hair, int(a.clip), a.bag, int(a.carry), d.Origin.X, d.Origin.Y, d.Origin.Z,
                        a.yaw, a.phase, a.blink, a.smile);
        }
    }
    return std::ferror(stdout) ? 1 : 0;
}
