#include "doomlike/Scene/TestMaps.h"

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

    // Each side of a line gets its own sidedef, as in Doom maps.
    auto solid = [&](VertexID from, VertexID to, SectorID sector) {
        map.AddLinedef({.v0 = from, .v1 = to, .front = map.AddSidedef({.sector = sector})});
    };
    auto portal = [&](VertexID from, VertexID to, SectorID front, SectorID back) {
        map.AddLinedef(
            {.v0 = from,
             .v1 = to,
             .front = map.AddSidedef({.sector = front}),
             .back = map.AddSidedef({.sector = back})}
        );
    };

    // Hall, clockwise: 0 1 2 3 4 5 6 7
    solid(v0, v1, hall);
    solid(v1, v2, hall);
    portal(v2, v3, hall, corridor); // upper wall
    solid(v3, v4, hall);
    solid(v4, v5, hall);
    portal(v5, v6, hall, step); // lower wall
    solid(v6, v7, hall);
    solid(v7, v0, hall);

    // Pillar, counter-clockwise so the hall is on the right
    solid(p0, p1, hall);
    solid(p1, p2, hall);
    solid(p2, p3, hall);
    solid(p3, p0, hall);

    // Step room, clockwise from the shared line (6 -> 5, which belongs to the portal above)
    solid(v5, s0, step);
    solid(s0, s1, step);
    solid(s1, s2, step);
    solid(s2, s3, step);
    solid(s3, v6, step);

    // Corridor, clockwise from the shared line (3 -> 2)
    solid(v2, c0, corridor);
    solid(c0, c1, corridor);
    solid(c1, v3, corridor);

    return map;
}
