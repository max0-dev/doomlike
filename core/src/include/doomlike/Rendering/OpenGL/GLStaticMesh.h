#pragma once

#include "doomlike/Rendering/OpenGL/GLElementBufferObject.h"
#include "doomlike/Rendering/OpenGL/GLVertexBufferObject.h"
#include <assimp/mesh.h>
namespace DoomlikeCore {
    class GLStaticMesh {
      private:
        GLVertexBufferObject mVBO;
        GLElementBufferObject mEBO;

      public:
        GLStaticMesh(const aiMesh* mesh);
        GLStaticMesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);
        // False when the mesh was rejected (logged) and nothing was uploaded.
        [[nodiscard]] bool IsValid() const { return mEBO.GetCount() > 0; }
        const GLVertexBufferObject& GetVBO() const { return mVBO; }
        const GLElementBufferObject& GetEBO() const { return mEBO; }
    };
} // namespace DoomlikeCore
