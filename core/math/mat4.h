#pragma once
#include "math_utils.h"
#include "mat3.h"
#include "vec3.h"

#include <array>
#include <cassert>
#include <cmath>

// Column-major: at(row, col) = m[col * 4 + row], the same layout the GPU API expects.
struct Mat4 {
    Real m[16]{};

    Real& at(int row, int col) {
        return m[col * 4 + row];
    }

    const Real& at(int row, int col) const {
        return m[col * 4 + row];
    }

    static Mat4 identity() {
        Mat4 result{};

        result.at(0, 0) = 1.0;
        result.at(1, 1) = 1.0;
        result.at(2, 2) = 1.0;
        result.at(3, 3) = 1.0;

        return result;
    }

    Mat4 operator*(const Mat4& B) const {
        Mat4 result{};

        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                for (int k = 0; k < 4; ++k) {
                    result.at(row, col) += at(row, k) * B.at(k, col);
                }
            }
        }

        return result;
    }

    // Embeds a 3x3 rotation in the top-left corner; the translation stays zero.
    static Mat4 from_mat3(const Mat3& R) {
        Mat4 result = identity();

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                result.at(row, col) = R.at(row, col);
            }
        }

        return result;
    }

    // fov_y is in radians. Maps the view frustum to the clip cube, -1..1 on each axis.
    static Mat4 perspective(Real fov_y, Real aspect, Real near_plane, Real far_plane) {
        assert(aspect > 0.0 && near_plane > 0.0 && far_plane > near_plane);

        const Real f = 1.0 / std::tan(fov_y / 2.0);

        Mat4 result{};

        result.at(0, 0) = f / aspect;
        result.at(1, 1) = f;
        result.at(2, 2) = (far_plane + near_plane) / (near_plane - far_plane);
        result.at(2, 3) = 2.0 * far_plane * near_plane / (near_plane - far_plane);
        result.at(3, 2) = -1.0;

        return result;
    }

    // World to eye space: the camera sits at eye and looks at target.
    static Mat4 look_at(Vec3 eye, Vec3 target, Vec3 up) {
        const Vec3 forward = (target - eye).normalized();
        const Vec3 side = forward.cross(up).normalized();
        assert(forward.length() > EPSILON && side.length() > EPSILON);

        const Vec3 true_up = side.cross(forward);

        Mat4 result = identity();

        result.at(0, 0) = side.x;
        result.at(0, 1) = side.y;
        result.at(0, 2) = side.z;
        result.at(1, 0) = true_up.x;
        result.at(1, 1) = true_up.y;
        result.at(1, 2) = true_up.z;
        result.at(2, 0) = -forward.x;
        result.at(2, 1) = -forward.y;
        result.at(2, 2) = -forward.z;
        result.at(0, 3) = -side.dot(eye);
        result.at(1, 3) = -true_up.dot(eye);
        result.at(2, 3) = forward.dot(eye);

        return result;
    }

    // 16 floats in column-major order, ready for glUniformMatrix4fv with transpose set to false.
    std::array<float, 16> to_gl() const {
        std::array<float, 16> out{};

        for (int i = 0; i < 16; ++i) {
            out[i] = static_cast<float>(m[i]);
        }

        return out;
    }
};
