#pragma once
#include "math_utils.h"

struct Vec3 {
    Real x;
    Real y;
    Real z;

    Real dot(const Vec3& b) const {
        return x*b.x+y*b.y+z*b.z;
    }
};




