module;
#include "pch.hpp"
export module ImmediateWriter;

import Common;

import DebugWriter;
import Rectangle;
import DebugCommon;


namespace Render::Debug {
    // Collects ad-hoc debug geometry from anywhere during a simulation step: `debug.line(a, b, color)` and so on.
    // Every call appends to one vertex list, and consecutive calls with the same packet share a section, so submission
    //   order is draw order. Switching modes starts a new section (one more draw call), so group calls by mode where
    //   order doesn't matter.
    // Geometry belongs to a simulation step, not a frame: call clear() at the start of every step and only submit during
    //   one. write() leaves what was collected in place, so it can be written again and the geometry stays put on
    //   frames that run no step.
    export class ImmediateWriter final : public Writer {
        std::vector<Vertex>  vertices;
        std::vector<Section> runs;

        void append(const DrawInfo info, const std::initializer_list<Vertex> new_vertices) {
            if (runs.empty() || runs.back().info != info) {
                runs.emplace_back(info, 0);
            }
            vertices.insert(vertices.end(), new_vertices);
            runs.back().count += new_vertices.size();
        }

    public:
        void line(const glm::vec2 a, const glm::vec2 b, const glm::vec4 color) {
            append({DrawMode::Lines}, {{a, color}, {b, color}});
        }

        void triangle(const glm::vec2 a, const glm::vec2 b, const glm::vec2 c, const glm::vec4 color) {
            append({DrawMode::Triangles}, {{a, color}, {b, color}, {c, color}});
        }

        // Outline of the rectangle (center +/- half-extents).
        void rect(const Rectangle &r, const glm::vec4 color) {
            const glm::vec2 a{r.center - r.size};
            const glm::vec2 c{r.center + r.size};
            const glm::vec2 b{c.x, a.y};
            const glm::vec2 d{a.x, c.y};
            append(
                {DrawMode::Lines},
                {{a, color}, {b, color}, {b, color}, {c, color}, {c, color}, {d, color}, {d, color}, {a, color}}
            );
        }

        // Filled rectangle (center +/- half-extents), counter-clockwise.
        void fill_rect(const Rectangle &r, const glm::vec4 color) {
            const glm::vec2 a{r.center - r.size};
            const glm::vec2 c{r.center + r.size};
            const glm::vec2 b{c.x, a.y};
            const glm::vec2 d{a.x, c.y};
            append({DrawMode::Triangles}, {{a, color}, {b, color}, {c, color}, {c, color}, {d, color}, {a, color}});
        }

        void clear() {
            vertices.clear();
            runs.clear();
        }

        void sections(std::vector<Section> &out) override {
            out.insert(out.end(), runs.begin(), runs.end());
        }

        [[nodiscard]] size_t write(const std::span<Vertex> out) override {
            if (vertices.size() > out.size()) {
                throw std::out_of_range("Immediate writer's slice is smaller than its geometry");
            }
            std::ranges::copy(vertices, out.begin());
            return vertices.size();
        }
    };
}
