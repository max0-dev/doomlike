#include "doomlike/Scene/TestMaps.h"
#include "doomlike/Rendering/OpenGL/GLTexture.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <numbers>
#include <random>
#include <vector>

using namespace DoomlikeCore;

namespace {
    namespace Tex = TestMaps::Textures;

    // Adds vertices, sectors and sidedefs to the map right away, but holds the linedefs back
    // until Finish, so the large maps can add them in shuffled order.
    class MapBuilder {
      public:
        explicit MapBuilder(Map& map) : mMap(map) {}

        SectorID Sector(float floorZ, float ceilZ, TextureID floorTexture) {
            return mMap.AddSector(
                {.floorZ = floorZ,
                 .ceilZ = ceilZ,
                 .floorTexture = floorTexture,
                 .ceilTexture = Tex::Ceiling}
            );
        }

        VertexID Vertex(float x, float y) { return mMap.AddVertex({x, y}); }

        void Solid(VertexID from, VertexID to, SectorID sector, TextureID middle) {
            mLines.push_back(
                {.v0 = from, .v1 = to, .front = mMap.AddSidedef({.sector = sector, .middle = middle})}
            );
        }

        // Two-sided line with `front` on its right. Both sides get the step and lintel textures,
        // so the lower and upper walls are textured whichever side ends up seeing them.
        void Portal(VertexID from, VertexID to, SectorID front, SectorID back) {
            auto side = [&](SectorID sector) {
                return mMap.AddSidedef({.sector = sector, .top = Tex::Lintel, .bottom = Tex::Step});
            };
            const SidedefID frontSide = side(front);
            const SidedefID backSide = side(back);
            mLines.push_back({.v0 = from, .v1 = to, .front = frontSide, .back = backSide});
        }

        // Closed loop of solid lines through new vertices at `points`, in order: clockwise for a
        // sector's outline, counter-clockwise for a hole in it.
        void SolidLoop(std::initializer_list<glm::vec2> points, SectorID sector, TextureID middle) {
            SolidLoop(std::vector<glm::vec2>(points), sector, middle);
        }
        void SolidLoop(const std::vector<glm::vec2>& points, SectorID sector, TextureID middle) {
            const std::vector<VertexID> ids = Vertices(points);
            for (size_t i = 0; i < ids.size(); i++) {
                Solid(ids[i], ids[(i + 1) % ids.size()], sector, middle);
            }
        }

        // Closed loop of two-sided lines, counter-clockwise: a hole in `outer` that `inner` fills.
        void PortalLoop(const std::vector<glm::vec2>& points, SectorID outer, SectorID inner) {
            const std::vector<VertexID> ids = Vertices(points);
            for (size_t i = 0; i < ids.size(); i++) {
                Portal(ids[i], ids[(i + 1) % ids.size()], outer, inner);
            }
        }

        // Adds the held linedefs to the map, in a fixed shuffled order if asked.
        void Finish(bool shuffle = false) {
            if (shuffle) {
                std::mt19937 rng(1234);
                std::ranges::shuffle(mLines, rng);
            }
            for (const Linedef& line : mLines) {
                mMap.AddLinedef(line);
            }
            mLines.clear();
        }

      private:
        std::vector<VertexID> Vertices(const std::vector<glm::vec2>& points) {
            std::vector<VertexID> ids;
            ids.reserve(points.size());
            for (const glm::vec2& p : points) {
                ids.push_back(mMap.AddVertex(p));
            }
            return ids;
        }

        Map& mMap;
        std::vector<Linedef> mLines;
    };

    // Rectangle corners, clockwise (an outline) or counter-clockwise (a hole).
    std::vector<glm::vec2> Rect(float x0, float y0, float x1, float y1, bool hole) {
        if (hole) {
            return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        }
        return {{x0, y0}, {x0, y1}, {x1, y1}, {x1, y0}};
    }
} // namespace

