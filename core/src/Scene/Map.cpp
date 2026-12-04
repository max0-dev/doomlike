#include "doomlike/Scene/Map.h"
#include "doomlike/Asset/Refs.h"
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include <algorithm>
#include <cstddef>
#include <float.h>
#include <format>
#include <memory>
#include <vector>
#include "Logging/CoreLog.h"
#include "doomlike/Rendering/OpenGL/GLTexture.h"
#include "glm/ext/vector_float3.hpp"
#include "glm/geometric.hpp"
#include <ranges>
using namespace DoomlikeCore;

void Map::BuildMesh() {
    std::vector<float> vbo;
    std::vector<std::vector<unsigned int>> indicesPerTexture(mTextures.size());
    std::vector<std::vector<Edge>> edgesPerSector(mSectors.size());
    auto pushQuad = [&](TextureID texture, unsigned int offset) {
        auto& indices = indicesPerTexture[texture];
        indices.insert(
            indices.end(),
            {offset + 0, offset + 2, offset + 1, offset + 1, offset + 2, offset + 3}
        );
    };
    for(const auto& linedef : mLinedefs) {
        if(linedef.front == NoSidedef) {
            Log::Error("Invalid linedef");
            return;
        }

        glm::vec2 v0 = mVertices[linedef.v1] - mVertices[linedef.v0];
        glm::vec3 normal(v0.y, 0.0f, -v0.x);
        normal = glm::normalize(normal);

        if(linedef.back == NoSidedef) {
            // One sided wall
            Sidedef side = mSidedefs[linedef.front];
            Sector sector = mSectors[side.sector];

            edgesPerSector[side.sector].emplace_back(linedef.v0, linedef.v1);

            HardRef<GLTexture> texture;
            // Has to have a texture for now, later will add fallback defaults
            if(side.middle == NoTexture) { continue; }
            texture = mTextures[side.middle];
            // 8 = Vertex size vec3 pos, vec3 normal, vec2 uv
            unsigned int offset = vbo.size() / 8;

            auto push_point = [&](glm::vec2 p, float z, float anchorZ, float dist) {
                vbo.push_back(p.x);
                vbo.push_back(z);
                vbo.push_back(p.y);
                vbo.push_back(normal.x);
                vbo.push_back(normal.y);
                vbo.push_back(normal.z);
                vbo.push_back((dist + side.uvOffset.x) / texture->GetWidth());
                vbo.push_back((z - anchorZ + side.uvOffset.y) / texture->GetHeight());
            };

            push_point(mVertices[linedef.v0], sector.floorZ, sector.ceilZ, 0);
            push_point(mVertices[linedef.v1], sector.floorZ, sector.ceilZ, glm::distance(mVertices[linedef.v1], mVertices[linedef.v0]));
            push_point(mVertices[linedef.v0], sector.ceilZ, sector.ceilZ, 0);
            push_point(mVertices[linedef.v1], sector.ceilZ, sector.ceilZ, glm::distance(mVertices[linedef.v1], mVertices[linedef.v0]));
            pushQuad(side.middle, offset);
        }
        else {
            Sidedef front = mSidedefs[linedef.front];
            Sidedef back = mSidedefs[linedef.back];
            Sector s0 = mSectors[front.sector];
            Sector s1 = mSectors[back.sector];
            
            if (front.sector != back.sector) {
                edgesPerSector[front.sector].emplace_back(linedef.v0, linedef.v1);
                edgesPerSector[back.sector].emplace_back(linedef.v1, linedef.v0);
            }

            unsigned int offset = vbo.size() / 8;
            float min_floorZ = std::min(s0.floorZ, s1.floorZ);
            float max_floorZ = std::max(s0.floorZ, s1.floorZ);
            
            HardRef<GLTexture> texture;
            // Has to have a texture for now, later will add fallback defaults
            Sidedef currentSide;
            bool flipNormal = false;
            auto push_point = [&](glm::vec2 p, float z, float anchorZ, float dist) {
                vbo.push_back(p.x);
                vbo.push_back(z);
                vbo.push_back(p.y);
                if(flipNormal) {
                    vbo.push_back(-normal.x);
                    vbo.push_back(-normal.y);
                    vbo.push_back(-normal.z);    
                } else {
                    vbo.push_back(normal.x);
                    vbo.push_back(normal.y);
                    vbo.push_back(normal.z);
                }
                vbo.push_back((dist + currentSide.uvOffset.x) / texture->GetWidth());
                vbo.push_back((z - anchorZ + currentSide.uvOffset.y) / texture->GetHeight());    
            };
            
            if(min_floorZ != max_floorZ && front.bottom != NoTexture) {
                
                if(s1.floorZ < s0.floorZ) {
                    currentSide = back;
                    flipNormal = true;
                }
                else {
                    currentSide = front;
                    flipNormal = false;
                }
                texture = mTextures[currentSide.bottom];
                
                push_point(mVertices[linedef.v0], min_floorZ, max_floorZ, 0);
                push_point(mVertices[linedef.v1], min_floorZ, max_floorZ, glm::distance(mVertices[linedef.v1],mVertices[linedef.v0]));
                push_point(mVertices[linedef.v0], max_floorZ, max_floorZ, 0);
                push_point(mVertices[linedef.v1], max_floorZ, max_floorZ, glm::distance(mVertices[linedef.v1],mVertices[linedef.v0]));
                pushQuad(currentSide.bottom, offset);
            }

            offset = vbo.size() / 8;
            float min_ceilZ = std::min(s0.ceilZ, s1.ceilZ);
            float max_ceilZ = std::max(s0.ceilZ, s1.ceilZ);
            if(min_ceilZ != max_ceilZ && front.top != NoTexture) {
                
                if(s1.ceilZ > s0.ceilZ) {
                    currentSide = back;
                    flipNormal = true;
                }
                else {
                    currentSide = front;
                    flipNormal = false;
                }

                texture = mTextures[currentSide.top];

                push_point(mVertices[linedef.v0], min_ceilZ, min_ceilZ, 0);
                push_point(mVertices[linedef.v1], min_ceilZ, min_ceilZ, glm::distance(mVertices[linedef.v1],mVertices[linedef.v0]));
                push_point(mVertices[linedef.v0], max_ceilZ, min_ceilZ, 0);
                push_point(mVertices[linedef.v1], max_ceilZ, min_ceilZ, glm::distance(mVertices[linedef.v1],mVertices[linedef.v0]));
                pushQuad(currentSide.top, offset);
            }
        }
    }

    std::vector<std::vector<Loop>> unfilteredLoopsPerSector(mSectors.size());
    for(int sectorID = 0; sectorID < mSectors.size(); sectorID++) {
        std::vector<Loop> loops;
        auto& edges = edgesPerSector[sectorID];
        if(edges.size() == 0) {
            Log::Error(std::format("Found no edges on sector: {}", sectorID));
            continue;
        }
        Loop currentLoop;
        VertexID startPoint = edges[0].from;
        currentLoop.push_back(edges[0].from);
        VertexID next = edges[0].to;
        std::vector<bool> used(edges.size(), false);
        used[0] = true;

        int usedCount = 1;
        while (usedCount < edges.size()) {
            bool progress = false;
            for(int i = 0; i < edges.size(); i++) {
                if(used[i]) { continue; }
                const auto& edge = edges[i];

                if(startPoint == -1) {
                    startPoint = edge.from;
                    currentLoop.push_back(startPoint);
                    next = edge.to;
                    used[i] = true;
                    usedCount++;
                    progress = true;
                    continue;
                }
                if(edge.from == next) {
                    currentLoop.push_back(next);
                    used[i] = true;
                    usedCount++;
                    next = edge.to;
                    progress = true;
                    if(edge.to == startPoint) {
                        loops.push_back(currentLoop);
                        currentLoop.clear();
                        startPoint = -1;
                        next = -1;
                    }
                }
            }
            if(!progress) {
                Log::Error(std::format("Unclosed loop found at sector: {}", sectorID));
                break;
            }
        }

        if(startPoint != -1) {
            Log::Error(std::format("Unclosed loop found at sector: {}", sectorID));
            loops.clear();
        }

        unfilteredLoopsPerSector[sectorID] = std::move(loops);
    }

    auto signedArea = [&](const Loop& loop) {
        float sum = 0.0f;
        for(int i = 0; i < loop.size(); i++) {
            const auto& a = mVertices[loop[i]];
            const auto& b = mVertices[loop[(i + 1) % loop.size()]];
            sum += a.x * b.y - b.x * a.y;
        }
        return sum / 2.0f;
    };
    
    std::vector<SectorPolygon> sectorPolygons(mSectors.size());
    for(int sectorID = 0; sectorID < unfilteredLoopsPerSector.size(); sectorID++) {
        SectorPolygon polygon;
        for (auto& loop : unfilteredLoopsPerSector[sectorID]) {
            float area = signedArea(loop);
            if(area < 0) {
                if(!polygon.outer.empty()) {
                    Log::Error(std::format("Caught multiple outer loops on sector: {}", sectorID));
                    polygon = {};
                    break;
                }
                else {
                    polygon.outer = std::move(loop);
                }
            }
            else if(area > 0) {
                polygon.holes.push_back(std::move(loop));
            }
            else {
                Log::Error(std::format("Zero area of a polygon of sector: {}", sectorID));
            }
        }
        if(polygon.outer.empty()) {
            if(!unfilteredLoopsPerSector[sectorID].empty()) {
                Log::Error(std::format("No outer loop found on sector: {}", sectorID));
                continue;
            }
        }
        sectorPolygons[sectorID] = std::move(polygon);
    }

    std::vector<unsigned int> ebo;
    mBatches.clear();
    for (size_t texture = 0; texture < indicesPerTexture.size(); texture++) {
        const auto& indices = indicesPerTexture[texture];
        if (indices.empty()) {
            continue;
        }
        mBatches.push_back(
            {.startIndex = static_cast<unsigned int>(ebo.size()),
             .length = static_cast<unsigned int>(indices.size()),
             .texture = mTextures[texture]}
        );
        ebo.insert(ebo.end(), indices.begin(), indices.end());
    }

    mMesh = std::make_unique<GLStaticMesh>(vbo, ebo);
}