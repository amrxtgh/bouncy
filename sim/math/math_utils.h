#pragma once
#include <cstdlib>

using Real = double;

constexpr Real EPSILON = 1e-5;

// converting the degrees into radians
constexpr Real PI = 3.14159265358979323846;
constexpr Real radians(Real degrees) {
    return degrees*PI/180.0;
}

// compare the floating point value
inline bool nearly_equal(Real a, Real b) {
    return std::abs(a-b) <= EPSILON;
}
