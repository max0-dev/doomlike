#pragma once
#include <glm/glm.hpp>
#include <doomlike/Input/Keys.h>
#include <doomlike/Input/Mouse.h>

namespace DoomlikeCore {
    class InputManager {
      private:
        static InputManager& instance() {
            static InputManager sInstance;
            return sInstance;
        }

      public:
        static bool IsKeyDown(Key key);
        static glm::vec2 GetMousePosition();
        static CursorMode GetCursorMode();
        static void SetCursorMode(CursorMode mode);
    };
} // namespace DoomlikeCore
