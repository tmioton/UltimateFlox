module;
#include "pch.hpp"
export module DebugGeometry;

import Common;

import BufferAllocator;
import DebugCommon;
import DebugWriter;
import DrawList;
import MapGuard;

// Could be moved out into a general geometry system, but

namespace Render::Debug {
    export class gl_invalid : public std::exception {};

    export class Geometry {
        // A writer's whole range in the buffer: all of its sections, back to back.
        struct Slice {
            size_t first;
            size_t count;
        };

        static constexpr size_t page_size{65536};

        GLuint id = 0;
        size_t size;

        std::reference_wrapper<BufferAllocator> allocator;

        // Scratch kept between frames so the vectors' capacity is reused.
        std::vector<Section> sections;
        std::vector<Slice>   slices;
        std::vector<Draw>    draws;

    public:
        explicit Geometry(BufferAllocator &buffer_allocator) : size(0), allocator{buffer_allocator} {}

        Geometry(Geometry&&) = delete;
        Geometry(Geometry const&) = delete;

        Geometry& operator=(Geometry&&) = delete;
        Geometry& operator=(Geometry const&) = delete;

        ~Geometry() {
            allocator.get().destroy(id);
        }

        [[nodiscard]] DrawList write(const std::span<Writer*> writers) {
            // TODO: Determine if it would be useful to track writers in a future version.
            sections.clear();
            slices.clear();
            draws.clear();
            slices.reserve(writers.size());

            // Every first and count has to fit in GLint/GLsizei, so bound the running total by GLint's max.
            constexpr auto max_vertices{static_cast<size_t>(std::numeric_limits<GLint>::max())};

            size_t vertex_count = 0;
            // Pass 1: collect every writer's sections, lay them out back to back, and size the buffer.
            for (auto *writer : writers) {
                const size_t first_section{sections.size()};
                writer->sections(sections);

                const size_t writer_first{vertex_count};
                for (size_t s = first_section; s < sections.size(); ++s) {
                    const auto &[info, count]{sections[s]};
                    if (count > max_vertices - vertex_count) {
                        throw std::length_error("Debug geometry exceeds the drawable vertex count");
                    }
                    // Empty sections take no space, so dropping them keeps the renderer from seeing zero-count draws.
                    if (count == 0) { continue; }

                    draws.emplace_back(
                        static_cast<GLint>(vertex_count), static_cast<GLsizei>(count), info
                    );
                    vertex_count += count;
                }
                slices.emplace_back(writer_first, vertex_count - writer_first);
            }
            const size_t new_size = vertex_count * sizeof(Vertex);
            if (new_size == 0) { return {}; }

            if (new_size > size) {
                const size_t pages{new_size / page_size + 1};
                const size_t new_max = pages * page_size;
                if (new_max > std::numeric_limits<GLsizeiptr>::max()) {
                    throw std::runtime_error("Unable to allocate the requested number of vertices");
                }

                size = new_max;
                recreate();
            }

            // Map the buffer for local write.
            MapGuard<Vertex> mapping{id, 0, vertex_count, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT};
            const std::span buffer{mapping.span()};

            // Pass 2: give each writer its own slice and hold it to filling exactly that.
            for (size_t i = 0; i < writers.size(); ++i) {
                const auto & [first, count]{slices[i]};
                const size_t written{writers[i]->write(buffer.subspan(first, count))};
                if (written != count) {
                    throw std::logic_error(
                        std::format(
                            "Debug writer {} wrote {} vertices into a slice of {}", i, written, count
                        )
                    );
                }
            }

            if (!mapping.unmap()) {
                throw gl_invalid();
            }

            return {.buffer = id, .draws = draws};
        }

    private:
        void recreate() {
            // Works fine with an uninitialized buffer.
            auto &buffer_allocator{allocator.get()};
            buffer_allocator.destroy(id);
            id = buffer_allocator.create();
            glNamedBufferStorage(id, static_cast<GLsizeiptr>(size), nullptr, GL_MAP_WRITE_BIT);
        }
    };
}
