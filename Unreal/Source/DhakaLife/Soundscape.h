#pragma once
#include "Life.h"
#include <atomic>
#include <mutex>

namespace Dhaka
{
// The scene producer owns all world access. The render callback sees only
// small value snapshots and immutable mono samples, never actors or the Game.
class Soundscape
{
  public:
    static constexpr int Rate = 24000;
    struct Sample
    {
        string name;
        vector<int16_t> pcm;
    };
    struct Source
    {
        const Sample* sample = nullptr;
        int id = 0;
        float gain = 0, pan = 0, pitch = 1, cutoff = 10000;
        bool loop = false;
    };
    explicit Soundscape(const string& directory);
    void update(const Game& game, float dt, float duck = 0);
    void render(int16_t* stereo, int frames);
    const vector<Source>& sources() const { return scene; }
    uint64_t framesRendered() const { return rendered.load(std::memory_order_relaxed); }

  private:
    struct Voice
    {
        Source target;
        double cursor = 0;
        float left = 0, right = 0, rate = 1, filter = 1, low = 0;
        float delay = 0;
        float history[16]{};
        unsigned head = 0;
        bool active = false;
    };
    struct Accent
    {
        const Sample* sample;
        V2 point;
        float gain, reach, pitch, remaining;
        int id, follow;
    };
    std::map<string, Sample> bank;
    vector<Source> scene;
    vector<Accent> accents;
    struct Contact
    {
        int side = 0, take = -1;
    };
    std::map<ActorKey, Contact> feet;
    int playerTake = -1;
    float sweep = 1, market = 1, frog = 1;
    int marketTake = 0;
    float drip = .3f, household = 14;
    std::map<int, float> speeds;
    int roomId = -1, serial = 0, seed = 951;
    V2 previous{};
    float horn = 0, bell = .65f, brakes = 0, boat = 3.4f, bird = 1, dishes = 2;
    float random();
    static constexpr int Limit = 32;
    struct Mix
    {
        std::array<Source, Limit> items{};
        int count = 0;
        float volume = 0;
    };
    std::mutex mutex;
    Mix pending, current;
    std::array<Voice, 2 * Limit> voices{};
    float volume = 0;
    std::atomic<uint64_t> rendered{0};
};
} // namespace Dhaka
