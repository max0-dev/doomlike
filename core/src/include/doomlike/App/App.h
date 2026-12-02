#pragma once
#include "doomlike/App/Window.h"
#include "doomlike/Events/Event.h"
#include <memory>

namespace DoomlikeCore {
    class App {
      protected:
        std::unique_ptr<Window> mWindow;
        virtual void Update(double dt) {}
        virtual void Render() {}
        double mDeltaTime;
      public:
        App();
        App(const App&) = delete;
        App(App&&) = delete;
        App& operator=(const App&) = delete;
        App& operator=(App&&) = delete;
        static App& instance();
        void Run();
        virtual void RaiseEvent(Event&) {}
        const std::unique_ptr<Window>& GetWindow() const { return mWindow; }
        virtual ~App();
    };
} // namespace DoomlikeCore