Map TestMaps::MakeThreeRooms() {
    Map map;

    const SectorID hall = map.AddSector(
        {.floorZ = 0.0F, .ceilZ = 128.0F, .floorTexture = Tex::Floor, .ceilTexture = Tex::Ceiling}
    );
    // Stone floor, so the step's edge stands out against the hall's tiles
    const SectorID step = map.AddSector(
        {.floorZ = 24.0F, .ceilZ = 128.0F, .floorTexture = Tex::Stone, .ceilTexture = Tex::Ceiling}
    );
    const SectorID corridor = map.AddSector(
        {.floorZ = 0.0F, .ceilZ = 72.0F, .floorTexture = Tex::Floor, .ceilTexture = Tex::Ceiling}
    );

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

Map TestMaps::MakeHoleZoo() {
    Map map;
    MapBuilder b(map);
    const SectorID hall = b.Sector(0.0F, 128.0F, Tex::Floor);

    // Outline, clockwise, with a notch cut into the top edge
    b.SolidLoop(
        {{0, 0}, {0, 1024}, {448, 1024}, {448, 896}, {576, 896}, {576, 1024}, {1024, 1024}, {1024, 0}},
        hall, Tex::Brick
    );

    // Holes, counter-clockwise
    b.SolidLoop(Rect(128, 128, 256, 256, true), hall, Tex::Metal);              // square
    b.SolidLoop({{384, 128}, {512, 128}, {448, 256}}, hall, Tex::Metal);       // triangle
    b.SolidLoop(                                                                // concave L
        {{640, 128}, {832, 128}, {832, 192}, {704, 192}, {704, 320}, {640, 320}}, hall, Tex::Metal
    );
    b.SolidLoop(Rect(8, 512, 72, 576, true), hall, Tex::Metal);                 // 8 from the wall
    b.SolidLoop(Rect(256, 512, 384, 640, true), hall, Tex::Metal);              // two squares,
    b.SolidLoop(Rect(400, 512, 528, 640, true), hall, Tex::Metal);              // 16 apart
    b.SolidLoop(                                                                // split sides
        {{640, 512}, {704, 512}, {768, 512}, {768, 576}, {768, 640}, {704, 640}, {640, 640}, {640, 576}},
        hall, Tex::Metal
    );
    b.SolidLoop(                                                                // octagon
        {{868, 436}, {932, 436}, {964, 468}, {964, 532}, {932, 564}, {868, 564}, {836, 532}, {836, 468}},
        hall, Tex::Metal
    );
    b.SolidLoop(Rect(128, 800, 640, 808, true), hall, Tex::Metal);              // sliver

    b.Finish();
    return map;
}

Map TestMaps::MakeNestedSectors() {
    Map map;
    MapBuilder b(map);
    const SectorID room = b.Sector(0.0F, 256.0F, Tex::Floor);
    const SectorID platform = b.Sector(32.0F, 224.0F, Tex::Stone);
    const SectorID pit = b.Sector(-64.0F, 256.0F, Tex::Metal);

    b.SolidLoop(Rect(0, 0, 1024, 1024, false), room, Tex::Brick);
    b.PortalLoop(Rect(256, 256, 768, 768, true), room, platform);
    b.PortalLoop(Rect(448, 448, 576, 576, true), platform, pit);

    b.Finish();
    return map;
}

Map TestMaps::MakeStairs() {
    Map map;
    MapBuilder b(map);
    constexpr int StepCount = 16;
    constexpr float StepDepth = 64.0F;
    constexpr float StepRise = 8.0F;

    const SectorID bottomRoom = b.Sector(0.0F, 160.0F, Tex::Floor);
    std::vector<SectorID> steps;
    for (int k = 0; k < StepCount; k++) {
        const float floorZ = StepRise * static_cast<float>(k + 1);
        steps.push_back(b.Sector(floorZ, floorZ + 160.0F, Tex::Stone));
    }
    const float topFloor = StepRise * static_cast<float>(StepCount + 1);
    const SectorID topRoom = b.Sector(topFloor, topFloor + 160.0F, Tex::Floor);

    // Where the step lines meet the stairs' sides: x = 64k, k = 0..16
    std::vector<VertexID> top;
    std::vector<VertexID> bottom;
    for (int k = 0; k <= StepCount; k++) {
        const float x = StepDepth * static_cast<float>(k);
        top.push_back(b.Vertex(x, 256));
        bottom.push_back(b.Vertex(x, 0));
    }

    // Bottom room, clockwise; its right side is split by the stairs' opening
    const VertexID a0 = b.Vertex(-256, -128);
    const VertexID a1 = b.Vertex(-256, 384);
    const VertexID a2 = b.Vertex(0, 384);
    const VertexID a5 = b.Vertex(0, -128);
    b.Solid(a0, a1, bottomRoom, Tex::Brick);
    b.Solid(a1, a2, bottomRoom, Tex::Brick);
    b.Solid(a2, top[0], bottomRoom, Tex::Brick);
    b.Portal(top[0], bottom[0], bottomRoom, steps[0]);
    b.Solid(bottom[0], a5, bottomRoom, Tex::Brick);
    b.Solid(a5, a0, bottomRoom, Tex::Brick);

    // Steps: the line on each step's right (going down) is front = that step, back = the next
    for (int k = 0; k < StepCount; k++) {
        const SectorID next = k + 1 < StepCount ? steps[static_cast<size_t>(k + 1)] : topRoom;
        const auto i = static_cast<size_t>(k);
        b.Solid(top[i], top[i + 1], steps[i], Tex::Panel);
        b.Portal(top[i + 1], bottom[i + 1], steps[i], next);
        b.Solid(bottom[i + 1], bottom[i], steps[i], Tex::Panel);
    }

    // Top room, clockwise; its left side is split by the stairs' opening
    const VertexID b0 = b.Vertex(1024, 384);
    const VertexID b1 = b.Vertex(1280, 384);
    const VertexID b2 = b.Vertex(1280, -128);
    const VertexID b3 = b.Vertex(1024, -128);
    b.Solid(b0, b1, topRoom, Tex::Brick);
    b.Solid(b1, b2, topRoom, Tex::Brick);
    b.Solid(b2, b3, topRoom, Tex::Brick);
    b.Solid(b3, bottom[StepCount], topRoom, Tex::Brick);
    b.Solid(top[StepCount], b0, topRoom, Tex::Brick);

    b.Finish();
    return map;
}

Map TestMaps::MakeComb() {
    Map map;
    MapBuilder b(map);
    const SectorID comb = b.Sector(0.0F, 160.0F, Tex::Floor);

    constexpr int TeethCount = 8;
    // Clockwise: up the first tooth's left side, then over each tooth, then back along the bottom
    std::vector<glm::vec2> points = {{0, 0}};
    for (int t = 0; t < TeethCount; t++) {
        const float x0 = 128.0F * static_cast<float>(t);
        const float x1 = x0 + 64.0F;
        if (t > 0) {
            points.emplace_back(x0, 128);
        }
        points.emplace_back(x0, 640);
        points.emplace_back(x1, 640);
        if (t < TeethCount - 1) {
            points.emplace_back(x1, 128);
        }
    }
    points.emplace_back(128.0F * TeethCount - 64.0F, 0);
    b.SolidLoop(points, comb, Tex::Brick);

    b.Finish();
    return map;
}

Map TestMaps::MakeRoomGrid(int roomsPerSide) {
    Map map;
    MapBuilder b(map);
    const int n = roomsPerSide;
    constexpr float RoomSize = 256.0F;

    // Room (i, j) covers x [256i, 256i + 256], y [256j, 256j + 256]. Neighbours always differ in
    // floor height, and often in ceiling height.
    std::vector<SectorID> rooms;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            const auto floorZ = static_cast<float>(8 * ((i * 3 + j * 5) % 4));
            const auto ceilZ = floorZ + 128.0F + static_cast<float>(16 * ((i + 2 * j) % 3));
            rooms.push_back(b.Sector(floorZ, ceilZ, (i + j) % 2 == 0 ? Tex::Floor : Tex::Stone));
        }
    }
    auto room = [&](int i, int j) { return rooms[static_cast<size_t>(i * n + j)]; };

    std::vector<VertexID> grid;
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= n; j++) {
            grid.push_back(b.Vertex(RoomSize * static_cast<float>(i), RoomSize * static_cast<float>(j)));
        }
    }
    auto corner = [&](int i, int j) { return grid[static_cast<size_t>(i * (n + 1) + j)]; };

    // Vertical lines at x = 256i. Going down, the room on the west is on the right.
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == 0) {
                b.Solid(corner(0, j), corner(0, j + 1), room(0, j), Tex::Brick);
            } else if (i == n) {
                b.Solid(corner(n, j + 1), corner(n, j), room(n - 1, j), Tex::Brick);
            } else {
                b.Portal(corner(i, j + 1), corner(i, j), room(i - 1, j), room(i, j));
            }
        }
    }
    // Horizontal lines at y = 256j. Going east, the room on the south is on the right.
    for (int j = 0; j <= n; j++) {
        for (int i = 0; i < n; i++) {
            if (j == 0) {
                b.Solid(corner(i + 1, 0), corner(i, 0), room(i, 0), Tex::Brick);
            } else if (j == n) {
                b.Solid(corner(i, n), corner(i + 1, n), room(i, n - 1), Tex::Brick);
            } else {
                b.Portal(corner(i, j), corner(i + 1, j), room(i, j - 1), room(i, j));
            }
        }
    }
    // A pillar in the middle of each room
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            const float x = RoomSize * static_cast<float>(i) + 96.0F;
            const float y = RoomSize * static_cast<float>(j) + 96.0F;
            b.SolidLoop(Rect(x, y, x + 64.0F, y + 64.0F, true), room(i, j), Tex::Metal);
        }
    }

    b.Finish(true);
    return map;
}

