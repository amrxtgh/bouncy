#pragma once
#include "core/math/mat4.h"
#include "core/math/vec3.h"

struct Camera {
    Vec3 eye;
    Vec3 target;
    Vec3 up;
    Real fov_y;
    Real aspect;
    Real near_plane;
    Real far_plane;

    Mat4 view() const {
        return Mat4::look_at(eye, target, up);
    }

    Mat4 projection() const {
        return Mat4::perspective(fov_y, aspect, near_plane, far_plane);
    }
};
