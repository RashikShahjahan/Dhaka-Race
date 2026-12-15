#pragma once

namespace Dhaka::RoomLayout
{
// Interior coordinates are metres. The entrance is at -Z, the shopkeeper at +Z.
// The two display islands leave a clear central aisle aligned with the doorway.
inline constexpr float counterFront = 1.25f, islandX = 3.12f, islandZ = -.95f;
// Instanced shop props from models.py. The teapot shares the cup texture.
inline constexpr int Chair = 923, Crate = 924, Cup = 925, Teapot = 926;
inline constexpr int Apple = 927, Lemon = 928, Lime = 929;
inline constexpr float seatOffset = 1.01f;
} // namespace Dhaka::RoomLayout
