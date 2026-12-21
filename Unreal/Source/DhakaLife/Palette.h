#pragma once

namespace Dhaka::Palette
{
#define DHAKA_RGB(name, value) inline constexpr int name = value;
#include "Swatches.inl"
#undef DHAKA_RGB
} // namespace Dhaka::Palette
