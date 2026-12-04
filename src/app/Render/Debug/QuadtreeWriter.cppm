module;
#include "pch.hpp"
export module QuadtreeWriter;

import Common;

import DebugCommon;
import DebugWriter;
import DrawList;
import Quadtree;
import Rectangle;


namespace Render::Debug {
    constexpr glm::vec4 DEPTH_COLORS[12]{
        {0.43137f, 0.64314f, 0.74902f, 1.0f},
        {0.40392f, 0.60000f, 0.70588f, 1.0f},
        {0.36863f, 0.55294f, 0.65490f, 1.0f},
        {0.33725f, 0.50196f, 0.60000f, 1.0f},
        {0.30196f, 0.45098f, 0.54510f, 1.0f},
        {0.26667f, 0.40000f, 0.49020f, 1.0f},
        {0.23137f, 0.34902f, 0.43529f, 1.0f},
        {0.19216f, 0.29804f, 0.38039f, 1.0f},
        {0.15686f, 0.24706f, 0.32549f, 1.0f},
        {0.12157f, 0.20000f, 0.27059f, 1.0f},
        {0.08627f, 0.15294f, 0.21569f, 1.0f},
        {0.05098f, 0.10588f, 0.16471f, 1.0f}
    };

    constexpr std::array LINE_OFFSETS{
        glm::vec2{-1.0f, -1.0f}, glm::vec2{1.0f, -1.0f},
        glm::vec2{1.0f, -1.0f}, glm::vec2{1.0f, 1.0f},
        glm::vec2{1.0f, 1.0f}, glm::vec2{-1.0f, 1.0f},
        glm::vec2{-1.0f, 1.0f}, glm::vec2{-1.0f, -1.0f}
    };

    constexpr std::array QUAD_OFFSETS{
        glm::vec2{-1.0f, -1.0f}, glm::vec2{1.0f, -1.0f}, glm::vec2{1.0f, 1.0f},
        glm::vec2{1.0f, 1.0f}, glm::vec2{-1.0f, 1.0f}, glm::vec2{-1.0f, -1.0f}
    };

    using Advance = size_t;

    template <size_t VertexCount>
    [[nodiscard]] Advance _emit(
        const std::span<Vertex> vertices, const size_t index, const Rectangle bound, const glm::vec4 color,
        const std::array<glm::vec2, VertexCount> &offsets
    ) {
        // The other half of the Writer contract: never write past the slice, even if the count was wrong.
        if (index > vertices.size() || VertexCount > vertices.size() - index) {
            throw std::out_of_range("Quadtree writer overran its slice");
        }
        for (size_t i = 0; i < VertexCount; ++i) {
            vertices[index + i].position = bound.center + bound.size * offsets[i];
            vertices[index + i].color = color;
        }
        return index + VertexCount;
    }

    [[nodiscard]] inline Advance emit(
        const std::span<Vertex> vertices, const size_t index, const Rectangle bound, const size_t depth, const DrawMode mode
    ) {
        switch (mode) {
            case DrawMode::Lines: return _emit(vertices, index, bound, glm::vec4(1.0f), LINE_OFFSETS);
            case DrawMode::Triangles: return _emit(vertices, index, bound, DEPTH_COLORS[depth], QUAD_OFFSETS);
            default:
                throw std::runtime_error("Invalid quadtree draw mode");
        }
    }


    // ** Quadtree Writer **
    export template <class T>
    class QuadtreeWriter final : public Writer {
        using QuadtreeType = const Quadtree<T>;

        DrawInfo                                    info;
        std::reference_wrapper<const Quadtree<T>> m_tree;

        [[nodiscard]] size_t vertices_per_node() const {
            switch (info.mode) {
                case DrawMode::Lines: return LINE_OFFSETS.size();
                case DrawMode::Triangles: return QUAD_OFFSETS.size();
                default: throw std::runtime_error("Invalid quadtree draw mode");
            }
        }

    public:
        explicit QuadtreeWriter(const DrawInfo p, const Quadtree<T> &tree)
            : info(p), m_tree(tree) {}

        void sections(std::vector<Section> &out) override {
            out.emplace_back(info, m_tree.get().size() * vertices_per_node());
        }

        [[nodiscard]] size_t write(const std::span<Vertex> vertices) override {
            // Pre-order: each node is emitted before its children, so in the colored view deeper nodes draw over their
            //   parents. Sibling order doesn't matter; siblings don't overlap.

            const auto &tree{m_tree.get()};
            size_t vertex_index = 0;
            size_t indices[QuadtreeType::MaxDepth + 1];
            indices[0] = 0;
            indices[1] = tree.node_child(0, 0);
            Rectangle bounds[QuadtreeType::MaxDepth + 1];
            bounds[0] = Rectangle{tree.bounds};
            vertex_index = emit(vertices, vertex_index, bounds[0], 0, info.mode);
            if (!indices[1]) { return vertex_index; }
            uint64_t quadrant_memory = 0;
            size_t   depth = 1;
            bool     ascended = false;

            while (true) {
                // quadrant_memory is a stack of 2-bit quadrant indices, one per level; the low 2 bits are this level's.
                uint8_t      quadrant = quadrant_memory & 0b11;
                const size_t node_index = indices[depth];

                if (!ascended) {
                    Rectangle new_bound{bounds[depth - 1]};
                    new_bound.size = new_bound.size * 0.5f;
                    new_bound.center = new_bound.center + new_bound.size * QuadrantOffsets[quadrant];
                    bounds[depth] = new_bound;
                    vertex_index = emit(vertices, vertex_index, new_bound, depth, info.mode);

                    if (tree.node_has_children(node_index)) {
                        indices[++depth] = tree.node_child(node_index, 0);
                        quadrant_memory <<= 2;
                        continue;
                    }
                }

                ++quadrant;

                if (quadrant >= QuadtreeChildCount) {
                    quadrant_memory >>= 2;
                    ascended = true;
                    --depth;

                    if (!depth) {
                        break;
                    }
                } else {
                    indices[depth] = tree.node_child(indices[depth - 1], quadrant);
                    quadrant_memory += 1;
                    ascended = false;
                }
            }

            return vertex_index;
        }
    };
}
