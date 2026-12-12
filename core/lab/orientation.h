#pragma once
#include "core/math/mat3.h"
#include "core/math/quat.h"
#include "core/math/vec3.h"

#include <algorithm>
#include <cmath>

enum class RotationMode { Matrix, Quaternion };

// Holds the cube's rotation in one representation at a time.
// Switching converts the current value, so the orientation itself never jumps.
class Orientation {
public:
    RotationMode mode() const {
        return mode_;
    }

    void set_mode(RotationMode mode) {
        if (mode == mode_) {
            return;
        }

        if (mode == RotationMode::Quaternion) {
            quat_ = Quat::from_mat3(matrix_);
        } else {
            matrix_ = quat_.to_mat3();
        }

        mode_ = mode;
    }

    void reset() {
        matrix_ = Mat3::identity();
        quat_ = Quat::identity();
    }

    // One step about a world-space axis. The step multiplies on the left,
    // so it acts on the current orientation.
    void rotate(Vec3 axis, Real angle) {
        if (mode_ == RotationMode::Matrix) {
            matrix_ = Mat3::from_axis_angle(axis, angle) * matrix_;
        } else {
            quat_ = (Quat::from_axis_angle(axis, angle) * quat_).normalized();
        }
    }

    Mat3 matrix() const {
        return mode_ == RotationMode::Matrix ? matrix_ : quat_.to_mat3();
    }

    Quat quaternion() const {
        return mode_ == RotationMode::Quaternion ? quat_ : Quat::from_mat3(matrix_);
    }

    // How far the active representation is from a valid rotation.
    // Quaternion: | |q| - 1 |. Matrix: largest entry of (R^T R - I).
    Real error() const {
        if (mode_ == RotationMode::Quaternion) {
            return std::abs(quat_.norm() - 1.0);
        }

        const Mat3 gram = matrix_.transpose() * matrix_;
        Real worst = 0.0;

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                const Real expected = (row == col) ? 1.0 : 0.0;
                worst = std::max(worst, std::abs(gram.at(row, col) - expected));
            }
        }

        return worst;
    }

private:
    RotationMode mode_ = RotationMode::Matrix;
    Mat3 matrix_ = Mat3::identity();
    Quat quat_ = Quat::identity();
};
