#include "doomlike/EditorApp.h"
#include "doomlike/App/App.h"
#include "doomlike/Input/Mouse.h"
#include "doomlike/Rendering/OpenGL/GLHandle.h"
#include "doomlike/Rendering/OpenGL/GLShader.h"
#include "doomlike/Rendering/OpenGL/GLStaticMesh.h"
#include "doomlike/Rendering/OpenGL/GLVertexArrayObject.h"
#include "doomlike/Rendering/OpenGL/GLVertexBufferObject.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <array>
#include <chrono>
#include <glm/glm.hpp>
#include <spdlog/spdlog.h>
#include <memory>
#include "doomlike/Input/InputManager.h"
#include "doomlike/Scene/Map.h"
#include "doomlike/Scene/TestMaps.h"
#include "glm/ext/matrix_transform.hpp"

using namespace DoomlikeEditor;
using namespace DoomlikeCore;

EditorApp::EditorApp() {
    InputManager::SetCursorMode(CursorMode::Hidden);
}

void EditorApp::Update(double dt) {
    mCamera.OnUpdate(dt);
}

void EditorApp::Render() {
    // TEST: one triangle drawn with the object_lit shaders, lit by a directional light and
    // viewed through the free-look camera. Created on the first frame, kept in statics.
    static constexpr std::array<float, 24> vertices = {
        // position          // normal (towards the camera at z = -3)  // uv
        -0.5F, -0.5F, 0.0F,  0.0F, 0.0F, -1.0F,                        0.0F, 0.0F, // bottom left
        0.5F,  -0.5F, 0.0F,  0.0F, 0.0F, -1.0F,                        1.0F, 0.0F, // bottom right
        0.0F,  0.5F,  0.0F,  0.0F, 0.0F, -1.0F,                        0.5F, 1.0F, // top
    };
    static GLShader shader("res/core/object_lit.vert", "res/core/object_lit.frag");
    static GLVertexBufferObject vbo;
    static GLVertexArrayObject vao;
    // The shader multiplies every color by its textures; a 1x1 white texture makes them no-ops.
    static GLHandle<GLTextureDestructor> whiteTexture;
    static bool initialized = false;

    if (!initialized) {
        vbo.BufferData(static_cast<GLsizeiptr>(sizeof(vertices)), vertices.data());
        vao.GetLayout().PushFloat(3); // location 0: aPos
        vao.GetLayout().PushFloat(3); // location 1: aNormal
        vao.GetLayout().PushFloat(2); // location 2: aUV
        vao.AddBuffer(vbo);

        constexpr std::array<unsigned char, 4> white = {255, 255, 255, 255};
        glCreateTextures(GL_TEXTURE_2D, 1, whiteTexture.AssignThroughPtr());
        glTextureStorage2D(whiteTexture.get(), 1, GL_RGBA8, 1, 1);
        glTextureSubImage2D(whiteTexture.get(), 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, white.data());

        // Material. All three samplers read texture unit 0 (the white texture).
        shader.Set("material.albedo", glm::vec3(1.0F, 0.5F, 0.2F));
        shader.Set("material.ambient", glm::vec3(1.0F));
        shader.Set("material.diffuse", glm::vec3(1.0F));
        shader.Set("material.specular", glm::vec3(0.5F));
        shader.Set("material.shinnines", 32.0F); // must be > 0, pow(0, 0) is undefined
        shader.Set("material.albedoTex", 0);
        shader.Set("material.diffuseTex", 0);
        shader.Set("material.specularTex", 0);

        // Directional light shining mostly along +z, onto the camera-facing side.
        // Point lights are left zeroed; the shader skips any with constant != 1.
        shader.Set("dirLight.direction", glm::vec3(0.3F, -0.4F, 1.0F));
        shader.Set("dirLight.ambient", glm::vec3(0.15F));
        shader.Set("dirLight.diffuse", glm::vec3(0.8F));
        shader.Set("dirLight.specular", glm::vec3(1.0F));

        glEnable(GL_DEPTH_TEST);
        initialized = true;
    }

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(mWindow->GetNative(), &width, &height);
    if (width == 0 || height == 0) {
        return; // minimized
    }
    mCamera.UpdateProjectionMatrix(static_cast<float>(width), static_cast<float>(height));
    mCamera.UpdateViewMatrix();

    glClearColor(0.1F, 0.1F, 0.1F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    static GLShader map_shader("res/core/debug_flat.vert", "res/core/debug_flat.frag");
    static Map map = [] {
        // Any map from TestMaps.h; the large ones take a size, e.g. MakeRoomGrid(64),
        // MakePillarField(48), MakeStarRoom(10000).
        Map m = TestMaps::MakeDoomlikeLevel(1, 256);
        TestMaps::LoadTextures(m);
        return m;
    }();
    static bool mapInit = false;
    if(!mapInit) {
        const auto buildStart = std::chrono::steady_clock::now();
        map.BuildMesh();
        const std::chrono::duration<double, std::milli> buildTime =
            std::chrono::steady_clock::now() - buildStart;
        spdlog::info(
            "BuildMesh: {:.1f} ms ({} sectors, {} linedefs)", buildTime.count(),
            map.GetSectors().size(), map.GetLinedefs().size()
        );
        vao.AddBuffer(map.GetMesh()->GetVBO());
        map.GetMesh()->GetEBO().Bind();
        mapInit = true;
    }

    shader.Set("model", glm::scale(glm::mat4(1.0F), glm::vec3(1.0F / 64.0F)));
    shader.Set("view", mCamera.GetViewMatrix());
    shader.Set("proj", mCamera.GetProjectionMatrix());
    shader.Set("cameraPos", mCamera.GetPosition());

    for(const auto& batch : map.GetBatches()) {
        shader.Bind();
        glBindTextureUnit(0, batch.texture->GetHandle());
        vao.Bind();
        // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDrawElements(GL_TRIANGLES, batch.length, GL_UNSIGNED_INT, (void*)(batch.startIndex * sizeof(unsigned int)));
    }
}
