#include "doomlike/Scene/Map.h"
#include "doomlike/Asset/Refs.h"
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <vector>
#include "Logging/CoreLog.h"
#include "doomlike/Rendering/OpenGL/GLTexture.h"
#include "glm/ext/vector_float3.hpp"
#include "glm/geometric.hpp"
#include <mapbox/earcut.hpp>
#include <array>

using namespace DoomlikeCore;

float Cross(glm::vec2 a, glm::vec2 b, glm::vec2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool SegmentsCross(glm::vec2 a, glm::vec2 b, glm::vec2 A, glm::vec2 B) {
    const float d1 = Cross(A, B, a);
    const float d2 = Cross(A, B, b);
    const float d3 = Cross(a, b, A);
    const float d4 = Cross(a, b, B);

    return ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) &&
           ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0));
}

bool OnSegment(glm::vec2 a, glm::vec2 b, glm::vec2 p) {
    return std::min(a.x, b.x) <= p.x && p.x <= std::max(a.x, b.x) &&
           std::min(a.y, b.y) <= p.y && p.y <= std::max(a.y, b.y);
}

void Map::BuildMesh() {
    std::vector<float> vbo;
    std::vector<std::vector<unsigned int>> indicesPerTexture(mTextures.size());
    std::vector<std::vector<Edge>> edgesPerSector(mSectors.size());
    auto pushQuad = [&](TextureID texture, unsigned int offset, bool flip) {
        auto& indices = indicesPerTexture[texture];
        if(flip) {
            indices.insert(
                indices.end(),
                {offset + 0, offset + 1, offset + 2, offset + 1, offset + 3, offset + 2}
            );
        }else {
            indices.insert(
                indices.end(),
                {offset + 0, offset + 2, offset + 1, offset + 1, offset + 2, offset + 3}
            );
        }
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
            pushQuad(side.middle, offset, false);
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
            
            if(min_floorZ != max_floorZ) {
                
                if(s1.floorZ < s0.floorZ) {
                    currentSide = back;
                    flipNormal = true;
                }
                else {
                    currentSide = front;
                    flipNormal = false;
                }
                if(currentSide.bottom == NoTexture) { return; }
                texture = mTextures[currentSide.bottom];
                
                float dist = glm::distance(mVertices[linedef.v0],mVertices[linedef.v1]);

                push_point(mVertices[linedef.v0], min_floorZ, max_floorZ, dist);
                push_point(mVertices[linedef.v1], min_floorZ, max_floorZ, 0);
                push_point(mVertices[linedef.v0], max_floorZ, max_floorZ, dist);
                push_point(mVertices[linedef.v1], max_floorZ, max_floorZ, 0);
                
                pushQuad(currentSide.bottom, offset, flipNormal);
            }

            offset = vbo.size() / 8;
            float min_ceilZ = std::min(s0.ceilZ, s1.ceilZ);
            float max_ceilZ = std::max(s0.ceilZ, s1.ceilZ);
            if(min_ceilZ != max_ceilZ) {
                
                if(s1.ceilZ > s0.ceilZ) {
                    currentSide = back;
                    flipNormal = true;
                }
                else {
                    currentSide = front;
                    flipNormal = false;
                }
                if(currentSide.top == NoTexture) { return; }
                texture = mTextures[currentSide.top];

                float dist = glm::distance(mVertices[linedef.v0],mVertices[linedef.v1]);
                float u0 = flipNormal ? 0.0f : dist;
                float u1 = flipNormal ? dist : 0.0f;

                push_point(mVertices[linedef.v0], min_ceilZ, min_ceilZ, u0);
                push_point(mVertices[linedef.v1], min_ceilZ, min_ceilZ, u1);
                push_point(mVertices[linedef.v0], max_ceilZ, min_ceilZ, u0);
                push_point(mVertices[linedef.v1], max_ceilZ, min_ceilZ, u1);

                pushQuad(currentSide.top, offset, flipNormal);
            }
        }
    }

    // Sorting edges to loops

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

    // Sorting loops into proper polygons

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

    // Sorting polygons to bridged loops
    // Tried to implement my own clipping algorithm and then realized i could use earclip, i treasure it
    /*
    std::vector<Loop> bridgedLoopsPerSector(mSectors.size()); 
    for(int sectorID = 0; sectorID < sectorPolygons.size(); sectorID++) {
        const auto& polygon = sectorPolygons[sectorID];
        std::vector<Edge> bridges;
        std::vector<bool> bridgedHoles(polygon.holes.size(), false);

        bool failed = false;

        for(int holeIndex = 0; holeIndex < polygon.holes.size(); holeIndex++) {
            const auto& hole = polygon.holes[holeIndex];
            Edge bridge{.from=-1, .to=-1};
            for(const auto& vertexID : hole) {
                const auto& a = mVertices[vertexID];

                auto checkCrossing = [](glm::vec2 a, glm::vec2 b, glm::vec2 A, glm::vec2 B) {
                    if(SegmentsCross(a, b, A, B)) { return true; }
                    if(A != a && A != b && Cross(a, b, A) == 0 && OnSegment(a, b, A)) { return true; }
                    return false;
                };

                auto checkEndpoints = [&](VertexID from, VertexID to) {
                    for(const auto& bridge : bridges) {
                        if(bridge.from == from || bridge.from == to || bridge.to == from || bridge.to == to) { return true; }
                    }
                    return false;
                };

                for (const auto& bID : polygon.outer) {
                    const auto& b = mVertices[bID];

                    bool crossed = false;
                    for (const auto& edge : edgesPerSector[sectorID]) {
                        const auto& A = mVertices[edge.from];
                        const auto& B = mVertices[edge.to];

                        if(checkCrossing(a, b, A, B)) { crossed = true; }
                    }
                    for (const auto& edge : bridges) {
                        const auto& A = mVertices[edge.from];
                        const auto& B = mVertices[edge.to];

                        if(checkCrossing(a, b, A, B)) { crossed = true; }
                    }

                    if(checkEndpoints(bID, vertexID)) { crossed = true; }

                    if(!crossed) {
                        bridge.from = bID;
                        bridge.to = vertexID;
                        bridgedHoles[holeIndex] = true;
                        break;
                    }
                }
                if(bridge.from != -1) {
                    bridges.push_back(bridge);
                    break;              
                } else {
                    for (int i = 0; i < polygon.holes.size(); i++) {
                        const auto& bridgedHole = polygon.holes[i];
                        if(bridgedHole == hole || bridgedHoles[i] == false) { continue; }
                        
                        for (const auto& bID : bridgedHole) {
                            const auto& b = mVertices[bID];
    
                            bool crossed = false;
                            for (const auto& edge : edgesPerSector[sectorID]) {
                                const auto& A = mVertices[edge.from];
                                const auto& B = mVertices[edge.to];
    
                                if(checkCrossing(a, b, A, B)) { crossed = true; }
                            }
                            for (const auto& edge : bridges) {
                                const auto& A = mVertices[edge.from];
                                const auto& B = mVertices[edge.to];
    
                                if(checkCrossing(a, b, A, B)) { crossed = true; }
                            }

                            if(checkEndpoints(bID, vertexID)) { crossed = true; }

                            if(!crossed) {
                                bridge.from = bID;
                                bridge.to = vertexID;
                                bridgedHoles[holeIndex] = true;
                                break;
                            }
                        }
                    }
                    if(bridge.from != -1) {
                        bridges.push_back(bridge);
                        break;
                    }
                }
            }
            if(bridge.from == -1) {
                Log::Error(std::format("No bridge found when building sector polygon on sector: {}", sectorID));
                failed = true;
            }
        }

        if(failed) { continue; }

        Loop bridgedLoop;
        for(const auto& vertex : polygon.outer) {
            bridgedLoop.push_back(vertex);
        }
        std::vector<bool> usedBridges(bridges.size(), false);
        for(int v = 0; v < bridgedLoop.size(); v++) {          
            for(int b = 0; b < bridges.size(); b++) {
                const auto& vertex = bridgedLoop[v];
                const auto& bridge = bridges[b];
                if(bridge.from == vertex && usedBridges[b] == false) {
                    for(const auto& hole : polygon.holes) {
                        auto it = std::ranges::find(hole, bridge.to);
                        if(it != hole.end()) {
                            // bridging
                            usedBridges[b] = true;
                            int pos = it - hole.begin();
                            for(int k = 0; k <= hole.size(); k++) {
                                int index = (pos + k) % hole.size();
                                bridgedLoop.insert(bridgedLoop.begin() + (v + 1) + k, hole[index]);
                            }
                            bridgedLoop.insert(bridgedLoop.begin() + (v + 1) + (hole.size() + 1), bridgedLoop[v]);
                            break;
                        }
                    }
                }
            }
        }

        bridgedLoopsPerSector[sectorID] = std::move(bridgedLoop);
    }
    */
    std::vector<unsigned int> ebo;
    mBatches.clear();

    using Point = std::array<float, 2>;
    
    for(int sectorID = 0; sectorID < sectorPolygons.size(); sectorID++) {
        const auto& polygon = sectorPolygons[sectorID];
        std::vector<std::vector<Point>> rings;
        std::vector<VertexID> ids;
    
        auto addRing = [&](const Loop& loop) {
            auto& ring = rings.emplace_back();
            for(const auto& id : loop) {
                ring.push_back({mVertices[id].x, mVertices[id].y});
                ids.push_back(id);
            }
        };

        addRing(polygon.outer);
        for(const auto& hole : polygon.holes) { addRing(hole); }
        std::vector<uint32_t> tris = mapbox::earcut<uint32_t>(rings);
        if(tris.empty()) { continue; }
        bool earcutClockwise = Cross(mVertices[ids[tris[0]]], mVertices[ids[tris[1]]], mVertices[ids[tris[2]]]) < 0.0f;

        auto emitFlat = [&](TextureID textureID, float z, float normalY, bool clockwise) {
            if(textureID == NoTexture) { return; }
            const auto& texture = mTextures[textureID];
            unsigned int offset = vbo.size() / 8;

            for(const auto& v : ids) {
                const auto& vertex = mVertices[v];
                vbo.insert(vbo.end(), {vertex.x, z, vertex.y, 0.0f, normalY, 0.0f, vertex.x / texture->GetWidth(), vertex.y / texture->GetHeight()});
            }

            bool flip = clockwise != earcutClockwise;

            for(int i = 0; i < tris.size(); i+=3) {
                //{offset + 0, offset + 2, offset + 1, offset + 1, offset + 2, offset + 3}
                indicesPerTexture[textureID].push_back(offset + tris[i]);
                indicesPerTexture[textureID].push_back(offset + tris[i + (flip ? 2 : 1)]);
                indicesPerTexture[textureID].push_back(offset + tris[i + (flip ? 1 : 2)]);
            }
        };

        const auto& sector = mSectors[sectorID];
        emitFlat(sector.floorTexture, sector.floorZ, 1.0f, true);
        emitFlat(sector.ceilTexture, sector.ceilZ, -1.0f, false);
    }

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