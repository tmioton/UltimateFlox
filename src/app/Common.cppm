module;
#include "pch.hpp"
export module Common;

export constexpr bool Debug{
#ifndef NDEBUG
    true
#else
    false
#endif
};

export typedef unsigned long long int UnsignedInt;
export typedef signed long long int   SignedInt;
export constexpr size_t               MaxDepth{11};
export constexpr size_t               BucketSize{16};
export constexpr std::array<float, 2> FloatEnable{0.0f, 1.0f};
export constexpr std::array<float, 2> FloatDisable{1.0f, 0.0f};
export constexpr float                Epsilon{std::numeric_limits<float>::epsilon()};
export using Vector = glm::vec<2, float>;
export using Color = glm::vec<4, float>;
export using Vec4 = glm::vec<4, float>;
export using Projection = glm::mat<4, 4, float>;

export template <int length, typename T, glm::qualifier Q>
std::ostream& operator<<(std::ostream &os, glm::vec<length, T, Q> vec) {
    os << '(';
    for (int i = 0; i < length; ++i) {
        if (i) { os << ", "; }
        os << vec[i];
    }
    os << ')';
    return os;
}
