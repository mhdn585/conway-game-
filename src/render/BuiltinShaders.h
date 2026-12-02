#pragma once

namespace render {

inline constexpr const char* kGridVertexShader = R"GLSL(#version 330 core

layout (location = 0) in vec2 aPosition;

uniform mat4 uViewProj;

void main() {
    gl_Position = uViewProj * vec4(aPosition, 0.0, 1.0);
}
)GLSL";

inline constexpr const char* kGridFragmentShader = R"GLSL(#version 330 core

uniform vec4 uColor;

out vec4 fragColor;

void main() {
    fragColor = uColor;
}
)GLSL";

} // namespace render
