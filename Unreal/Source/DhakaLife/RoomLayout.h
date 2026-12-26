#pragma once

namespace Dhaka::RoomLayout
{
// Interior coordinates are metres. The entrance is at -Z, the shopkeeper at +Z.
// The two display islands leave a clear central aisle aligned with the doorway.
inline constexpr float counterFront = 1.25f, islandX = 3.12f, islandZ = -.95f;
// Instanced shop props from models.py.
inline constexpr int Chair = 923, Crate = 924, Cup = 925, Teapot = 926;
inline constexpr int Apple = 927, Lemon = 928, Lime = 929;
inline constexpr int Succulent = 930, Planter = 931, Foliage = 932, Settee = 933, Sofa = 934, Bench = 935;
inline constexpr int Jug = 936, BrassVase = 937, CeramicVase = 938, TeaTable = 939;
inline constexpr float seatOffset = 1.01f;
inline constexpr float tableTop = .83f, counterTop = 1.02f;
inline constexpr bool shell(int id) { return (id >= 500 && id <= 547) || (id >= 910 && id <= 920); }
} // namespace Dhaka::RoomLayout
