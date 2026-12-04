module;
#include "pch.hpp"
export module DebugCommon;

import Common;

namespace Render::Debug {

    export struct Vertex {
        glm::vec2 position;
        glm::vec4 color;
    };
}
