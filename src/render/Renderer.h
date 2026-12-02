#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <vector>

#include <GL/glew.h>

#include "render/Shader.h"

namespace scene {
struct LodGeometry;
}

namespace render {

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void initialize();

    void uploadLevels(const scene::LodGeometry& geometry);

    void uploadFill(const std::vector<float>& triangles);

    void draw(const std::array<float, 16>& viewProj, int viewportW, int viewportH);

    static constexpr float kMinorBrightness = 0.35f;
    static constexpr float kMajorBrightness = 0.60f;
    static constexpr float kSuperBrightness = 1.00f;

    static constexpr float kCellRed = 0.55f;
    static constexpr float kCellGreen = 1.00f;
    static constexpr float kCellBlue = 0.62f;
    static constexpr float kCellAlpha = 0.85f;

private:
    struct Level {
        GLuint vao = 0;
        GLuint vbo = 0;
        GLsizei vertexCount = 0;
    };

    static void uploadLevel(Level& level, const std::vector<float>& vertices);

    Shader shader_;
    Level levels_[3];
    Level fill_{};
};

} // namespace render
