module;
#include "pch.hpp"
export module WorldBlock;

import Common;

namespace {
    struct alignas(16) WorldData {
        glm::mat4 projection{1.0f};
        glm::mat4 view{1.0f};
    };
}

export class WorldBlock {
    WorldData    data{};
    lwvl::Buffer buffer{};

public:
    static constexpr GLint bind_point = 0;

    WorldBlock() {
        buffer.store(&data, sizeof(WorldData), lwvl::bits::Dynamic);
    }

    void projection(const std::span<const float, 16> p) {
        std::memcpy(glm::value_ptr(data.projection), p.data(), sizeof(glm::mat4));
    }

    void projection(const glm::mat4 &p) {
        data.projection = p;
    }

    void view(const std::span<const float, 16> v) {
        std::memcpy(glm::value_ptr(data.view), v.data(), sizeof(glm::mat4));
    }

    void view(const glm::mat4 &v) {
        data.view = v;
    }

    void update() {
        buffer.update(&data, sizeof(WorldData));
    }

    void bind() const {
        buffer.bind(lwvl::Buffer::IndexedTarget::Uniform, bind_point);
    }
};
