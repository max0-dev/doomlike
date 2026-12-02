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
#include <glm/glm.hpp>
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

    shader.Set("model", glm::mat4(1.0F));
    shader.Set("view", mCamera.GetViewMatrix());
    shader.Set("proj", mCamera.GetProjectionMatrix());
    shader.Set("cameraPos", mCamera.GetPosition());

    shader.Bind();
    glBindTextureUnit(0, whiteTexture.get());
    vao.Bind();
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // Map test

    static GLShader map_shader("res/core/debug_flat.vert", "res/core/debug_flat.frag");
    static Map map(TestMaps::MakeThreeRooms());
    static GLVertexArrayObject map_vao;
    static std::shared_ptr<GLStaticMesh> mesh = map.BuildMesh();
    static bool mapInit = false;
    if(!mapInit) {
        map_vao.GetLayout().PushFloat(3);   // location 0: aPos (the only attribute)
        mapInit = true;
    }
    map_vao.AddBuffer(mesh->GetVBO());
    map_vao.Bind();
    mesh->GetEBO().Bind();
    
    map_shader.Bind();
    map_shader.Set("model", glm::scale(glm::identity<glm::mat4>(), glm::vec3(0.01f)));
    map_shader.Set("view", mCamera.GetViewMatrix());
    map_shader.Set("proj", mCamera.GetProjectionMatrix());
    map_shader.Set("color", glm::vec3(0.8F, 0.6F, 0.4F));
    glDrawElements(GL_TRIANGLES, mesh->GetEBO().GetCount(), GL_UNSIGNED_INT, 0);

}
