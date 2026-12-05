#include "doomlike/Scene/TestMaps.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <map>
#include <numbers>
#include <utility>
#include <vector>

using namespace DoomlikeCore;

namespace {
    // The edges facing each sector, directed so the sector is on their right.
    std::vector<std::vector<Edge>> EdgesBySector(const Map& map) {
        std::vector<std::vector<Edge>> edges(map.GetSectors().size());
        for (const Linedef& line : map.GetLinedefs()) {
            const SectorID front = map.GetSidedefs()[static_cast<size_t>(line.front)].sector;
            edges[static_cast<size_t>(front)].push_back({line.v0, line.v1});
            if (line.back != NoSidedef) {
                const SectorID back = map.GetSidedefs()[static_cast<size_t>(line.back)].sector;
                edges[static_cast<size_t>(back)].push_back({line.v1, line.v0});
            }
        }
        return edges;
    }

    // Sector on the right: outer loops are clockwise, holes counter-clockwise, so the negated
    // shoelace sum of a sector's edges is its area.
    std::vector<double> SectorAreas(const Map& map) {
        const auto vertices = map.GetVertices();
        std::vector<double> areas;
        for (const auto& sectorEdges : EdgesBySector(map)) {
            double twiceArea = 0.0;
            for (const Edge& e : sectorEdges) {
                const glm::vec2 a = vertices[static_cast<size_t>(e.from)];
                const glm::vec2 b = vertices[static_cast<size_t>(e.to)];
                twiceArea -= static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
            }
            areas.push_back(twiceArea / 2.0);
        }
        return areas;
    }

    bool IsTestTexture(TextureID id, bool optional) {
        if (id == NoTexture) {
            return optional;
        }
        return id >= 0 && static_cast<size_t>(id) < TestMaps::Textures::Paths.size();
    }

    // What every test map must satisfy, whatever its shape.
    void CheckWellFormed(const Map& map) {
        const auto vertexCount = map.GetVertices().size();
        const auto sectorCount = map.GetSectors().size();
        const auto sidedefCount = map.GetSidedefs().size();
        REQUIRE(sectorCount > 0);

        for (const Sector& sector : map.GetSectors()) {
            CHECK(sector.floorZ < sector.ceilZ);
            CHECK(IsTestTexture(sector.floorTexture, false));
            CHECK(IsTestTexture(sector.ceilTexture, false));
        }
        for (const Sidedef& side : map.GetSidedefs()) {
            REQUIRE(side.sector >= 0);
            REQUIRE(static_cast<size_t>(side.sector) < sectorCount);
            CHECK(IsTestTexture(side.top, true));
            CHECK(IsTestTexture(side.bottom, true));
            CHECK(IsTestTexture(side.middle, true));
        }
        for (const Linedef& line : map.GetLinedefs()) {
            REQUIRE(line.v0 != line.v1);
            REQUIRE(static_cast<size_t>(line.v0) < vertexCount);
            REQUIRE(static_cast<size_t>(line.v1) < vertexCount);
            REQUIRE(line.front != NoSidedef);
            REQUIRE(static_cast<size_t>(line.front) < sidedefCount);
            if (line.back != NoSidedef) {
                REQUIRE(static_cast<size_t>(line.back) < sidedefCount);
                const auto& sides = map.GetSidedefs();
                CHECK(sides[static_cast<size_t>(line.front)].sector != sides[static_cast<size_t>(line.back)].sector);
            }
        }

        // Simple closed loops: in every sector, each vertex is left by exactly one edge and
        // entered by exactly one (so an outline never touches itself), and exactly one of the
        // loops is clockwise, the outline: the sector is one connected area.
        const auto vertices = map.GetVertices();
        const auto edges = EdgesBySector(map);
        for (size_t sector = 0; sector < edges.size(); sector++) {
            CAPTURE(sector);
            REQUIRE(!edges[sector].empty());
            std::map<VertexID, VertexID> next;
            std::map<VertexID, int> entered;
            for (const Edge& e : edges[sector]) {
                CAPTURE(e.from);
                REQUIRE(next.emplace(e.from, e.to).second);
                REQUIRE(++entered[e.to] == 1);
            }
            REQUIRE(entered.size() == next.size());

            int outlines = 0;
            std::map<VertexID, bool> visited;
            for (const auto& [start, unused] : next) {
                if (visited[start]) {
                    continue;
                }
                double twiceArea = 0.0;
                VertexID v = start;
                do {
                    visited[v] = true;
                    const VertexID to = next.at(v);
                    const glm::vec2 a = vertices[static_cast<size_t>(v)];
                    const glm::vec2 b = vertices[static_cast<size_t>(to)];
                    twiceArea += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
                    v = to;
                } while (v != start);
                outlines += twiceArea < 0.0 ? 1 : 0;
            }
            CHECK(outlines == 1);
        }
    }

