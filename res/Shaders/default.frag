#version 430 core

in vec4 vertex_color;

out vec4 final;

void main() {
    final = vertex_color;
}
