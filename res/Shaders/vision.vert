#version 430 core

layout(location = 0) in vec4 position;
layout(location = 1) in vec2 offset;

layout(std140, binding = 0) uniform World {
    mat4 projection;
    mat4 view;
};
uniform float scale = 10.0;

out vec4 vertex_color;

void main() {
    mat4 model = mat4(
    scale,    0.0,      0.0, 0.0,
    0.0,      scale,    0.0, 0.0,
    0.0,      0.0,      1.0, 0.0,
    offset.x, offset.y, 0.0, 1.0
    );

    gl_Position = projection * view * model * position;
    vertex_color = vec4(1.0, 1.0, 1.0, 0.3);
}
