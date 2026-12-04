module;
#include "pch.hpp"
export module MapGuard;

import Common;

// The only good way I could think of to handle exceptions from the writer without repeating the exit path.
// Based on scope_guard.


namespace Render {
    // Scoped glMapNamedBufferRange over a range of T. The destructor unmaps, so an exception while the buffer is
    //   mapped can't leave it mapped.
    // On the normal path, call unmap() and check it: GL_FALSE from glUnmapNamedBuffer means the buffer's contents
    //   were lost (e.g. a display mode change) and must be rewritten, which a destructor has no way to report. (Zig+)
    export template <class T>
    class MapGuard {
        GLuint       id;
        std::span<T> mapped;

    public:
        // offset and count are in elements of T, not bytes.
        MapGuard(const GLuint buffer, const size_t offset, const size_t count, const GLbitfield access) : id(0) {
            constexpr size_t max_elements{static_cast<size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(T)};
            if (count == 0) {
                throw std::invalid_argument("Unable to map an empty buffer range");
            }
            if (count > max_elements || offset > max_elements - count) {
                throw std::length_error("Requested buffer range is too large to map");
            }

            T *data{
                static_cast<T*>(
                    glMapNamedBufferRange(
                        buffer,
                        static_cast<GLintptr>(offset * sizeof(T)),
                        static_cast<GLsizeiptr>(count * sizeof(T)),
                        access
                    )
                )
            };

            if (!data) {
                throw std::runtime_error("Unable to map buffer due to GL error");
            }

            id = buffer;
            mapped = std::span<T>{data, count};
        }

        MapGuard(MapGuard&&) = delete;
        MapGuard(MapGuard const&) = delete;

        MapGuard& operator=(MapGuard&&) = delete;
        MapGuard& operator=(MapGuard const&) = delete;

        ~MapGuard() {
            if (id) {
                glUnmapNamedBuffer(id);
            }
        }

        [[nodiscard]] std::span<T> span() const {
            return mapped;
        }

        // Returns false if the buffer's contents were lost while mapped. Safe to call more than once.
        [[nodiscard]] bool unmap() {
            if (!id) { return true; }
            const bool intact{glUnmapNamedBuffer(id) == GL_TRUE};
            id = 0;
            mapped = {};
            return intact;
        }
    };
}
