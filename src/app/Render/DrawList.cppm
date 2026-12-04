module;
#include "pch.hpp"
export module DrawList;

namespace Render {
    export enum class DrawMode {
        Lines = GL_LINES,
        Triangles = GL_TRIANGLES
    };

    export struct DrawInfo {
        DrawMode mode;

        bool operator==(const DrawInfo &) const = default;
    };

    // One section's range in the form glDrawArrays takes it.
    export struct Draw {
        GLint   first;
        GLsizei count;
        DrawInfo  info;
    };

    // Renderers should re-bind `buffer` on every draw.
    export struct DrawList {
        GLuint                buffer{0};
        std::span<const Draw> draws;

        [[nodiscard]] bool empty() const {
            return buffer == 0 || draws.empty();
        }
    };

    export struct Section {
        DrawInfo info;
        size_t count;
    };
}
