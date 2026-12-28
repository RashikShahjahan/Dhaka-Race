#pragma once
#include "Life.h"

namespace Dhaka::Dialogue
{
enum Line { Hello, Reunion, Well, Cricket, Result, Rain, Interest, More, Shop, Goodbye, Count };
inline constexpr const char* files[] = {"hello", "reunion", "well", "cricket", "result", "rain",
                                        "interest", "more", "shop", "goodbye"};
static_assert(std::size(files) == Count);

struct Voice
{
    const char* name;
    const char* question;
    const char* followUp;
    const char* cricket;
    const char* caption[Count];
};

inline constexpr Voice cast[] = {
    {"sketch", "Where do you like to draw?", "What do you see from up there?", "Did you catch the last over?",
     {"How’s it going?", "Hey, you!", "Good, I got a little time off today.", "So tense!",
      "We hit a four off the last ball and won!", "I left my umbrella at home!",
      "I sit on the roof and draw Dhaka.", "The rooftops look golden in the afternoon.", "What do you need?",
      "All right, see you again."}},
    {"football", "Where do you play football?", "Do you have proper goals?", "How was our batting?",
     {"Hey, all good?", "Where have you been all this time?", "Great! I’ve got a game this afternoon.",
      "Our opener was on fire today!", "Two runs to go and it started raining!", "The field’s flooded.",
      "There’s a little field at the end of the lane.", "We use our shoes as goalposts!", "What can I get you?",
      "All right, I’m off."}},
    {"breakfast", "What’s your morning routine?", "What do you put on it?", "Did you follow the match?",
     {"How are you? Had breakfast?", "Oh, it’s you again!", "I could go for some tea.",
      "I heard the whole match on the radio.", "We lost by one run. Can you believe it?",
      "Rain always makes me crave khichuri.", "I go out for hot paratha in the morning.",
      "With a little sugar. So good!", "What do you need?", "Get home safely."}},
    {"books", "Where do you look for books?", "Ever find anything unusual?", "Who turned the match around?",
     {"Salaam, how are you?", "We meet again. All good?", "I’m well, thank God.",
      "The bowlers turned the game around.", "Bangladesh won by ten runs.",
      "Wait for the rain to ease before going out.", "I hunt for old books in Nilkhet.",
      "Once I found a letter inside a book.", "What are you looking for?", "All right, take care."}},
    {"garden", "Do you grow anything at home?", "How hot are they?", "Did you hear the score?",
     {"Come on over! What’s new?", "Oh, how are you doing?", "Work’s keeping me busy.",
      "I can tell the score from the kids shouting.", "We won, so I had sweets!",
      "Oh no, the laundry got soaked!", "I’ve planted green chillies on my balcony.",
      "Just one makes the whole curry hot!", "Tell me what you need. I’ll show you.",
      "Come by again when you have time."}},
    {"river", "Where do you go to unwind?", "What do you like about the river?", "What did you think of that catch?",
     {"Hey, everything okay?", "It’s been ages! What’s new?", "Getting by. Traffic’s awful!",
      "How did they drop that catch?", "It ended in a tie.", "It’s so hard to find a rickshaw now.",
      "Sometimes I head down to Sadarghat.", "I like hearing the ferry horns.",
      "Which one would you like to see?", "I’ll head off. Talk later."}},
    {"mystery", "How do you spend your evenings?", "What keeps you turning the pages?", "Did you see the match?",
     {"Keeping well?", "It’s good to see you.", "I’m well. Just out for a walk.", "I only saw the end.",
      "We won on the very last ball.", "Hear the rain on the tin roof?", "I read stories in the evening.",
      "If it’s a mystery, I can’t sleep.", "What would you like?", "Take care. Come back soon."}},
    {"birds", "What’s the first thing you do at dawn?", "Which bird shows up first?", "What cricket did you grow up watching?",
     {"How’s life treating you?", "A familiar face! How are you?", "I’m well. What a lovely breeze today!",
      "We used to watch Test cricket.", "Five days of play and still a draw!",
      "The trees seem to have come back to life.", "I feed the birds on the roof at dawn.",
      "One myna always gets there first.", "Yes, what do you need?", "I’ll be going. Stay well."}},
};

// A profile follows the person from pavement to dinner. Anonymous customers
// and staff reuse actor slots indoors, so key those by their shop instead.
inline int speaker(const Game& g, const Prompt& person)
{
    auto [role, id] = person.speaker;
    int model = person.speakerModel;
    if (person.kind == Target::Resident)
    {
        id = person.id;
        model = g.population.people[id].design;
    }
    else if (role == Role::Clerk || role == Role::Shop || role == Role::Customer)
    {
        const int site = role == Role::Shop ? id / 2 : g.avatar.room.site;
        const bool staff = role == Role::Clerk || (role == Role::Shop && id % 2 == 0);
        id = site ^ (staff ? 0x32000000 : 0x21000000);
        if (staff)
            model = g.city.sites[site].shopSeed();
    }
    else
        id ^= 0x11000000;
    static_assert(std::size(cast) % 2 == 0);
    return int(weatherSeed(id) % (std::size(cast) / 2)) * 2 + (model & 1);
}

inline void reply(Game& game, StreetMenu& menu, int index, bool returning = true)
{
    const auto& t = menu.target;
    auto& choice = menu.actions[index];
    const auto& voice = cast[speaker(game, t)];
    Line line;
    switch (choice.verb)
    {
    case Verb::Hello:
    {
        const auto role = t.speaker.first;
        bool keeper = role == Role::Clerk || (role == Role::Shop && t.speaker.second % 2 == 0);
        line = keeper ? Shop :
               returning && t.kind == Target::Resident ? Reunion : Hello;
        choice = {Verb::Well, line == Shop ? "Just looking. How are you?" : "I’m well. How are you?"};
        break;
    }
    case Verb::Well: line = Well; break;
    case Verb::Interest:
        line = Interest;
        choice = {Verb::More, voice.followUp};
        break;
    case Verb::More: line = More; break;
    case Verb::Cricket:
        line = Cricket;
        choice = {Verb::MatchResult, "And how did that match end?"};
        break;
    case Verb::MatchResult: line = Result; break;
    case Verb::Rain: line = Rain; break;
    case Verb::Goodbye: line = Goodbye; break;
    default: return;
    }
    game.notices.sound(string("Dialogue/") + voice.name + "/" + files[line], Audio::Neighbour);
    menu.feedback = voice.caption[line];
    if (line == Goodbye)
    {
        game.notices.news = t.title + "   “" + menu.feedback + "”";
        game.menus.open(Panel::None);
    }
}
} // namespace Dhaka::Dialogue
