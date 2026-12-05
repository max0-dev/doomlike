#pragma once
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include "doomlike/Rendering/OpenGL/GLTexture.h"
#include <glm/vec2.hpp>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>
#include "doomlike/Asset/Refs.h"

namespace DoomlikeCore {

    using VertexID = int;
    using SectorID = int;
    using SidedefID = int;
    using TextureID = int;
    constexpr SidedefID NoSidedef = -1;
    constexpr TextureID NoTexture = -1;
    using Loop = std::vector<VertexID>;

    struct Sector {
        float floorZ = 0.0F;
        float ceilZ = 0.0F;
        TextureID floorTexture = NoTexture;
        TextureID ceilTexture = NoTexture;
    };
    struct Sidedef {
        SectorID sector = -1;

        TextureID top = NoTexture;
        TextureID bottom = NoTexture;
        TextureID middle = NoTexture;

        glm::vec2 uvOffset{0.0f};
    };
    struct Linedef {
        VertexID v0 = 0;
        VertexID v1 = 0;
        SidedefID front = NoSidedef;
        SidedefID back = NoSidedef; // NoSidedef: one-sided (solid) wall
    };

    struct Edge {
        VertexID from;
        VertexID to;
    };

    struct SectorPolygon{
        Loop outer;
        std::vector<Loop> holes;
    };

    struct MapRenderBatch {
        unsigned int startIndex;
        unsigned int length;
        HardRef<GLTexture> texture;
    };

    class Map {
      private:
        std::vector<glm::vec2> mVertices;
        std::vector<Sector> mSectors;
        std::vector<Sidedef> mSidedefs;
        std::vector<Linedef> mLinedefs;
        std::vector<HardRef<GLTexture>> mTextures;
        std::unique_ptr<GLStaticMesh> mMesh;
        std::vector<MapRenderBatch> mBatches;
        std::vector<TextureID> mBatcheCache;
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
        TextureID AddTexture(HardRef<GLTexture> texture) {
            mTextures.push_back(texture);
            return static_cast<TextureID>(mTextures.size() - 1);
        }
        void AddLinedef(const Linedef& linedef) { mLinedefs.push_back(linedef); }

        [[nodiscard]] std::span<const glm::vec2> GetVertices() const { return mVertices; }
        [[nodiscard]] std::span<const Sector> GetSectors() const { return mSectors; }
        [[nodiscard]] std::span<const Sidedef> GetSidedefs() const { return mSidedefs; }
        [[nodiscard]] std::span<const Linedef> GetLinedefs() const { return mLinedefs; }

        // Null until BuildMesh() has run.
        [[nodiscard]] const GLStaticMesh* GetMesh() const { return mMesh.get(); }
        [[nodiscard]] const std::vector<MapRenderBatch>& GetBatches() const { return mBatches; }
        [[nodiscard]] const std::vector<TextureID>& GetBatchCache() const { return mBatcheCache; }

        void BuildMesh();
    };
} // namespace DoomlikeCore