    void CheckAreas(const Map& map, const std::vector<double>& expected) {
        const std::vector<double> areas = SectorAreas(map);
        REQUIRE(areas.size() == expected.size());
        for (size_t sector = 0; sector < areas.size(); sector++) {
            CAPTURE(sector);
            CHECK(areas[sector] == expected[sector]);
        }
    }
} // namespace

TEST_CASE("three rooms test map is well formed", "[map]") {
    const Map map = TestMaps::MakeThreeRooms();
    CheckWellFormed(map);

    REQUIRE(map.GetSectors().size() == 3);
    REQUIRE(map.GetLinedefs().size() == 20);
    int twoSided = 0;
    for (const Linedef& line : map.GetLinedefs()) {
        twoSided += line.back != NoSidedef ? 1 : 0;
    }
    CHECK(twoSided == 2);
    CheckAreas(map, {258048.0, 163840.0, 32768.0});
}

TEST_CASE("hole zoo test map is well formed", "[map]") {
    const Map map = TestMaps::MakeHoleZoo();
    CheckWellFormed(map);
    CheckAreas(map, {915456.0});
}

TEST_CASE("nested sectors test map is well formed", "[map]") {
    const Map map = TestMaps::MakeNestedSectors();
    CheckWellFormed(map);
    CheckAreas(map, {786432.0, 245760.0, 16384.0});
}

TEST_CASE("stairs test map is well formed", "[map]") {
    const Map map = TestMaps::MakeStairs();
    CheckWellFormed(map);
    std::vector<double> expected = {131072.0};
    expected.insert(expected.end(), 16, 16384.0);
    expected.push_back(131072.0);
    CheckAreas(map, expected);
}

TEST_CASE("comb test map is well formed", "[map]") {
    const Map map = TestMaps::MakeComb();
    CheckWellFormed(map);
    CheckAreas(map, {385024.0});
}

TEST_CASE("room grid test map is well formed", "[map]") {
    const Map map = TestMaps::MakeRoomGrid(4);
    CheckWellFormed(map);
    CheckAreas(map, std::vector<double>(16, 61440.0));
    // 2 * 4 * 5 grid lines + 4 per pillar
    CHECK(map.GetLinedefs().size() == 40 + 16 * 4);
}

TEST_CASE("pillar field test map is well formed", "[map]") {
    const Map map = TestMaps::MakePillarField(4);
    CheckWellFormed(map);
    CheckAreas(map, {512.0 * 512.0 - 16.0 * 1024.0});
}

TEST_CASE("star room test map is well formed", "[map]") {
    constexpr int Spikes = 64;
    const Map map = TestMaps::MakeStarRoom(Spikes);
    CheckWellFormed(map);
    CHECK(map.GetLinedefs().size() == static_cast<size_t>(2 * Spikes));

    // 2 * spikes triangles from the centre, each between an outer and an inner vertex
    const double expected =
        2.0 * Spikes * 0.5 * 4096.0 * 3840.0 * std::sin(std::numbers::pi / Spikes);
    const std::vector<double> areas = SectorAreas(map);
    REQUIRE(areas.size() == 1);
    CHECK_THAT(areas[0], Catch::Matchers::WithinRel(expected, 1e-4));
}

TEST_CASE("doomlike level test map is well formed", "[map]") {
    // A few seeds and sizes: the cleanup has to hold for any layout.
    for (const auto& [seed, size] : {std::pair{1U, 48}, std::pair{7U, 64}, std::pair{42U, 96}}) {
        CAPTURE(seed, size);
        const Map map = TestMaps::MakeDoomlikeLevel(seed, size);
        CheckWellFormed(map);
        CHECK(map.GetSectors().size() > 10);

        // Every sector is a set of whole 64x64 cells
        for (const double area : SectorAreas(map)) {
            CHECK(area > 0.0);
            CHECK(std::fmod(area, 4096.0) == 0.0);
        }
    }
}

TEST_CASE("doomlike level is the same for the same seed", "[map]") {
    const Map a = TestMaps::MakeDoomlikeLevel(5, 64);
    const Map b = TestMaps::MakeDoomlikeLevel(5, 64);
    REQUIRE(a.GetSectors().size() == b.GetSectors().size());
    REQUIRE(a.GetLinedefs().size() == b.GetLinedefs().size());
    REQUIRE(a.GetVertices().size() == b.GetVertices().size());
    for (size_t i = 0; i < a.GetVertices().size(); i++) {
        CHECK(a.GetVertices()[i] == b.GetVertices()[i]);
    }
}