Map TestMaps::MakePillarField(int pillarsPerSide) {
    Map map;
    MapBuilder b(map);
    const float size = 128.0F * static_cast<float>(pillarsPerSide);
    const SectorID hall = b.Sector(0.0F, 192.0F, Tex::Floor);

    b.SolidLoop(Rect(0, 0, size, size, false), hall, Tex::Brick);
    for (int i = 0; i < pillarsPerSide; i++) {
        for (int j = 0; j < pillarsPerSide; j++) {
            const float x = 128.0F * static_cast<float>(i) + 48.0F;
            const float y = 128.0F * static_cast<float>(j) + 48.0F;
            b.SolidLoop(Rect(x, y, x + 32.0F, y + 32.0F, true), hall, Tex::Metal);
        }
    }

    b.Finish(true);
    return map;
}

Map TestMaps::MakeStarRoom(int spikes) {
    Map map;
    MapBuilder b(map);
    const SectorID star = b.Sector(0.0F, 256.0F, Tex::Floor);

    // Decreasing angle: clockwise
    const int count = 2 * spikes;
    const double step = std::numbers::pi / static_cast<double>(spikes);
    std::vector<glm::vec2> points;
    points.reserve(static_cast<size_t>(count));
    for (int k = 0; k < count; k++) {
        const double radius = k % 2 == 0 ? 4096.0 : 3840.0;
        const double angle = -step * static_cast<double>(k);
        points.emplace_back(
            static_cast<float>(radius * std::cos(angle)), static_cast<float>(radius * std::sin(angle))
        );
    }
    b.SolidLoop(points, star, Tex::Brick);

    b.Finish(true);
    return map;
}

void TestMaps::LoadTextures(Map& map) {
    for (const char* path : Textures::Paths) {
        map.AddTexture(std::make_shared<GLTexture>(path));
    }
}
