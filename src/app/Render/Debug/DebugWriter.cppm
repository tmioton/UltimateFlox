module;
#include "pch.hpp"
export module DebugWriter;

import Common;

import DrawList;
import DebugCommon;

namespace Render::Debug {
    // A source of debug geometry, written in two passes:
    //   1. sections(): append one Section per draw, in the order the vertices will be written.
    //   2. write():    fill `out` with every section's vertices back to back, in section order.
    //                  `out` is exactly the sum of the section counts.
    //                  Return how many vertices were written; Geometry rejects anything other than the full slice.
    // Nothing may change between the two passes that would change the counts.
    export class Writer {
    public:
        Writer() = default;
        virtual ~Writer() = default;

        Writer(Writer &&) = delete;
        Writer(Writer const &) = delete;

        Writer& operator=(Writer &&) = delete;
        Writer& operator=(Writer const &) = delete;

        virtual void                 sections(std::vector<Section> &out) = 0;
        [[nodiscard]] virtual size_t write(std::span<Vertex> out) = 0;
    };
}
