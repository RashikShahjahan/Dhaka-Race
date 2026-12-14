#include "Soundscape.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace Dhaka
{
Soundscape::Soundscape(const string& directory)
{
    std::ifstream manifest(directory + "/bank.txt");
    string file;
    while (std::getline(manifest, file))
    {
        std::filesystem::path path(file);
        if (path.has_parent_path() || path.extension() != ".pcm")
            throw std::runtime_error("Invalid ambient sound file");
        auto name = path.stem().string();
        path = std::filesystem::path(directory) / path;
        auto bytes = std::filesystem::file_size(path);
        if (bytes < 8 || bytes % 2 || bytes > 8 * 1024 * 1024)
            throw std::runtime_error("Invalid ambient sound: " + name);
        auto& sample = bank[name];
        sample.name = name;
        sample.pcm.resize(bytes / 2);
        if (!std::ifstream(path, std::ios::binary).read(reinterpret_cast<char*>(sample.pcm.data()), bytes))
            throw std::runtime_error("Cannot read ambient sound: " + name);
    }
    if (bank.empty() || !manifest.eof())
        throw std::runtime_error("Cannot read ambient sound bank");
    scene.reserve(Limit);
}

// Called on the audio render thread. If the game is publishing, retain the
// previous targets for one buffer. No file access or per-buffer allocation.
void Soundscape::render(int16_t* stereo, int frames)
{
    int requested = frames;
    if (mutex.try_lock())
    {
        current = pending;
        mutex.unlock();
    }
    for (auto& v : voices)
        v.active = false;
    for (int i = 0; i < current.count; ++i)
    {
        const auto& src = current.items[i];
        auto it = std::find_if(voices.begin(), voices.end(), [&](const Voice& v)
        { return v.target.sample == src.sample && v.target.id == src.id; });
        if (it == voices.end())
        {
            it = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b)
            { return (a.active ? 10 : a.left + a.right) < (b.active ? 10 : b.left + b.right); });
            *it = {};
            it->rate = src.pitch;
            it->delay = 14*src.pan;
            if (src.loop)
                it->cursor = weatherSeed(src.id) % src.sample->pcm.size();
        }
        it->active = true;
        it->target = src;
    }

    constexpr int Block = 512;
    while (frames > 0)
    {
        float mix[Block * 2]{};
        int n = std::min(frames, Block);
        for (auto& v : voices)
        {
            const auto& s = v.target;
            if (!s.sample)
                continue;
            const auto& data = s.sample->pcm;
            float gain = v.active ? s.gain : 0;
            float left = gain * std::sqrt(.5f - .46f*s.pan);
            float right = gain * std::sqrt(.5f + .46f*s.pan);
            float filter = 1 - std::exp(-2 * 3.141593f * s.cutoff / Rate);
            float slew = !v.active ? .0013f : s.loop ? .00085f : .009f;
            for (int i = 0; i < n; ++i)
            {
                size_t a = size_t(v.cursor);
                if (a >= data.size())
                    break; // keep a completed one-shot silent until its event retires
                size_t b = a + 1 == data.size() ? 0 : a + 1;
                float sample = data[a] + (data[b] - data[a]) * float(v.cursor - a);
                v.rate += .00085f * (s.pitch - v.rate);
                v.cursor += v.rate;
                if (s.loop && v.cursor >= data.size())
                    v.cursor -= data.size();
                v.filter += .002f * (filter - v.filter);
                v.low += v.filter * (sample - v.low);
                v.left += slew * (left - v.left);
                v.right += slew * (right - v.right);
                // Up to 0.58 ms later at the far ear. Interpolate the tap so
                // crossing the stereo field does not jump by a whole sample.
                v.delay += .001f * (14*s.pan - v.delay);
                v.history[v.head & 15] = v.low;
                float delay = std::abs(v.delay);
                auto tap = v.head++ - unsigned(delay);
                float farEar = std::lerp(v.history[tap & 15], v.history[(tap-1) & 15], delay - unsigned(delay));
                mix[2*i] += v.left * (v.delay > 0 ? farEar : v.low);
                mix[2*i+1] += v.right * (v.delay < 0 ? farEar : v.low);
            }
            if (!v.active && (v.left + v.right < .0001f || v.cursor >= data.size()))
                v = {};
        }
        for (int i = 0; i < n; ++i)
        {
            volume += .0008f * (current.volume - volume);
            for (int side = 0; side < 2; ++side)
            {
                float x = mix[2*i+side] * volume;
                // Soft knee leaves headroom for dialogue, thunder and music.
                *stereo++ = int16_t(x / (1 + std::abs(x) / 28000));
            }
        }
        frames -= n;
    }
    if (current.count && current.volume > 0)
        rendered.fetch_add(requested, std::memory_order_relaxed);
}
} // namespace Dhaka
