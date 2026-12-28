#pragma once
#include "Banasree.h"

namespace Dhaka
{
// Wall time matters here. A fast machine can finish the scripted street
// replay before even the first loop of the soundtrack has played.
struct AudioPreview
{
    float seconds = 0, counterTime = 0;
    bool repeated = false, answered = false;
    void input(Game& g, Request& r, StreetReplay& route)
    {
        if (seconds == 0)
        {
            g.household.autonomy = false;
            g.avatar.inside = true;
            g.household.family[0].queue = {{Trip, 60, 0, g.city.home, 6, false, true, true}};
            g.menus.open(Panel::Encounter);
        }
        seconds += r.Dt;
        if (!repeated && seconds >= 5)
        {
            repeated = true;
            g.notices.sound(g.city.contacts[g.city.places[g.city.home].contact].recording(), Audio::Neighbour);
            // Advance the frozen encounter clock across a known lightning strike.
            g.sim.clock = 56657;
            g.sim.fraction = .26f;
        }
        if (seconds < 11)
        {
            if (repeated)
                g.sim.fraction = std::min(.47f, g.sim.fraction + r.Dt*.125f);
            return;
        }
        if (!answered)
        {
            answered = true;
            g.answer(true);
            g.household.family[0].queue.clear();
            route.begin(g, "rain");
        }
        if (!route.paid)
            route.input(g, r);
        else
        {
            r.Vertical = r.Horizontal = 0;
            g.avatar.room.angle = 22 * std::sin(seconds * .24f);
            if (counterTime < .35f && counterTime + r.Dt >= .35f)
            {
                // Drink the packed tea while the payment notification is still sounding.
                g.actions.openBag();
                g.actions.choose(int(g.household.bag.size()) - 1);
                g.menus.open(Panel::None);
            }
            counterTime += r.Dt;
            if (seconds > 150 && counterTime >= 120)
                g.quit = true;
        }
    }
};
}
