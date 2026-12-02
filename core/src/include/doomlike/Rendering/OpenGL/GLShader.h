#pragma once
#include "doomlike/Rendering/OpenGL/GLHandle.h"
#include <GL/glew.h>
#include <cstddef>
#include <functional>
#include <glm/glm.hpp>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>

namespace DoomlikeCore {
    class GLShader {
      private:
        // Transparent hash so lookups by const char* / string_view don't allocate a std::string.
        struct StringHash {
            using is_transparent = void;
            size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
        };

        GLHandle<GLProgramDestructor> mHandle;
        std::unordered_map<std::string, GLint, StringHash, std::equal_to<>> mLocationCache;

      public:
        GLShader(std::string vertexPath, std::string fragmentPath);
        void Bind() const;
        // -1 when the uniform doesn't exist or was optimized out; setting -1 is a no-op in GL.
        GLint GetUniformLocation(const char* name);

        // Setters use glProgramUniform*, so the shader doesn't need to be bound.
        void Set(const char* name, bool value);
        void Set(const char* name, int value);
        void Set(const char* name, unsigned int value);
        void Set(const char* name, float value);

        void Set(const char* name, const glm::vec2& value);
        void Set(const char* name, const glm::vec3& value);
        void Set(const char* name, const glm::vec4& value);
        void Set(const char* name, const glm::ivec2& value);
        void Set(const char* name, const glm::ivec3& value);
        void Set(const char* name, const glm::ivec4& value);
        void Set(const char* name, const glm::uvec2& value);
        void Set(const char* name, const glm::uvec3& value);
        void Set(const char* name, const glm::uvec4& value);

        void Set(const char* name, const glm::mat2& value);
        void Set(const char* name, const glm::mat3& value);
        void Set(const char* name, const glm::mat4& value);

        // Uniform arrays, e.g. "uLights" for `uniform vec3 uLights[8];`.
        void Set(const char* name, std::span<const int> values);
        void Set(const char* name, std::span<const float> values);
        void Set(const char* name, std::span<const glm::vec2> values);
        void Set(const char* name, std::span<const glm::vec3> values);
        void Set(const char* name, std::span<const glm::vec4> values);
        void Set(const char* name, std::span<const glm::mat3> values);
        void Set(const char* name, std::span<const glm::mat4> values);
    };
} // namespace DoomlikeCore
