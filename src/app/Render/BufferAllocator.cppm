module;
#include "pch.hpp"
export module BufferAllocator;

import Common;


namespace Render {
    using Tick = std::size_t;

    // First real renderer piece, a manager for creating and deleting buffers so we can defer deleting them.
    // `create` stores the buffer, `delete` marks the buffer with a frame stamp for deferred deletion.
    // We could have a pool for buffers to be reused, but everything in this program should only grow.
    export class BufferAllocator {
        struct DeferInfo {
            Tick   free_at;
            GLuint id;
        };

        // How many ticks a destroyed buffer waits before glDeleteBuffers.
        static constexpr Tick free_delay{3};

        std::vector<GLuint>    ids;
        std::vector<DeferInfo> to_free;
        Tick                   current_tick{0};

    public:
        BufferAllocator() = default;

        // Ignoring the case of moving the buffer allocator. Right now on any issue, the policy is to just recreate the entire context.
        BufferAllocator(BufferAllocator&&) = delete;
        BufferAllocator(BufferAllocator const&) = delete;

        BufferAllocator& operator=(BufferAllocator&&) = delete;
        BufferAllocator& operator=(BufferAllocator const&) = delete;

        ~BufferAllocator() {
            for (auto [_, id] : to_free) {
                glDeleteBuffers(1, &id);
            }
            if (!ids.empty()) {
                std::cerr << "[OpenGL] Not all buffer ids were returned" << '\n';
            }
        }

        // `ids` stays dense (destroy() swap-removes), so a new id always goes on the end.
        [[nodiscard]] GLuint create() {
            GLuint id{0};
            glCreateBuffers(1, &id);
            if (id == 0) {
                // Only happens without a current context or after a GL error; the debug callback will have the details.
                throw std::runtime_error("glCreateBuffers returned no buffer");
            }
            ids.push_back(id);
            return id;
        }

        // Ignores 0 and ids this allocator doesn't own, so destroying an empty or already-destroyed handle is a no-op.
        void destroy(const GLuint id) {
            if (id == 0) { return; }

            const auto found{std::ranges::find(ids, id)};
            if (found == ids.end()) { return; }

            to_free.emplace_back(current_tick + free_delay, id);
            // Swap-remove: order doesn't matter, and it keeps `ids` dense for create().
            *found = ids.back();
            ids.pop_back();
        }

        void update(const Tick render_tick) {
            current_tick = render_tick;
            const size_t size{to_free.size()};
            if (!size) { return; }
            auto new_end = static_cast<int64_t>(size - 1);
            for (int64_t i = new_end; i >= 0; --i) {
                if (render_tick >= to_free[i].free_at) {
                    glDeleteBuffers(1, &to_free[i].id);
                    to_free[i] = to_free[new_end--];
                    to_free.pop_back();
                }
            }
        }
    };
}
