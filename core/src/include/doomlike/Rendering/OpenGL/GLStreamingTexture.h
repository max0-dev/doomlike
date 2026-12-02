#pragma once
#include "doomlike/Rendering/OpenGL/GLHandle.h"

namespace DoomlikeCore {
    class GLStreamingTexture {
      private:
        GLHandle<GLTextureDestructor> mTexture;
        GLHandle<GLFrameBufferDestructor> mReadFBO;
        int mWidth;
        int mHeight;

      public:
        GLStreamingTexture(int width, int height);
    };
} // namespace DoomlikeCore
