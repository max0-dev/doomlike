#include "doomlike/Scene/Map.h"
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include <algorithm>
#include <memory>
#include <vector>
#include "Logging/CoreLog.h"
#include "glm/ext/vector_float3.hpp"
#include "glm/gtc/type_ptr.hpp"
using namespace DoomlikeCore;

std::shared_ptr<GLStaticMesh> Map::BuildMesh() const {
    std::vector<float> vbo;
    std::vector<unsigned int> ebo;
    for(const auto& linedef : mLinedefs) {
        if(linedef.front == NoSidedef) {
            Log::Error("Invalid linedef");
            return nullptr;
        }

        if(linedef.back == NoSidedef) {
            // One sided wall
            Sidedef side = mSidedefs[linedef.front];
            Sector sector = mSectors[side.sector];

            unsigned int offset = vbo.size() / 3;
            // p0
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(sector.floorZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p1
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(sector.floorZ);
            vbo.push_back(mVertices[linedef.v1].y);
            // p2
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(sector.ceilZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p3
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(sector.ceilZ);
            vbo.push_back(mVertices[linedef.v1].y);

            //t1
            ebo.push_back(offset + 0);
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            //t2
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            ebo.push_back(offset + 3);
        }
        else {
            // Portal
            Sidedef front = mSidedefs[linedef.front];
            Sidedef back = mSidedefs[linedef.back];
            Sector s0 = mSectors[front.sector];
            Sector s1 = mSectors[back.sector];

            unsigned int offset = vbo.size() / 3;
            float min_floorZ = std::min(s0.floorZ, s1.floorZ);
            float max_floorZ = std::max(s0.floorZ, s1.floorZ);

            // p0
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(min_floorZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p1
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(min_floorZ);
            vbo.push_back(mVertices[linedef.v1].y);
            // p2
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(max_floorZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p3
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(max_floorZ);
            vbo.push_back(mVertices[linedef.v1].y);

            //t1
            ebo.push_back(offset + 0);
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            //t2
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            ebo.push_back(offset + 3);

            offset = vbo.size() / 3;
            float min_ceilZ = std::min(s0.ceilZ, s1.ceilZ);
            float max_ceilZ = std::max(s0.ceilZ, s1.ceilZ);

            // p0
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(min_ceilZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p1
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(min_ceilZ);
            vbo.push_back(mVertices[linedef.v1].y);
            // p2
            vbo.push_back(mVertices[linedef.v0].x);
            vbo.push_back(max_ceilZ);
            vbo.push_back(mVertices[linedef.v0].y);
            // p3
            vbo.push_back(mVertices[linedef.v1].x);
            vbo.push_back(max_ceilZ);
            vbo.push_back(mVertices[linedef.v1].y);

            //t1
            ebo.push_back(offset + 0);
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            //t2
            ebo.push_back(offset + 1);
            ebo.push_back(offset + 2);
            ebo.push_back(offset + 3);
        }
    }
      
    return std::make_shared<GLStaticMesh>(vbo, ebo);
}