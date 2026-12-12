#include "core/lab/orientation.h"
#include "core/lab/rotation_lab.h"
#include "core/math/math_utils.h"

#include <cassert>
#include <cmath>
#include <iostream>

static bool same_mat(const Mat3& a, const Mat3& b) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (!nearly_equal(a.at(row, col), b.at(row, col))) {
                return false;
            }
        }
    }
    return true;
}

static bool same_vec(Vec3 a, Vec3 b) {
    return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

int main() {
    const Vec3 x_axis{1.0, 0.0, 0.0};
    const Vec3 y_axis{0.0, 1.0, 0.0};
    const Vec3 z_axis{0.0, 0.0, 1.0};

    // Reset returns to the identity
    Orientation reset_test;
    reset_test.rotate(z_axis, radians(30.0));
    reset_test.reset();
    assert(same_mat(reset_test.matrix(), Mat3::identity()));

    // Nine 10-degree steps about Z make 90 degrees, in both modes
    Orientation matrix_mode;
    Orientation quat_mode;
    quat_mode.set_mode(RotationMode::Quaternion);
    for (int i = 0; i < 9; ++i) {
        matrix_mode.rotate(z_axis, radians(10.0));
        quat_mode.rotate(z_axis, radians(10.0));
    }
    assert(same_vec(matrix_mode.matrix() * x_axis, Vec3{0.0, 1.0, 0.0}));
    assert(same_mat(matrix_mode.matrix(), quat_mode.matrix()));

    // Each step multiplies on the left: X then Y gives Y * X
    Orientation order;
    order.rotate(x_axis, radians(90.0));
    order.rotate(y_axis, radians(90.0));
    assert(same_mat(order.matrix(), Mat3::rotation_y(radians(90.0)) * Mat3::rotation_x(radians(90.0))));

    // Switching modes keeps the orientation, in both directions
    Orientation switching;
    switching.rotate(Vec3{1.0, 2.0, 3.0}, radians(40.0));
    switching.rotate(x_axis, radians(25.0));
    const Mat3 before_switch = switching.matrix();
    switching.set_mode(RotationMode::Quaternion);
    assert(same_mat(switching.matrix(), before_switch));
    switching.rotate(y_axis, radians(15.0));
    const Mat3 after_quat_step = switching.matrix();
    switching.set_mode(RotationMode::Matrix);
    assert(same_mat(switching.matrix(), after_quat_step));

    // Long runs: the quaternion stays unit length, and the matrix stays orthonormal
    Orientation long_quat;
    long_quat.set_mode(RotationMode::Quaternion);
    Orientation long_matrix;
    for (int i = 0; i < 10000; ++i) {
        long_quat.rotate(Vec3{1.0, 1.0, 0.0}, radians(3.7));
        long_matrix.rotate(Vec3{1.0, 1.0, 0.0}, radians(3.7));
    }
    assert(long_quat.error() < 1e-9);
    assert(long_matrix.error() < 1e-9);

    // A key press turns the cube one 10-degree step about Z
    RotationLab lab;
    lab.apply(Command::RotateZ);
    assert(nearly_equal(lab.model().at(1, 0), std::sin(radians(10.0))));

    // Spin is toggled, and it only moves the cube while on
    lab.apply(Command::ToggleSpin);
    assert(lab.spinning());
    const Mat3 before_spin = lab.orientation().matrix();
    lab.update(0.5);
    assert(same_mat(lab.orientation().matrix(), Mat3::rotation_y(radians(22.5)) * before_spin));
    lab.apply(Command::ToggleSpin);
    const Mat3 frozen = lab.orientation().matrix();
    lab.update(1.0);
    assert(same_mat(lab.orientation().matrix(), frozen));

    // Arrow toggle, mode switch, and reset
    lab.apply(Command::ToggleArrow);
    assert(!lab.arrow_visible());
    lab.apply(Command::UseQuaternion);
    assert(lab.orientation().mode() == RotationMode::Quaternion);
    lab.apply(Command::Reset);
    assert(same_mat(lab.orientation().matrix(), Mat3::identity()));

    std::cout << "Orientation tests passed!\n";
    return 0;
}
