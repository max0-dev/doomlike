#pragma once
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include <glm/vec2.hpp>
#include <memory>
#include <span>
#include <vector>

namespace DoomlikeCore {

    // Indices into the Map's arrays.
    using VertexID = int;
    using SectorID = int;
    using SidedefID = int;
    constexpr SidedefID NoSidedef = -1;

    struct Sector {
        float floorZ = 0.0F;
        float ceilZ = 0.0F;
    };
    struct Sidedef {
        SectorID sector = -1;
    };
    // 2D map space, y up (like Doom). Walking v0 -> v1, the front side is on the right,
    // so a sector's outer boundary runs clockwise and its holes counter-clockwise.
    struct Linedef {
        VertexID v0 = 0;
        VertexID v1 = 0;
        SidedefID front = NoSidedef;
        SidedefID back = NoSidedef; // NoSidedef: one-sided (solid) wall
    };

    class Map {
      private:
        std::vector<glm::vec2> mVertices;
        std::vector<Sector> mSectors;
        std::vector<Sidedef> mSidedefs;
        std::vector<Linedef> mLinedefs;

      public:
        VertexID AddVertex(glm::vec2 pos) {
            mVertices.push_back(pos);
            return static_cast<VertexID>(mVertices.size() - 1);
        }
        SectorID AddSector(const Sector& sector) {
            mSectors.push_back(sector);
            return static_cast<SectorID>(mSectors.size() - 1);
        }
        SidedefID AddSidedef(const Sidedef& sidedef) {
            mSidedefs.push_back(sidedef);
            return static_cast<SidedefID>(mSidedefs.size() - 1);
        }
        void AddLinedef(const Linedef& linedef) { mLinedefs.push_back(linedef); }

        [[nodiscard]] std::span<const glm::vec2> GetVertices() const { return mVertices; }
        [[nodiscard]] std::span<const Sector> GetSectors() const { return mSectors; }
        [[nodiscard]] std::span<const Sidedef> GetSidedefs() const { return mSidedefs; }
        [[nodiscard]] std::span<const Linedef> GetLinedefs() const { return mLinedefs; }

        std::shared_ptr<GLStaticMesh> BuildMesh() const;
    };
} // namespace DoomlikeCore
