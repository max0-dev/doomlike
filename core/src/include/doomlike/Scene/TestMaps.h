#pragma once
#include "doomlike/Scene/Map.h"
#include <array>

namespace DoomlikeCore::TestMaps {

    // Three sectors that cover every case the mesh builder has to handle (map units, y up):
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
    // The sidedefs only hold TextureIDs: call LoadThreeRoomsTextures (needs a GL context)
    // before building the mesh.
    Map MakeThreeRooms();

    namespace ThreeRoomsTextures {
        constexpr TextureID Brick = 0;
        constexpr TextureID Stone = 1;
        constexpr TextureID Metal = 2;
        constexpr TextureID Panel = 3;
        constexpr TextureID Step = 4;
        constexpr TextureID Lintel = 5;
        // Indexed by the IDs above.
        constexpr std::array<const char*, 6> Paths = {
            "res/core/textures/test/brick.png", "res/core/textures/test/stone.png",
            "res/core/textures/test/metal.png", "res/core/textures/test/panel.png",
            "res/core/textures/test/step.png",  "res/core/textures/test/lintel.png",
        };
    } // namespace ThreeRoomsTextures

    // Loads ThreeRoomsTextures::Paths into the map, so their IDs match.
    void LoadThreeRoomsTextures(Map& map);

} // namespace DoomlikeCore::TestMaps
