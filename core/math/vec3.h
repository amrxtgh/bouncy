#pragma once
#include "math_utils.h"

#include <cmath>

struct Vec3 {
    Real x;
    Real y;
    Real z;

    Real dot(const Vec3& b) const {
        return x*b.x+y*b.y+z*b.z;
    }

    Vec3 cross(const Vec3& b) const {
        return Vec3{y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x};
    }

    Vec3 operator+(const Vec3& b) const {
        return Vec3{x+b.x, y+b.y, z+b.z};
    }

    Vec3 operator-(const Vec3& b) const {
        return Vec3{x-b.x, y-b.y, z-b.z};
    }

    Vec3 operator*(Real s) const {
        return Vec3{x*s, y*s, z*s};
    }

    Real length() const {
        return std::sqrt(dot(*this));
    }

    Vec3 normalized() const {
        Real len = length();
        if (len < EPSILON) {
            return Vec3{0.0, 0.0, 0.0};
        }
        return *this * (1.0 / len);
    }
};

inline Vec3 operator*(Real s, const Vec3& v) {
    return v * s;
}
