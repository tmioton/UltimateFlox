module;
#include "pch.hpp"
export module DebugRenderer;

import Common;

import DebugCommon;
import DrawList;

namespace Render::Debug {
    constexpr GLuint position_attribute{0};
    constexpr GLuint color_attribute{1};
    constexpr GLuint vertex_binding{0};

    export class Renderer {
        GLuint        vao_id{0};
        lwvl::Program program;

        static GLuint reserve_vao() {
            GLuint tmp{0};
            glCreateVertexArrays(1, &tmp);
            return tmp;
        }

    public:
        Renderer()
            : vao_id(reserve_vao()) {
            glEnableVertexArrayAttrib(vao_id, position_attribute);
            glVertexArrayAttribFormat(vao_id, position_attribute, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
            glVertexArrayAttribBinding(vao_id, position_attribute, vertex_binding);

            glEnableVertexArrayAttrib(vao_id, color_attribute);
            glVertexArrayAttribFormat(vao_id, color_attribute, 4, GL_FLOAT, GL_FALSE, offsetof(Vertex, color));
            glVertexArrayAttribBinding(vao_id, color_attribute, vertex_binding);

            program.link(
                lwvl::VertexShader::readFile("Data/Shaders/debug.vert"),
                lwvl::FragmentShader::readFile("Data/Shaders/default.frag")
            );
        }

        Renderer(Renderer &&) = delete;
        Renderer(Renderer const &) = delete;

        Renderer& operator=(Renderer &&) = delete;
        Renderer& operator=(Renderer const &) = delete;

        ~Renderer() {
            glDeleteVertexArrays(1, &vao_id);
        }

        void draw(const DrawList &draw_list) const {
            if (draw_list.empty()) { return; }

            // Right now just a drawArrays call per draw. Indirect needs a buffer on the GPU storing the draw data.
            program.bind();
            glBindVertexArray(vao_id);
            glVertexArrayVertexBuffer(vao_id, vertex_binding, draw_list.buffer, 0, sizeof(Vertex));
            for (const auto &[first, count, info] : draw_list.draws) {
                glDrawArrays(static_cast<GLenum>(info.mode), first, count);
            }
        }
    };
}
