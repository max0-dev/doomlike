#pragma once
#include "doomlike/Scene/Map.h"
#include <array>
#include <cstdint>

// Hand-made maps for trying out the mesh builder in the editor and in tests. Map units, y up.
// Every sector is on the right of its lines: outer outlines run clockwise, holes counter-clockwise.
// The sidedefs and sectors only hold TextureIDs from TestMaps::Textures: call LoadTextures
// (needs a GL context) before building the mesh.
namespace DoomlikeCore::TestMaps {

    // ---- Small maps: one case each ------------------------------------------------------------

    // Three sectors that cover every case the mesh builder has to handle:
    //
    //            y=768  +-----+
    //                   |  C  |                 +-----------+ y=640
    //                   |     |                 |           |
    //   y=512 +---------+=====+--------+        |           |
    //         |       upper wall       |  +-----+     B     |
    //         |                        |  |                 |
    //         |         [P]         lower |       (L-shape) |
    //         |       pillar        wall  |                 |
    //         |           A            |  +-----------------+ y=128
    //   y=0   +------------------------+
    //        x=0     192   320       x=512   640           896
    //
    // A  hall      floor 0,  ceil 128. Square with a 64x64 pillar hole P (224..288).
    // B  step      floor 24, ceil 128. Concave L shape, shares x=512 (y 128..384) with A:
    //              the floors differ, so that line gets a 24-unit lower wall facing A.
    // C  corridor  floor 0,  ceil 72.  Shares y=512 (x 192..320) with A: the ceilings differ,
    //              so that line gets a 56-unit upper wall facing A.
    //
    // What a builder should produce:
    //   middle walls: 18 (A: 6 outer + 4 pillar, B: 5, C: 3), lower: 1, upper: 1
    //   floor/ceiling area: A 258048 (512^2 - 64^2), B 163840, C 32768
    // A's top and right edges are split where the shared lines meet them, so its outline has
    // collinear vertices (2, 3 and 5, 6): the triangulation has to cope with those.
    //
    // Textures (1 texel = 1 map unit): A brick, pillar metal, B stone, C panel, the lower wall
    // step (64x32, light trim on its top edge), the upper wall lintel (dark beam on its bottom
    // edge). The trim and beam show the pegging: they should sit on the step's top edge and
    // right above the corridor opening.
    // Flats: A and C floor tiles, B stone, all ceilings plaster. Flats are aligned to world
    // space, and the floor tile's red corner notch shows its orientation.
    Map MakeThreeRooms();

    // One sector with eight holes of different shapes, in a concave outline:
    //   - the outline is 1024x1024 with a 128x128 notch cut into its top edge (x 448..576)
    //   - square, triangle, concave L, octagon
    //   - a square 8 units from the outer wall, two squares 16 units apart
    //   - a square whose sides are each split in two (collinear vertices on a hole)
    //   - a 512x8 sliver
    // Floor 0, ceil 128. Area 915456 (1032192 outline - 116736 holes).
    Map MakeHoleZoo();

    // Sectors inside the holes of other sectors, all joined by two-sided lines:
    //   room      (0..1024)^2     floor 0,   ceil 256, area 786432
    //   platform  (256..768)^2    floor 32,  ceil 224, area 245760
    //   pit       (448..576)^2    floor -64, ceil 256, area 16384
    // The room sees a lower wall up to the platform and an upper wall down to it; the pit sees
    // a lower wall up to the platform and an upper wall up into its own higher ceiling.
    Map MakeNestedSectors();

    // A flight of 16 steps between two rooms, each step its own sector:
    //   bottom room x -256..0,    y -128..384, floor 0,   ceil 160
    //   step k      x 64k..64k+64, y 0..256,  floor 8k+8, ceil 8k+168
    //   top room    x 1024..1280, y -128..384, floor 136, ceil 296
    // Every step line has a lower and an upper wall. Both rooms' sides are split where the stairs
    // meet them (collinear vertices). Areas: rooms 131072 each, steps 16384 each.
    Map MakeStairs();

    // One very concave sector shaped like a comb: a 960x128 bar along the bottom with eight
    // 64x512 teeth going up, 64 apart. Floor 0, ceil 160. Area 385024.
    Map MakeComb();

    // ---- Large maps: build speed ---------------------------------------------------------------
    // Sizes are parameters, so tests can build small versions and the editor large ones.
    // Their linedefs are added in a fixed shuffled order, as in real map files, where line order
    // says nothing about which lines join up.

    // roomsPerSide^2 square rooms of 256x256, each a sector with a 64x64 pillar hole in the
    // middle and its own floor and ceiling heights, so most shared lines get lower and upper
    // walls. Many small sectors: per-sector overhead. Each room's area is 61440.
    // 64 -> 4096 sectors, about 25k linedefs.
    Map MakeRoomGrid(int roomsPerSide);

    // One hall of side 128 * pillarsPerSide with a 32x32 pillar every 128 units.
    // One sector with many holes: loop sorting and hole bridging.
    // Area: (128 * pillarsPerSide)^2 - 1024 * pillarsPerSide^2.
    // 48 -> 2304 holes, about 9.2k linedefs.
    Map MakePillarField(int pillarsPerSide);

    // One star-shaped sector with `spikes` spikes (2 * spikes vertices), outer radius 4096,
    // inner radius 3840. One very long concave outline: loop sorting and ear clipping.
    // 10000 -> 20000 linedefs.
    Map MakeStarRoom(int spikes);

    // A procedural Doom-style level on a grid of 64-unit cells, cellsPerSide x cellsPerSide:
    // rooms at different heights joined by corridors with doorways (low-ceiling sectors) and
    // stairs; rooms with pillars, raised platforms (sometimes nested), pits, recessed ceilings,
    // L shapes, and column halls. Walls are axis-aligned. The same seed gives the same level.
    // The start room's centre is at the origin, floor 0. Every sector is one connected area
    // whose outline never touches itself.
    // 192 -> 12288 x 12288 units, about 170 rooms and a few thousand sectors.
    Map MakeDoomlikeLevel(uint32_t seed, int cellsPerSide);

    // ---- Textures ------------------------------------------------------------------------------

    namespace Textures {
        constexpr TextureID Brick = 0;
        constexpr TextureID Stone = 1;
        constexpr TextureID Metal = 2;
        constexpr TextureID Panel = 3;
        constexpr TextureID Step = 4;
        constexpr TextureID Lintel = 5;
        constexpr TextureID Floor = 6;
        constexpr TextureID Ceiling = 7;
        // Indexed by the IDs above.
        constexpr std::array<const char*, 8> Paths = {
            "res/core/textures/test/brick.png", "res/core/textures/test/stone.png",
            "res/core/textures/test/metal.png", "res/core/textures/test/panel.png",
            "res/core/textures/test/step.png",  "res/core/textures/test/lintel.png",
            "res/core/textures/test/floor.png", "res/core/textures/test/ceiling.png",
        };
    } // namespace Textures

    // Loads Textures::Paths into the map, so their IDs match. Works for every map above.
    void LoadTextures(Map& map);

} // namespace DoomlikeCore::TestMaps
