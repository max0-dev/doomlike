#pragma once
#include "doomlike/Rendering/OpenGL/GLHandle.h"
#include <string>

namespace DoomlikeCore {
    class GLTexture {
      private:
        GLHandle<GLTextureDestructor> mHandle;
        int mWidth = 0;
        int mHeight = 0;
      public:
        GLTexture(std::string source);
        void Bind(GLenum textureSlot = GL_TEXTURE0);
        GLuint GetHandle() const;
        int GetWidth() const { return mWidth; }
        int GetHeight() const { return mHeight; }
    };
} // namespace DoomlikeCore
