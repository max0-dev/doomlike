#include "doomlike/App/Window.h"
#include "Logging/CoreLog.h"
#include <GLFW/glfw3.h>
#include <cassert>
#include <format>
#include <string_view>
#include <utility>

namespace {
#ifdef DOOMLIKE_DEBUG
    std::string_view GLDebugSourceName(GLenum source) {
        switch (source) {
        case GL_DEBUG_SOURCE_API: return "API";
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "Window System";
        case GL_DEBUG_SOURCE_SHADER_COMPILER: return "Shader Compiler";
        case GL_DEBUG_SOURCE_THIRD_PARTY: return "Third Party";
        case GL_DEBUG_SOURCE_APPLICATION: return "Application";
        default: return "Other";
        }
    }

    std::string_view GLDebugTypeName(GLenum type) {
        switch (type) {
        case GL_DEBUG_TYPE_ERROR: return "Error";
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "Deprecated";
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: return "Undefined Behavior";
        case GL_DEBUG_TYPE_PORTABILITY: return "Portability";
        case GL_DEBUG_TYPE_PERFORMANCE: return "Performance";
        case GL_DEBUG_TYPE_MARKER: return "Marker";
        default: return "Other";
        }
    }

    void APIENTRY GLDebugCallback(
        GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei /*length*/,
        const GLchar* message, const void* /*userParam*/
    ) {
        std::string text = std::format(
            "[OpenGL {} | {} | {}] {}", GLDebugSourceName(source), GLDebugTypeName(type), id,
            message
        );
        switch (severity) {
        case GL_DEBUG_SEVERITY_HIGH: Log::Error(std::move(text)); break;
        case GL_DEBUG_SEVERITY_MEDIUM:
        case GL_DEBUG_SEVERITY_LOW: Log::Warn(std::move(text)); break;
        default: Log::Info(std::move(text)); break;
        }
    }

    void EnableGLDebugOutput() {
        GLint flags = 0;
        glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
        if ((flags & GL_CONTEXT_FLAG_DEBUG_BIT) == 0 || glDebugMessageCallback == nullptr) {
            Log::Warn("OpenGL debug context unavailable; GL debug output disabled");
            return;
        }
        glEnable(GL_DEBUG_OUTPUT);
        // Report on the calling thread, inside the offending GL call, so a breakpoint in
        // GLDebugCallback shows the call stack that caused it.
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(GLDebugCallback, nullptr);
        // Drop driver chatter (e.g. NVIDIA's buffer placement notes).
        glDebugMessageControl(
            GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE
        );
        Log::Info("OpenGL debug output enabled");
    }
#endif
} // namespace

DoomlikeCore::Window::Window() : DoomlikeCore::Window(WindowContext{}) {}

DoomlikeCore::Window::Window(WindowContext context) : mContext(std::move(context)) {
    int glfwSuccess = glfwInit();

    assert(glfwSuccess == GLFW_TRUE);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
#ifdef DOOMLIKE_DEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    mPtr = glfwCreateWindow(
        mContext.width, mContext.height, mContext.title.c_str(), nullptr, nullptr
    );
    assert(mPtr != nullptr);

    glfwMakeContextCurrent(mPtr);
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    assert(err == GLEW_OK);
    Log::Info("Created a window!");
#ifdef DOOMLIKE_DEBUG
    EnableGLDebugOutput();
#endif

    glfwSetWindowSizeCallback(mPtr, [](GLFWwindow*, int width, int height) {
        glViewport(0, 0, width, height);
    });

    glEnable(GL_CULL_FACE);
}

DoomlikeCore::Window::~Window() {
    glfwDestroyWindow(mPtr);
    glfwTerminate();
}
void DoomlikeCore::Window::SwapBuffers() { glfwSwapBuffers(mPtr); }
bool DoomlikeCore::Window::ShouldClose() const { return glfwWindowShouldClose(mPtr); }
