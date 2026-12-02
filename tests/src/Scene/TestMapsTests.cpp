#include "doomlike/Scene/TestMaps.h"
#include <catch2/catch_test_macros.hpp>
#include <map>
#include <utility>
#include <vector>

using namespace DoomlikeCore;

namespace {
    struct Edge {
        VertexID from;
        VertexID to;
    };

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
} // namespace

TEST_CASE("three rooms test map is well formed", "[map]") {
    const Map map = TestMaps::MakeThreeRooms();
    const auto vertices = map.GetVertices();

    REQUIRE(map.GetSectors().size() == 3);
    REQUIRE(map.GetLinedefs().size() == 20);

    int twoSided = 0;
    for (const Linedef& line : map.GetLinedefs()) {
        REQUIRE(line.v0 != line.v1);
        REQUIRE(line.front != NoSidedef);
        twoSided += line.back != NoSidedef ? 1 : 0;
    }
    CHECK(twoSided == 2);

    const auto edges = EdgesBySector(map);
    const std::vector<double> expectedArea = {258048.0, 163840.0, 32768.0};
    for (size_t sector = 0; sector < edges.size(); sector++) {
        CAPTURE(sector);

        // Closed loops: every vertex is entered as often as it is left.
        std::map<VertexID, int> balance;
        for (const Edge& e : edges[sector]) {
            balance[e.from]++;
            balance[e.to]--;
        }
        for (const auto& [vertex, count] : balance) {
            CAPTURE(vertex);
            CHECK(count == 0);
        }

        // Sector on the right: outer loops are clockwise, holes counter-clockwise, so the
        // negated shoelace sum is the sector's area.
        double twiceArea = 0.0;
        for (const Edge& e : edges[sector]) {
            const glm::vec2 a = vertices[static_cast<size_t>(e.from)];
            const glm::vec2 b = vertices[static_cast<size_t>(e.to)];
            twiceArea -= static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
        }
        CHECK(twiceArea / 2.0 == expectedArea[sector]);
    }
}
