#pragma once
#include "doomlike/App/App.h"
#include "doomlike/Scene/FreeLook3D.h"

namespace DoomlikeEditor {
    class EditorApp : public DoomlikeCore::App {
      private:
        void Update(double dt) override;
        void Render() override;
        DoomlikeCore::FreeLook3D mCamera;
      public:
        EditorApp();
    };
} // namespace DoomlikeEditor
