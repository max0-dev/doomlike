#include "doomlike/App/App.h"
#include "doomlike/App/Window.h"
#include <GLFW/glfw3.h>
#include <fmt/base.h>
#include <memory>

using namespace DoomlikeCore;

static App* sInstance = nullptr;

App::App() {
    mWindow = std::make_unique<Window>();
    sInstance = this;
}

void App::Run() {
    while (!mWindow->ShouldClose()) {
        double lastTime = glfwGetTime();
        glfwPollEvents();

        Update(mDeltaTime);

        Render();

        mWindow->SwapBuffers();
        mDeltaTime = glfwGetTime() - lastTime;
    }
}

App& App::instance() { return *sInstance; }

App::~App() { sInstance = nullptr; }
