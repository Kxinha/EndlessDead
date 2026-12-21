#pragma once
// The standard sizes of the whole game. Everything placed in the world (walls, doors, furniture,
// floors, rooms) uses whole centimetres on the building grid. Simulation, scenes, the future
// editor and the generator read these numbers instead of writing their own.
namespace grid {
// Building grid: every position and size of walls and furniture is a multiple of it. Fine enough for
// real measures (a 15 cm wall, a 60 cm counter), coarse enough to line pieces up by hand. It is only a
// rule for coordinates: nothing is stored per 10 cm cell.
constexpr int cm = 10;
// Floor tile: one floor material per tile, 2 bytes each. Five grid steps, so walls on the grid always
// fall on a tile edge or at a whole fifth of it.
constexpr int tileCm = 50;
// Chunk: 32 x 32 tiles = 16 x 16 m. A power of two keeps the divisions cheap, 1024 tiles x 2 bytes =
// 2 KiB of floor fits the CPU cache, and a house lot fits in one or two chunks.
constexpr int chunkTiles = 32;
// Sector of the object index inside a chunk: 4 x 4 m, 8 tiles, 16 per chunk. A room usually spans one to
// four sectors, so sight rays and collision only look at a few short lists.
constexpr int sectorTiles = 8;
// Height: a house storey is 3 m from floor to floor: 2.70 m of free height plus a 30 cm slab.
constexpr int ceilingCm = 270, slabCm = 30, storeyCm = ceilingCm + slabCm;
// Taller buildings (sheds, shops) use a whole number of storeys without the floor between them.
constexpr int shedCm = 2 * storeyCm - slabCm; // 5.70 m.
// Walls lie centred on a grid line. Thin partition, inner masonry and outer masonry.
constexpr int partitionCm = 10, innerCm = 15, outerCm = 20;
// Doors: an 80 cm leaf with a 10 cm frame on each side is a 100 cm opening of two tiles.
constexpr int leafCm = 80, frameCm = 10, doorWidthCm = leafCm + 2 * frameCm, doorCm = 210;
// Windows: sill and top, from the floor.
constexpr int sillCm = 90, windowTopCm = 210;

constexpr bool on(int value) { return value % cm == 0; }
static_assert(tileCm % cm == 0 && doorWidthCm % tileCm == 0, "doors span whole tiles");
static_assert(chunkTiles % sectorTiles == 0, "sectors split chunks evenly");
} // namespace grid
