#include "doomlike/Rendering/OpenGL/GLShader.h"
#include "Logging/CoreLog.h"
#include "doomlike/Rendering/OpenGL/GLHandle.h"
#include <cstddef>
#include <format>
#include <glm/gtc/type_ptr.hpp>
#include <span>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

using namespace DoomlikeCore;

GLShader::GLShader(std::string vertexPath, std::string fragmentPath) {
    std::string sVertex;
    std::string sFragment;

    Log::Info(std::format("At file: {}", vertexPath));
    if (std::ifstream file{vertexPath}) {
        std::stringstream ss;
        ss << file.rdbuf();
        sVertex = ss.str();
    } else {
        Log::Warn("Couldn't open file");
        return;
    }

    Log::Info(std::format("At file: {}", fragmentPath));
    if (std::ifstream file{fragmentPath}) {
        std::stringstream ss;
        ss << file.rdbuf();
        sFragment = ss.str();
    } else {
        Log::Warn("Couldn't open file");
        return;
    }

    GLHandle<GLShaderDestructor> vertex(glCreateShader(GL_VERTEX_SHADER));
    GLHandle<GLShaderDestructor> fragment(glCreateShader(GL_FRAGMENT_SHADER));

    const char* sVertex_c = sVertex.c_str();
    const char* sFragment_c = sFragment.c_str();

    glShaderSource(vertex.get(), 1, &sVertex_c, nullptr);
    glShaderSource(fragment.get(), 1, &sFragment_c, nullptr);

    glCompileShader(vertex.get());
    glCompileShader(fragment.get());

    int vSuccess;
    glGetShaderiv(vertex.get(), GL_COMPILE_STATUS, &vSuccess);

    if (!vSuccess) {
        int len;
        glGetShaderiv(vertex.get(), GL_INFO_LOG_LENGTH, &len);
        std::string info_log;
        info_log.resize(static_cast<size_t>(len));
        glGetShaderInfoLog(vertex.get(), len, &len, &info_log[0]);
        Log::Warn("Vertex shader compilation error: " + info_log);
        return;
    }

    int fSuccess;
    glGetShaderiv(fragment.get(), GL_COMPILE_STATUS, &fSuccess);

    if (!fSuccess) {
        int len;
        glGetShaderiv(fragment.get(), GL_INFO_LOG_LENGTH, &len);
        std::string info_log;
        info_log.resize(static_cast<size_t>(len));
        glGetShaderInfoLog(fragment.get(), len, &len, &info_log[0]);
        Log::Warn("Fragment shader compilation error: " + info_log);
        return;
    }

    mHandle.Assign(glCreateProgram());

    glAttachShader(mHandle.get(), vertex.get());
    glAttachShader(mHandle.get(), fragment.get());

    glLinkProgram(mHandle.get());

    int pSuccess;
    glGetProgramiv(mHandle.get(), GL_LINK_STATUS, &pSuccess);
    if (!pSuccess) {
        int len;
        glGetProgramiv(mHandle.get(), GL_INFO_LOG_LENGTH, &len);
        std::string info_log;
        info_log.resize(static_cast<size_t>(len));
        glGetProgramInfoLog(mHandle.get(), len, &len, &info_log[0]);
        Log::Warn("Shader program validation error: " + info_log);
        mHandle.Reset();
        return;
    }

    // Cleanup

    glDetachShader(mHandle.get(), vertex.get());

    glDetachShader(mHandle.get(), fragment.get());
}

void GLShader::Bind() const { glUseProgram(mHandle.get()); }
GLint GLShader::GetUniformLocation(const char* name) {
    if (auto it = mLocationCache.find(std::string_view(name)); it != mLocationCache.end()) {
        return it->second;
    }
    GLint location = glGetUniformLocation(mHandle.get(), name);
    if (location == -1) {
        // Cached as -1 below, so this warns once per name.
        Log::Warn(std::format("Uniform '{}' not found (typo, or optimized out)", name));
    }
    mLocationCache.emplace(name, location);
    return location;
}

// Scalars
void GLShader::Set(const char* name, bool value) {
    glProgramUniform1i(mHandle.get(), GetUniformLocation(name), value ? 1 : 0);
}
void GLShader::Set(const char* name, int value) {
    glProgramUniform1i(mHandle.get(), GetUniformLocation(name), value);
}
void GLShader::Set(const char* name, unsigned int value) {
    glProgramUniform1ui(mHandle.get(), GetUniformLocation(name), value);
}
void GLShader::Set(const char* name, float value) {
    glProgramUniform1f(mHandle.get(), GetUniformLocation(name), value);
}

// Vectors
void GLShader::Set(const char* name, const glm::vec2& value) {
    glProgramUniform2fv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::vec3& value) {
    glProgramUniform3fv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::vec4& value) {
    glProgramUniform4fv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::ivec2& value) {
    glProgramUniform2iv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::ivec3& value) {
    glProgramUniform3iv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::ivec4& value) {
    glProgramUniform4iv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::uvec2& value) {
    glProgramUniform2uiv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::uvec3& value) {
    glProgramUniform3uiv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::uvec4& value) {
    glProgramUniform4uiv(mHandle.get(), GetUniformLocation(name), 1, glm::value_ptr(value));
}

// Matrices (glm is column-major like GLSL, so no transpose)
void GLShader::Set(const char* name, const glm::mat2& value) {
    glProgramUniformMatrix2fv(mHandle.get(), GetUniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::mat3& value) {
    glProgramUniformMatrix3fv(mHandle.get(), GetUniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}
void GLShader::Set(const char* name, const glm::mat4& value) {
    glProgramUniformMatrix4fv(mHandle.get(), GetUniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

// Arrays. glm vectors/matrices are tightly packed floats, so a span of them is a flat float array.
void GLShader::Set(const char* name, std::span<const int> values) {
    glProgramUniform1iv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()), values.data());
}
void GLShader::Set(const char* name, std::span<const float> values) {
    glProgramUniform1fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()), values.data());
}
void GLShader::Set(const char* name, std::span<const glm::vec2> values) {
    glProgramUniform2fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()),
                        values.empty() ? nullptr : glm::value_ptr(values.front()));
}
void GLShader::Set(const char* name, std::span<const glm::vec3> values) {
    glProgramUniform3fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()),
                        values.empty() ? nullptr : glm::value_ptr(values.front()));
}
void GLShader::Set(const char* name, std::span<const glm::vec4> values) {
    glProgramUniform4fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()),
                        values.empty() ? nullptr : glm::value_ptr(values.front()));
}
void GLShader::Set(const char* name, std::span<const glm::mat3> values) {
    glProgramUniformMatrix3fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()), GL_FALSE,
                              values.empty() ? nullptr : glm::value_ptr(values.front()));
}
void GLShader::Set(const char* name, std::span<const glm::mat4> values) {
    glProgramUniformMatrix4fv(mHandle.get(), GetUniformLocation(name), static_cast<GLsizei>(values.size()), GL_FALSE,
                              values.empty() ? nullptr : glm::value_ptr(values.front()));
}
