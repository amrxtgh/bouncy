#include <cassert>
#include <cmath>
#include <iostream>

#include "core/scenes/lab.h"
#include "sim/lab/controls.cpp"

static bool same_mat(const mat3& a, const mat3& b) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (!NearlyEqual(a.E[row][col], b.E[row][col])) {
                return false;
            }
        }
    }
    return true;
}

static bool same_vec(v3 a, v3 b) {
    return NearlyEqual(a.x, b.x) && NearlyEqual(a.y, b.y) && NearlyEqual(a.z, b.z);
}

static lab_view shown = {};

static lab_state new_lab(void) {
    lab_state lab;
    InitializeLab(&lab);
    return lab;
}

// One frame with a single key pressed.
static void press(lab_state* lab, key k) {
    app_input input = {};
    input.Keys[k].EndedDown = true;
    input.Keys[k].HalfTransitionCount = 1;
    UpdateLab(lab, &shown, &input, 0.0);
}

static void step_time(lab_state* lab, f64 dt) {
    app_input input = {};
    UpdateLab(lab, &shown, &input, dt);
}

int main() {
    const v3 x_axis{1.0, 0.0, 0.0};
    const v3 y_axis{0.0, 1.0, 0.0};
    const v3 z_axis{0.0, 0.0, 1.0};

    // Reset returns to the identity
    lab_state reset_test = new_lab();
    RotateOrientation(&reset_test, z_axis, Radians(30.0));
    ResetOrientation(&reset_test);
    assert(same_mat(GetRotation(&reset_test), Identity3()));

    // Nine 10-degree steps about Z make 90 degrees, in both modes
    lab_state matrix_mode = new_lab();
    lab_state quat_mode = new_lab();
    SetRotationMode(&quat_mode, Rotation_Quaternion);
    for (int i = 0; i < 9; ++i) {
        RotateOrientation(&matrix_mode, z_axis, Radians(10.0));
        RotateOrientation(&quat_mode, z_axis, Radians(10.0));
    }
    assert(same_vec(GetRotation(&matrix_mode) * x_axis, v3{0.0, 1.0, 0.0}));
    assert(same_mat(GetRotation(&matrix_mode), GetRotation(&quat_mode)));

    // Each step multiplies on the left: X then Y gives Y * X
    lab_state order = new_lab();
    RotateOrientation(&order, x_axis, Radians(90.0));
    RotateOrientation(&order, y_axis, Radians(90.0));
    assert(same_mat(GetRotation(&order), YRotation(Radians(90.0)) * XRotation(Radians(90.0))));

    // Switching modes keeps the orientation, in both directions
    lab_state switching = new_lab();
    RotateOrientation(&switching, v3{1.0, 2.0, 3.0}, Radians(40.0));
    RotateOrientation(&switching, x_axis, Radians(25.0));
    const mat3 before_switch = GetRotation(&switching);
    SetRotationMode(&switching, Rotation_Quaternion);
    assert(same_mat(GetRotation(&switching), before_switch));
    RotateOrientation(&switching, y_axis, Radians(15.0));
    const mat3 after_quat_step = GetRotation(&switching);
    SetRotationMode(&switching, Rotation_Matrix);
    assert(same_mat(GetRotation(&switching), after_quat_step));

    // Long runs: the quaternion stays unit length, and the matrix stays orthonormal
    lab_state long_quat = new_lab();
    SetRotationMode(&long_quat, Rotation_Quaternion);
    lab_state long_matrix = new_lab();
    for (int i = 0; i < 10000; ++i) {
        RotateOrientation(&long_quat, v3{1.0, 1.0, 0.0}, Radians(3.7));
        RotateOrientation(&long_matrix, v3{1.0, 1.0, 0.0}, Radians(3.7));
    }
    assert(RotationError(&long_quat) < 1e-9);
    assert(RotationError(&long_matrix) < 1e-9);

    // A key press turns the cube one 10-degree step about Z
    lab_state lab = new_lab();
    press(&lab, Key_Z);
    assert(NearlyEqual(ToMat4(GetRotation(&lab)).E[1][0], std::sin(Radians(10.0))));

    // Spin is toggled, and it only moves the cube while on
    press(&lab, Key_Space);
    assert(lab.Spinning);
    const mat3 before_spin = GetRotation(&lab);
    step_time(&lab, 0.5);
    assert(same_mat(GetRotation(&lab), YRotation(Radians(22.5)) * before_spin));
    press(&lab, Key_Space);
    const mat3 frozen = GetRotation(&lab);
    step_time(&lab, 1.0);
    assert(same_mat(GetRotation(&lab), frozen));

    // Arrow toggle, mode switch, and reset
    press(&lab, Key_V);
    assert(shown.ArrowHidden);
    press(&lab, Key_Q);
    assert(lab.Mode == Rotation_Quaternion);
    press(&lab, Key_R);
    assert(same_mat(GetRotation(&lab), Identity3()));

    // The recorded step reproduces the current rotation from the one before it
    const f64 radians_step = Radians(30.0);
    lab_state stepped = new_lab();
    RotateOrientation(&stepped, x_axis, radians_step);
    RotateOrientation(&stepped, y_axis, radians_step);
    assert(stepped.HasStep);
    assert(same_mat(AxisAngle3(stepped.StepAxis, stepped.StepAngle) * stepped.MatrixBefore, stepped.Matrix));
    ResetOrientation(&stepped);
    assert(!stepped.HasStep);

    std::cout << "Orientation tests passed!\n";
    return 0;
}
