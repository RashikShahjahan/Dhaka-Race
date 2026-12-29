#pragma once
#include <algorithm>
#include <cstdint>

namespace Dhaka::Speech
{
// 40 ms of 8 kHz mono per unreliable packet. Every byte is an independent
// mu-law sample, so neither loss nor malformed input needs decoder state.
constexpr int Rate = 8000, Samples = Rate / 25;
inline uint8_t encode(int16_t pcm)
{
    int sign = pcm < 0 ? 128 : 0;
    int linear = std::min(32635, sign ? -int(pcm) : int(pcm)) + 132;
    int exponent = 0;
    while (linear >= (256 << exponent))
        ++exponent;
    int mantissa = (linear >> (exponent + 3)) & 15;
    return uint8_t(~(sign | (exponent << 4) | mantissa));
}
inline int16_t decode(uint8_t value)
{
    int bits = value ^ 255;
    int linear = ((132 + 8 * (bits & 15)) << ((bits >> 4) & 7)) - 132;
    return int16_t(bits & 128 ? -linear : linear);
}
}
