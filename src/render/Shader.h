#pragma once

#include <array>

#include <GL/glew.h>

namespace render {

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void build(const char* vertexSource, const char* fragmentSource);

    void use() const;
    void setMatrix4(const char* name, const std::array<float, 16>& columnMajor) const;
    void setVec4(const char* name, float x, float y, float z, float w) const;

private:
    [[nodiscard]] static GLuint compileStage(GLenum type, const char* source,
                                             const char* label);
    [[nodiscard]] GLint location(const char* name) const;

    GLuint program_ = 0;
};

} // namespace render
