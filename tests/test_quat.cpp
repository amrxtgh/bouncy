#include "core/math/quat.h"
#include "core/math/mat3.h"
#include "core/math/math_utils.h"

#include <cassert>
#include <iostream>

static bool same_vec(Vec3 a, Vec3 b) {
    return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

static bool same_quat(Quat a, Quat b) {
    return nearly_equal(a.w, b.w) && nearly_equal(a.x, b.x)
        && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

int main() {
    const Vec3 v{1.0, 2.0, 3.0};
    const Quat q = Quat::from_axis_angle(Vec3{0.0, 0.0, 1.0}, radians(90.0));

    // Identity leaves a vector unchanged
    assert(same_vec(Quat::identity().rotate(v), v));

    // 90 degrees around Z turns X into Y
    assert(same_vec(q.rotate(Vec3{1.0, 0.0, 0.0}), Vec3{0.0, 1.0, 0.0}));

    // to_mat3 matches the matrix rotation
    const Mat3 from_quat = q.to_mat3();
    const Mat3 from_matrix = Mat3::rotation_z(radians(90.0));

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            assert(nearly_equal(from_quat.at(row, col), from_matrix.at(row, col)));
        }
    }

    // q * conj(q) is identity
    assert(same_quat(q * q.conjugate(), Quat::identity()));

    // Composition: (q2 * q1) rotates like q1 first, then q2
    const Quat q1 = Quat::from_axis_angle(Vec3{1.0, 0.0, 0.0}, radians(30.0));
    const Quat q2 = Quat::from_axis_angle(Vec3{0.0, 1.0, 0.0}, radians(70.0));
    assert(same_vec((q2 * q1).rotate(v), q2.rotate(q1.rotate(v))));

    // -q gives the same rotation
    const Quat negated{-q.w, -q.x, -q.y, -q.z};
    assert(same_vec(negated.rotate(v), q.rotate(v)));

    // Slerp hits both endpoints and the halfway angle
    const Quat start = Quat::identity();
    const Quat end = q;
    const Quat halfway = Quat::from_axis_angle(Vec3{0.0, 0.0, 1.0}, radians(45.0));

    assert(same_quat(Quat::slerp(start, end, 0.0), start));
    assert(same_quat(Quat::slerp(start, end, 1.0), end));
    assert(same_quat(Quat::slerp(start, end, 0.5), halfway));

    // Repeated multiplication drifts off unit length; normalized() fixes it
    const Quat step{1.01, 0.1, 0.02, 0.0};
    Quat acc = Quat::identity();
    for (int i = 0; i < 200; ++i) {
        acc = acc * step;
    }
    assert(!nearly_equal(acc.norm(), 1.0));
    assert(nearly_equal(acc.normalized().norm(), 1.0));

    std::cout << "Quat tests passed!\n";
    return 0;
}
