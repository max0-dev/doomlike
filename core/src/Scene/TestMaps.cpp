#include "doomlike/Scene/TestMaps.h"
#include "doomlike/Rendering/OpenGL/GLTexture.h"
#include <memory>

using namespace DoomlikeCore;

Map TestMaps::MakeThreeRooms() {
    Map map;

    const SectorID hall = map.AddSector({.floorZ = 0.0F, .ceilZ = 128.0F});
    const SectorID step = map.AddSector({.floorZ = 24.0F, .ceilZ = 128.0F});
    const SectorID corridor = map.AddSector({.floorZ = 0.0F, .ceilZ = 72.0F});

    // Hall outline
    const VertexID v0 = map.AddVertex({0, 0});
    const VertexID v1 = map.AddVertex({0, 512});
    const VertexID v2 = map.AddVertex({192, 512});
    const VertexID v3 = map.AddVertex({320, 512});
    const VertexID v4 = map.AddVertex({512, 512});
    const VertexID v5 = map.AddVertex({512, 384});
    const VertexID v6 = map.AddVertex({512, 128});
    const VertexID v7 = map.AddVertex({512, 0});
    // Pillar
    const VertexID p0 = map.AddVertex({224, 224});
    const VertexID p1 = map.AddVertex({288, 224});
    const VertexID p2 = map.AddVertex({288, 288});
    const VertexID p3 = map.AddVertex({224, 288});
    // Step room (L shape)
    const VertexID s0 = map.AddVertex({640, 384});
    const VertexID s1 = map.AddVertex({640, 640});
    const VertexID s2 = map.AddVertex({896, 640});
    const VertexID s3 = map.AddVertex({896, 128});
    // Corridor
    const VertexID c0 = map.AddVertex({192, 768});
    const VertexID c1 = map.AddVertex({320, 768});

    namespace Tex = ThreeRoomsTextures;

    // Each side of a line gets its own sidedef, as in Doom maps.
    auto solid = [&](VertexID from, VertexID to, SectorID sector, TextureID middle) {
        map.AddLinedef(
            {.v0 = from,
             .v1 = to,
             .front = map.AddSidedef({.sector = sector, .middle = middle})}
        );
    };
    auto portal = [&](VertexID from, VertexID to, const Sidedef& front, const Sidedef& back) {
        map.AddLinedef(
            {.v0 = from, .v1 = to, .front = map.AddSidedef(front), .back = map.AddSidedef(back)}
        );
    };

    // Hall, clockwise: 0 1 2 3 4 5 6 7
    solid(v0, v1, hall, Tex::Brick);
    solid(v1, v2, hall, Tex::Brick);
    // Upper wall, seen from the hall (the higher ceiling)
    portal(v2, v3, {.sector = hall, .top = Tex::Lintel}, {.sector = corridor});
    solid(v3, v4, hall, Tex::Brick);
    solid(v4, v5, hall, Tex::Brick);
    // Lower wall, seen from the hall (the lower floor)
    portal(v5, v6, {.sector = hall, .bottom = Tex::Step}, {.sector = step});
    solid(v6, v7, hall, Tex::Brick);
    solid(v7, v0, hall, Tex::Brick);

    // Pillar, counter-clockwise so the hall is on the right
    solid(p0, p1, hall, Tex::Metal);
    solid(p1, p2, hall, Tex::Metal);
    solid(p2, p3, hall, Tex::Metal);
    solid(p3, p0, hall, Tex::Metal);

    // Step room, clockwise from the shared line (6 -> 5, which belongs to the portal above)
    solid(v5, s0, step, Tex::Stone);
    solid(s0, s1, step, Tex::Stone);
    solid(s1, s2, step, Tex::Stone);
    solid(s2, s3, step, Tex::Stone);
    solid(s3, v6, step, Tex::Stone);

    // Corridor, clockwise from the shared line (3 -> 2)
    solid(v2, c0, corridor, Tex::Panel);
    solid(c0, c1, corridor, Tex::Panel);
    solid(c1, v3, corridor, Tex::Panel);

    return map;
}

void TestMaps::LoadThreeRoomsTextures(Map& map) {
    for (const char* path : ThreeRoomsTextures::Paths) {
        map.AddTexture(std::make_shared<GLTexture>(path));
    }
}
